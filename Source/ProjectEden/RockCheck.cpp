#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "UnrealClient.h"

// One -EdenRock run per process. Let Chaos advance normally between ticks.
void AEdenCamera::CheckRock(float Seconds)
{
    struct FRun
    {
        int32 Items=0, Proxies=0, Instances=0, Root=INDEX_NONE;
        FVector Origin=FVector::ZeroVector;
        double Radius=0., CarryError=0., CarryPx=0., SwingPx=0., SwingLag=0., Speed=0., Range=0.;
        FVector Launch=FVector::ZeroVector;
        bool Tap=false, Drop=false, Picked=false;
    };
    static FRun Run;
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_ROCK FAIL phase=%d t=%.3f reason=%s carryCm=%.2f swingCm=%.2f speed=%.1f items=%d"),
            TestPhase,TestTime,Reason,Run.CarryError,Run.SwingLag,Run.Speed,Island->Items.Num());
        FPlatformMisc::RequestExit(false);
    };
    auto Advance=[&](){ ++TestPhase; TestTime=0.f; };
    auto Point=[&](FVector2D UV)
    {
        MouseStep=Screen*UV-Pointer;
        Pointer=Screen*UV;
        TracePointer();
        const FVector2D Next=Island->Grid.SourceXY(Contact)-Focus;
        if (MouseStep.IsNearlyZero()) Offset=Next;
        Aim(Seconds,Next-Offset);
    };
    const FVector2D Rock(.174,.282), Base(.5,.8);
    if (TestPhase==0)
    {
        int32 Width=0,Height=0;
        CastChecked<APlayerController>(GetController())->GetViewportSize(Width,Height);
        if (!HandMesh || Width<2 || Height<2) return Fail(TEXT("viewport or hand"));
        Screen=FVector2D(Width,Height);
        Point(Rock);
        if (!Bodies.FindRef(Hover).IsValid() || !Island->Items[Hover].bRock)
            return Fail(TEXT("opening rock"));
        Run.Root=Hover;
        Run.Items=Island->Items.Num();
        Run.Proxies=Bodies.Num();
        Run.Instances=Island->Items[Hover].Group->GetInstanceCount();
        Run.Origin=Bodies[Hover]->GetComponentLocation();
        Run.Radius=Bodies[Hover]->GetScaledSphereRadius();
        Advance();
    }
    auto* Body=Bodies.FindRef(Run.Root).Get();
    if (!Body) return Fail(TEXT("lost rock proxy"));
    auto Intact=[&]()
    {
        const auto& Item=Island->Items[Run.Root];
        return Item.RockParent==INDEX_NONE && Island->Items.Num()==Run.Items && Bodies.Num()==Run.Proxies
            && FMath::IsNearlyEqual(double(Body->GetScaledSphereRadius()),Run.Radius,.1)
            && Item.Group->GetInstanceCount()==Run.Instances;
    };
    auto Reset=[&]()
    {
        Restore();
        const auto& Item=Island->Items[Run.Root];
        FTransform Pose;
        return Intact() && Held==INDEX_NONE && !Body->IsSimulatingPhysics()
            && Body->GetComponentLocation().Equals(Run.Origin,.1)
            && Item.Group->GetInstanceTransform(Item.Index,Pose) && Pose.Equals(Item.Original,.1);
    };
    auto TwoPieces=[&]()
    {
        if (Island->Items.Num()!=Run.Items+1 || Bodies.Num()!=Run.Proxies+1) return false;
        const auto* Child=Bodies.FindRef(Run.Items).Get();
        return Child && Held==INDEX_NONE && Island->Items[Run.Items].RockParent==Run.Root
            && Island->Items[Run.Root].RockParent==Run.Root && Child->GetScaledSphereRadius()<Run.Radius
            && Body->GetScaledSphereRadius()<Run.Radius;
    };
    auto GripError=[&]()
    {
        const FVector Grip=Body->GetComponentLocation()+GetActorUpVector()*(GripTop*Body->GetScaledSphereRadius());
        const FVector P=GetActorTransform().InverseTransformPosition(Grip);
        const double Focal=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.)));
        return (Screen*.5+FVector2D(P.Y,-P.Z)*(Focal/FMath::Max(.001,P.X))-Pointer).Size();
    };
    const bool First=TestTime==0.f;
    TestTime+=Seconds;
    const TCHAR* Image=nullptr;
    switch (TestPhase)
    {
    case 1:
        Point(Rock);
        if (TestTime>.6f)
        {
            RockInput(true,true,Seconds);
            Run.Tap=TwoPieces();
            if (!Run.Tap) return Fail(TEXT("short tap"));
            Advance();
        }
        break;
    case 2:
        Point(Base);
        if (TestTime>.42f)
        {
            Image=TEXT("RockTap.png");
            Advance();
        }
        break;
    case 3:
        if (!Reset()) return Fail(TEXT("tap reset"));
        Advance();
        break;
    case 4:
    case 7:
        Point(Rock);
        RockInput(First,TestTime>.32f,Seconds);
        if (TestTime>.32f)
        {
            if (Held!=Run.Root || bSwing || !Intact()) return Fail(TEXT("hold pickup"));
            Advance();
        }
        break;
    case 5:
    case 8:
    {
        Point(FMath::Lerp(Rock,Base,FMath::SmoothStep(.25,.85,double(TestTime))));
        const FVector2D XY=Island->Grid.SourceXY(Contact);
        if (TestTime>.3f && TestTime<.8f)
        {
            Run.CarryError=FMath::Max(Run.CarryError,100.*(Island->Grid.SourceXY(Body->GetComponentLocation())-XY).Size());
            Run.CarryPx=FMath::Max(Run.CarryPx,GripError());
        }
        if (TestPhase==5 && TestTime>=.57f && TestTime-Seconds<.57f) Image=TEXT("RockCarry.png");
        if (TestTime>1.1f)
        {
            if (Held!=Run.Root || Run.CarryError>1. || Run.CarryPx>1.) return Fail(TEXT("carry lag"));
            if (TestPhase==5)
            {
                RockInput(true,true,Seconds);
                if (Held!=INDEX_NONE || !Body->GetPhysicsLinearVelocity().IsNearlyZero(1.))
                    return Fail(TEXT("gentle release"));
            }
            else RockInput(true,false,Seconds);
            Advance();
        }
        break;
    }
    case 6:
        Point(Rock);
        if (TestTime>1.7f)
        {
            const FVector P=Body->GetComponentLocation();
            const auto XY=Island->Grid.SourceXY(P);
            Run.Drop=Intact() && FMath::Abs(P.Z-Run.Radius-Island->Grid.Ground(XY.X,XY.Y)*100.)<30.;
            if (!Run.Drop || !Reset()) return Fail(TEXT("drop or reset"));
            Advance();
        }
        break;
    case 9:
    {
        if (!bSwing || Held!=Run.Root) return Fail(TEXT("swing input"));
        Point(FMath::Lerp(Base,FVector2D(.5,.51),FMath::Min(1.,TestTime/.1)));
        SwingDistance+=MouseStep.Size();
        const double Lag=FVector::Dist2D(Body->GetComponentLocation(),Contact);
        Run.SwingLag=FMath::Max(Run.SwingLag,Lag);
        Run.SwingPx=FMath::Max(Run.SwingPx,GripError());
        const bool ReleaseNow=TestTime>=.099f;
        if (!ReleaseNow && TestTime>=.065f && TestTime-Seconds<.065f) Image=TEXT("RockSwing.png");
        RockInput(false,ReleaseNow,Seconds);
        if (ReleaseNow)
        {
            Run.Launch=Body->GetComponentLocation();
            Run.Speed=Body->GetPhysicsLinearVelocity().Size();
            if (Held!=INDEX_NONE || Run.SwingLag<20. || Run.SwingPx<10. || Run.SwingPx>Screen.Y*.20 || Run.Speed<1800. || !Intact())
                return Fail(TEXT("throw"));
            Advance();
        }
        break;
    }
    case 10:
        Point(Base);
        SteerFlight(Seconds);
        if (!Intact())
        {
            Run.Range=FVector::Dist2D(Run.Launch,Body->GetComponentLocation());
            if (!TwoPieces() || Run.Range<500.) return Fail(TEXT("impact"));
            Advance();
        }
        else if (TestTime>5.f) return Fail(TEXT("impact timeout"));
        break;
    case 11:
    {
        if (!TwoPieces()) return Fail(TEXT("piece count"));
        // Frame the actual landing site, without moving the physics bodies.
        const FVector A=Body->GetComponentLocation(), B=Bodies[Run.Items]->GetComponentLocation();
        const FRotator Look(-52.,GetActorRotation().Yaw,0.);
        SetActorLocationAndRotation((A+B)*.5-Look.Vector()*FMath::Max(1450.,FVector::Dist(A,B)*1.8),Look);
        Point(FVector2D(.8,.76));
        if (TestTime>.12f && TestTime-Seconds<=.12f) Image=TEXT("RockSplit.png");
        if (TestTime>1.6f)
        {
            if (FVector::Dist(A,B)<Run.Radius) return Fail(TEXT("overlapping pieces"));
            Image=TEXT("RockPieces.png");
            Advance();
        }
        break;
    }
    case 12:
    {
        const auto* Child=Bodies.FindRef(Run.Items).Get();
        if (!Child) return Fail(TEXT("missing fragment"));
        const FVector P=Child->GetComponentLocation();
        SetActorLocationAndRotation(P-GetActorForwardVector()*1500.,GetActorRotation());
        Point(FVector2D(.5,.5));
        if (Hover!=Run.Items) return Fail(TEXT("fragment ray"));
        Action(true);
        Action(false);
        Run.Picked=Held==Run.Items;
        if (!Run.Picked) return Fail(TEXT("fragment pickup"));
        Advance();
        break;
    }
    case 13:
        Point(FVector2D(.5,.5));
        if (TestTime>.6f)
        {
            if (Held!=Run.Items || !Bodies[Held]->IsSimulatingPhysics()) return Fail(TEXT("fragment carry"));
            Image=TEXT("RockPickup.png");
            Advance();
        }
        break;
    case 14:
        if (!Reset()) return Fail(TEXT("fragment reset"));
        if (!SplitRock(Run.Root) || !SplitRock(Run.Items) || !SplitRock(Run.Items)
            || SplitRock(Run.Items) || !Reset()) return Fail(TEXT("repeated split"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_ROCK PASS tap=%d carryCm=%.2f carryPx=%.3f drop=%d swingCm=%.2f swingPx=%.2f speed=%.1f rangeCm=%.1f pieces=2 picked=%d reset=1"),
            Run.Tap,Run.CarryError,Run.CarryPx,Run.Drop,Run.SwingLag,Run.SwingPx,Run.Speed,Run.Range,Run.Picked);
        FPlatformMisc::RequestExit(false);
        return;
    }
    DrawHand(Seconds);
    if (Image) FScreenshotRequest::RequestScreenshot(Image,false,false);
}
