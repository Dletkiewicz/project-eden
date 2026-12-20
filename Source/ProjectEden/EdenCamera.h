#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "EdenCamera.generated.h"

UCLASS()
class AEdenMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AEdenMode();
};

UCLASS()
class AEdenCamera : public APawn
{
    GENERATED_BODY()
public:
    AEdenCamera();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    void View(int32 Index);
    void UpdatePose(float Seconds);
    int32 Nearest() const;
    void InitHand();
    void HandView();
    void Grab(int32 Index);
    void Aim(float Seconds, FVector2D Delta);
    void Release(bool bForward=false, bool bGentle=false);
    void SyncBodies();
    void DrawHand();
    FVector LaunchVelocity(bool bForward) const;
    FVector2D HandPoint() const;
    void ResetBody(int32 Index);
    TMap<int32,TWeakObjectPtr<class USphereComponent>> Bodies;
    FVector2D Offset=FVector2D::ZeroVector, Gesture=FVector2D::ZeroVector;
    double CarryHeight=3;
    int32 TestItem=INDEX_NONE, TestPhase=0;
    FVector TestOrigin=FVector::ZeroVector;
    double TestHeight=0, TestRange=0;
    bool bTestOK=false, bLanded=false;
    float TestTime=0;
    void Restore();
    bool CheckHand(float Seconds);
    double LiftAt(FVector Position) const;
    int32 Held=INDEX_NONE;
    bool bHand=false;
    double Lift=0, TargetHeight=1.8;
    FVector OpeningEye, OpeningTarget;
    void Tour(float Seconds);

    UPROPERTY()
    TObjectPtr<class AEdenIsland> Island;
    FVector2D Focus, DesiredFocus;
    double Arm=0, DesiredArm=0, Azimuth=0, DesiredAzimuth=0, Tilt=0, DesiredTilt=0;
    float Age=0;
    int32 Shot=0;
    bool bTour=false, bOpeningChecked=false;
    bool bCheckInput=false;
    TArray<float> Samples;
    double MinClearance=1.e6;
};
