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
    View(4);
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
        if (Held!=INDEX_NONE) MoveHeld(true);
        bHand=!bHand;
    }
    if (PC->WasInputKeyJustPressed(EKeys::Five))
    {
        for (const auto& Item:Island->Items)
        {
            if (!Item.bLoose || Item.Bounds.GetCenter().Z<Island->Grid.Sea*100) continue;
            const FVector P=Item.Bounds.GetCenter();
            Focus=DesiredFocus=FIslandGrid::SourceXY(P);
            Arm=DesiredArm=23;
            Tilt=DesiredTilt=49;
            bHand=true;
            break;
        }
    }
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
    DesiredArm=FMath::Clamp(DesiredArm*FMath::Exp(-Wheel*.19+Seconds*(Key(EKeys::PageDown)-Key(EKeys::PageUp))),4.,2700.);
    DesiredFocus.X=FMath::Clamp(DesiredFocus.X,900.,3580.);
    DesiredFocus.Y=FMath::Clamp(DesiredFocus.Y,1380.,3900.);
    UpdatePose(Seconds);
    if (bHand)
    {
        int32 Pick=Held==INDEX_NONE ? Nearest() : Held;
        if (Pick!=INDEX_NONE)
        {
            if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) Held=Pick;
            if (Held!=INDEX_NONE) MoveHeld(!PC->IsInputKeyDown(EKeys::LeftMouseButton));
            const FBox& Box=Island->Items[Pick].Bounds;
            DrawDebugBox(GetWorld(),Box.GetCenter(),Box.GetExtent(),Held==INDEX_NONE ? FColor::Yellow : FColor::Green);
        }
        DrawDebugSphere(GetWorld(),Island->Grid.World(Focus.X,Focus.Y,
            Island->Grid.Ground(Focus.X,Focus.Y)+.4),35,12,FColor::White);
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
        Samples.Sort();
        auto* Viewport=GetWorld()->GetGameViewport()->Viewport;
        UE_LOG(LogTemp,Display,TEXT("EDEN_TOUR %dx%d N=%d median=%.2fms p95=%.2fms clearance=%.2fm"),
            Viewport->GetSizeXY().X,Viewport->GetSizeXY().Y,Samples.Num(),Samples[Samples.Num()/2],
            Samples[Samples.Num()*95/100],MinClearance);
        CheckHand();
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

int32 AEdenCamera::Nearest() const
{
    FVector Point=Island->Grid.World(Focus.X,Focus.Y,0);
    int32 Best=INDEX_NONE;
    double Distance=500.*500.;
    for (int32 I=0; I<Island->Items.Num(); ++I)
    {
        const auto& Item=Island->Items[I];
        if (!Item.bLoose) continue;
        double D=FVector::DistSquared2D(Point,Item.Bounds.GetCenter());
        if (D<Distance) { Best=I; Distance=D; }
    }
    return Best;
}

static bool PlaceItem(FSceneItem& Item,const FTransform& Pose)
{
    if (!Item.Group.IsValid() || !Item.Group->UpdateInstanceTransform(Item.Index,Pose,false,true,true)) return false;
    Item.Bounds=Item.Group->GetStaticMesh()->GetBoundingBox().TransformBy(Pose.ToMatrixWithScale());
    return true;
}

void AEdenCamera::MoveHeld(bool bDrop)
{
    auto& Item=Island->Items[Held];
    const auto& Grid=Island->Grid;
    double Floor=Grid.Ground(Focus.X,Focus.Y);
    FTransform Pose=Item.Original;
    if (!bDrop || Floor>Grid.Sea)
    {
        Pose.SetTranslation(FVector::ZeroVector);
        auto Bounds=Item.Group->GetStaticMesh()->GetBoundingBox().TransformBy(Pose.ToMatrixWithScale());
        FVector Base=Bounds.GetCenter();
        Base.Z=Bounds.Min.Z;
        Pose.SetTranslation(Grid.World(Focus.X,Focus.Y,FMath::Max(double(Grid.Sea),Floor)+(bDrop ? 0. : 3.))-Base);
    }
    PlaceItem(Item,Pose);
    if (bDrop) Held=INDEX_NONE;
}

void AEdenCamera::Restore()
{
    Held=INDEX_NONE;
    for (auto& Item:Island->Items) if (Item.bLoose) PlaceItem(Item,Item.Original);
}

void AEdenCamera::CheckHand()
{
    bool Passed=false;
    for (auto& Item:Island->Items)
    {
        if (!Item.bLoose) continue;
        FVector P=Item.Bounds.GetCenter();
        Focus=FIslandGrid::SourceXY(P);
        if (Island->Grid.Ground(Focus.X+2,Focus.Y)<=Island->Grid.Sea) continue;
        const bool Clear=P.Z+LiftAt(P)*100>Item.Bounds.Max.Z;
        Held=Nearest();
        if (Held==INDEX_NONE) continue;
        auto& Pick=Island->Items[Held];
        Focus.X+=2;
        MoveHeld(false);
        double Z=Pick.Bounds.Min.Z;
        MoveHeld(true);
        FTransform Actual;
        bool Moved=Pick.Group->GetInstanceTransform(Pick.Index,Actual) && !Actual.Equals(Pick.Original)
            && FMath::Abs(Z-Pick.Bounds.Min.Z-300)<.1;
        Restore();
        const bool Reset=Pick.Group->GetInstanceTransform(Pick.Index,Actual) && Actual.Equals(Pick.Original,.1);
        UE_LOG(LogTemp,Display,TEXT("EDEN_CHECK clear=%d moved=%d reset=%d"),Clear,Moved,Reset);
        Passed=Clear && Moved && Reset;
        break;
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_HAND_COLLISION %s"),Passed ? TEXT("PASS") : TEXT("FAIL"));
}
