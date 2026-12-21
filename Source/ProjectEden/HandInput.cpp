#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Components/SphereComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

void AEdenCamera::CenterPointer()
{
    bRecenter=true;
    bZoomPin=bJump=false;
    HandSize=WristRoll=0;
    ClickAge=10;
    bSwing=bDrag=bChord=false;
    Hover=INDEX_NONE;
    Edge=0;
    Pointer=Screen*.5;
    Gesture=FVector2D::ZeroVector;
}

FVector AEdenCamera::PointerRay(FVector2D Pixel) const
{
    // Match the camera's vertical projection at any viewport aspect.
    const double Focal=Screen.Y*2./(3.*FMath::Tan(FMath::DegreesToRadians(35.)));
    return (GetActorForwardVector()*Focal+GetActorRightVector()*(Pixel.X-Screen.X*.5)
        +GetActorUpVector()*(Screen.Y*.5-Pixel.Y)).GetSafeNormal();
}

void AEdenCamera::TracePointer()
{
    Ray=PointerRay(Pointer);
    const FVector Eye=GetActorLocation();
    const double Sea=Island->Grid.Sea*100.;
    double Distance=FMath::Clamp(Arm*300.,15000.,800000.);
    if (Ray.Z<-.0001) Distance=FMath::Min(Distance,(Sea-Eye.Z)/Ray.Z);
    FCollisionQueryParams Query;
    for (const auto& Pair:Bodies) Query.AddIgnoredComponent(Pair.Value.Get());
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Ray*Distance,ECC_PhysicsBody,Query))
        Distance=Hit.Distance;
    Contact=Eye+Ray*Distance;
    Hover=INDEX_NONE;
    if (Held!=INDEX_NONE) return;
    double Best=Distance;
    for (const auto& Pair:Bodies)
    {
        const auto* Body=Pair.Value.Get();
        FVector To=Body->GetComponentLocation()-Eye;
        const double Depth=To.Dot(Ray);
        const double Radius=Body->GetScaledSphereRadius()+FMath::Min(45.,Depth*.009);
        const double D2=(To-Depth*Ray).SizeSquared();
        if (Depth<=0 || D2>Radius*Radius) continue;
        const double Front=Depth-FMath::Sqrt(Radius*Radius-D2);
        if (Front<Best)
        {
            Best=Front;
            Hover=Pair.Key;
        }
    }
    if (Hover!=INDEX_NONE) Contact=Eye+Ray*Best;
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
        Pointer=Screen*.5;
        PC->SetMouseLocation(W/2,H/2);
        bRecenter=false;
    }
    else if (bCheckInput || PC->GetMousePosition(X,Y))
    {
        FVector2D Next(FMath::Clamp(double(X),0.,Screen.X),FMath::Clamp(double(Y),0.,Screen.Y));
        if (bCheckInput) Next=TestPhase>=6 ? TestPointer : Pointer;
        MouseStep=Next-Pointer;
        Pointer=Next;
    }
    bool Left=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    bool Right=PC->IsInputKeyDown(EKeys::RightMouseButton);
    bool Middle=PC->IsInputKeyDown(EKeys::MiddleMouseButton);
    if (!Left && !Right) bChord=false;
    if (Left && Right) bChord=true;
    const FVector2D Step=MouseStep*(900./H);
    const double Border=H*.02;
    ClickAge+=Seconds;
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        TracePointer();
        Edge=(Pointer.X<Border || Pointer.X>W-Border) ? 1 :
            (Pointer.Y<Border || Pointer.Y>H-Border) ? 2 : 0;
        bJump=ClickAge<.32 && (Pointer-AnchorPixel).Size()<H*.015 && !bChord && !Edge;
        ClickAge=bJump ? 10 : 0;
        AnchorPixel=Pointer;
        GroundAnchor=Contact;
        bZoomPin=false;
        if (bJump) DesiredFocus=FIslandGrid::SourceXY(Contact);
        else if (!Edge && !bChord) DesiredFocus=Focus;
    }
    if (!Left) { Edge=0; bJump=false; }
    bDrag=Left && !Edge && !bChord && !Middle && !bJump;
    if (bChord || Middle)
    {
        bZoomPin=bSwing=false;
        DesiredAzimuth-=Step.X*.24;
        if (bChord) DesiredArm*=FMath::Exp(Step.Y*.006);
        else DesiredTilt+=Step.Y*.2;
    }
    else if (Edge==1)
    {
        const FVector2D A=Pointer-MouseStep-Screen*.5, B=Pointer-Screen*.5;
        if (FMath::Min(A.Size(),B.Size())>H*.1)
            DesiredAzimuth-=FMath::RadiansToDegrees(FMath::Atan2(A.X*B.Y-A.Y*B.X,A.Dot(B)));
    }
    else if (Edge==2) DesiredTilt-=Step.Y*.25;
}

void AEdenCamera::ZoomAtPointer(double Wheel)
{
    if (Wheel==0.) return;
    if (!bDrag && !bChord && !Edge)
    {
        TracePointer();
        GroundAnchor=Contact;
        AnchorPixel=Pointer;
        bZoomPin=Ray.Z<-.08;
        if (bZoomPin) DesiredFocus=Focus;
    }
    DesiredArm*=FMath::Exp(-Wheel*.16);
}

void AEdenCamera::PinGround(float Seconds)
{
    if (!bDrag && !bZoomPin) return;
    // Keep the original depth plane even as the cursor crosses roofs or sky.
    const FVector Direction=PointerRay(bDrag ? Pointer : AnchorPixel);
    const FVector Eye=GetActorLocation();
    if (Direction.Z>=-.06 || Eye.Z<=GroundAnchor.Z)
    {
        bZoomPin=false;
        return;
    }
    const double T=(GroundAnchor.Z-Eye.Z)/Direction.Z;
    const FVector2D Error=FIslandGrid::SourceXY(GroundAnchor)-FIslandGrid::SourceXY(Eye+Direction*T);
    const double Response=bDrag ? 35. : 52.;
    const double Limit=FMath::Min(1.-FMath::Exp(-Response*Seconds),
        Arm*3.*Seconds/FMath::Max(.0001,Error.Size()));
    Focus+=Error*Limit;
    Focus.X=FMath::Clamp(Focus.X,900.,3580.);
    Focus.Y=FMath::Clamp(Focus.Y,1380.,3900.);
    DesiredFocus=Focus;
    UpdatePose(0);
    if (bZoomPin && FMath::Abs(DesiredArm-Arm)<.001*Arm) bZoomPin=false;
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
