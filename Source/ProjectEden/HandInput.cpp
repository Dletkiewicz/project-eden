#include "EdenCamera.h"
#include "EdenCalf.h"
#include "EdenMenu.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "Components/SphereComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

bool AEdenController::InputKey(const FInputKeyEventArgs& Params)
{
    if (auto* Menu=Cast<AEdenMenu>(GetHUD()); Menu && Menu->Handle(Params)) return true;
    if ((Params.Key==EKeys::LeftMouseButton || Params.Key==EKeys::RightMouseButton) && Params.Viewport &&
        (Params.Event==IE_Pressed || Params.Event==IE_DoubleClick))
    {
        (Params.Key==EKeys::LeftMouseButton ? PressPixel : RightPressPixel)=FVector2D(Params.Viewport->GetMouseX(),Params.Viewport->GetMouseY());
    }
    return Super::InputKey(Params);
}

void AEdenCamera::CenterPointer()
{
    if (Village) Village->FocusAgora(INDEX_NONE);
    if (Calf) Calf->Cancel();
    SettleTime=0;
    bPitchEye=false;
    bJump=false;
    HandSize=WristRoll=WristPitch=0;
    ContactTilt=FQuat::Identity;
    CameraWeights=FVector::ZeroVector;
    GripAlpha=DragAlpha=HoverAlpha=0;
    MouseStep=FVector2D::ZeroVector;
    TapRock=INDEX_NONE;
    ClickAge=10;
    bSwing=bDrag=bChord=false;
    Hover=INDEX_NONE;
    Edge=0;
    Gesture=FVector2D::ZeroVector;
}

void AEdenCamera::SetPointer(FVector2D UV)
{
    if (Calf) Calf->Cancel();
    StartUV=UV;
    Pointer=Screen*UV;
    bRecenter=true;
}

FVector AEdenCamera::PointerRay(FVector2D Pixel) const
{
    // Match the camera's vertical projection at any viewport aspect.
    const double Focal=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.)));
    return (GetActorForwardVector()*Focal+GetActorRightVector()*(Pixel.X-Screen.X*.5)
        +GetActorUpVector()*(Screen.Y*.5-Pixel.Y)).GetSafeNormal();
}

// Left-button navigation uses the surface behind portable scenery.
static FVector TraceGround(UWorld& World,const AEdenIsland& Island,
    const TMap<int32,TWeakObjectPtr<UShapeComponent>>& Bodies,const FVector& Eye,const FVector& Ray,double Arm)
{
    const double Sea=Island.Grid.Sea*100.;
    double Distance=FMath::Clamp(Arm*300.,15000.,800000.);
    if (Ray.Z<-.0001) Distance=FMath::Min(Distance,(Sea-Eye.Z)/Ray.Z);
    FCollisionQueryParams Query;
    for (const auto& Pair:Bodies) Query.AddIgnoredComponent(Pair.Value.Get());
    FHitResult Hit;
    if (World.LineTraceSingleByChannel(Hit,Eye,Eye+Ray*Distance,ECC_PhysicsBody,Query))
        Distance=Hit.Distance;
    else if (Ray.Z<-.01 && Distance<=30000.)
    {
        // Chaos can miss a shared triangle edge. Keep pickups on the visible
        // heightfield instead of letting the hand pass through to sea level.
        auto Height=[&](double D)
        {
            const FVector P=Eye+Ray*D;
            const auto XY=Island.Grid.SourceXY(P);
            return P.Z-Island.Grid.Ground(XY.X,XY.Y)*100.;
        };
        if (Height(Distance)<-1.)
        {
            double Low=0.,High=Distance;
            for (int32 I=0;I<16;++I)
            {
                const double Mid=(Low+High)*.5;
                if (Height(Mid)>0.) Low=Mid; else High=Mid;
            }
            Distance=High;
        }
    }
    return Eye+Ray*Distance;
}

