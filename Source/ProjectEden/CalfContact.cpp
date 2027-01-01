#include "EdenCamera.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"

void AEdenCamera::BeginContact()
{
    auto& C=*Calf;
    using Subject=FEdenCalf::EContactSubject;
    auto& E=C.Experience;
    E.PinObject(C.Time);
    C.Rated=false;
    C.Feedback=Subject::None;
    const bool Intended=E.InContact && !E.Pin.Executed;
    if (E.InContact && (Intended || (E.LastAt>C.MealTime && E.LastAt>C.Lessons.CastAt)))
        C.Feedback=Subject::Object;
    else if (C.Time-C.MealTime<=3. && C.MealTime>C.Lessons.CastAt)
    {
        C.Feedback=Subject::Meal;
        E.Pin=C.Meal;
    }
    else if (C.Lessons.CanAssess(C.Time))
    {
        C.Feedback=Subject::Spell;
        E.Pin=C.Spell;
    }
    else if (C.Mind.Rateable(C.Time) && C.Activity.Id && C.Activity.Id>E.Model.LastRatedId())
    {
        E.Pin=C.Activity;
        C.Feedback=Subject::Activity;
    }
    E.InContact=C.Feedback==Subject::Object;
    C.Mind.Suspend(C);
    CancelExperiment();
    C.Mind.Stop(C,2.);
    C.Cancel();
    C.Close=true;
    C.Leaving=C.Released=false;
    C.PendingMeal=C.Feedback==Subject::Meal;
    C.MealTime=-100.;
    C.LastOrder=-1.;
    C.Blend=C.Appraisal=C.FeedbackEnd=0.;
    C.ResetTouch();
    C.NextTouch=C.Time+.55;
    C.ReturnView=GetActorTransform();
    C.StartYaw=C.Yaw;
    // Leave orbit and its target untouched. Only the camera transform is
    // driven by the close-up, including when interrupting the push-in.
    const FVector Pivot=C.Feet+FVector(0,0,402.);
    int32 BestMisses=MAX_int32;
    for (double Angle:{12.,-12.,0.,27.,-27.,48.,-48.,76.,-76.,110.,-110.,145.,-145.,180.})
    {
        const double Turn=Angle-FMath::Clamp(Angle,-22.,22.);
        const FRotator Facing(0,C.Yaw+Turn,0);
        const FVector Axis=FRotator(0,C.Yaw+Angle,0).Vector();
        for (double Range:{940.,900.,1020.})
        {
            FVector Eye=Pivot+Axis*Range+FVector(0,0,90.);
            const auto XY=Island->Grid.SourceXY(Eye);
            Eye.Z=FMath::Max(Eye.Z,115.+100.*Island->Grid.Ground(XY.X,XY.Y));
            if (Eye.Z>Pivot.Z+420.) continue;
            int32 Misses=0;
            // Probe both sides of the animated silhouette. A branch can pass
            // between an eye and the collar while leaving the centre clear.
            for (const FVector& Local:{FVector(226,0,498),FVector(112,-72,550),FVector(112,72,550),
                FVector(42,-174,566),FVector(42,174,566),FVector(120,-120,580),FVector(120,120,580),
                FVector(165,-82,485),FVector(165,82,485),FVector(100,-112,442),FVector(100,112,442),
                FVector(98,0,396),FVector(70,-156,368),FVector(70,156,368),
                FVector(90,-105,330),FVector(90,105,330),FVector(90,0,260),
                FVector(75,-86,220),FVector(75,86,220)})
            {
                const FVector Delta=C.Feet+Facing.RotateVector(Local)-Eye;
                double Depth=Delta.Size();
                if (Island->TraceScenery(Eye,Delta.GetSafeNormal(),Depth)>=0) ++Misses;
                else for (int32 J=1;J<10;++J)
                {
                    const FVector P=Eye+Delta*(.1*J);
                    const auto UV=Island->Grid.SourceXY(P);
                    if (P.Z<=Island->Grid.Ground(UV.X,UV.Y)*100.+18.) { ++Misses; break; }
                }
                if (Misses>=BestMisses) break;
            }
            if (Misses<BestMisses)
            {
                BestMisses=Misses;
                C.FaceView=FTransform((Pivot-Eye).Rotation(),Eye);
                C.FaceYaw=C.Yaw+Turn;
            }
            if (BestMisses==0) break;
        }
        if (BestMisses==0) break;
    }
    if (BestMisses==MAX_int32)
    {
        const FVector Eye=Pivot+FRotator(0,C.Yaw,0).Vector()*820.+FVector(0,0,485.);
        C.FaceView=FTransform((Pivot-Eye).Rotation(),Eye);
        C.FaceYaw=C.Yaw;
    }
    if (bCalfTest)
    {
        bTestOK&=BestMisses==0;
        UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_VIEW blocked=%d yaw=%.1f meal=%d"),BestMisses,C.FaceYaw-C.Yaw,C.PendingMeal);
    }
    SettleTime=0;
}

