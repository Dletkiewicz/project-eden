#include "EdenCamera.h"
#include "EdenCalf.h"
#include "EdenMenu.h"
#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "Serialization/JsonSerializer.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

AEdenMode::AEdenMode()
{
    HUDClass=AEdenMenu::StaticClass();
    DefaultPawnClass=AEdenCamera::StaticClass();
    PlayerControllerClass=AEdenController::StaticClass();
}

AEdenCamera::AEdenCamera()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Orbit"));
    RootComponent=Camera;
    // Keep the vertical extent of a 70-degree 16:9 view on widescreen displays.
    Camera->AspectRatio=16.f/9.f;
    Camera->FieldOfView=70;
    Camera->bOverrideAspectRatioAxisConstraint=true;
    Camera->AspectRatioAxisConstraint=AspectRatio_MaintainYFOV;
}

void AEdenCamera::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<AEdenIsland> It(GetWorld()); It; ++It) { Island=*It; break; }
    if (!Island) Island=GetWorld()->SpawnActor<AEdenIsland>();
    bRockCheck=FParse::Param(FCommandLine::Get(),TEXT("EdenRock"));
    bDepthCheck=FParse::Param(FCommandLine::Get(),TEXT("EdenDepth"));
    bPickupCheck=FParse::Param(FCommandLine::Get(),TEXT("EdenPickup"));
    bLiving=FParse::Param(FCommandLine::Get(),TEXT("EdenLiving"));
    bTour=FParse::Param(FCommandLine::Get(),TEXT("EdenTour"));
    FString Text;
    TSharedPtr<FJsonObject> ShotData;
    if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Local/Opening.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),ShotData) || !ShotData)
    {
        UE_LOG(LogTemp,Error,TEXT("Missing tutorial shot. Run Tools/land1.py"));
        View(0);
        return;
    }
    auto Point=[&](const TCHAR* Name)
    {
        const auto& V=ShotData->GetArrayField(Name);
        return FVector(V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber());
    };
    OpeningEye=Point(TEXT("eye"));
    OpeningTarget=Point(TEXT("target"));
    InitHand();
    LoadHand();
    InitVillage();
    InitSound();
    bCalfTest=FParse::Param(FCommandLine::Get(),TEXT("EdenCalfTest"));
    if ((!VillageTest || bBrainTest || FParse::Param(FCommandLine::Get(),TEXT("EdenGestureTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("EdenMindTest")) || FParse::Param(FCommandLine::Get(),TEXT("EdenLearningTest"))) &&
        (!AudioCheck || bCalfTest) && !bTour && !bLiving && !bCheckInput && !bDepthCheck && !bPickupCheck && !bRockCheck) InitCalf();
    View(4);
    SetPointer(FVector2D(.485,.729));

}

void AEdenCamera::View(int32 Index)
{
    Release(false,true);
    Offset=FVector2D::ZeroVector;
    struct FView { double X,Y,Distance,Yaw,Pitch; };
    static const FView Views[]={
        {1805,2525,501,74,19}, {1780,2685,83,56,22},
        {2170,2540,2630,86,67}, {1700,2290,241,30,8}
    };
    CenterPointer();
    FView V;
    TargetHeight=1.8;
    if (Index==4)
    {
        FVector Look=OpeningTarget-OpeningEye;
        V={OpeningTarget.X,OpeningTarget.Y,Look.Size(),Look.Rotation().Yaw,-Look.Rotation().Pitch};
        // The script and first drag demo share an eye and axis, but the
        // demonstration pivots at the terrain intersection farther along it.
        V.Distance=26.225;
        const FVector Pivot=OpeningEye+Look.GetSafeNormal()*V.Distance;
        V.X=Pivot.X;
        V.Y=Pivot.Y;
        TargetHeight=Pivot.Z-FMath::Max(Island->Grid.Sea,Island->Grid.Ground(V.X,V.Y));
    }
    else V=Views[Index];
    Focus=DesiredFocus=FVector2D(V.X,V.Y);
    Arm=DesiredArm=V.Distance;
    Azimuth=DesiredAzimuth=V.Yaw;
    Tilt=DesiredTilt=V.Pitch;
    Lift=0;
    UpdatePose(0);
    if (Index==4 && !bOpeningChecked)
    {
        const auto& G=Island->Grid;
        FVector Expected=G.World(OpeningEye.X,OpeningEye.Y,OpeningEye.Z);
        FVector Aim=G.World(OpeningTarget.X,OpeningTarget.Y,OpeningTarget.Z);
        double Error=FVector::Distance(GetActorLocation(),Expected);
        bool Facing=GetActorForwardVector().Dot((Aim-Expected).GetSafeNormal())>.999999;
        bool Right=GetActorRightVector().X>0;
        UE_LOG(LogTemp,Display,TEXT("EDEN_OPENING %s errorCm=%.4f yaw=%.4f pitch=%.4f"),
            Error<.01 && Facing && Right ? TEXT("PASS") : TEXT("FAIL"),Error,GetActorRotation().Yaw,GetActorRotation().Pitch);
        bOpeningChecked=true;
    }
}

void AEdenCamera::UpdatePose(float Seconds)
{
    const double Blend=1-FMath::Exp(-9.*Seconds);
    const double Orbit=1-FMath::Exp(-6.*Seconds);
    Focus+=(DesiredFocus-Focus)*Blend;
    Arm*=FMath::Pow(DesiredArm/Arm,Blend);
    Tilt+=(DesiredTilt-Tilt)*Orbit;
    Azimuth+=(DesiredAzimuth-Azimuth)*Orbit;
    const auto& Grid=Island->Grid;
    FRotator Rotation(-Tilt,Azimuth,0);
    if (bPitchEye)
    {
        const FVector Location=GetActorLocation();
        const FVector2D XY=Grid.SourceXY(Location);
        const FVector Look=FVector(XY.X,XY.Y,Location.Z*.01)+Rotation.Vector()*Arm;
        Focus=DesiredFocus=FVector2D(Look.X,Look.Y);
        TargetHeight=Look.Z-FMath::Max(Grid.Sea,Grid.Ground(Look.X,Look.Y));
        Lift=0;
        SetActorRotation(FRotator(-Tilt,-Azimuth,0));
        if (Edge!=2 && FMath::Abs(DesiredTilt-Tilt)<.01) bPitchEye=false;
        return;
    }
    FVector Target(Focus.X,Focus.Y,FMath::Max(Grid.Sea,Grid.Ground(Focus.X,Focus.Y))+TargetHeight);
    FVector Eye=Target-Rotation.Vector()*Arm;
    const double Floor=FMath::Max(Grid.Sea,Grid.Ground(Eye.X,Eye.Y));
    Eye.Z=FMath::Max(Eye.Z,Floor+2.6);
    Lift=FMath::Max(LiftAt(Grid.World(Eye.X,Eye.Y,Eye.Z)),Lift*(1-Blend));
    Eye.Z+=Lift;
    MinClearance=FMath::Min(MinClearance,Eye.Z-Floor);
    SetActorLocationAndRotation(Grid.World(Eye.X,Eye.Y,Eye.Z),(Grid.World(Target.X,Target.Y,Target.Z)-Grid.World(Eye.X,Eye.Y,Eye.Z)).Rotation());
}

void AEdenCamera::Tick(float Seconds)
{
    Super::Tick(Seconds);
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!Island || !PC || bMenuOpen) return;
    if (bCalfTest) { CheckCalf(Seconds); return; }
    if (AudioCheck) { CheckSound(Seconds); return; }
    if (VillageTest)
    {
        TestVillage(Seconds);
        // HandFrame already updates the listener once per recorded frame.
        if (!bBrainTest && !FParse::Param(FCommandLine::Get(),TEXT("EdenChargeFilm")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("EdenGestureTest")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("EdenMindTest")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("EdenLearningTest"))) Listen(Seconds);
        return;
    }
    if (!bInputReady && !bTour && !bRockCheck && !bPickupCheck && !bDepthCheck && !bLiving && !bCheckInput)
    {
        bInputReady=true;
        if (auto* Menu=Cast<AEdenMenu>(PC->GetHUD()))
        {
            Menu->Start(this);
            return;
        }
        PC->bShowMouseCursor=true;
        PC->DefaultMouseCursor=EMouseCursor::None;
        PC->CurrentMouseCursor=EMouseCursor::None;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways));
    }