void AEdenCamera::TracePointer()
{
    Ray=PointerRay(Pointer);
    const FVector Eye=GetActorLocation();
    Contact=TraceGround(*GetWorld(),*Island,Bodies,Eye,Ray,Arm);
    DropPoint=Contact;
    if (Village)
    {
        Village->Hover=-1;
        auto& Stock=Village->Supply;
        Stock.Field=Stock.Pile=-1;
        Stock.HoverKind=EVillageResource::None;
        Village->StoreHover=Village->StorageAt(Contact);
        if (Stock.Busy())
        {
            Hover=INDEX_NONE;
            TraceSupply();
            return;
        }
        if (Village->Held>=0)
        {
            Hover=INDEX_NONE;
            const auto& P=Village->People[Village->Held];
            double Best=FVector::Dist(Contact,Eye);
            for (int32 Id:Village->Towns[P.Town].Sites)
            {
                const auto& S=Village->Sites[Id];
                if (S.Item<0 || S.bRemoved) continue;
                const auto& Item=Island->Items[S.Item];
                if (Item.bHarvested || Item.bUprooted || !Item.bTree ||
                    !FMath::LineBoxIntersection(Item.Bounds.ExpandBy(25.),Eye,Eye+Ray*Best,Ray*Best)) continue;
                if (Island->TraceTree(Item,Eye,Ray,Best)) DropPoint=S.Source;
            }
            if (P.Life==EVillageLife::Adult)
                for (const auto& Q:Village->People)
                {
                    if (Q.Id==P.Id || Q.Town!=P.Town || !Q.bAlive || Q.bHeld ||
                        Q.bFemale==P.bFemale || Q.Life!=EVillageLife::Adult) continue;
                    const FVector V=Q.Position+FVector(0,0,85.*Q.Height)-Eye;
                    const double D=V|Ray;
                    const double Det=FMath::Square(65.*Q.Height)-(V-Ray*D).SizeSquared();
                    if (D>0 && Det>=0 && D-FMath::Sqrt(Det)<Best)
                    {
                        Best=D-FMath::Sqrt(Det);
                        DropPoint=Q.Position;
                    }
                }
            Village->DropPointPreview=DropPoint;
            double Depth=FVector::Dist(Contact,Eye);
            TraceVillage(Depth);
            return;
        }
    }
    const double Distance=FVector::Distance(Contact,Eye);
    const int32 Previous=Hover;
    Hover=INDEX_NONE;
    if (Held!=INDEX_NONE)
    {
        // Find the lifted rock center whose grip projects onto the mouse.
        // On very low views prefer safe ground clearance to exact projection.
        const auto& Grid=Island->Grid;
        const auto& Item=Island->Items[Held];
        const double Radius=Item.bTree ? Item.PickExtent.Z : HalfHeight(Bodies[Held].Get());
        const FVector Top=GripOffset();
        double Far=Distance, Near=FMath::Min(Far,FMath::Max(2.*Radius,Distance*.12));
        // Long trees need space below the grip when viewed at a grazing angle.
        if (Item.bTree) Near=FMath::Min(Far,FMath::Max(Near,3.55*Radius));
        if (Ray.Z<-.01)
        {
            for (int32 I=0; I<18; ++I)
            {
                const double Mid=(Near+Far)*.5;
                const FVector Center=Eye+Ray*Mid-Top;
                const auto XY=Grid.SourceXY(Center);
                const double Floor=100.*FMath::Max(Grid.Sea,Grid.Ground(XY.X,XY.Y));
                if (Center.Z<Floor+CarryHeight*100.+Radius) Far=Mid;
                else Near=Mid;
            }
        }
        Contact=Eye+Ray*Far-Top;
        return;
    }
    double Best=Distance;
    // Tree bounds are a broad phase only. Never let an empty corner shorten the ray.
    for (int32 I=0; I<Island->Items.Num(); ++I)
    {
        const auto& Item=Island->Items[I];
        if (Item.bHarvested || (!Item.bTree && !Item.bFence)) continue;
        const FVector Center=Item.Bounds.GetCenter();
        const double Depth=(Center-Eye).Dot(Ray);
        // In the overview, tiny silhouettes should not steal terrain navigation.
        // This angular threshold corresponds to about 12 pixels at 1080p.
        if (2.*Item.PickExtent.GetMax()<Depth*.009) continue;
        // Include the maximum world-space wind offset in the tree broad phase.
        const double Pad=Item.bTree ? 25. : FMath::Clamp(Depth*.004,2.,25.)+(Previous==I ? 5. : 0.);
        if (Depth<=0 || !FMath::LineBoxIntersection(Item.Bounds.ExpandBy(Pad),Eye,Eye+Ray*Best,Ray*Best)) continue;
        if (Item.bTree)
        {
            if (Island->TraceTree(Item,Eye,Ray,Best)) Hover=I;
            continue;
        }
        const auto* Body=Bodies.FindRef(I).Get();
        const FQuat Rotation=Body ? Body->GetComponentQuat() : Item.Original.GetRotation();
        const FVector Start=Rotation.UnrotateVector(Eye-Center);
        const FVector Extent=Item.PickExtent+FVector(Pad);
        FVector Point,Normal;
        float Time;
        if (FMath::LineExtentBoxIntersection(FBox(-Extent,Extent),Start,Start+Rotation.UnrotateVector(Ray)*Best,
            FVector::ZeroVector,Point,Normal,Time) && Time>=0. && Time<1.)
        {
            Best*=Time;
            Hover=I;
        }
    }
    for (const auto& Pair:Bodies)
    {
        const auto& Item=Island->Items[Pair.Key];
        if (Item.bTree || Item.bFence || Item.bCarriedByCalf) continue;
        const auto* Body=Pair.Value.Get();
        FVector To=Body->GetComponentLocation()-Eye;
        const double Depth=To.Dot(Ray);
        const double Radius=HalfHeight(Body)+FMath::Min(45.,Depth*.009);
        const double D2=(To-Depth*Ray).SizeSquared();
        // A narrow exit band avoids rapid changes at a silhouette. Never
        // enlarge the depth of a hit or occlude a closer candidate.
        const double Margin=Previous==Pair.Key ? FMath::Min(10.,Depth*.0025) : 0.;
        if (Depth<=0 || D2>FMath::Square(Radius+Margin)) continue;
        const double Front=Depth-FMath::Sqrt(FMath::Max(0.,Radius*Radius-D2));
        if (Front<Best)
        {
            Best=Front;
            Hover=Pair.Key;
        }
    }
    if (Village)
    {
        TraceVillage(Best);
        if (Hover<0 && Village->Hover<0) TraceSupply();
    }
    if (Hover!=INDEX_NONE || (Village && Village->Hover>=0)) Contact=Eye+Ray*Best;
}

