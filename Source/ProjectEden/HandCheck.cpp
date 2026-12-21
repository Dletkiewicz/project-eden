#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Components/SphereComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "UnrealClient.h"

// Exercise the same grip and release paths over real Chaos steps, without touching saves.
bool AEdenCamera::CheckHand(float Seconds)
{
    TestTime+=Seconds;
    if (TestPhase==0)
    {
        HandView();
        TracePointer();
        TestItem=Hover;
        if (TestItem==INDEX_NONE)
        {
            UE_LOG(LogTemp,Error,TEXT("EDEN_HAND_COLLISION FAIL no target"));
            return true;
        }
        auto& Item=Island->Items[TestItem];
        const FVector P=Item.Bounds.GetCenter();
        bTestOK=P.Z+LiftAt(P)*100>Item.Bounds.Max.Z;
        Action(true);
        Action(false);
        bTestOK&=Held==TestItem && HandMesh!=nullptr;
        TestPhase=1;
        TestTime=0;
    }
    auto* Body=Bodies[TestItem].Get();
    const auto& Grid=Island->Grid;
    const FVector P=Body->GetComponentLocation();
    const FVector2D XY=Grid.SourceXY(P);
    const double Clearance=P.Z-Body->GetScaledSphereRadius()-100.*Grid.Ground(XY.X,XY.Y);
    auto Advance=[&](){ ++TestPhase; TestTime=0; };
    switch (TestPhase)
    {
    case 1:
        Aim(Seconds,FVector2D::ZeroVector);

        if (TestTime>.9)
        {
            bTestOK&=Body->IsSimulatingPhysics() && FMath::Abs(Clearance-300)<10;
            FScreenshotRequest::RequestScreenshot(TEXT("HandGrip.png"),false,false);
            TestOrigin=P;
            Advance();
        }
        break;
    case 2:
        if (TestTime>.15)
        {
            Action(true);
            Action(false);
            bTestOK&=Body->GetPhysicsLinearVelocity().IsNearlyZero(1.);
            Advance();
        }
        break;
    case 3:
        if (TestTime>1.5)
        {
            bool Landed=FMath::Abs(Clearance)<20 && TestOrigin.Z-P.Z>250;
            UE_LOG(LogTemp,Display,TEXT("EDEN_DROP ground=%d clearanceCm=%.2f"),Landed,Clearance);
            bTestOK&=Landed;
            Grab(TestItem);
            Advance();
        }
        break;
    case 4:
        Aim(Seconds,FVector2D::ZeroVector);
        if (TestTime>.9)
        {
            TestOrigin=P;
            Release(true);
            Advance();
        }
        break;
    case 5:
        TestRange=FMath::Max(TestRange,FVector::Dist2D(P,TestOrigin));
        if (P.Z-TestOrigin.Z>TestHeight) TestHeight=P.Z-TestOrigin.Z;
        if (TestTime>.5 && TestTime-Seconds<=.5)
            FScreenshotRequest::RequestScreenshot(TEXT("HandThrow.png"),false,false);
        if (TestTime>1 && FMath::Abs(Clearance)<14) bLanded=true;
        if (TestTime>3)
        {
            UE_LOG(LogTemp,Display,TEXT("EDEN_THROW rangeCm=%.1f riseCm=%.1f landed=%d clearanceCm=%.1f"),
                TestRange,TestHeight,bLanded,Clearance);
            bTestOK&=TestRange>1000 && TestHeight>120 && bLanded && FMath::Abs(Clearance)<40;
            Restore();
            Grab(TestItem);
            Advance();
        }
        break;
    case 6:
        Aim(Seconds,FVector2D::ZeroVector);
        if (TestTime>.8)
        {
            Action(true);
            Aim(.06f,FVector2D(0,1.4));
            SwingDistance=48;
            Action(false);
            FVector V=Body->GetPhysicsLinearVelocity();
            bTestOK&=V.Y<-500 && V.Z>100 && V.Size()<=2451;
            TestOrigin=P;
            Advance();
        }
        break;
    case 7:
        if (TestTime>.28)
        {
            bTestOK&=P.Y<TestOrigin.Y-100;
            const FVector SeaPoint=Grid.World(Grid.Left-10,Grid.Top-10,Grid.Sea);
            Body->SetWorldLocation(SeaPoint,false,nullptr,ETeleportType::TeleportPhysics);
            SyncBodies();
            const bool WaterReset=!Body->IsSimulatingPhysics();
            bTestOK&=WaterReset;
            Grab(TestItem);
            Restore();
            const auto& Item=Island->Items[TestItem];
            FTransform Actual;
            bool Reset=Item.Group->GetInstanceTransform(Item.Index,Actual) && Actual.Equals(Item.Original,.1)
                && Held==INDEX_NONE && !Body->IsSimulatingPhysics();
            bTestOK&=Reset;
            UE_LOG(LogTemp,Display,TEXT("EDEN_FLICK travelCm=%.1f waterReset=%d reset=%d"),TestOrigin.Y-P.Y,WaterReset,Reset);
            UE_LOG(LogTemp,Display,TEXT("EDEN_HAND_COLLISION %s"),bTestOK ? TEXT("PASS") : TEXT("FAIL"));

            return true;
        }
        break;
    }
    return false;
}
