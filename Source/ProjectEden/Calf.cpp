#include "EdenCamera.h"
#include "EdenCalf.h"
#include "CalfVisual.h"
#include "CalfLead.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"

namespace
{
bool OpenSpot(const FVillageNavigation& Nav,FVector Point)
{
    if (!Nav.Walkable(Point)) return false;
    for (int32 I=0;I<8;++I)
    {
        const FVector Edge=Point+FRotator(0,45.*I,0).Vector()*152.;
        if (!Nav.Walkable(Edge) || FMath::Abs(Nav.Ground(Edge)-Nav.Ground(Point))>48.) return false;
    }
    return true;
}
}

void AEdenCamera::SaveCalf()
{
    if (!Calf || !Calf->Memory.Enabled() || Calf->Experience.Model.Frozen) return;
    if (!Calf->Memory.Save(*Calf) && Village)
        Village->Report(TEXT("Nie udało się zapisać pamięci krowy"));
}

void AEdenCamera::InitCalf()
{
    if (Calf)
    {
        SaveCalf();
        Calf->Art->Clear();
        Calf->Lead->Clear();
        Calf.Reset();
    }
    if (!Village || Village->Towns.IsEmpty()) return;
    auto Lead=MakeShared<FCalfLead>();
    auto& Nav=Lead->Nav;
    Nav.Init(*Island,{Village->Towns[0].Store},true);
    FVector Spot=FVector::ZeroVector;
    const FVector Origin=Village->Towns[0].Store;
    // Search the village foreground in a fixed order, keeping the lateral
    // clearance for a large animal and the ground in front of it in view.
    bool Found=false;
    for (int32 I=0;I<36 && !Found;++I)
    {
        const FVector Axis=FRotator(0,78.+(I%2 ? -1 : 1)*((I+1)/2)*10.,0).Vector();
        for (double D=2030.;D<=3350.;D+=240.)
        {
            Spot=Origin+Axis*D;
            Spot.Z=Nav.Ground(Spot);
            if (OpenSpot(Nav,Spot) && OpenSpot(Nav,Spot+FVector(-310,345,0)))
            {
                Found=true;
                break;
            }
        }
    }
    if (!Found && !Nav.Project(Origin+FVector(-550,2200,0),Spot)) return;
    Calf=MakeShared<FEdenCalf>();
    Calf->Art=MakeShared<FCalfVisual>();
    Calf->Lead=Lead;
    Calf->Home=Calf->Feet=Spot;
    // QA worlds never touch the player's profile, including during Restore.
    const TCHAR* Args=FCommandLine::Get();
    const bool Game=!bBrainTest && !VillageTest && !bCalfTest && !AudioCheck && !FApp::IsUnattended() &&
        !FParse::Param(Args,TEXT("EdenMenuTest")) && !FParse::Param(Args,TEXT("EdenNoMemory"));
    if (Game || (bBrainTest && !FParse::Param(Args,TEXT("EdenEducation")) && !FParse::Param(Args,TEXT("EdenSoak")) &&
        !FParse::Param(Args,TEXT("EdenPlanTest")) && !FParse::Param(Args,TEXT("EdenFieldTrip")) && !FParse::Param(Args,TEXT("EdenChargeFilm"))))
    {
        if (!Calf->Memory.Open(*Calf,bBrainTest)) Village->Report(TEXT("Pamięć krowy niedostępna. Zapis wyłączony"));
        else if (Calf->Memory.Recovered()) Village->Report(TEXT("Odzyskano pamięć krowy z kopii"));
    }
    auto& M=Calf->Experience;
    M.Tracing=bBrainTest || FParse::Param(Args,TEXT("EdenTrace"));
    M.Debug=FParse::Param(Args,TEXT("EdenMindDebug"));
    M.Model.Frozen=Calf->Perception.Frozen=Calf->Lessons.Mentor.Frozen=FParse::Param(Args,TEXT("EdenFreezeMind"));
    Calf->Perception.Recall=!FParse::Param(Args,TEXT("EdenNoRecall"));
    Calf->Planner.Enabled=!FParse::Param(Args,TEXT("EdenNoGOAP"));
    FParse::Value(Args,TEXT("EdenPlanBudget="),Calf->Planner.Budget);
    int32 Seed=0;
    if (FParse::Value(Args,TEXT("EdenSeed="),Seed)) Calf->Mind.SetSeed(Seed);
    UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_INIT position=%s clearance=%d"),*Spot.ToString(),Found);
}