void AEdenCamera::ReadPointer(APlayerController* PC,float Seconds)
{
    int32 W,H;
    PC->GetViewportSize(W,H);
    if (W<2 || H<2) return;
    Screen=FVector2D(W,H);
    float X=0,Y=0;
    MouseStep=FVector2D::ZeroVector;
    if (bRecenter)
    {
        Pointer=Screen*StartUV;
        if (!bCheckInput) PC->SetMouseLocation(FMath::RoundToInt(Pointer.X),FMath::RoundToInt(Pointer.Y));
        bRecenter=false;
    }
    else if (bCheckInput || PC->GetMousePosition(X,Y))
    {
        FVector2D Next(FMath::Clamp(double(X),0.,Screen.X),FMath::Clamp(double(Y),0.,Screen.Y));
        if (bCheckInput) Next=TestPhase>=6 ? TestPointer : Pointer;
        MouseStep=Next-Pointer;
        Pointer=Next;
    }
    if (Calf && Calf->Close) return;
    bool Left=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    bool Right=PC->IsInputKeyDown(EKeys::RightMouseButton);
    bool Middle=PC->IsInputKeyDown(EKeys::MiddleMouseButton);
    if (!Left && !Right) bChord=false;
    if (Left && Right) bChord=true;
    const FVector2D Step=MouseStep*(900./H);
    const double Border=H*.05;
    ClickAge+=Seconds;
    const bool Pressed=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool Released=PC->WasInputKeyJustReleased(EKeys::LeftMouseButton);
    if (Pressed || Middle || Right) SettleTime=0;
    if (Pressed)
    {
        const FVector2D Current=Pointer;
        if (auto* Input=Cast<AEdenController>(PC); Input && Input->PressPixel.IsSet() && !bCheckInput)
        {
            const FVector2D Start=Input->PressPixel.GetValue();
            if (Start.X>=0 && Start.Y>=0 && Start.X<W && Start.Y<H) Pointer=Start;
            Input->PressPixel.Reset();
            // Some devices coalesce all positions into the final coordinate.
            if (Pointer.Equals(Current,1.) && MouseStep.Size()>H*.08)
                Pointer=Current-MouseStep;
        }
        TracePointer();
        Edge=(Pointer.X<W*.055 || Pointer.X>W*.945) ? 1 :
            (Pointer.Y<Border || Pointer.Y>H-Border) ? 2 : 0;
        bJump=ClickAge<.32 && (Pointer-AnchorPixel).Size()<H*.015 && !bChord && !Edge;
        ClickAge=bJump ? 10 : 0;
        AnchorPixel=Pointer;
        BeginDrag();
        if (bJump) DesiredFocus=FIslandGrid::SourceXY(GroundAnchor);
        else if (!Edge && !bChord) DesiredFocus=Focus;
        Pointer=Current;
        MouseStep=Current-AnchorPixel;
    }
    // Finish the last segment of a quick drag even if mouse-up arrives
    // before the next game tick. Never follow subsequent free cursor motion.
    if (Released && (bDrag || (Pressed && !Edge && !bJump)) && !bChord && !Middle)
    {
        ReleasePixel=Pointer;
        SettleTime=.30;
        if ((ReleasePixel-AnchorPixel).Size()>Screen.Y*.015) ClickAge=10;
        UE_LOG(LogTemp,Display,TEXT("EDEN_PAN release deltaPx=%.1f"),(ReleasePixel-AnchorPixel).Size());
    }
    if (!Left) { Edge=0; bJump=false; }
    const bool WasDragging=bDrag;
    bDrag=Left && !Edge && !bChord && !Middle && !bJump;
    if (Soundscape && bDrag && !WasDragging && GroundAnchor.Z>Island->Grid.Sea*100.+1.)
        Soundscape->Play(EEdenCue::Land,GroundAnchor);
    if (bChord || Middle)
    {
        bSwing=false;
        DesiredAzimuth-=Step.X*.24;
        if (bChord) DesiredArm*=FMath::Exp(Step.Y*.006);
        else DesiredTilt+=Step.Y*.2;
    }
    else if (Edge) EdgeMotion(MouseStep);
}

