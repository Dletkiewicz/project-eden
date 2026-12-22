#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "EdenCamera.generated.h"

UCLASS()
class AEdenController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    TOptional<FVector2D> PressPixel, RightPressPixel;
};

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
    void InitHand();
    void HandView();
    void Grab(int32 Index);
    void Aim(float Seconds, FVector2D Delta);
    void Release(bool bForward=false, bool bGentle=false);
    void SyncBodies();
    void LoadHand();
    void CheckRock(float Seconds);
    bool bRockCheck=false;
    void RockInput(bool Pressed,bool Released,float Seconds);
    int32 TapRock=INDEX_NONE;
    FVector2D TapPixel=FVector2D::ZeroVector;
    double TapTime=0;
    void ArmRockThrow(int32 Index);
    bool SplitRock(int32 Index);
    void RestoreRocks();
    void AddLooseBody(int32 Index);
    void UpdateLooseMesh(int32 Index);
    UFUNCTION()
    void RockHit(UPrimitiveComponent* HitComponent,AActor* OtherActor,UPrimitiveComponent* OtherComp,
        FVector NormalImpulse,const FHitResult& Hit);
    void CheckLivingHand(float Seconds);
    bool bLiving=false;
    TSharedPtr<struct FEdenHandRig> HandRig;
    FQuat ContactTilt=FQuat::Identity;
    FVector CameraWeights=FVector::ZeroVector;
    double HandTime=0;
    void DrawHand(float Seconds);
    void ReadPointer(APlayerController* PC,float Seconds);
    void CenterPointer();
    void TracePointer();
    FVector PointerRay(FVector2D Pixel) const;
    void BeginDrag();
    void PinGround(float Seconds);
    FVector DragOrigin=FVector::ZeroVector, DragNormal=FVector::UpVector;
    bool bInputReady=false;
    double SettleTime=0;
    FVector2D ReleasePixel=FVector2D::ZeroVector;
    void Zoom(double Wheel);
    void EdgeMotion(FVector2D Step);
    void CompareDemo();
    void SetPointer(FVector2D UV);
    void CheckNavigation(APlayerController* PC,float Seconds);
    void Action(bool bDown);
    void SteerFlight(float Seconds);
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> HandMesh;
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> HandOverlay;
    TArray<FVector> HandVertices,HandNormals;
    TArray<int32> HandIndices;
    FVector2D Pointer=FVector2D::ZeroVector, Screen=FVector2D(1600,900);
    FVector2D MouseStep=FVector2D::ZeroVector;
    FVector Contact=FVector::ZeroVector;
    FVector Ray=FVector::ForwardVector;
    FVector GroundAnchor=FVector::ZeroVector;
    FVector2D AnchorPixel=FVector2D::ZeroVector;
    bool bJump=false, bPitchEye=false;
    FVector2D StartUV=FVector2D(.485,.729);
    double WristPitch=0, TipGap=0;
    double HandSize=0, WristRoll=0;
    FVector2D TestPointer=FVector2D::ZeroVector;
    double TestArm=0, TestHandSize=0;
    double GripAlpha=0, DragAlpha=0, HoverAlpha=0, ThrowTime=0, ClickAge=10, SwingDistance=0;
    int32 Hover=INDEX_NONE, Flying=INDEX_NONE;
    bool bSwing=false, bDrag=false, bChord=false, bRecenter=true;
    int32 Edge=0;
    FVector LaunchVelocity(bool bForward) const;
    FVector2D HandPoint() const;
    void ResetBody(int32 Index);
    TMap<int32,TWeakObjectPtr<class USphereComponent>> Bodies;
    FVector2D Offset=FVector2D::ZeroVector, Gesture=FVector2D::ZeroVector;
    double CarryHeight=3;
    static constexpr double GripTop=.68;
    int32 TestItem=INDEX_NONE, TestPhase=0;
    FVector TestOrigin=FVector::ZeroVector;
    double TestHeight=0, TestRange=0;
    bool bTestOK=false, bLanded=false;
    float TestTime=0;
    void Restore();
    bool CheckHand(float Seconds);
    double LiftAt(FVector Position) const;
    int32 Held=INDEX_NONE;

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