#if !UE_BUILD_SHIPPING
    if (Calf)
    {
        auto& C=*Calf;
        auto& Mind=C.Experience;
        const auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
        if (Press(EKeys::F4))
        {
            Mind.Debug=!Mind.Debug;
            if (!Mind.Debug)
            {
                C.DebugPaused=false;
                if (C.DebugSpeed!=1.) UGameplayStatics::SetGlobalTimeDilation(this,1.f);
                C.DebugSpeed=1.;
            }
        }
        if (Mind.Debug)
        {
            if (Press(EKeys::F5)) C.DebugPaused=!C.DebugPaused;
            if (Press(EKeys::F7))
            {
                C.DebugSpeed=C.DebugSpeed<4. ? 2.*C.DebugSpeed : 1.;
                UGameplayStatics::SetGlobalTimeDilation(this,C.DebugSpeed);
            }
            if (Press(EKeys::F8))
            {
                const FString Path=FPaths::ProjectSavedDir()/TEXT("MindTrace.txt");
                const bool Saved=FFileHelper::SaveStringArrayToFile(Mind.Trace,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                UE_LOG(LogTemp,Display,TEXT("EDEN_TRACE_EXPORT success=%d rows=%d"),Saved,Mind.Trace.Num());
            }
            // Editing needs is restricted to an explicitly selected lab profile.
            FString Slot;
            if (FParse::Value(FCommandLine::Get(),TEXT("EdenMindSlot="),Slot))
            {
                if (Press(EKeys::F9)) C.Hunger=C.Hunger>.5 ? .05 : .85;
                if (Press(EKeys::F10)) C.Fatigue=C.Fatigue>.5 ? .05 : .85;
            }
            // Step the village and calf clocks together, leaving the renderer live.
            if (C.DebugPaused)
            {
                if (!Press(EKeys::F6)) return;
                Seconds=.1f;
            }
        }
    }
#endif
    TickSoil(Seconds);
    SyncBodies();
    if (bDepthCheck) { CheckDepth(Seconds); return; }
    if (bPickupCheck) { CheckPickup(Seconds); return; }
    if (bRockCheck) { CheckRock(Seconds); return; }
    if (bLiving) { CheckLivingHand(Seconds); return; }
    if (bTour && FParse::Param(FCommandLine::Get(),TEXT("EdenCompareOnly")))
    {
        CompareDemo();
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bTour)
    {
        Tour(Seconds);
        TracePointer();
        DrawHand(Seconds);
        return;
    }
    if (bCheckInput) CheckNavigation(PC,Seconds);
    TickVillage(Seconds);
    const bool Pressed=PC->WasInputKeyJustPressed(EKeys::RightMouseButton);
    const bool Released=PC->WasInputKeyJustReleased(EKeys::RightMouseButton);
    const bool Down=PC->IsInputKeyDown(EKeys::RightMouseButton);
    if (Calf && Calf->Close)
    {
        ReadPointer(PC,Seconds);
        HandFrame(Seconds,Pressed,Released,Down,false,false);
        return;
    }
    const FTransform LastView=GetActorTransform();
    if (Village && PC->WasInputKeyJustPressed(EKeys::F3)) Village->bDebug=!Village->bDebug;
    auto Key=[PC](FKey K){ return PC->IsInputKeyDown(K) ? 1. : 0.; };
    if (bFollowCalf)
    {
        for (const auto& K:{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,
            EKeys::Seven,EKeys::Eight,EKeys::BackSpace,EKeys::T,EKeys::L,EKeys::RightMouseButton})
            if (PC->WasInputKeyJustPressed(K)) bFollowCalf=false;
        if (!Calf || Key(EKeys::W)+Key(EKeys::S)+Key(EKeys::A)+Key(EKeys::D)>0 ||
            Key(EKeys::LeftMouseButton) || Key(EKeys::MiddleMouseButton)) bFollowCalf=false;
    }
    if (PC->WasInputKeyJustPressed(EKeys::One)) View(0);
    if (PC->WasInputKeyJustPressed(EKeys::Two)) { if (Village) AgoraView(); else View(1); }
    if (PC->WasInputKeyJustPressed(EKeys::Three)) View(2);
    if (PC->WasInputKeyJustPressed(EKeys::Four)) View(3);
    if (PC->WasInputKeyJustPressed(EKeys::Six)) View(4);
    if (PC->WasInputKeyJustPressed(EKeys::BackSpace)) Restore();
    if (PC->WasInputKeyJustPressed(EKeys::Five)) HandView();
    if (PC->WasInputKeyJustPressed(EKeys::Seven)) FramePickup(0);
    if (Village && PC->WasInputKeyJustPressed(EKeys::Eight)) VillageView();
    if (Village)
    {
        if (PC->WasInputKeyJustPressed(EKeys::T)) TempleCommand(TemplePanel::Focus);
        if (PC->WasInputKeyJustPressed(EKeys::Z)) TempleCommand(TemplePanel::Less);
        if (PC->WasInputKeyJustPressed(EKeys::X)) TempleCommand(TemplePanel::More);
        if (PC->WasInputKeyJustPressed(EKeys::H)) TempleCommand(TemplePanel::Heal);
        if (PC->WasInputKeyJustPressed(EKeys::G)) TempleCommand(TemplePanel::Food);
        if (PC->WasInputKeyJustPressed(EKeys::M)) TempleCommand(TemplePanel::Fold);
    }
    if (Calf && PC->WasInputKeyJustPressed(EKeys::Nine))
    {
        if (!Key(EKeys::LeftShift) && !Key(EKeys::RightShift)) CalfView();
        else if (bFollowCalf) bFollowCalf=false;
        else FollowCalf(true);
    }
    const double Speed=CameraSpeed*FMath::Clamp(Arm*.75,7.,680.)*Seconds*(1+Key(EKeys::LeftShift)*1.8);
    ReadPointer(PC,Seconds);
    FVector2D Forward(1,0);
    Forward=Forward.GetRotated(Azimuth);
    const FVector2D Right(Forward.Y,-Forward.X);
    DesiredFocus+=Speed*(Forward*(Key(EKeys::W)-Key(EKeys::S))+Right*(Key(EKeys::D)-Key(EKeys::A)));
    DesiredAzimuth-=Seconds*78*(Key(EKeys::E)-Key(EKeys::Q));
    if (PC->WasInputKeyJustPressed(EKeys::SpaceBar)) DesiredTilt=42.;
    const bool HoldingPerson=Village && Village->Held>=0;
    DesiredTilt=FMath::Clamp(DesiredTilt+Seconds*45*(Key(EKeys::R)-(HoldingPerson ? 0. : Key(EKeys::F))),-30.,78.75);
    double Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if (Key(EKeys::W)+Key(EKeys::S)+Key(EKeys::A)+Key(EKeys::D)+Key(EKeys::Q)+Key(EKeys::E)>0) { bPitchEye=false; SettleTime=0; }
    Zoom(Wheel);
    DesiredArm=FMath::Clamp(DesiredArm*FMath::Exp(Seconds*(Key(EKeys::PageDown)-Key(EKeys::PageUp))),4.,2700.);
    if (bFollowCalf) FollowCalf(false);
    DesiredFocus.X=FMath::Clamp(DesiredFocus.X,900.,3580.);
    DesiredFocus.Y=FMath::Clamp(DesiredFocus.Y,1380.,3900.);
    UpdatePose(Seconds);
    PinGround(Seconds);
    const bool MovingView=!GetActorLocation().Equals(LastView.GetLocation(),.1) ||
        !GetActorQuat().Equals(LastView.GetRotation(),1.e-5) || Key(EKeys::MiddleMouseButton) ||
        Key(EKeys::LeftMouseButton) || Edge || Wheel!=0 || bDrag || bChord;
    HandFrame(Seconds,Pressed,Released,Down,PC->WasInputKeyJustPressed(EKeys::L),MovingView && !bFollowCalf);
}

