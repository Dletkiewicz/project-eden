#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "EdenAudio.h"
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
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
private:
    friend class AEdenMenu;
    friend struct FCalfObjects;
    TSharedPtr<FEdenAudio> Soundscape;
    TSharedPtr<struct FEdenAudioCheck> AudioCheck;
    TSharedPtr<struct FEdenCalf> Calf;
    bool bCalfTest=false,bBrainTest=false;
    void InitCalf();
    void SaveCalf();
    void ShowObjectUse(int32 Index,bool Thrown);
    void ShowSupplyUse(bool Food,bool Stored,FVector Point);
    void CancelExperiment();
    bool TickExperiment(bool Busy);
    void AdvanceExperiment();
    bool ConsiderObjects();
    void ChooseObjectUse();
    bool CheckCalfSoak(bool Resources);
    void TestCalfBrain(float Seconds,int32 Frame,bool& Ok);
    TSharedPtr<struct FCalfBrainCheck> BrainCheck;
    void CalfView();
    bool bFollowCalf=false;
    double NextFollowCheck=0.;
    void FollowCalf(bool Begin);
    void TraceCalf();
    bool CalfInput(bool Pressed,bool Released,double Seconds,bool Select);
    void CalfOrder();
    void CalfSound(int32 Event);
    void CalfLeash(int32 Mode,bool Attach,bool GestureHit=false);
    void MoveCalf(double Seconds,bool Busy);
    bool CheckCalfSpeed();
    bool LeadInput(bool Pressed,bool Released,double Seconds);
    void TickLead(double Seconds);
    void DrawLead();
    bool CheckCalfAnchors();
    bool CanStepCalf(FVector Next) const;
    bool CaptureCalfSound(float Seconds,bool Finish);
    void BeginContact();
    void EndContact();
    void ContactFrame(double Seconds,bool Pressed,bool Released);
    void TouchCalf(double Seconds);
    void HandFrame(float Seconds,bool Pressed,bool Released,bool Down,bool Select,bool Navigating);
    void DrawGesture(double Seconds);
    void FeedCalf(int32 Count);
    void TickCalf(double Seconds);
    void CheckCalf(float Seconds);
    void InitSound();
    void CheckSound(float Seconds);
    void Listen(float Seconds);
    bool bWetPointer=false;
    TSharedPtr<struct FVillageSimulation> Village;
    TSharedPtr<struct FTempleArt> TempleArt;
    TSharedPtr<struct FWorshipCourt> Court;
    void AgoraView();
    TSharedPtr<struct FMiracleArt> MiracleArt,CalfMiracleArt;
    void TempleView();
    void DrawTemple();
    void TempleCommand(int32 Command,bool ByGesture=false);
    bool HandleMiracles(float Seconds,bool Pressed,bool Released,bool Down);
    bool TempleHit() const;
    void TestCalfMind(float Seconds,int32 Frame,bool& Ok);
    TSharedPtr<struct FCalfMindCheck> MindCheck;
    void TestCalfLearning(float Seconds,int32 Frame,bool& Ok);
    void TestMiracles(float Seconds,int32 Frame,bool& Ok);
    TSharedPtr<struct FVillagerVisual> VillagerArt;
    TSharedPtr<struct FVillageLandscape> VillageArt;
    TSharedPtr<struct FVillageTestRun> VillageTest;
    double VillageCpu=0,AnimationCpu=0,LastReaction=-1;
    FVector DropPoint=FVector::ZeroVector;
    void InitVillage(int32 Count=0);
    void TickVillage(double Seconds);
    void DrawVillage();
    void TraceVillage(double& Depth);
    void TraceAgora(bool Blocked);
    bool VillageInput(bool Family);
    bool GiveTree();
    bool StoreTree(int32 Item,int32 Town);
    struct FTimberCut
    {
        int32 Item,Town,Value;
        double Age=0;
        FVector From;
        FQuat Rotation;
        TWeakObjectPtr<class UProceduralMeshComponent> Pieces;
    };
    TArray<FTimberCut> TimberCuts;
    void TickTimber(double Seconds);
    void ClearTimber();
    TSet<int32> ThrownTrees;
    TArray<TSharedPtr<struct FHandGoods>> SupplyMeshes;
    void TraceSupply();
    bool SupplyInput();
    void TickSupply(float Seconds,bool Down);
    FVector SupplyGrip() const;
    void DrawSupply();
    void TestSupply(float Seconds);
    void VillageView(int32 Person=-1);
    void TestVillage(float Seconds);
    void TestBelief(float Seconds,int32 Frame,bool& Ok);
    void TestVillageHand();
    bool bMenuOpen=false, bTreeMarker=true;
    double CameraSpeed=1.;
    void View(int32 Index);
    void UpdatePose(float Seconds);
    void InitHand();
    void HandView();
    static double HalfHeight(const class UShapeComponent* Body);
    void Grab(int32 Index);
    void PullTree(float Seconds, FVector Target);
    FVector GripOffset() const;
    double PullTime=0;
    static constexpr double TreeBreakTime=.14;
    static constexpr double TreeCarryTime=.34;
    FVector ReachFrom=FVector::ZeroVector;
    struct FSoilBurst
    {
        TWeakObjectPtr<class UProceduralMeshComponent> Mesh;
        int32 Index;
        float Time;
    };
    TArray<FSoilBurst> SoilBursts;
    void ScatterSoil(int32 Index);
    void TickSoil(float Seconds);
    void ClearSoil(int32 Index);
    void Aim(float Seconds, FVector2D Delta);
    void Release(bool bForward=false, bool bGentle=false);
    void SyncBodies();
    void LoadHand();
    void CheckRock(float Seconds);
    int32 FramePickup(int32 Kind);
    void CheckPickup(float Seconds);
    void CheckDepth(float Seconds);
    bool bDepthCheck=false;
    void ShowTreeTarget();
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> TreeTarget;
    bool bPickupCheck=false;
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
    double HandTime=0,PourPose=0;
    FVector HandTip=FVector::ZeroVector;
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
    TMap<int32,TWeakObjectPtr<class UShapeComponent>> Bodies;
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