void AEdenCamera::EdgeMotion(FVector2D Step)
{
    if (Edge==1)
    {
        const FVector2D A=Pointer-Step-Screen*.5, B=Pointer-Screen*.5;
        if (FMath::Min(A.Size(),B.Size())>Screen.Y*.1)
            DesiredAzimuth+=FMath::RadiansToDegrees(FMath::Atan2(A.X*B.Y-A.Y*B.X,A.Dot(B)));
    }
    else if (Edge==2)
    {
        // A pitch gesture starts as the hand leaves the edge band.
        if (!bPitchEye && (Pointer.Y<Screen.Y*.06 || Pointer.Y>Screen.Y*.94)) return;
        bPitchEye=true;
        const double Delta=Step.Y/Screen.Y;
        DesiredTilt=FMath::Clamp(DesiredTilt-Delta*122.5,-30.,78.75);
    }
}

void AEdenCamera::Zoom(double Wheel)
{
    if (Wheel==0.) return;
    SettleTime=0;
    bPitchEye=false;
    DesiredArm*=FMath::Exp(-Wheel*.16);
}

void AEdenCamera::BeginDrag()
{
    GroundAnchor=TraceGround(*GetWorld(),*Island,Bodies,GetActorLocation(),PointerRay(Pointer),Arm);
    const auto& Grid=Island->Grid;
    DragOrigin=Grid.World(Focus.X,Focus.Y,FMath::Max(Grid.Sea,Grid.Ground(Focus.X,Focus.Y))+TargetHeight);
    const FVector Forward=GetActorForwardVector().GetSafeNormal2D();
    const double Span=FMath::Clamp(Arm*2.35,15.,120.);
    const auto Start=Grid.SourceXY(GetActorLocation());
    const auto End=Grid.SourceXY(GetActorLocation()+Forward*(Span*100.));
    const double Grade=FMath::Clamp((Grid.Ground(End.X,End.Y)-Grid.Ground(Start.X,Start.Y))/Span,-.11,.11);
    DragNormal=FVector::UpVector-Forward*Grade;
}

