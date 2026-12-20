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
    void Tour(float Seconds);

    UPROPERTY()
    TObjectPtr<class AEdenIsland> Island;
    FVector2D Focus, DesiredFocus;
    double Arm=0, DesiredArm=0, Azimuth=0, DesiredAzimuth=0, Tilt=0, DesiredTilt=0;
    float Age=0;
    int32 Shot=0;
    bool bTour=false;
    bool bCheckInput=false;
    TArray<float> Samples;
    double MinClearance=1.e6;
};