void AEdenCamera::FollowCalf(bool Begin)
{
    const auto& C=*Calf;
    if (Begin)
    {
        bFollowCalf=true;
        NextFollowCheck=0.;
        CenterPointer();
        bPitchEye=false;
        Lift=SettleTime=0.;
        Arm=DesiredArm=19.5;
        Tilt=DesiredTilt=21.;
        Azimuth=DesiredAzimuth=85.;
        TargetHeight=2.98;
        Focus=Island->Grid.SourceXY(C.Feet);
        SetPointer(FVector2D(.81,.71));
    }
    const double Study=C.Grasp.Active() ? C.Grasp.Inspect : 0.;
    DesiredArm=19.5-4.5*Study;
    const FVector Lead=FRotator(0,C.Yaw,0).Vector()*(.21*C.Speed+Study*48.);
    DesiredFocus=Island->Grid.SourceXY(C.Feet+Lead);
    if (C.Time<NextFollowCheck) return;
    NextFollowCheck=C.Time+.22;
    // Keep branches out of the tracking shot. Probe both the head and
    // shoulders slightly ahead of the calf before starting a new orbit.
    auto Obstructed=[&](double Angle,double Pitch)
    {
        const FVector Aim=C.Feet+Lead*1.35+FVector(0,0,TargetHeight*100.);
        const FVector Eye=Aim-FRotator(-Pitch,-Angle,0).Vector()*(DesiredArm*100.);
        for (double Height:{120.,-80.})
        {
            const FVector Ray=Aim+FVector(0,0,Height)-Eye;
            double Distance=Ray.Size()-120.;
            if (Island->TraceScenery(Eye,Ray.GetSafeNormal(),Distance)>=0) return true;
        }
        return false;
    };
    // In tracking mode ease around to a three-quarter view before the
    // hands close. Keep the current side and leave the manual camera alone.
    if (C.Experiment.Active() && C.Grasp.Phase!=ECalfGrip::Carry &&
        C.Grasp.Phase!=ECalfGrip::Recover && C.Grasp.Phase!=ECalfGrip::Toss &&
        FVector::Dist2D(C.Feet,C.Experiment.Goal.Point)<1700.)
    {
        const double Angle=FMath::UnwindDegrees(180.-DesiredAzimuth-C.Yaw);
        const double Turn=FMath::Clamp(FMath::Abs(Angle)-56.,0.,9.)*FMath::Sign(Angle);
        if (!Obstructed(DesiredAzimuth+Turn,DesiredTilt)) DesiredAzimuth+=Turn;
    }
    if (!Obstructed(DesiredAzimuth,DesiredTilt)) return;
    for (double Angle:{25.,-25.,50.,-50.,80.,-80.,120.,-120.,160.,-160.})
    {
        if (Obstructed(DesiredAzimuth+Angle,DesiredTilt)) continue;
        DesiredAzimuth+=Angle;
        NextFollowCheck=C.Time+.55;
        break;
    }
}

void AEdenCamera::CalfView()
{
    bFollowCalf=false;
    auto& C=*Calf;
    CenterPointer();
    CancelExperiment();
    C.Mind.Stop(C,3.);
    C.Cancel();
    Focus=DesiredFocus=Island->Grid.SourceXY(C.Feet);
    Arm=DesiredArm=11.9;
    Tilt=DesiredTilt=10.;
    Azimuth=DesiredAzimuth=157.-C.Yaw;
    TargetHeight=2.63*C.Scale;
    Lift=0.;
    UpdatePose(0);
    SetPointer(FVector2D(.74,.58));
    C.ShowHint=5.;
    C.NextIdle=C.Time+11.;
    if (C.VoiceEnd<C.Time) C.NextMoo=C.Time+.55;
}