void AEdenCamera::EndContact()
{
    auto& C=*Calf;
    if (C.Experience.InContact && !C.Experience.Pin.Executed) C.Experience.Forget();
    C.Experience.Pin={};
    C.Feedback=FEdenCalf::EContactSubject::None;
    C.Leaving=true;
    C.Experience.InContact=false;
    C.PendingMeal=false;
    C.ResetTouch();
    C.Cancel();
}

void AEdenCamera::ContactFrame(double Seconds,bool Pressed,bool Released)
{
    auto& C=*Calf;
    if (Pressed) EndContact();
    if (Released) C.Released=true;
    if (auto* PC=Cast<AEdenController>(GetController()))
    {
        PC->PressPixel.Reset();
        PC->RightPressPixel.Reset();
    }
    C.Blend=FMath::Clamp(C.Blend+Seconds*(C.Leaving ? -2.7 : 2.),0.,1.);
    const double Alpha=FMath::SmoothStep(0.,1.,C.Blend);
    FTransform Pose;
    Pose.Blend(C.ReturnView,C.FaceView,Alpha);
    FVector Eye=Pose.GetLocation();
    if (Alpha>0 && Alpha<1)
    {
        // Lift the arc above rising terrain when coming from the far side.
        const auto UV=Island->Grid.SourceXY(Eye);
        Eye.Z=FMath::Max(Island->Grid.Ground(UV.X,UV.Y)*100.+70.,
            Eye.Z+FMath::Sin(UE_DOUBLE_PI*Alpha)*FMath::Min(640.,
            .28*FVector::Dist(C.ReturnView.GetLocation(),C.FaceView.GetLocation())));
    }
    SetActorLocationAndRotation(Eye,Pose.GetRotation());
    C.Yaw=FMath::Lerp(C.StartYaw,C.FaceYaw,Alpha);
    Ray=PointerRay(Pointer);
    Contact=Eye+Ray*710.;
    DropPoint=C.Feet;
    Hover=Village->Hover=Village->StoreHover=-1;
    TraceCalf();
    if (!Released && C.Released && !C.Leaving && C.Blend>=1.) TouchCalf(Seconds);
    if (C.Leaving && C.Blend<=0.)
    {
        SetActorTransform(C.ReturnView);
        C.Close=C.Leaving=false;
        C.DrawAfter=C.Time+.18;
        C.NextIdle=C.Time+4.;
        TracePointer();
        TraceCalf();
    }
}

void FEdenCalf::ResetTouch()
{
    PetProgress=SweepX=SweepY=0.;
    SweepSamples=PetSamples=0;
    Furthest=FVector2D::ZeroVector;
    LastTouch=-10.;
}

