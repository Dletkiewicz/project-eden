#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ShapeComponent.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace
{
bool IsClearTreeShot(const AEdenIsland& Island,const FSceneItem& Tree)
{
    const FVector P=Tree.Original.GetLocation();
    const double Height=Tree.Bounds.GetSize().Z;
    if (Height<800. || Height>1200.) return false;
    const FVector2D XY=Island.Grid.SourceXY(P);
    for (const FVector2D Step:{FVector2D(4.,0.),FVector2D(-4.,0.),FVector2D(0.,4.),FVector2D(0.,-4.)})
        if (FMath::Abs(Island.Grid.Ground(XY.X+Step.X,XY.Y+Step.Y)-P.Z*.01)>.75) return false;
    for (const auto& Other:Island.Items)
        if (&Other!=&Tree && FVector::DistSquared2D(P,Other.Original.GetLocation())<1200.*1200.) return false;
    return true;
}
}

int32 AEdenCamera::FramePickup(int32 Kind)
{
    Release(false,true);
    Offset=FVector2D::ZeroVector;
    const auto& Grid=Island->Grid;
    // Find an exposed instance on dry ground using the normal cursor trace.
    CenterPointer();
    SetPointer(FVector2D(.5,.5));
    for (int32 I=0; I<Island->Items.Num(); ++I)
    {
        const auto& Item=Island->Items[I];
        if (!Item.bLoose || !(Kind==0 ? Item.bTree : Kind==1 ? Item.bFence : Item.bRock)) continue;
        if (Item.bTree && (Item.bUprooted || !IsClearTreeShot(*Island,Item))) continue;
        const FVector Origin=Item.Bounds.GetCenter();
        Focus=DesiredFocus=Grid.SourceXY(Origin);
        const double Ground=Grid.Ground(Focus.X,Focus.Y);
        if (Ground<Grid.Sea+.5 || FMath::Abs(Grid.Ground(Focus.X+2.,Focus.Y)-Ground)>.5) continue;
        TargetHeight=Origin.Z*.01-Ground+(Item.bTree ? FMath::Min(3.2,Item.PickExtent.Z*.7*.01) : 0.);
        Arm=DesiredArm=Item.bTree ? (Item.Bounds.GetSize().Z+400.)*.0185 : FMath::Max(20.,Item.Bounds.GetSize().Size()*.035);
        Tilt=DesiredTilt=Item.bTree ? 17. : 42.;
        Azimuth=DesiredAzimuth=90.;
        Lift=0.;
        UpdatePose(0);
        TracePointer();
        if (Hover==I && (!Item.bTree || Lift<.5)) return I;
    }
    View(3);
    return INDEX_NONE;
}