// Interactive play and the fixed-step checks use the same event routing.
// A held button, an up edge and a frame with no button are distinct inputs.
void AEdenCamera::HandFrame(float Seconds,bool Pressed,bool Released,bool Down,bool Select,bool Navigating)
{
    if (Calf && Calf->Close)
    {
        // The viewport can release capture without delivering an up edge.
        // Re-arm touch once the opening button is up, never while held.
        if (Village) Village->FocusAgora(INDEX_NONE);
        if (!Down && !Pressed) Calf->Released=true;
        ContactFrame(Seconds,Pressed,Released);
        TickSupply(Seconds,false);
        TickCalf(Seconds);
        DrawVillage();
        DrawHand(Seconds);
        Listen(Seconds);
        return;
    }
    const FVector2D Before=Offset;
    TracePointer();
    if (Village && Village->Held>=0 && !Pressed && GetController() &&
        CastChecked<APlayerController>(GetController())->WasInputKeyJustPressed(EKeys::F)) VillageInput(true);
    TraceCalf();
    if (Calf)
    {
        Calf->BlockDrawing=Navigating || Down;
        if (Navigating || Down || Pressed || Released) Calf->ClearGesture();
        if (Calf->SpellUntil>0. && (Calf->Time>=Calf->SpellUntil || Pressed || Down || Select ||
            bDrag || bChord || Held>=0 || Village->Held>=0 || Village->Supply.Busy()))
        {
            Calf->Cancel();
            if (Soundscape) Soundscape->EndSpellGesture();
        }
        if (!Navigating && !Pressed && !Down && !Released &&
            (Calf->SpellUntil>0. || Village->Magic.Selected!=EMiracle::None) &&
            Calf->Shake(Pointer,Screen.Y))
        {
            TempleCommand(TemplePanel::Cancel);
            Calf->DrawAfter=Calf->Time+.28;
        }
        if (Navigating && Calf->Input==FEdenCalf::EInput::Reel) Calf->Cancel();
    }
    TraceAgora(bDrag || bChord);
    const bool Used=HandleMiracles(Seconds,Pressed,Released,Down) || CalfInput(Pressed,Released,Seconds,Select);
    if (!Used) RockInput(Pressed,false,Seconds);
    if (Village && (Used || Down || Pressed || Released)) Village->FocusAgora(INDEX_NONE);
    const FVector2D Next=Island->Grid.SourceXY(Contact)-Focus;
    const bool bMoved=!MouseStep.IsNearlyZero() && !bDrag && !bChord && !Navigating;
    Offset=bMoved ? Before : Next;
    Aim(Seconds,Next-Offset);
    if (bSwing) SwingDistance+=MouseStep.Size();
    if (!Used && Released) RockInput(false,true,0.f);
    TickSupply(Seconds,!Used && Down && !bDrag && !bChord);
    SteerFlight(Seconds);
    TickCalf(Seconds);
    DrawVillage();
    DrawHand(Seconds);
    Listen(Seconds);
}

