#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Serialization/JsonSerializer.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DrawDebugHelpers.h"

AEdenMode::AEdenMode()
{
    DefaultPawnClass=AEdenCamera::StaticClass();
}

AEdenCamera::AEdenCamera()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Orbit"));
    RootComponent=Camera;
    // Keep the vertical extent of a 70-degree 4:3 view on widescreen displays.
    Camera->AspectRatio=4.f/3.f;
    Camera->FieldOfView=70;
    Camera->bOverrideAspectRatioAxisConstraint=true;
    Camera->AspectRatioAxisConstraint=AspectRatio_MaintainYFOV;
}

void AEdenCamera::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<AEdenIsland> It(GetWorld()); It; ++It) { Island=*It; break; }
    if (!Island) Island=GetWorld()->SpawnActor<AEdenIsland>();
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
    View(4);
    if (auto* PC=Cast<APlayerController>(GetController()))
        PC->SetInputMode(FInputModeGameOnly());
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
    FView V;
    TargetHeight=1.8;
    if (Index==4)
    {
        FVector Look=OpeningTarget-OpeningEye;
        V={OpeningTarget.X,OpeningTarget.Y,Look.Size(),Look.Rotation().Yaw,-Look.Rotation().Pitch};
        TargetHeight=OpeningTarget.Z-FMath::Max(Island->Grid.Sea,Island->Grid.Ground(V.X,V.Y));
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
    double Blend=1-FMath::Exp(-9.*Seconds);
    Focus+=(DesiredFocus-Focus)*Blend;
    Arm+=(DesiredArm-Arm)*Blend;
    Tilt+=(DesiredTilt-Tilt)*Blend;
    Azimuth+=(DesiredAzimuth-Azimuth)*Blend;
    const auto& Grid=Island->Grid;
    FRotator Rotation(-Tilt,Azimuth,0);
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
    if (!Island || !PC) return;
    SyncBodies();
    if (bTour) { Tour(Seconds); return; }
    if (bCheckInput)
    {
        Age+=Seconds;
        if (Age>=1.f)
        {
            const bool Passed=Focus.Y>2530 && Arm<470 && Azimuth<68 && Tilt>21 && MinClearance>=2.59;
            UE_LOG(LogTemp,Display,TEXT("EDEN_CONTROLS %s focus=%.1f,%.1f arm=%.1f yaw=%.1f tilt=%.1f"),
                Passed ? TEXT("PASS") : TEXT("FAIL"),Focus.X,Focus.Y,Arm,Azimuth,Tilt);
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    auto Key=[PC](FKey K){ return PC->IsInputKeyDown(K) ? 1. : 0.; };
    if (PC->WasInputKeyJustPressed(EKeys::Escape)) PC->ConsoleCommand(TEXT("quit"));
    if (PC->WasInputKeyJustPressed(EKeys::One)) View(0);
    if (PC->WasInputKeyJustPressed(EKeys::Two)) View(1);
    if (PC->WasInputKeyJustPressed(EKeys::Three)) View(2);
    if (PC->WasInputKeyJustPressed(EKeys::Four)) View(3);
    if (PC->WasInputKeyJustPressed(EKeys::Six)) View(4);
    if (PC->WasInputKeyJustPressed(EKeys::BackSpace)) Restore();
    if (PC->WasInputKeyJustPressed(EKeys::H))
    {
        Release(false,true);
        Offset=FVector2D::ZeroVector;
        bHand=!bHand;
    }
    if (PC->WasInputKeyJustPressed(EKeys::Five)) HandView();
    const double Speed=FMath::Clamp(Arm*.75,7.,680.)*Seconds*(1+Key(EKeys::LeftShift)*1.8);
    float DX,DY;
    PC->GetInputMouseDelta(DX,DY);
    FVector2D Forward(1,0);
    Forward=Forward.GetRotated(Azimuth);
    const FVector2D Right(Forward.Y,-Forward.X);
    DesiredFocus+=Speed*(Forward*(Key(EKeys::W)-Key(EKeys::S))+Right*(Key(EKeys::D)-Key(EKeys::A)));
    if (Key(EKeys::MiddleMouseButton))
        DesiredFocus-=(Right*DX+Forward*DY)*Arm*.00125;
    DesiredAzimuth-=Seconds*78*(Key(EKeys::E)-Key(EKeys::Q));
    if (Key(EKeys::RightMouseButton))
    {
        DesiredAzimuth-=DX*.24;
        DesiredTilt-=DY*.2;
    }
    DesiredTilt=FMath::Clamp(DesiredTilt+Seconds*45*(Key(EKeys::R)-Key(EKeys::F)),7.,85.);
    double Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if (Held!=INDEX_NONE)
    {
        CarryHeight=FMath::Clamp(CarryHeight+Wheel*.55,.2,8.);
        Wheel=0;
    }
    DesiredArm=FMath::Clamp(DesiredArm*FMath::Exp(-Wheel*.19+Seconds*(Key(EKeys::PageDown)-Key(EKeys::PageUp))),4.,2700.);
    DesiredFocus.X=FMath::Clamp(DesiredFocus.X,900.,3580.);
    DesiredFocus.Y=FMath::Clamp(DesiredFocus.Y,1380.,3900.);
    UpdatePose(Seconds);
    if (bHand)
    {
        const double Scale=FMath::Clamp(Arm*.00115,.01,.055);
        const FVector2D Delta=Key(EKeys::RightMouseButton) || Key(EKeys::MiddleMouseButton)
            ? FVector2D::ZeroVector : (Right*DX+Forward*DY)*Scale;
        if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) Grab(Nearest());
        Aim(Seconds,Delta);
        if (PC->WasInputKeyJustPressed(EKeys::SpaceBar)) Release(true);
        else if (!Key(EKeys::LeftMouseButton)) Release();
        DrawHand();
    }
}

void AEdenCamera::Tour(float Seconds)
{
    Age+=Seconds;
    if (Shot<5 && Age>7+Shot*3)
    {
        const int32 Preset=(Shot+4)%5;
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Eden%d.png"),Preset),false,false);
        UE_LOG(LogTemp,Display,TEXT("EDEN_SHOT %d %s"),Preset,*GetActorLocation().ToString());
        ++Shot;
    }
    if (Shot>0 && Shot<5 && Age>5+Shot*3) View(Shot-1);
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
    for (int32 I=0; I<Island->Items.Num(); ++I)
    {
        const FBox& Box=Island->Items[I].Bounds;
        if (I==Held || Position.Z<Box.Min.Z-80 || Position.Z>Box.Max.Z+80) continue;
        FVector Probe=Position;
        Probe.Z=Box.GetCenter().Z;
        const double Weight=FMath::Clamp((360.-FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(Probe)))/300.,0.,1.);
        Extra=FMath::Max(Extra,(Box.Max.Z+80-Position.Z)*Weight*.01);
    }
    return Extra;
}