void AEdenCamera::CalfSound(int32 Event)
{
    auto& C=*Calf;
    const double Duration=Soundscape ? Soundscape->Calf(C.Feet+FVector(0,0,Event==3 ? 15 : 350),Event) : 0.;
    if (Event<=2 || Event==FEdenAudio::CalfChew || Event==FEdenAudio::CalfRefuse)
    {
        const bool Negative=Event==1 || Event==FEdenAudio::CalfRefuse;
        C.VoiceDuration=Duration>0. ? Duration : Event==0 ? 1.45 : (Negative ? .4 : .79);
        C.VoiceEnd=C.Time+C.VoiceDuration;
        C.NextMoo=C.Time+19.;
    }
}

void FEdenCalf::AdvanceBody(double Seconds,bool Moving,bool Busy)
{
    // The sandbox already enables leashes (development stage 3 or later).
    // Keep the metabolic turn independent of the rendering frequency.
    constexpr double Turn=FVillageSimulation::Step;
    constexpr int64 TurnsPerYear=int64(AgeSeconds/Turn+.5);
    BodyLag+=Seconds;
    while (BodyLag+1.e-9>=Turn)
    {
        BodyLag-=Turn;
        const double Age=1.+double(BodyTurns++/TurnsPerYear);
        const double Energy=1.-Hunger;
        if (!Moving)
        {
            const double Youth=FMath::Clamp(8.*(1.-Age*60./GrowthMinutes),0.,2.);
            BodySize=FMath::Min(2.,BodySize+Youth*FMath::Max(0.,Energy-Fatigue)*Turn/(60.*GrowthMinutes));
        }
        // The original has a dedicated rest action. Eden starts it when
        // tired and stationary, without interrupting orders or hand contact.
        Resting=!Moving && !Busy && (Resting ? Fatigue>0. : Fatigue>=TiredThreshold);
        Hunger=FMath::Min(1.,Hunger+EnergyPerTurn/(1.+BodySize*.5+(Resting ? 3. : 0.)));
        if (Moving)
        {
            const double Load=FMath::Max(1.,4.-.15*Age)*ExhaustionPerTurn;
            Fatigue=FMath::Min(1.,Fatigue+Load*(1.-Hunger<LowEnergy ? 1.3 : 1.));
        }
        else if (Resting) Fatigue=FMath::Max(0.,Fatigue-.2*RestPerTurn);
    }
}

void FEdenCalf::EatGrain(int32 Units)
{
    if (Units<=0) return;
    Eaten+=Units;
    const double Energy=Units/(Digest*FMath::Min(.8,BodySize));
    Hunger=FMath::Max(0.,Hunger-Energy);
    Lessons.Power=FMath::Min(1.,Lessons.Power+Energy);
}

void AEdenCamera::FeedCalf(int32 Count)
{
    auto& C=*Calf;
    C.Mind.ForgetAction();
    C.Experience.Forget();
    C.Lessons.CloseRating();
    C.Experiment.LastMeal=C.Time;
    const bool Given=C.Time>=C.Mind.EatingUntil;
    auto& E=C.Experience;
    const int32 Context=CalfFeature::Grain|(Given ? CalfFeature::Given : 0)|(C.Hunger>=C.HungerThreshold ? CalfFeature::Hungry : 0);
    auto Cause=E.Causes(C,ECalfDrive::Eat,C.Hunger,1.,E.Frustration);
    if (Given) Cause.Object=ECalfOrigin::Forced;
    if (Given || E.Plan.Use!=ECalfUse::Eat)
        E.Decide(ECalfObject::Food,ECalfUse::Eat,Context,INDEX_NONE,C.Feet,C.Time,Cause,C.Hunger);
    const double Hunger=C.Hunger;
    C.EatGrain(Count);
    E.Confirm(C.Time,true,Hunger-C.Hunger);
    C.Meal=E.Outcome;
    Village->Observe(EBeliefEvent::Creature,C.Feet,Count);
    C.MealTime=C.Time;
    C.Touch=.7;
    CalfSound(FEdenAudio::CalfChew);
    Village->Report(FString::Printf(TEXT("Krowa zjadła zboże   ·   %d"),Count));
}