void AEdenCamera::Tour(float Seconds)
{
    Age+=Seconds;
    if (Shot<5 && Age>7+Shot*3)
    {
        const int32 Preset=(Shot+4)%5;
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Eden%d.png"),Preset),false,false);
        if (HandMesh)
        {
            FBox2D Rect(ForceInit);
            auto* PC=CastChecked<APlayerController>(GetController());
            for (const FVector& V:HandVertices)
            {
                FVector2D Pixel;
                if (PC->ProjectWorldLocationToScreen(HandMesh->GetComponentTransform().TransformPosition(V),Pixel))
                    Rect+=Pixel;
            }
            UE_LOG(LogTemp,Display,TEXT("EDEN_CONTACT view=%d tipCm=%.2f"),Preset,TipGap);
            UE_LOG(LogTemp,Display,TEXT("EDEN_SCALE view=%d arm=%.1fm width=%.1f height=%.1f"),
                Preset,Arm,Rect.GetSize().X,Rect.GetSize().Y);
        }
        UE_LOG(LogTemp,Display,TEXT("EDEN_SHOT %d %s"),Preset,*GetActorLocation().ToString());
        ++Shot;
    }
    if (Shot>0 && Shot<5 && Age>5+Shot*3)
    {
        View(Shot-1);
        Pointer=Screen*.5;
    }
    if (Age>20 && Age<30)
    {
        DesiredAzimuth+=Seconds*28;
        DesiredFocus.X+=Seconds*16;
        DesiredArm=FMath::Max(5.,DesiredArm-Seconds*4);
        UpdatePose(Seconds);
        Samples.Add(Seconds*1000);
    }
    if (Age>=30 && Samples.Num()>0)
    {
        if (!CheckHand(Seconds)) return;
        Samples.Sort();
        auto* Viewport=GetWorld()->GetGameViewport()->Viewport;
        UE_LOG(LogTemp,Display,TEXT("EDEN_TOUR %dx%d N=%d median=%.2fms p95=%.2fms clearance=%.2fm"),
            Viewport->GetSizeXY().X,Viewport->GetSizeXY().Y,Samples.Num(),Samples[Samples.Num()/2],
            Samples[Samples.Num()*95/100],MinClearance);
        bTour=false;
        bCheckInput=true;
        TestPhase=0;
        Age=0;
        View(0);
        auto* PC=CastChecked<APlayerController>(GetController());
        for (auto Key:{EKeys::W,EKeys::PageUp,EKeys::E,EKeys::R})
            PC->InputKey(FInputKeyEventArgs(Viewport,FInputDeviceId::CreateFromInternalId(0),
                Key,IE_Pressed,FPlatformTime::Cycles64()));
    }
}