// Run with -EdenPickup. Allow normal physics ticks between release and re-grab.
void AEdenCamera::CheckPickup(float Seconds)
{
    const TCHAR* Kinds[]={TEXT("Tree"),TEXT("Fence"),TEXT("Rock")};
    const int32 Kind=TestPhase/3;
    if (Kind>=3) return;
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_PICKUP FAIL kind=%s item=%d reason=%s"),Kinds[Kind],TestItem,Reason);
        FPlatformMisc::RequestExit(false);
    };
    if (TestPhase%3==0 && TestItem==INDEX_NONE)
    {
        TestItem=FramePickup(Kind);
        if (TestItem==INDEX_NONE) return Fail(TEXT("no selectable instance"));
        TestOrigin=Island->Items[TestItem].Bounds.GetCenter();
        TestTime=0;
    }
    if (TestPhase%3==0)
    {
        // Let the camera settle and allow time for the first visible scenery batches.
        TestTime+=Seconds;
        DrawHand(Seconds);
        if (Kind==0 && TestTime<2.f)
        {
            if (TestTime>=1.8f && TestTime-Seconds<1.8f)
                FScreenshotRequest::RequestScreenshot(TEXT("PickupTreePlanted.png"),false,false);
            return;
        }
        if (Kind==0)
        {
            // Let go under tension, before committing to an extraction.
            Grab(TestItem);
            Aim(.08f,FVector2D::ZeroVector);
            Release(false,true);
            const auto& Tree=Island->Items[TestItem];
            if (Held!=INDEX_NONE || Tree.bUprooted || Tree.RootMesh.IsValid() || Tree.SoilMesh.IsValid()
                || !Tree.Bounds.GetCenter().Equals(TestOrigin,.1))
                return Fail(TEXT("cancel before breakaway"));
        }
        if (Kind==0) RockInput(true,true,Seconds);
        else { Action(true); Action(false); }
        if (Held!=TestItem) return Fail(TEXT("grab"));
        TestTime=0;
        ++TestPhase;
    }
    const float Previous=TestTime;
    TestTime+=Seconds;
    auto* Body=Bodies.FindRef(TestItem).Get();
    if (!Body) return Fail(TEXT("missing body"));
    const auto& Item=Island->Items[TestItem];
    if (TestPhase%3==1)
    {
        FVector2D Next(2.*FMath::Min(1.,TestTime/.4),0.);
        if (Item.bTree)
        {
            // Hold the pointer still through the release, then carry to the right.
            Pointer=Screen*FVector2D(.5+.115*FMath::SmoothStep(.57f,1.14f,TestTime),.5);
            TracePointer();
            Next=Island->Grid.SourceXY(Contact)-Focus;
        }
        Aim(Seconds,Next-Offset);
        DrawHand(Seconds);
        if (Item.bTree)
        {
            auto Sample=[&](float At,const TCHAR* Stage)
            {
                if (Previous>=At || TestTime<At) return;
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PickupTree%s.png"),Stage),false,false);
                UE_LOG(LogTemp,Display,TEXT("EDEN_UPROOT stage=%s t=%.3f liftCm=%.1f uprooted=%d roots=%d soil=%d"),
                    Stage,TestTime,Item.Bounds.GetCenter().Z-TestOrigin.Z,Item.bUprooted,Item.RootMesh.IsValid(),Item.SoilMesh.IsValid());
            };
            Sample(.10f,TEXT("Tension"));
            Sample(.21f,TEXT("Break"));
            Sample(.34f,TEXT("Lift"));
            if (TestTime<.135f && (Item.bUprooted || !Item.Bounds.GetCenter().Equals(TestOrigin,.1)))
                return Fail(TEXT("premature uproot"));
            if (TestTime>.18f && !Item.bUprooted) return Fail(TEXT("late breakaway"));
            if (!Body->GetComponentQuat().Equals(Item.Original.GetRotation(),.001))
                return Fail(TEXT("tilted tree"));
            if (TestTime<1.4f) return;
            if (!Item.bUprooted || !Item.RootMesh.IsValid() || !Item.SoilMesh.IsValid())
                return Fail(TEXT("missing uproot geometry"));
        }
        if (TestTime<.65f) return;
        TestHeight=Body->GetComponentLocation().Z;
        if (FVector::Dist2D(Item.Bounds.GetCenter(),TestOrigin)<100. || TestHeight<TestOrigin.Z+50.)
            return Fail(TEXT("carry"));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Pickup%s.png"),Kinds[Kind]),false,false);
        Release(false,true);
        if (Held!=INDEX_NONE || !Body->IsSimulatingPhysics()) return Fail(TEXT("release"));
        TestTime=0;
        ++TestPhase;
        return;
    }
    if (TestTime<.6f) return;
    const double Fall=TestHeight-Body->GetComponentLocation().Z;
    if (Fall<30. || Item.Bounds.GetCenter().Equals(TestOrigin,.1)) return Fail(TEXT("fall"));
    const auto Roots=Item.RootMesh;
    const auto Soil=Item.SoilMesh;
    Grab(TestItem);
    if (Held!=TestItem) return Fail(TEXT("re-grab"));
    if (Item.bTree && (!Item.bUprooted || !Roots.IsValid() || !Soil.IsValid() || Item.RootMesh!=Roots || Item.SoilMesh!=Soil))
        return Fail(TEXT("repeated uproot"));
    Restore();
    if (Item.bTree && (!SoilBursts.IsEmpty() || Item.bUprooted || Roots.IsValid() || Soil.IsValid() || Bodies.Contains(TestItem)))
        return Fail(TEXT("uproot reset"));
    FTransform Pose;
    if (Held!=INDEX_NONE || !Item.Group->GetInstanceTransform(Item.Index,Pose) || !Pose.Equals(Item.Original,.01)
        || !Item.Bounds.GetCenter().Equals(TestOrigin,.1)) return Fail(TEXT("restore"));
    UE_LOG(LogTemp,Display,TEXT("EDEN_PICKUP kind=%s item=%d fallCm=%.1f"),Kinds[Kind],TestItem,Fall);
    TestItem=INDEX_NONE;
    if (++TestPhase==9)
    {
        UE_LOG(LogTemp,Display,TEXT("EDEN_PICKUP PASS"));
        FPlatformMisc::RequestExit(false);
    }
}
