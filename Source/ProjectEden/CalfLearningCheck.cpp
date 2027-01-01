#include "EdenCamera.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "CalfLead.h"
#include "VillageSimulation.h"
#include "UnrealClient.h"

namespace
{
bool CheckLessonThreshold(int32 Base,bool Classic,int32 Shows,int64 Gap)
{
    FCalfLesson Lesson(Base,Classic);
    if (Lesson.Points!=0 || Lesson.Known() || Lesson.Percent()!=0) return false;
    for (int32 I=0;I<Shows;++I)
    {
        const int64 Turn=I*Gap;
        if (I && (Lesson.WaitTurns(Turn-1)!=1 || Lesson.Record(Turn-1,true))) return false;
        if (!Lesson.Record(Turn,true) || Lesson.Points!=3*(I+1) || Lesson.Known()!=(I+1==Shows)) return false;
        if (!Classic && I==0 && Lesson.Percent()!=50) return false;
    }
    return Lesson.Percent()==100 && !Lesson.Record(Shows*Gap,true) && Lesson.Points==3*Shows;
}
}

void AEdenCamera::TestCalfLearning(float Seconds,int32 Frame,bool& Ok)
{
    auto Check=[&](bool Valid,const TCHAR* Label)
    {
        if (!Valid) UE_LOG(LogTemp,Error,TEXT("EDEN_LEARN check=%s frame=%d"),Label,Frame);
        Ok&=Valid;
    };
    if (!Calf)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_LEARNING FAIL initialization"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("EdenChargeFilm"));
    const int32 Hz=FMath::RoundToInt(1./Seconds);
    auto At=[&](double T){return Frame==1+FMath::RoundToInt(T*Hz);};
    const double Elapsed=(Frame-1)/double(Hz);
    auto& C=*Calf;
    auto& L=C.Lessons;
    const int32 FoodPoints=L.Classic ? 27 : 6;
    auto& S=*Village;
    auto& M=S.Magic;
    auto& Town=S.Towns[0];
    if (!Film && FParse::Param(FCommandLine::Get(),TEXT("EdenMentorTest")))
    {
        // A single real horn in an understocked town. No action, method,
        // destination, opinion, or held object is assigned to the student.
        constexpr int32 Load=186;
        if (Frame==1)
        {
            Check(CheckCalfMentor(),TEXT("mentor paired controls"));
            Check(CheckCalfMentorWorld(C,S,*Island),TEXT("same skill, different recipient"));
            CalfLeash(0,true);
            C.Yaw=(Town.Store-C.Feet).Rotation().Yaw;
            S.TakeStock(0,EVillageResource::Food,Town.Food);
            M.Mana=M.FoodCost;
            S.SelectMiracle(EMiracle::Food);
            const auto Before=L.Witness(C,S,*Island,EMiracle::Food,Town.Store,0);
            const double Need=Town.FoodNeed(),Bias=L.Mentor.DeliveryBias(true,Need);
            Check(S.PourFood(Town.Store,0,0.),TEXT("observed actual horn"));
            L.Observe(C,S,*Island,M.Effect,M.Origin,0,false,&Before);
            S.SelectMiracle(EMiracle::None);
            const double After=L.Mentor.DeliveryBias(true,Need);
            UE_LOG(LogTemp,Display,TEXT("EDEN_MENTOR_GOAL need=%.4f before=%.4f after=%.4f skill=%d"),
                Need,Bias,After,L.Food.Percent());
            Check(C.Attached && L.Food.Points==3 && !L.Food.Known() && After>Bias+.1,
                TEXT("infer need before mastering spell"));
            L.Mentor.Frozen=true;
            TestItem=Town.HandFoodDelta;
            TestHeight=0.;
            Focus=DesiredFocus=Island->Grid.SourceXY(FMath::Lerp(Town.Store,C.Feet,.39));
            Arm=DesiredArm=43.;
            Tilt=DesiredTilt=48.;
            Azimuth=DesiredAzimuth=62.;
        }
        if (At(1.2))
        {
            CalfLeash(0,false);
            Check(!C.Attached,TEXT("released after watching horn"));
            const auto& Nav=C.Lead->Nav;
            for (int32 I=0;I<16;++I)
            {
                const double Delta=(I%2 ? -1. : 1.)*(70.+(I/2)*6.);
                FVector P=C.Feet+FRotator(0,C.Yaw+Delta,0).Vector()*740.;
                if (!Nav.Walkable(P) || !Nav.Clear(C.Feet,P) || S.IsWorshipSite(P) || S.StorageAt(P)>=0) continue;
                P.Z=Nav.Ground(P);
                S.Supply.AddPile(P,EVillageResource::Food,Load);
                break;
            }
            Check(S.Supply.Piles.Num()==1,TEXT("available alternate method"));
            FollowCalf(true);
        }
        TickVillage(Seconds);
        SyncBodies();
        if (!C.Attached) FollowCalf(false);
        UpdatePose(Seconds);
        Pointer=Screen*FVector2D(.81,.71);
        HandFrame(Seconds,false,false,false,false,false);
        if (At(.5))
        {
            Check(C.Attached && L.Focusing(C.Time),TEXT("watching the demonstration"));
            FScreenshotRequest::RequestScreenshot(TEXT("MentorWatch.png"),false,false);
        }
        if (At(2.6)) FScreenshotRequest::RequestScreenshot(TEXT("MentorFree.png"),false,false);
        if (TestHeight==0. && C.Grasp.Phase==ECalfGrip::Carry && C.Objects.Holding() && !C.Attached)
        {
            TestHeight=1.;
            FScreenshotRequest::RequestScreenshot(TEXT("MentorCarry.png"),false,false);
        }
        const int32 Delivered=Town.HandFoodDelta-TestItem;
        if (Elapsed<40. && Delivered==0) return;
        Check(Delivered==Load && S.Supply.Piles.IsEmpty() && !C.Objects.Holding() && !C.Attached &&
            L.LastCast==EMiracle::None && !L.Food.Known() && C.Experience.LastUse==ECalfUse::Deliver,
            TEXT("carry after spell without spell skill"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_MENTOR_WORLD %s hz=%d seconds=%.2f skill=%d cast=%d delivered=%d"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Hz,Elapsed,L.Food.Percent(),int32(L.LastCast),Delivered);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (Frame==1)
    {
        const bool Rules=CheckLessonThreshold(12,false,2,10) && CheckLessonThreshold(15,false,2,10) &&
            CheckLessonThreshold(12,true,9,51) && CheckLessonThreshold(15,true,11,51) &&
            L.Classic==FParse::Param(FCommandLine::Get(),TEXT("EdenClassicLearning"));
        Check(Rules,TEXT("lesson thresholds and cooldowns"));
        if (!Film)
        {
            Check(CheckCalfMentor(),TEXT("mentor paired controls"));
            Check(CheckCalfMentorWorld(C,S,*Island),TEXT("recipient transfer with real healing"));
        }
        UE_LOG(LogTemp,Display,TEXT("EDEN_LEARNING_RULES %s fast=2/2 classic=9/11 gap=10/51"),
            Rules ? TEXT("PASS") : TEXT("FAIL"));
        FEdenCalf Probe;
        Probe.Feet=C.Feet;
        Probe.Yaw=(Town.Store-C.Feet).Rotation().Yaw+180.;
        Probe.Attached=true;
        for (int32 Mode=0;Mode<3;++Mode)
        {
            Probe.Mode=Mode;
            Probe.Lessons.Tick(Probe,S,*Island,false,Seconds);
            Check(!Probe.Lessons.Food.Points && !Probe.Lessons.Heal.Points &&
                Probe.Lessons.Mentor.DeliveryBias(true,1.)==0.,TEXT("leash alone grants no knowledge"));
        }
        Probe.Attached=false;
        Probe.Mode=0;
        auto Watch=[&](){ Probe.Lessons.Observe(Probe,S,*Island,EMiracle::Food,Town.Store,0,false); };
        Watch();
        Check(Probe.Lessons.Food.Points==0,TEXT("behind"));
        Probe.Yaw-=180.;
        Probe.Attached=true;
        Probe.Resting=true;
        Watch();
        Probe.Resting=false;
        Probe.Lessons.Observe(Probe,S,*Island,EMiracle::Food,C.Feet+FVector(40000,0,0),-1,false);
        Check(Probe.Lessons.Food.Points==0,TEXT("rest and distance"));
        Probe.Mode=1;
        Watch();
        Check(Probe.Lessons.Food.Points==1,TEXT("ordinary observation"));
        Probe.Mode=0;
        Probe.Yaw+=180.;
        Probe.AdvanceBody(5.2,false,false);
        Watch();
        Check(Probe.Lessons.Food.Points==1,TEXT("look required on leash"));
        Probe.Yaw-=180.;
        Probe.Lessons.Tick(Probe,S,*Island,false,Seconds);
        Check(Probe.Lessons.Food.Points==4,TEXT("turned toward impact"));
        if (!L.Classic && !Film)
        {
            auto& Trial=Probe.Lessons;
            Probe.Time+=4.;
            Check(!Trial.WantsToCast(Probe,S,*Island),TEXT("held leash blocks practice"));
            Probe.Attached=false;
            Probe.Path.Add(Town.Store);
            Check(Trial.WantsToCast(Probe,S,*Island) && Trial.Casting==EMiracle::None,TEXT("practice intent"));
            Trial.Tick(Probe,S,*Island,false,Seconds);
            Check(Trial.Casting==EMiracle::None,TEXT("respect active route"));
            Probe.Path.Reset();
            Trial.Tick(Probe,S,*Island,false,Seconds);
            Check(Trial.Casting==EMiracle::Food,TEXT("practice windup"));
            Probe.Time+=Trial.Windup+.1;
            Trial.Tick(Probe,S,*Island,false,Seconds);
            Probe.Time+=125.;
            Check(Trial.Food.Points==4 && !Trial.Food.Practice && Trial.LastCast==EMiracle::None &&
                Trial.Power==1. && !Trial.WantsToCast(Probe,S,*Island),TEXT("practice needs a new demonstration"));
        }
        CalfLeash(0,true);
        C.Yaw=(Town.Store-C.Feet).Rotation().Yaw;
        // The default run starts from zero. Classic needs seven earlier demonstrations
        // so both modes finish with the same two casts through live pointer input.
        for (int32 I=0;I<FoodPoints/3-2;++I)
        {
            L.Observe(C,S,*Island,EMiracle::Food,Town.Store,0,false);
            C.AdvanceBody(5.2,false,false);
            C.Time+=5.2;
        }
        Check(L.Food.Points==FoodPoints-6 && L.Food.Percent()==(L.Classic ? 79 : 0) &&
            L.Heal.Points==0,TEXT("initial progress"));
        Focus=DesiredFocus=Island->Grid.SourceXY(FMath::Lerp(Town.Store,C.Feet,.39));
        Arm=DesiredArm=43.;
        Tilt=DesiredTilt=48.;
        Azimuth=DesiredAzimuth=62.;
        UpdatePose(0.);
        M.Mana=M.FoodCost;
        if (!Film)
        {
            TempleCommand(TemplePanel::Food);
            TempleCommand(TemplePanel::Cancel);
            Check(L.Food.Points==FoodPoints-6,TEXT("selection and cancellation"));
        }
        C.NextMoo=C.Time+17.;
    }
    TickVillage(Seconds);
    const FVector D=Town.Store+FVector(0,0,230.)-GetActorLocation();
    const double Pixels=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.))*(D|GetActorForwardVector()));
    Pointer=Screen*.5+FVector2D(D|GetActorRightVector(),-(D|GetActorUpVector()))*Pixels;
    if (At(1.2) || At(6.6))
    {
        M.Mana=M.FoodCost;
        TempleCommand(TemplePanel::Food);
    }
    // Let the Polish announcement finish before dismissing each horn.
    if (At(5.) || At(10.4)) TempleCommand(TemplePanel::Cancel);
    if (At(10.65)) CalfLeash(0,false);
    if (Elapsed>10.45)
        Pointer=FMath::Lerp(Pointer,Screen*FVector2D(.56,.82),FMath::SmoothStep(10.45,11.25,Elapsed));
    const bool Start=At(2.5) || At(4.) || At(8.);
    const bool End=At(3.2) || At(4.5) || At(8.7);
    const bool Flow=(Elapsed>=2.5 && Elapsed<3.2) || (Elapsed>=4. && Elapsed<4.5) ||
        (Elapsed>=8. && Elapsed<8.7);
    if (At(14.55)) BeginContact();
    HandFrame(Seconds,Start,End,Flow,false,false);
    if (At(2.25)) Check(L.Watching && M.Aiming(),TEXT("watching"));
    if (At(4.7)) Check(M.Delivery==0 && L.Food.Points==FoodPoints-3 &&
        L.Food.Percent()==(L.Classic ? 90 : 50),TEXT("one horn one lesson"));
    if (At(9.)) Check(L.Food.Known() && L.Food.Points==FoodPoints && L.Heal.Points==0,TEXT("food mastery"));
    if (At(10.65))
    {
        TestHeight=M.Mana;
        TestItem=Town.HandFoodDelta;
    }
    if (!Film)
    {
        if (At(2.2)) FScreenshotRequest::RequestScreenshot(TEXT("LearningWatch.png"),false,false);
        if (At(3.4)) FScreenshotRequest::RequestScreenshot(TEXT("LearningFood.png"),false,false);
        if (At(9.2)) FScreenshotRequest::RequestScreenshot(TEXT("LearningMaster.png"),false,false);
        if (At(12.)) FScreenshotRequest::RequestScreenshot(TEXT("LearningCast.png"),false,false);
        if (At(12.37)) FScreenshotRequest::RequestScreenshot(TEXT("LearningFlight.png"),false,false);
        if (At(12.8)) FScreenshotRequest::RequestScreenshot(TEXT("LearningImpact.png"),false,false);
        if (At(15.65)) FScreenshotRequest::RequestScreenshot(TEXT("LearningReport.png"),false,false);
    }
    if (Frame!=Hz*16) return;
    Check(L.LastCast==EMiracle::Food && Town.HandFoodDelta-TestItem==M.FoodUnits && L.Power<.5 &&
        M.Mana==TestHeight && M.Selected==EMiracle::None && L.Food.Points==FoodPoints,TEXT("independent cast"));
    Check(Soundscape && Soundscape->Plays(EEdenCue::MiracleFood)==4,TEXT("food sound"));
    if (!Film)
    {
        Check(L.Assess(C.Time,true) && L.Food.Preference>0. && !L.Assess(C.Time,false),TEXT("rate once"));
        auto& P=S.People[0];
        P.Position=C.Feet+FVector(230,0,0);
        P.Health=.3f;
        FEdenCalf Student;
        Student.Feet=C.Feet;
        Student.Lead=C.Lead;
        Student.Yaw=0.;
        Student.Attached=true;
        Student.Anchor=Town.StorageItem;
        auto& Book=Student.Lessons;
        const auto SavedMagic=M;
        const int32 HealShows=L.Classic ? 11 : 2;
        for (int32 I=0;I<HealShows;++I)
        {
            TGuardValue<double> EventTime(S.Time,S.Time+Student.Time);
            Check(!Book.Heal.Known(),TEXT("heal not early"));
            P.Health=.3f;
            M.Mana=M.HealCost;
            S.SelectMiracle(EMiracle::Heal);
            const auto Before=Book.Witness(Student,S,*Island,EMiracle::Heal,P.Position,INDEX_NONE);
            Check(S.CastMiracle(P.Position,-1,&Student) && P.Health==1.f,TEXT("player heal demonstration"));
            Book.Observe(Student,S,*Island,M.Effect,M.Origin,-1,false,&Before);
            const double Gap=I+1==HealShows ? 5.2 : Book.Heal.Interval*S.Step;
            Student.AdvanceBody(Gap,false,false);
            Student.Time+=Gap;
        }
        M=SavedMagic;
        P.Health=.3f;
        Check(Book.Heal.Known() && Book.Heal.Points==3*HealShows && Book.Food.Points==0,TEXT("tethered heal mastery"));
        auto Wait=[&](int32 Count)
        {
            for (int32 I=0;I<Count*Hz;++I)
            {
                Student.Time+=Seconds;
                Student.Perception.ScanVillage(Student,S,*Island,Student.Feet,false,false);
                Book.Tick(Student,S,*Island,false,Seconds);
            }
        };
        Book.Power=0.;
        Wait(2);
        Check(P.Health<1.f && Book.LastCast==EMiracle::None,TEXT("insufficient power"));
        Student.EatGrain(500);
        Wait(1);
        Check(Book.Casting==EMiracle::Heal,TEXT("heal windup"));
        P.Health=1.f;
        Wait(2);
        Check(Book.LastCast==EMiracle::None && Book.Power==1.,TEXT("target already healed"));
        P.Health=.3f;
        Wait(3);
        Check(Book.LastCast==EMiracle::Heal && P.Health==1.f && M.Mana==TestHeight &&
            Book.Assess(Student.Time,false) && Book.Heal.Preference<0.,TEXT("autonomous heal and reprimand"));
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_LEARNING %s hz=%d food=%d delivered=%d mana=%.2f"),
        Ok ? TEXT("PASS") : TEXT("FAIL"),Hz,L.Food.Percent(),Town.HandFoodDelta-TestItem,M.Mana);
    if (!Film) FPlatformMisc::RequestExit(false);
}
