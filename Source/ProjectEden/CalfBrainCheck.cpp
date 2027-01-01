#include "EdenCamera.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "CalfLead.h"
#include "VillageSimulation.h"
#include "Components/ShapeComponent.h"
#include "UnrealClient.h"

struct FCalfBrainCheck
{
    int32 Stone=INDEX_NONE,Deposits=0,Contact=0,Visits=0;
    double ReactAt=-1.,SelectedAt=0.,Error=0.;
    ECalfGrip Last=ECalfGrip::None;
    bool HeldRock=false,HeldGrain=false,Launched=false,Carried=false,Released=false;
    FVector Start=FVector::ZeroVector;
};

void AEdenCamera::TestCalfBrain(float Seconds,int32 Frame,bool& Ok)
{
    using G=ECalfGrip;
    using K=ECalfObject;
    using U=ECalfUse;
    auto Check=[&](bool Valid,const TCHAR* Label)
    {
        if (!Valid) UE_LOG(LogTemp,Error,TEXT("EDEN_BRAIN check=%s frame=%d"),Label,Frame);
        Ok&=Valid;
    };
    if (!Calf || !Village) { Check(false,TEXT("initialization")); FPlatformMisc::RequestExit(false); return; }
    const TCHAR* Args=FCommandLine::Get();
    const bool Film=FParse::Param(Args,TEXT("EdenChargeFilm"));
    const bool Field=FParse::Param(Args,TEXT("EdenFieldTrip"));
    const bool Recover=FParse::Param(Args,TEXT("EdenBrainRecover"));
    auto& C=*Calf;
    auto& S=*Village;
    auto& M=C.Experience;
    auto& Nav=C.Lead->Nav;
    const int32 Hz=FMath::RoundToInt(1./Seconds);
    const double Elapsed=(Frame-1)/double(Hz);
    auto Forecast=[&](const TCHAR* Stage)
    {
        auto Clone=M.Model;
        const int32 Unseen=CalfFeature::Rock|CalfFeature::Large;
        const double Same=Clone.Predict(U::Toss,CalfFeature::Rock).Score;
        const double Novel=Clone.Predict(U::Toss,Unseen).Score;
        const uint64 Previous=Clone.LastRatedId();
        const auto Next=Clone.NextDecisionId();
        const bool Single=!Clone.Assess(Previous,U::Toss,Unseen,1.) && Clone.Assess(Next,U::Toss,Unseen,-1.);
        const double Further=Clone.Predict(U::Toss,Unseen).Score;
        Check(Single && Same<0. && Novel<0. && Further<Novel,TEXT("prior and next lesson"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_FORECAST %s same=%.8f novel=%.8f next=%.8f duplicateRejected=%d"),
            Stage,Same,Novel,Further,Single);
    };
    if (Frame==1)
    {
        if (FParse::Param(Args,TEXT("EdenPlanTest")))
        {
            TGuardValue<TSharedPtr<FEdenAudio>> Quiet(Soundscape,TSharedPtr<FEdenAudio>());
            TGuardValue<bool> Simulation(C.bSoak,true);
            auto& L=C.Lessons;
            C.Attached=true;
            C.Mode=0;
            const auto World=MakeUnique<FVillageSimulation>(S);
            FVector Site;
            bool Witnessed=false;
            for (int32 I=0;I<36;++I)
            {
                const auto Aim=C.Feet+FRotator(0,148.+I*10.,0).Vector()*980.;
                if (!Nav.Project(Aim,Site,150.f) || !Nav.Clear(C.Feet,Site) || S.StorageAt(Site)>=0 || S.IsWorshipSite(Site)) continue;
                C.Yaw=(Site-C.Feet).Rotation().Yaw;
                for (int32 J=0;J<(L.Classic ? 9 : 2);++J)
                {
                    S.Magic.Mana=S.Magic.FoodCost;
                    S.SelectMiracle(EMiracle::Food);
                    const auto Before=L.Witness(C,S,*Island,EMiracle::Food,Site,INDEX_NONE);
                    if (S.PourFood(Site,INDEX_NONE,0.))
                        L.Observe(C,S,*Island,EMiracle::Food,S.Magic.Origin,INDEX_NONE,false,&Before);
                    S.SelectMiracle(EMiracle::None);
                    S.Time+=5.2;
                    C.Time+=5.2;
                    C.AdvanceBody(5.2,false,false);
                }
                if (L.Food.Known()) { Witnessed=true; break; }
            }
            Check(Witnessed,TEXT("known ground cast"));
            S=*World;
            L.EndImitation();
            C.Attached=false;
            C.Hunger=.67;
            const auto Start=MakeUnique<FEdenCalf>(C);
            for (int32 Mode:{0,1,2})
            {
                S=*World;
                C=*Start;
                auto& Plan=C.Planner;
                Plan.Enabled=Mode!=0;
                Plan.Budget=Mode==1 ? 1 : 18;
                for (int32 I=0;I<190 && Plan.Completed==0;++I) TickCalf(.1);
                int32 Stock=0;
                for (const auto& P:S.Supply.Piles) if (P.Kind==EVillageResource::Food) Stock+=P.Count;
                const bool Expected=Mode==2 ? Plan.Completed==1 && C.Eaten>0 && C.Hunger<.1 &&
                    Stock+C.Eaten==S.Magic.FoodUnits && Plan.Searches==1 :
                    Plan.Completed==0 && !C.Eaten && !Stock && (Mode==0 ? Plan.Searches==0 : Plan.Expanded>0);
                Check(Expected,TEXT("GOAP control or transfer"));
                UE_LOG(LogTemp,Display,TEXT("EDEN_PLAN mode=%d ok=%d queries=%d expanded=%d us=%.2f complete=%d eaten=%d stock=%d"),
                    Mode,Expected,Plan.Searches,Plan.Expanded,Plan.Microseconds,Plan.Completed,C.Eaten,Stock);
            }
            UE_LOG(LogTemp,Display,TEXT("EDEN_PLAN %s cases=3"),Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (FParse::Param(Args,TEXT("EdenSoak")))
        {
            Check(CheckCalfSoak(!FParse::Param(Args,TEXT("EdenScarce"))),TEXT("hour of autonomy"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (FParse::Param(Args,TEXT("EdenEducation")))
        {
            TGuardValue<TSharedPtr<FEdenAudio>> Quiet(Soundscape,TSharedPtr<FEdenAudio>());
            Check(FCalfOpinion::Check(),TEXT("opinion"));
            Check(CheckCalfMentor(),TEXT("mentor"));
            Check(CheckCalfPerception(*this,C,S,*Island),TEXT("perception"));
            UE_LOG(LogTemp,Display,TEXT("EDEN_EDUCATION %s suites=3"),Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (FParse::Param(Args,TEXT("EdenMigrate")))
        {
            Check(C.Memory.Enabled() && M.Total()==2 && C.Lessons.Food.Known() && C.Lessons.Heal.Points==3 &&
                M.Opinion(K::Rock,U::Toss,1)<0. && M.Opinion(K::Food,U::Deliver,4)>0. &&
                !C.Objects.Holding() && !C.Grasp.Active() && !C.Experiment.Active(),TEXT("v1 transfer"));
            Check(C.Memory.Save(C),TEXT("migrated save"));
            UE_LOG(LogTemp,Display,TEXT("EDEN_MIGRATE %s samples=%d toss=%.4f deliver=%.4f"),
                Ok ? TEXT("PASS") : TEXT("FAIL"),M.Total(),M.Opinion(K::Rock,U::Toss,1),M.Opinion(K::Food,U::Deliver,4));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (FParse::Param(Args,TEXT("EdenBrainProtect")))
        {
            Check(C.Memory.Failed() && !C.Memory.Save(C) && M.Total()==0,TEXT("protect newer format"));
            UE_LOG(LogTemp,Display,TEXT("EDEN_PROTECT %s"),Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (Recover || FParse::Param(Args,TEXT("EdenBrainRecall")))
        {
            Check(C.Memory.Enabled() && C.Memory.Recovered()==Recover && M.Total()==2 &&
                M.Samples.Num()==2 && C.Lessons.Food.Known() && C.Lessons.Heal.Points==3 &&
                C.Grain>.15 && !C.Objects.Holding() && !C.Experiment.Active(),TEXT("restore durable memory only"));
            Check(M.Habit(K::Rock,U::Toss).Scolds==1 && M.Habit(K::Food,U::Deliver).Rewards==1 &&
                M.Interest(K::Rock,U::Toss,1)<M.Interest(K::Rock,U::Place,1) &&
                M.Interest(K::Food,U::Deliver,4)>M.Interest(K::Food,U::Place,4),TEXT("opposite decisions after restart"));
            Forecast(TEXT("reload"));
            // Compare decisions with identical surroundings. Changing the
            // profile temporarily here must never touch a file or a real prop.
            const FEdenCalf Initial=C;
            const FCalfExperience Trained=M;
            C.Experiment.Goal.Kind=K::Rock;
            C.Experiment.Goal.Point=C.Feet+FVector(235,0,20);
            C.Experiment.Context=1;
            M.Model=FCalfOpinion{};
            M.Model.Frozen=true;
            ChooseObjectUse();
            Check(C.Experiment.Use==U::Toss,TEXT("safe untrained throw"));
            M=Trained;
            M.Model.Frozen=true;
            ChooseObjectUse();
            Check(C.Experiment.Use==U::Place,TEXT("prefer placing after reprimand"));
            CancelExperiment();
            C=Initial;
            Check(C.Memory.Save(C),TEXT("restore backup"));
            UE_LOG(LogTemp,Display,TEXT("EDEN_%s %s samples=%d food=%d heal=%d"),Recover ? TEXT("RECOVER") : TEXT("RECALL"),
                Ok ? TEXT("PASS") : TEXT("FAIL"),M.Samples.Num(),C.Lessons.Food.Percent(),C.Lessons.Heal.Percent());
            FPlatformMisc::RequestExit(false);
            return;
        }
        BrainCheck=MakeShared<FCalfBrainCheck>();
        auto& Q=*BrainCheck;
        Q.Start=C.Feet;
        Check(Field || Film || (C.Memory.Enabled() && M.Total()==0),TEXT("fresh isolated profile"));
        if (!Field && !Film)
        {
            // Exercise the real interruption and delivery paths without ticking the
            // village or broadcasting test sounds. Observe() updates every town.
            TGuardValue<TSharedPtr<FEdenAudio>> Quiet(Soundscape,TSharedPtr<FEdenAudio>());
            TGuardValue<FHandSupply> Supplies(S.Supply,FHandSupply{});
            auto PreviousTowns=S.Towns;
            FEdenCalf PreviousCalf=C;
            auto& Town=S.Towns[0];
            constexpr int32 Load=173,Reserved=89,Free=41;
            const int32 WoodBefore=Town.Wood,DeltaBefore=Town.HandWoodDelta;
            auto& Piles=S.Supply.Piles;
            S.Supply.AddPile(C.Feet,EVillageResource::Wood,Load);
            auto PickWood=[&]()
            {
                FCalfObject Bundle{K::Wood,0,C.Feet};
                const bool Picked=C.Objects.Pick(*this,Bundle);
                Check(Picked && Piles.IsEmpty() && C.Objects.Held.Count==Load,TEXT("pick one bundle"));
                return Picked;
            };
            auto LeftOnGround=[&](int32 Units)
            {
                return !C.Objects.Holding() && Piles.Num()==1 &&
                    Piles[0].Kind==EVillageResource::Wood && Piles[0].Count==Units;
            };
            if (PickWood())
            {
                C.Experiment.Goal=C.Objects.Held;
                C.Experiment.Use=U::Deliver;
                C.Grasp.Phase=G::Carry;
                C.Objects.Move(*this,C.Feet+FVector(170,0,245),FRotator::ZeroRotator);
                C.Attached=true;
                Check(!TickExperiment(false),TEXT("leash interrupts carry"));
                CancelExperiment();
                Check(!C.Experiment.Active() && !C.Grasp.Active() && LeftOnGround(Load) &&
                    Town.Wood==WoodBefore && Town.HandWoodDelta==DeltaBefore,TEXT("return wood once after cancellation"));
                C.Attached=false;
                if (LeftOnGround(Load))
                {
                    C.Feet=Piles[0].Point;
                    if (PickWood())
                    {
                        Town.MaxWood=WoodBefore+Reserved+Free;
                        Town.IncomingWood=Reserved;
                        C.Feet=Town.Store+(C.Feet-Town.Store).GetSafeNormal2D()*1810.;
                        C.Feet.Z=Nav.Ground(C.Feet);
                        C.Objects.Move(*this,C.Feet+FVector(0,0,245),FRotator::ZeroRotator);
                        Check(C.Objects.Drop(*this,Town.Store,false,true) && Town.Wood==WoodBefore+Free &&
                            Town.IncomingWood==Reserved && Town.HandWoodDelta==DeltaBefore+Free &&
                            LeftOnGround(Load-Free),TEXT("reserve incoming wood and return overflow"));
                    }
                }
            }
            S.Towns=MoveTemp(PreviousTowns);
            // Retain the hidden render component for the subsequent live pickup.
            if (!C.Objects.Holding()) PreviousCalf.Objects=C.Objects;
            C=MoveTemp(PreviousCalf);
        }
        // Learn two opposing examples of the same action with the same object.
        FCalfExperience Intent;
        Intent.Record(K::Rock,U::Pick,1,true,1.);
        Intent.Decide(K::Rock,U::Toss,1,77,C.Feet,2.,{},1.);
        Intent.PinObject(2.1);
        Intent.Cancel(TEXT("contact"));
        Check(!Intent.Pin.Executed && Intent.Assess(false) && !Intent.Assess(false) &&
            Intent.Opinion(K::Rock,U::Toss,1)<0. && Intent.Habit(K::Rock,U::Toss).Attempts==0 &&
            Intent.Habit(K::Rock,U::Pick).Scolds==0,TEXT("rate interrupted intention once"));
        Intent.PinObject(20.);
        Check(!Intent.Assess(false),TEXT("expired gesture"));
        Intent.Record(K::Wood,U::Place,8,true,21.);
        Intent.PinObject(31.1);
        Check(!Intent.InContact && !Intent.Assess(true),TEXT("late actual gesture"));
        FCalfExperience Probe;
        for (int32 Row:{1,65})
        {
            Probe.Record(K::Rock,U::Toss,Row,true,0.);
            Probe.PinObject(1.3);
            Check(Probe.Assess(Row==1) && !Probe.Assess(Row!=1),TEXT("one rating per event"));
        }
        Check(Probe.Opinion(K::Rock,U::Toss,1)>0. && Probe.Opinion(K::Rock,U::Toss,65)<0.,
            TEXT("split on nearby people"));
        if (!Field)
        {
            // Stage a real loose rock in the clearing. No forced calf action,
            // fabricated prop, hidden teleport of the animal or manual pickup.
            TArray<FCalfObject> Props;
            C.Objects.CollectWorld(*this,Props,15500.);
            double Best=MAX_dbl;
            for (const auto& O:Props)
            {
                if (O.Kind!=K::Rock) continue;
                const double Score=FMath::Abs(O.Radius-50.);
                if (Score<Best) { Best=Score; Q.Stone=O.Index; }
            }
            auto* Body=Bodies.FindRef(Q.Stone).Get();
            bool Staged=false;
            if (Body) for (int32 I=0;I<32;++I)
            {
                const FVector Dir=FRotator(0,148.+I*11.25,0).Vector();
                FVector P=C.Feet+Dir*1050.;
                if (!Nav.Walkable(P) || !Nav.Clear(C.Feet,P) || S.IsWorshipSite(P)) continue;
                P.Z=Nav.Ground(P)+HalfHeight(Body)+2.;
                Body->SetSimulatePhysics(false);
                Body->SetWorldLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
                UpdateLooseMesh(Q.Stone);
                Nav.Refresh(*Island,&C.Feet);
                Staged=true;
                UE_LOG(LogTemp,Display,TEXT("EDEN_BRAIN stage index=%d radius=%.1f candidates=%d"),
                    Q.Stone,HalfHeight(Body),Props.Num());
                break;
            }
            Check(Staged,TEXT("accessible rigid body"));
            if (Staged && !Film)
            {
                const auto SavedMind=M;
                const auto SavedYaw=C.Yaw;
                const auto SavedMode=C.Mode;
                C.Yaw=(Body->GetComponentLocation()-C.Feet).Rotation().Yaw;
                ShowObjectUse(Q.Stone,true);
                Check(!M.Habit(K::Rock,U::Toss).Examples,TEXT("free calf ignores lesson"));
                C.Attached=true;
                C.Mode=0;
                ShowObjectUse(Q.Stone,true);
                Check(M.Habit(K::Rock,U::Pick).Examples==1 && M.Habit(K::Rock,U::Toss).Examples==1,
                    TEXT("watch the held prop on learning leash"));
                C.Attached=false;
                C.Mode=SavedMode;
                C.Yaw=SavedYaw;
                M=SavedMind;
            }
        }
        FollowCalf(true);
        UpdatePose(0.);
    }
    auto& Q=*BrainCheck;
    TickVillage(Seconds);
    SyncBodies();
    const FVector Prev=C.Feet;
    const FVector2D Before=Pointer;
    if (!C.Close)
    {
        FollowCalf(false);
        UpdatePose(Seconds);
        Pointer=Screen*FVector2D(.81,.71);
    }
    if (!Field && Q.ReactAt<0. && M.Ready(C.Time) && C.Time-M.LastAt>1.3 &&
        ((Q.Contact==0 && M.LastUse==U::Toss) || (Q.Contact==1 && M.LastUse==U::Deliver)))
    {
        Q.ReactAt=Elapsed;
        BeginContact();
        Check(M.InContact,TEXT("identify the recent act"));
    }
    if (Q.ReactAt>=0.)
    {
        const double T=Elapsed-Q.ReactAt;
        if (FMath::Abs(T-1.6)<Seconds*.5)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Lesson-%d.png"),Q.Contact),false,false);
        if (T<2.1)
        {
            if (Q.Contact==0)
            {
                const double Travel=FMath::Clamp((T-.96)/.105,0.,1.);
                Pointer=Screen*FVector2D(.438+.124*Travel,.65);
            }
            else
            {
                const double Travel=FMath::Clamp((T-.74)/.8,0.,1.);
                Pointer=Screen*FVector2D(.497-.045*FMath::Cos(2.*UE_DOUBLE_PI*Travel),.66);
            }
        }
        else if (!C.Leaving && C.Close)
        {
            Check(M.Total()==Q.Contact+1,TEXT("live gesture feedback"));
            EndContact();
        }
        else if (!C.Close)
        {
            ++Q.Contact;
            Q.ReactAt=-1.;
            if (Q.Contact==1)
            {
                Q.Deposits=S.Towns[0].HandFoodDelta;
                bool Found=false;
                for (int32 I=0;I<24;++I)
                {
                    FVector P=C.Feet+FRotator(0,C.Yaw+75.+I*15.,0).Vector()*740.;
                    if (!Nav.Walkable(P) || !Nav.Clear(C.Feet,P) || S.IsWorshipSite(P) || S.StorageAt(P)>=0) continue;
                    P.Z=Nav.Ground(P);
                    S.Supply.AddPile(P,EVillageResource::Food,186);
                    Found=true;
                    break;
                }
                Check(Found,TEXT("supply stimulus"));
            }
        }
    }
    MouseStep=Pointer-Before;
    HandFrame(Seconds,false,false,false,false,false);
    const auto Phase=C.Grasp.Phase;
    if (Frame%Hz==0 && (Phase==G::Carry || C.Close))
        UE_LOG(LogTemp,Display,TEXT("EDEN_TRACK t=%.2f path=%d/%d speed=%.2f yaw=%.1f hunger=%.2f fatigue=%.2f waiting=%d contact=%d rated=%d hover=%d"),
            Elapsed,C.Waypoint,C.Path.Num(),C.Speed,C.Yaw,C.Hunger,C.Fatigue,C.Experiment.Waiting,int32(C.Feedback),C.Rated,C.Hovered);
    if (C.Objects.Holding())
    {
        const auto& O=C.Objects.Held;
        Q.HeldGrain|=O.Kind==K::Food;
        Q.HeldRock|=O.Kind==K::Rock;
        if (Phase==G::Carry && C.Speed>200.) Q.Carried=true;
        Q.Error=FMath::Max(Q.Error,FVector::Distance(C.Grasp.Center,O.Point));
    }
    if (Phase!=Q.Last)
    {
        UE_LOG(LogTemp,Display,TEXT("EDEN_BRAIN t=%.2f phase=%d kind=%d use=%d holding=%d moved=%.1f rated=%d"),
            Elapsed,int32(Phase),int32(C.Experiment.Goal.Kind),int32(C.Experiment.Use),C.Objects.Holding(),
            FVector::Dist2D(C.Feet,Q.Start)*.01,M.Total());
        if (Phase==G::Recover)
        {
            Q.Released=true;
            if (M.LastUse==U::Toss)
            {
                auto* Body=Bodies.FindRef(Q.Stone).Get();
                Q.Launched=Body && Body->IsSimulatingPhysics() && Body->GetPhysicsLinearVelocity().Size2D()>180.;
            }
        }
        Q.Last=Phase;
        Q.SelectedAt=Elapsed;
        ++Q.Visits;
    }
    if (!Film && FMath::Abs((Elapsed-Q.SelectedAt)-.36)<Seconds*.5 && Phase!=G::None)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Brain%d-%d.png"),Q.Visits,int32(Phase)),false,false);
    if (FVector::Dist2D(C.Feet,Prev)>Seconds*840.+1. && Ok) Check(false,TEXT("no teleport"));
    if (Field)
    {
        if (Elapsed<96. && !(Q.Released && !C.Grasp.Active())) return;
        Check(Q.HeldRock && Q.Carried && Q.Released && !C.Objects.Holding() && Q.Error<25. &&
            Nav.Walkable(C.Feet) && FVector::Dist2D(C.Feet,Q.Start)<850. && M.LastUse==U::Bring,TEXT("round trip to rocks"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_TRIP %s time=%.1f error=%.1f"),Ok ? TEXT("PASS") : TEXT("FAIL"),Elapsed,Q.Error);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (Film ? Frame!=Hz*26 : (Elapsed<40. && Q.Contact<2)) return;
    Check(Q.HeldRock && Q.Launched && Q.HeldGrain && Q.Carried && Q.Error<25. && M.Total()==2,TEXT("real pickup, throw and supplies"));
    if (!Film)
    {
        Check(Q.Contact==2 && M.Total()==2 && M.Habit(K::Rock,U::Toss).Scolds==1 &&
            M.Habit(K::Food,U::Deliver).Rewards==1,TEXT("specific feedback"));
        Check(!C.Objects.Holding() && S.Supply.Piles.IsEmpty() && S.Towns[0].HandFoodDelta-Q.Deposits==186,
            TEXT("conserved delivery"));
        // A separate spell fixture covers automatic saving of existing
        // knowledge using the same learning calls as a player demonstration.
        CalfLeash(0,true);
        C.Yaw=(S.Towns[0].Store-C.Feet).Rotation().Yaw;
        for (int32 I=0;I<2;++I)
        {
            C.Lessons.Observe(C,S,*Island,EMiracle::Food,S.Towns[0].Store,0,false);
            C.AdvanceBody(1.1,false,false);
            C.Time+=1.1;
        }
        C.Lessons.Observe(C,S,*Island,EMiracle::Heal,C.Feet,-1,true);
        C.Grain=.24;
        Check(C.Lessons.Food.Known() && C.Lessons.Heal.Points==3 && C.Memory.Save(C),TEXT("save lessons"));
        Forecast(TEXT("trained"));
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_BRAIN %s hz=%d rated=%d launch=%d carried=%d error=%.1f deposit=%d"),
        Ok ? TEXT("PASS") : TEXT("FAIL"),Hz,M.Total(),Q.Launched,Q.Carried,Q.Error,S.Towns[0].HandFoodDelta-Q.Deposits);
    if (!Film) FPlatformMisc::RequestExit(false);
}
