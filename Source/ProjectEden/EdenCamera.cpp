#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"

AEdenMode::AEdenMode()
{
    DefaultPawnClass=AEdenCamera::StaticClass();
}

AEdenCamera::AEdenCamera()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Orbit"));
    RootComponent=Camera;
    Camera->FieldOfView=69;
}

void AEdenCamera::BeginPlay()
{
    Super::BeginPlay();
    for (TActorIterator<AEdenIsland> It(GetWorld()); It; ++It) { Island=*It; break; }
    if (!Island) Island=GetWorld()->SpawnActor<AEdenIsland>();
    bTour=FParse::Param(FCommandLine::Get(),TEXT("EdenTour"));
    View(0);
    if (auto* PC=Cast<APlayerController>(GetController()))
        PC->SetInputMode(FInputModeGameOnly());
}

void AEdenCamera::View(int32 Index)
{
    struct FView { double X,Y,Distance,Yaw,Pitch; };
    static const FView Views[]={
        {1805,2525,501,74,19}, {1780,2685,83,56,22},
        {2170,2540,2630,86,67}, {1700,2290,241,30,8}
    };
    const FView& V=Views[Index];
    Focus=DesiredFocus=FVector2D(V.X,V.Y);
    Arm=DesiredArm=V.Distance;
    Azimuth=DesiredAzimuth=V.Yaw;
    Tilt=DesiredTilt=V.Pitch;
    UpdatePose(0);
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
    FVector Target(Focus.X,Focus.Y,FMath::Max(Grid.Sea,Grid.Ground(Focus.X,Focus.Y))+1.8);
    FVector Eye=Target-Rotation.Vector()*Arm;
    const double Floor=FMath::Max(Grid.Sea,Grid.Ground(Eye.X,Eye.Y));
    Eye.Z=FMath::Max(Eye.Z,Floor+2.6);
    MinClearance=FMath::Min(MinClearance,Eye.Z-Floor);
    SetActorLocationAndRotation(Grid.World(Eye.X,Eye.Y,Eye.Z),(Target-Eye).Rotation());
}

void AEdenCamera::Tick(float Seconds)
{
    Super::Tick(Seconds);
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!Island || !PC) return;
    if (bTour) { Tour(Seconds); return; }
    if (bCheckInput)
    {
        Age+=Seconds;
        if (Age>=1.f)
        {
            const bool Passed=Focus.Y>2530 && Arm<470 && Azimuth>80 && Tilt>21 && MinClearance>=2.59;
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
    const double Speed=FMath::Clamp(Arm*.75,7.,680.)*Seconds*(1+Key(EKeys::LeftShift)*1.8);
    float DX,DY;
    PC->GetInputMouseDelta(DX,DY);
    FVector2D Forward(1,0);
    Forward=Forward.GetRotated(Azimuth);
    const FVector2D Right(-Forward.Y,Forward.X);
    DesiredFocus+=Speed*(Forward*(Key(EKeys::W)-Key(EKeys::S))+Right*(Key(EKeys::D)-Key(EKeys::A)));
    if (Key(EKeys::MiddleMouseButton))
        DesiredFocus-=(Right*DX+Forward*DY)*Arm*.00125;
    DesiredAzimuth+=Seconds*78*(Key(EKeys::E)-Key(EKeys::Q));
    if (Key(EKeys::RightMouseButton))
    {
        DesiredAzimuth+=DX*.24;
        DesiredTilt-=DY*.2;
    }
    DesiredTilt=FMath::Clamp(DesiredTilt+Seconds*45*(Key(EKeys::R)-Key(EKeys::F)),7.,85.);
    double Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    DesiredArm=FMath::Clamp(DesiredArm*FMath::Exp(-Wheel*.19+Seconds*(Key(EKeys::PageDown)-Key(EKeys::PageUp))),4.,2700.);
    DesiredFocus.X=FMath::Clamp(DesiredFocus.X,900.,3580.);
    DesiredFocus.Y=FMath::Clamp(DesiredFocus.Y,1380.,3900.);
    UpdatePose(Seconds);
}

void AEdenCamera::Tour(float Seconds)
{
    Age+=Seconds;
    if (Shot<4 && Age>7+Shot*3)
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Eden%d.png"),Shot),false,false);
        UE_LOG(LogTemp,Display,TEXT("EDEN_SHOT %d %s"),Shot,*GetActorLocation().ToString());
        ++Shot;
    }
    if (Shot>0 && Shot<4 && Age>5+Shot*3) View(Shot);
    if (Age>17 && Age<27)
    {
        DesiredAzimuth+=Seconds*28;
        DesiredFocus.X+=Seconds*16;
        DesiredArm=FMath::Max(5.,DesiredArm-Seconds*4);
        UpdatePose(Seconds);
        Samples.Add(Seconds*1000);
    }
    if (Age>=27 && Samples.Num()>0)
    {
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