void AEdenCamera::PinGround(float Seconds)
{
    if (!bDrag && SettleTime<=0.) return;
    if (!bDrag) SettleTime=FMath::Max(0.,SettleTime-Seconds);
    const auto& Grid=Island->Grid;
    const FVector Direction=PointerRay(bDrag ? Pointer : ReleasePixel);
    const FVector Eye=GetActorLocation();
    const double Denom=Direction.Dot(DragNormal);
    if (Denom>=-.055) return;
    const double Depth=(GroundAnchor-Eye).Dot(DragNormal)/Denom;
    if (Depth<=0.) return;
    const FVector2D Error=Grid.SourceXY(GroundAnchor)-Grid.SourceXY(Eye+Direction*Depth);
    const double Limit=FMath::Min(1.-FMath::Exp((bDrag ? -6. : -16.)*Seconds),
        Arm*3.*Seconds/FMath::Max(.0001,Error.Size()));
    Focus+=Error*Limit;
    Focus.X=FMath::Clamp(Focus.X,900.,3580.);
    Focus.Y=FMath::Clamp(Focus.Y,1380.,3900.);
    DesiredFocus=Focus;
    const double Plane=(DragOrigin-Grid.World(Focus.X,Focus.Y,0.)).Dot(DragNormal)*.01;
    TargetHeight=Plane-FMath::Max(Grid.Sea,Grid.Ground(Focus.X,Focus.Y));
    UpdatePose(0);
}

void AEdenCamera::RockInput(bool Pressed,bool Released,float Seconds)
{
    if (bChord || bDrag)
    {
        TapRock=INDEX_NONE;
        bSwing=false;
        return;
    }
    if (Pressed)
    {
        TapRock=INDEX_NONE;
        if (Village && Village->Supply.Busy()) { SupplyInput(); return; }
        if (Village && Village->Held>=0) { VillageInput(false); return; }
        if (Held!=INDEX_NONE) Action(true);
        else
        {
            TapPixel=Pointer;
            // A quick pickup may move off the object before the next tick.
            if (auto* PC=Cast<AEdenController>(GetController()); PC && PC->RightPressPixel && !bCheckInput && !bRockCheck && !bDepthCheck && !bPickupCheck)
            {
                const FVector2D Start=PC->RightPressPixel.GetValue();
                if (Start.X>=0 && Start.Y>=0 && Start.X<Screen.X && Start.Y<Screen.Y)
                    TapPixel=Start;
                PC->RightPressPixel.Reset();
            }
            const FVector2D Current=Pointer;
            Pointer=TapPixel;
            TracePointer();
            const int32 Hit=Hover;
            Pointer=Current;
            if (Village && Village->Hover>=0) VillageInput(false);
            else if (Hit!=INDEX_NONE && Island->Items[Hit].bRock && HalfHeight(Bodies[Hit].Get())>=60.)
            {
                TapRock=Hit;
                TapTime=0.;
            }
            else if (Hit>=0 || !Village || !SupplyInput()) Grab(Hit);
            TracePointer();
        }
    }
    if (TapRock!=INDEX_NONE)
    {
        if (!Pressed) TapTime+=Seconds;
        const bool Pickup=TapTime>=.20 || (Pointer-TapPixel).Size()>Screen.Y*.009;
        if (Pickup || Released)
        {
            const int32 Index=TapRock;
            TapRock=INDEX_NONE;
            if (Pickup || !SplitRock(Index)) Grab(Index);
            TracePointer();
        }
    }
    if (Released && bSwing) Action(false);
}

void AEdenCamera::Action(bool bDown)
{
    if (bDown)
    {
        if (Held==INDEX_NONE) Grab(Hover);
        else
        {
            bSwing=true;
            SwingDistance=0;
            Gesture=FVector2D::ZeroVector;
        }
    }
    else if (bSwing)
    {
        Release(false,SwingDistance<8);
        bSwing=false;
    }
}

void AEdenCamera::SteerFlight(float Seconds)
{
    if (Flying==INDEX_NONE) return;
    auto* Body=Bodies[Flying].Get();
    ThrowTime+=Seconds;
    if (ThrowTime>.65 || !Body->IsSimulatingPhysics() || Body->GetPhysicsLinearVelocity().Z<0)
    {
        Flying=INDEX_NONE;
        return;
    }
    if (!bDrag && !bChord)
        Body->AddForce(GetActorRightVector()*FMath::Clamp(MouseStep.X*2./FMath::Max(Seconds,.001f),-1150.,1150.),NAME_None,true);
}