void AEdenCamera::TouchCalf(double Seconds)
{
    auto& C=*Calf;
    const FVector2D Delta=MouseStep/Screen.Y;
    const double Dist=Delta.Size();
    if (!C.Hovered || C.Time<C.NextTouch || Dist>.125 || Dist>6.*Seconds)
    {
        C.ResetTouch();
        return;
    }
    // A natural pause at the turnaround and quantized mouse input should
    // preserve a stroke. A long pause or lost contact starts a fresh one.
    if (C.Time-C.LastTouch>.38) C.ResetTouch();
    if (Dist<.00025) return;
    const double Elapsed=FMath::Max(Seconds,FMath::Min(.04,C.Time-C.LastTouch));
    C.LastTouch=C.Time;
    const bool Fast=FMath::Abs(Delta.X)>1.65*FMath::Abs(Delta.Y) && Dist>1.16*Elapsed;
    if (!Fast || C.Time-C.SweepStart>.15 || C.SweepX*Delta.X<0.)
    {
        C.SweepSamples=0;
        C.SweepX=C.SweepY=0;
    }
    bool Reward=false;
    if (Fast)
    {
        if (!C.SweepSamples) C.SweepStart=C.Time-Seconds;
        C.SweepX+=Delta.X;
        C.SweepY+=FMath::Abs(Delta.Y);
        ++C.SweepSamples;
        if (C.SweepSamples<3 || FMath::Abs(C.SweepX)<.109 ||
            FMath::Abs(C.SweepX)<C.SweepY*2. || FMath::Abs(C.SweepX)<1.48*(C.Time-C.SweepStart)) return;
        C.Recoil=FMath::Sign(C.SweepX);
    }
    else
    {
        if (!C.Pettable || Dist>1.65*Elapsed) { C.ResetTouch(); return; }
        // Use the entire outward displacement as the axis. The first pixel
        // is often mostly jitter and does not predict the player's intent.
        const FVector2D Point=Pointer/Screen.Y;
        if (!C.PetSamples)
        {
            C.PetOrigin=Point;
            C.PetStart=C.Time;
        }
        ++C.PetSamples;
        const FVector2D Travel=Point-C.PetOrigin;
        if (Travel.SizeSquared()>C.Furthest.SizeSquared()) C.Furthest=Travel;
        const double Out=C.Furthest.Size();
        const double Back=Out>0. ? ((C.Furthest-Travel)|C.Furthest)/Out : 0.;
        constexpr double Reach=.026, Return=.021;
        C.PetProgress=.5*FMath::Min(Out/Reach,1.);
        if (Out<Reach) return;
        C.PetProgress+=.5*FMath::Clamp(Back/Return,0.,1.);
        if (Back<Return || C.Time-C.PetStart<.20 || C.PetSamples<5) return;
        Reward=true;
        C.Recoil=0.;
    }
    // Integrate travel and duration in screen heights and seconds. Use
    // saturating bands so complete strokes survive frame quantisation.
    const double Energy=Reward ? C.Furthest.Size()*FMath::Min(1.,(C.Time-C.PetStart)/.26) :
        FMath::Abs(C.SweepX)*FMath::Min(1.,FMath::Abs(C.SweepX)/(1.65*(C.Time-C.SweepStart)));
    const double Strength=Energy>=(Reward ? .05 : .109) ? 1. : .7;
    C.ResetTouch();
    C.NextTouch=C.Time+(Reward ? .68 : .86);
    C.Praised=Reward;
    C.FeedbackEnd=C.Time+1.6;
    C.Touch=Reward ? 1. : -1.;
    C.Appraisal=FMath::Clamp(C.Appraisal+C.Touch*.34,-1.,1.);
    auto& E=C.Experience;
    const double Signal=C.Touch*Strength;
    E.React(Signal,!C.Rated);
    if (!C.Rated && !E.Model.Frozen) C.Bond=FMath::Clamp(C.Bond+Signal*.16,-1.,1.);
    CalfSound(Reward ? 2 : 1);
    using Subject=FEdenCalf::EContactSubject;
    if (!C.Rated && !E.Model.Frozen)
    {
        C.Rated=true;
        if (C.Feedback==Subject::Object && E.Assess(Reward,Strength*(E.Pin.Use==ECalfUse::Deliver ? .8 : 1.)))
        {
            if (E.Pin.Use==ECalfUse::Deliver)
                C.Lessons.Mentor.RateDelivery(E.Pin.Kind==ECalfObject::Food,Reward,Strength*.2);
            if (E.Pin.Executed && E.Pin.Success && E.Pin.Subject>=0 && E.Pin.Kind==ECalfObject::Person)
                C.Perception.Remember({ECalfEvent::Visit,E.Pin.Subject,E.Pin.Point,C.Time,0.,E.Joy-E.Fear,Signal});
            Village->Report(Reward ? TEXT("Krowa chętniej to powtórzy") : TEXT("Krowa zapamiętała skarcenie"));
        }
        else if (C.Feedback==Subject::Meal)
        {
            if (E.Pin.Id) E.Teach(E.Pin,Signal);
            C.Grain=FMath::Clamp(C.Grain+C.Touch*.24,-1.,1.);
            C.PendingMeal=false;
            Village->Report(Reward ? TEXT("Krowa chętniej zje zboże") : TEXT("Krowa mniej chętnie zje zboże"));
        }
        else if (C.Feedback==Subject::Spell && C.Lessons.Assess(C.Lessons.CastAt,Reward,Strength))
        {
            if (E.Pin.Id) E.Teach(E.Pin,Signal*.25);
            Village->Report(Reward ? TEXT("Krowa chętniej powtórzy ten cud") : TEXT("Krowa rzadziej użyje tego cudu"));
        }
        else if (C.Feedback==Subject::Activity && E.Teach(E.Pin,Signal))
        {
            if (E.Pin.Executed && E.Pin.Success && E.Pin.Subject>=0 && E.Pin.Kind==ECalfObject::Person)
                C.Perception.Remember({ECalfEvent::Visit,E.Pin.Subject,E.Pin.Point,C.Time,0.,E.Joy-E.Fear,Signal});
            C.Mind.ForgetAction();
            Village->Report(Reward ? TEXT("Krowa chętniej to powtórzy") : TEXT("Krowa rzadziej będzie to robić"));
        }
    }
    SaveCalf();
    if (bCalfTest) UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_TOUCH sign=%.0f grain=%.2f"),C.Touch,C.Grain);
}