double AEdenCamera::LiftAt(FVector Position) const
{
    double Extra=0;
    if (Village)
    {
        const FVector D=Position-Village->TempleCenter;
        const double Fade=1.-FMath::SmoothStep(1440.,2080.,D.Size2D());
        Extra=FMath::Max(0.,(3910.-D.Z)*Fade*.01);
    }
    for (int32 I=0; I<Island->Items.Num(); ++I)
    {
        const FBox& Box=Island->Items[I].Bounds;
        if (I==Held || Island->Items[I].bHarvested || Position.Z<Box.Min.Z-80 || Position.Z>Box.Max.Z+80) continue;
        FVector Probe=Position;
        Probe.Z=Box.GetCenter().Z;
        const double Weight=FMath::Clamp((360.-FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(Probe)))/300.,0.,1.);
        Extra=FMath::Max(Extra,(Box.Max.Z+80-Position.Z)*Weight*.01);
    }
    return Extra;
}

void AEdenCamera::CheckNavigation(APlayerController* PC,float Seconds)
{
    Age+=Seconds;
    auto Send=[&](FKey Key,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),Key,Event,FPlatformTime::Cycles64()));
    };
    if (Age>=1.f && TestPhase==0)
    {
        const bool Passed=Focus.Y>2530 && Arm<470 && Azimuth<68 && Tilt>21 && MinClearance>=2.59;
        UE_LOG(LogTemp,Display,TEXT("EDEN_CONTROLS %s focus=%.1f,%.1f arm=%.1f yaw=%.1f tilt=%.1f"),
            Passed ? TEXT("PASS") : TEXT("FAIL"),Focus.X,Focus.Y,Arm,Azimuth,Tilt);
        for (auto Key:{EKeys::W,EKeys::PageUp,EKeys::E,EKeys::R}) Send(Key,IE_Released);
        Send(EKeys::Six,IE_Pressed);
        TestPhase=1;
    }
    else if (TestPhase==1 && Age>1.15f)
    {
        Send(EKeys::Six,IE_Released);
        // Left limestone in the opening view, measured at 1600 x 900.
        Pointer=FVector2D(Screen.X*.174,Screen.Y*.282);
        Send(EKeys::RightMouseButton,IE_Pressed);
        TestPhase=2;
    }
    else if (TestPhase==2 && Age>1.46f)
    {
        Send(EKeys::RightMouseButton,IE_Released);
        TestPhase=3;
    }
    else if (TestPhase==3 && Age>1.65f)
    {
        bTestOK=Held!=INDEX_NONE && !bSwing;
        FScreenshotRequest::RequestScreenshot(TEXT("OpeningGrip.png"),false,false);
        Send(EKeys::RightMouseButton,IE_Pressed);
        TestPhase=4;
    }
    else if (TestPhase==4)
    {
        Send(EKeys::RightMouseButton,IE_Released);
        TestPhase=5;
        TestTime=0;
    }
    else if (TestPhase==5)
    {
        // Screenshot encoding can take longer than the entire release interval.
        // Wait for input dispatch relative to the release, not to the start of the tour.
        TestTime+=Seconds;
        if (TestTime<.2f || (Held!=INDEX_NONE && TestTime<.5f)) return;
        UE_LOG(LogTemp,Display,TEXT("EDEN_POINTER %s carry=%d released=%d"),
            bTestOK && Held==INDEX_NONE ? TEXT("PASS") : TEXT("FAIL"),bTestOK,Held==INDEX_NONE);
        View(1);
        TestPhase=6;
        TestPointer=Screen*.5;
        TestTime=0;
    }
    else if (TestPhase>=6)
    {
        TestTime+=Seconds;
        if (TestPhase==6 && TestTime>.2)
        {
            TestOrigin=GetActorLocation();
            Send(EKeys::LeftMouseButton,IE_Pressed);
            TestPhase=7;
        }
        else if (TestPhase==7 && TestTime>.3)
        {
            TestPointer.X=Screen.X*(.5+.09*FMath::Clamp((TestTime-.3)/.35,0.,1.));
            if (TestTime>1.35)
            {
                const double Travel=(TestOrigin-GetActorLocation()).Size();
                const double Miss=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
                    (GroundAnchor-GetActorLocation()).GetSafeNormal().Dot(PointerRay(Pointer)),-1.,1.)));
                bTestOK=Travel>100 && Miss<.6;
                UE_LOG(LogTemp,Display,TEXT("EDEN_DRAG travelCm=%.1f missDeg=%.3f"),Travel,Miss);
                Send(EKeys::LeftMouseButton,IE_Released);
                TestPhase=8;
            }
        }
        else if (TestPhase==8 && TestTime>1.55)
        {
            TestArm=Arm;
            TestHandSize=HandSize;
            TestOrigin=FIslandGrid::World(Focus.X,Focus.Y,0);
        Zoom(3.);
            TestPhase=9;
        }
        else if (TestPhase==9 && TestTime>2.45)
        {
            const double Shift=FVector::Dist(TestOrigin,FIslandGrid::World(Focus.X,Focus.Y,0));
            bTestOK&=Arm<TestArm*.7 && HandSize>TestHandSize && Shift<1.;
            UE_LOG(LogTemp,Display,TEXT("EDEN_NAVIGATION %s zoom=%.3f sizeRatio=%.3f pivotShiftCm=%.3f"),
                bTestOK ? TEXT("PASS") : TEXT("FAIL"),Arm/TestArm,HandSize/TestHandSize,Shift);
            CompareDemo();
            FPlatformMisc::RequestExit(false);
        }
    }
}
