#include "EdenCamera.h"
#include "EdenCalf.h"
#include "CalfLead.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "UnrealClient.h"

struct FCalfMindCheck
{
    double Distance=0.,Farthest=0.,TopSpeed=0.,Gaze=0.,Still=0.,CommandAt=0.;
    ECalfAct Last=ECalfAct::Count;
    int32 Runs=0,Visits=0,Trips=0,Meal=0;
    bool Running=false,Interrupted=false,Resumed=false,SawRest=false;
    FVector Grain=FVector::ZeroVector,Order=FVector::ZeroVector;
};

void AEdenCamera::TestCalfMind(float Seconds,int32 Frame,bool& Ok)
{
    if (!Calf || !Village)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_MIND FAIL initialization"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int32 Hz=FMath::RoundToInt(1./Seconds);
    const double Elapsed=(Frame-1)/double(Hz);
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("EdenChargeFilm"));
    auto At=[&](double T){return Frame==1+FMath::RoundToInt(T*Hz);};
    auto Check=[&](bool Valid,const TCHAR* Label)
    {
        if (!Valid && Ok) UE_LOG(LogTemp,Error,TEXT("EDEN_MIND check=%s frame=%d"),Label,Frame);
        Ok&=Valid;
    };
    auto& C=*Calf;
    auto& M=C.Mind;
    auto& S=*Village;
    auto& Nav=C.Lead->Nav;
    if (Frame==1)
    {
        MindCheck=MakeShared<FCalfMindCheck>();
        FollowCalf(true);
        UpdatePose(0.);
        C.Hunger=.54;
        // Only the stimulus is scripted. The animal chooses the action,
        // plans the path, eats from the real pile and decides when to leave.
        for (int32 I=0;I<24;++I)
        {
            const FVector Dir=FRotator(0,148.+15.*I,0).Vector();
            FVector Goal=C.Feet+Dir*1430.;
            Goal.Z=Nav.Ground(Goal);
            if (!Nav.Walkable(Goal) || !Nav.Clear(C.Feet,Goal) || S.IsWorshipSite(Goal)) continue;
            MindCheck->Grain=Goal;
            S.Supply.AddPile(Goal,EVillageResource::Food,430);
            break;
        }
        Check(S.Supply.Piles.Num()==1,TEXT("grain placement"));
        if (!Film)
        {
            auto Probe=C;
            Probe.Drawing=true;
            Probe.Time=2.;
            Probe.Mind.Tick(Probe,S,*Island,Probe.Home,false,true,false);
            Check(Probe.Mind.Travelling() && Probe.Mind.Act==ECalfAct::Forage,TEXT("gesture does not freeze AI"));
            const FVector Point=MindCheck->Grain;
            const auto Piles=S.Supply.Piles;
            S.Supply.Piles.Reset();
            Probe.Time+=.3;
            Probe.Mind.Tick(Probe,S,*Island,Point,false,false,false);
            Check(Probe.Path.IsEmpty() && !Probe.Mind.Travelling(),TEXT("pile taken while running"));
            Probe.Hunger=0.;
            Probe.Time+=1.;
            Probe.Mind.Tick(Probe,S,*Island,Point,true,false,false);
            Check(Probe.Mind.Act==ECalfAct::Hand && Probe.Mind.Travelling(),TEXT("notice offered grain"));
            Check(Probe.Mind.Assess(true) && !Probe.Mind.Assess(false),TEXT("rate action once"));
            S.Supply.Piles=Piles;

            // Use the same free-running path as the hand trial. A trained
            // creature can stop to heal without consuming player mana.
            Probe.Attached=true;
            Probe.Mode=0;
            Probe.Damage=.5;
            for (int32 I=0;I<(Probe.Lessons.Classic ? 11 : 2);++I)
            {
                Probe.Lessons.Observe(Probe,S,*Island,EMiracle::Heal,Probe.Feet,-1,true);
                Probe.AdvanceBody(5.2,false,false);
                Probe.Time+=5.2;
            }
            Probe.Attached=false;
            const double Power=S.Magic.Mana;
            Check(Probe.Lessons.Heal.Known() && Probe.Mind.Travelling(),TEXT("healer moving"));
            Probe.Mind.Tick(Probe,S,*Island,Point,true,false,false);
            Check(!Probe.Mind.Travelling() && Probe.Path.IsEmpty(),TEXT("yield free path to heal"));
            Probe.Lessons.Tick(Probe,S,*Island,false,Seconds);
            Check(Probe.Lessons.Casting==EMiracle::Heal && S.Magic.Mana==Power,TEXT("start healing"));

        }
    }
    auto& Q=*MindCheck;
    TickVillage(Seconds);
    if (!Film && Elapsed>18. && !Q.Interrupted && M.Travelling() && C.Speed>400.)
    {
        Q.Interrupted=true;
        Q.CommandAt=Elapsed;
        Q.Order=C.Path.Last();
        CalfLeash(0,true);
        Check(C.Path.IsEmpty() && !M.Travelling(),TEXT("lead preemption"));
        C.Target=Q.Order;
        C.TargetItem=-1;
        CalfOrder();
        Check(!C.Path.IsEmpty(),TEXT("player route"));
    }
    if (C.Holding() && Elapsed-Q.CommandAt>5.)
    {
        Check(FVector::Dist2D(C.Feet,Q.Order)<30.,TEXT("order completed"));
        CalfLeash(0,false);
    }
    if (At(35.)) C.Fatigue=.405;
    if (At(38.))
    {
        Check(C.Resting && C.Fatigue<.4,TEXT("recovering while resting"));
        C.Fatigue=.001;
    }
    if (At(40.)) Check(!C.Resting && C.Fatigue<.01,TEXT("rest recovery"));
    const FVector Prev=C.Feet;
    // Orbit as with Q/E to show the gait from both sides in the preview.
    if (Elapsed>=5. && Elapsed<10.)
    {
        const double Alpha=FMath::SmoothStep(5.,10.,Elapsed+Seconds)-FMath::SmoothStep(5.,10.,Elapsed);
        DesiredAzimuth-=110.*Alpha;
    }
    FollowCalf(false);
    UpdatePose(Seconds);
    Pointer=Screen*FVector2D(.81,.71);
    HandFrame(Seconds,false,false,false,false,false);
    const double D=FVector::Dist2D(Prev,C.Feet);
    const bool Run=M.Travelling() || (C.Experiment.Active() && C.Path.IsValidIndex(C.Waypoint));
    Check(D<=Seconds*722.+.01 && Nav.Walkable(C.Feet),TEXT("safe step"));
    if (C.Holding()) Check(!Run,TEXT("route ownership"));
    if (C.Resting) Q.SawRest=true;
    if (Run)
    {
        Q.Distance+=D;
        Q.TopSpeed=FMath::Max(Q.TopSpeed,C.Speed);
        if (!Q.Running) ++Q.Runs;
        if (Q.Interrupted && !C.Attached && D>Seconds*100.) Q.Resumed=true;
    }
    else if (!C.Attached) Q.Still+=Seconds;
    Q.Farthest=FMath::Max(Q.Farthest,FVector::Dist2D(C.Feet,C.Home));
    if (M.Attending(C.Time) && FMath::Abs(C.Look)>.18) Q.Gaze+=Seconds;
    if (Q.Last!=M.Act || Q.Running!=Run)
    {
        if (M.Act==ECalfAct::Explore && Run) ++Q.Trips;
        if (M.Act==ECalfAct::Visit && Run) ++Q.Visits;
        Q.Last=M.Act;
        Q.Running=Run;
        UE_LOG(LogTemp,Display,TEXT("EDEN_MIND_STATE t=%.2f action=%d run=%d offset=%.0f,%.0f gaze=%.2f ate=%d"),
            Elapsed,int32(M.Act),Run,C.Feet.X-C.Home.X,C.Feet.Y-C.Home.Y,C.Look,C.Eaten);
    }
    if (At(6.))
    {
        Q.Meal=C.Eaten;
        Check(C.Hunger<.1 && Q.Meal>120 && S.Supply.Piles.Num()==1 &&
            S.Supply.Piles[0].Count+Q.Meal==430,TEXT("one meal conserved"));
    }
    if (!Film)
    {
        if (At(1.25)) FScreenshotRequest::RequestScreenshot(TEXT("MindLook.png"),false,false);
        if (At(2.65)) FScreenshotRequest::RequestScreenshot(TEXT("MindRun.png"),false,false);
        if (At(4.05)) FScreenshotRequest::RequestScreenshot(TEXT("MindEat.png"),false,false);
        if (At(7.5)) FScreenshotRequest::RequestScreenshot(TEXT("MindVisit.png"),false,false);
        if (At(10.5)) FScreenshotRequest::RequestScreenshot(TEXT("MindGaze.png"),false,false);
        if (At(14.5)) FScreenshotRequest::RequestScreenshot(TEXT("MindTrip.png"),false,false);
        if (At(17.5)) FScreenshotRequest::RequestScreenshot(TEXT("MindFollow.png"),false,false);
        if (At(36.)) FScreenshotRequest::RequestScreenshot(TEXT("MindRest.png"),false,false);
    }
    if (Frame!=(Film ? 23 : 45)*Hz) return;
    Check(Q.TopSpeed>=700. && Q.Runs>=2 && Q.Still>3. && Q.Gaze>.4 && Q.Distance>1900. &&
        Q.Farthest>900. && C.Eaten==Q.Meal,TEXT("roam, pause, look"));
    if (!Film)
    {
        Check(Q.Visits>0 && Q.Trips>0,TEXT("visit and explore"));
        Check(Q.Interrupted && Q.Resumed && Q.SawRest,TEXT("interrupt, resume, rest"));
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_MIND %s hz=%d distance_m=%.1f max_m=%.1f speed=%.1f runs=%d visits=%d trips=%d gaze_s=%.1f still_s=%.1f meal=%d order=%d resume=%d rest=%d"),
        Ok ? TEXT("PASS") : TEXT("FAIL"),Hz,Q.Distance*.01,Q.Farthest*.01,Q.TopSpeed,Q.Runs,Q.Visits,
        Q.Trips,Q.Gaze,Q.Still,Q.Meal,Q.Interrupted,Q.Resumed,Q.SawRest);
    if (!Film) FPlatformMisc::RequestExit(false);
}