void AEdenCamera::TickCalf(double Seconds)
{
    if (!Calf || !Village) return;
    auto& C=*Calf;
    C.Profile.Start();
    C.Time+=Seconds;
    C.Objects.TickFlight(*this);
    C.Experience.TickEmotion(Seconds);
    C.Selecting=FMath::Max(0.,C.Selecting-Seconds);
    C.ShowHint=FMath::Max(0.,C.ShowHint-Seconds);
    C.Switch=FMath::Max(0.,C.Switch-Seconds*3.);
    C.Touch=FMath::FInterpConstantTo(C.Touch,0.,Seconds,1.15);
    C.HoverTime=C.Hovered ? C.HoverTime+Seconds : 0.;
    const double ModeMood=!C.Attached || C.Mode==0 ? FMath::Clamp(C.Bond*.36+.28*C.Experience.Joy-.42*C.Experience.Fear+.2*C.Experience.Temper,-1.,1.) : (C.Mode==1 ? 1. : -1.);
    C.Mood=FMath::Lerp(C.Mood,ModeMood,1.-FMath::Exp(-5.*Seconds));
    const bool Busy=Village->Supply.bFeeding || C.Input==FEdenCalf::EInput::Feed || C.Close;
    const auto& H=Village->Supply;
    const bool Offering=H.Kind==EVillageResource::Food && H.Amount>0 && !H.Moving;
    const bool Playing=Held>=0 || Village->Held>=0 || C.Drawing || MouseStep.SizeSquared()>9.;
    C.Profile.StartAI();
    C.Perception.Scan(C,*Village,*Island,*this,DropPoint,Offering,Playing);
    const bool Planning=C.Planner.Tick(C,*Village,*Island,Busy);
    const bool Experiment=!Planning && TickExperiment(Busy);
    if (!Experiment && !Planning)
    {
        C.Mind.Tick(C,*Village,*Island,DropPoint,Offering,Playing,Busy);
        if (const int32 Count=C.Mind.Bite(C,*Village)) FeedCalf(Count);
    }
    const auto Cast=C.Lessons.Tick(C,*Village,*Island,Busy || C.Grasp.Active() || C.Time<C.Mind.EatingUntil,Seconds);
    if (Cast!=EMiracle::None) C.Experience.Forget();
    if (C.Planner.Current()==FCalfPlanner::EStep::Make && Cast==EMiracle::Food &&
        FVector::Dist2D(C.Planner.Site,C.Lessons.Target)<200.)
    {
        C.Planner.Advance(C,FCalfPlanner::EStep::Make);
        C.Mind.Stop(C,.45);
    }
    if (Cast!=EMiracle::None && Soundscape)
        Soundscape->Play(Cast==EMiracle::Food ? EEdenCue::MiracleFood : EEdenCue::MiracleHeal,C.Lessons.Target);
    C.Profile.StopAI();
    TickLead(Seconds);
    MoveCalf(Seconds,Busy);
    if (Experiment) AdvanceExperiment();
    if (C.Time>=C.NextSave)
    {
        SaveCalf();
        C.NextSave=C.Time+8.;
    }
    DrawLead();
    if (Soundscape) Soundscape->CalfMotion(C.Feet+FVector(0,0,350),C.DrawRate,C.ReelSpeed,C.Tension,C.Close && !C.Leaving,C.Time);
    C.Profile.Finish(C.Time,sizeof(C),Village->People.Num(),Island->Items.Num());
}
