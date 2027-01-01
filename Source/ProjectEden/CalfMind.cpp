#include "CalfMind.h"
#include "CalfLead.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"

namespace CalfAI
{
constexpr double Roam=3600.,Notice=2900.,Muzzle=308.;

bool Grain(const FVillageSimulation& S,const FSupplyPile& P)
{
    return P.Kind==EVillageResource::Food && P.Count>0 && !S.IsWorshipSite(P.Point);
}

// Approach from the current side. Rotate the approach if blocked, never
// pull a mouthful through a wall or redirect a ground order from the player.
bool Approach(FEdenCalf& C,FVector Point,double Reach,FVector& Result)
{
    auto& Nav=C.Lead->Nav;
    const FVector Out=(C.Feet-Point).GetSafeNormal2D(1.e-6,FVector::ForwardVector);
    for (double Turn:{0.,35.,-35.,75.,-75.,135.,-135.,180.})
    {
        const FVector Dir=FRotator(0,Turn,0).RotateVector(Out);
        FVector Candidate=Point+Dir*Reach;
        if (!Nav.Walkable(Candidate) || FVector::Dist2D(Candidate,C.Home)>Roam+320.) continue;
        Candidate.Z=Nav.Ground(Candidate);
        if (FMath::Abs(Candidate.Z-Point.Z)>110.) continue;
        Result=Candidate;
        return true;
    }
    return false;
}

struct FPlan
{
    ECalfAct Action;
    double Score;
    FVector Goal;
    FVector Point;
    int32 Person;
    ECalfUse Method;
    FCalfCredit Cause;
    int32 Context;
};
}

void FCalfMind::Watch(FVector Point,double Until,double Energy)
{
    Interest=Point;
    InterestUntil=Until;
    Excitement=Energy;
}

void FCalfMind::Suspend(FEdenCalf& C)
{
    if (!OwnsPath || (Act!=ECalfAct::Explore && Act!=ECalfAct::Forage)) return;
    Paused=Act;
    ResumeAt=Subject;
    ResumeUntil=C.Time+12.;
    Cooldown[int32(Act)]=C.Time;
}

void FCalfMind::Stop(FEdenCalf& C,double Delay)
{
    if (OwnsPath)
    {
        if (C.Experience.Plan.Use>ECalfUse::Deliver) C.Experience.Cancel(TEXT("movement-interrupted"));
        C.Path.Reset();
        C.Waypoint=0;
        OwnsPath=false;
    }
    Person=INDEX_NONE;
    Act=ECalfAct::Look;
    InterestUntil=RestUntil=EatingUntil=BiteAt=Excitement=0.;
    NextPlan=C.Time+Delay;
}

bool FCalfMind::Run(FEdenCalf& C,FVector Goal)
{
    auto& Nav=C.Lead->Nav;
    TArray<FVector> Path;
    if (!Nav.Route(C.Feet,Goal,Path) || Path.IsEmpty()) return false;
    double Distance=0.;
    FVector Previous=C.Feet;
    for (const FVector& Leg:Path)
    {
        Distance+=FVector::Dist2D(Previous,Leg);
        Previous=Leg;
    }
    if (Distance>FVector::Dist2D(C.Feet,Goal)*1.75+420.) return false;
    C.Path=MoveTemp(Path);
    C.Waypoint=0;
    NextPath=C.Time+.85;
    OwnsPath=true;
    return true;
}

void FCalfMind::Arrive(FEdenCalf& C)
{
    using E=ECalfAct;
    OwnsPath=false;
    const double Now=C.Time;
    if (Act!=E::Forage && C.Experience.Plan.Id==C.Activity.Id && C.Activity.Id)
    {
        const auto* P=C.Perception.Person(Person);
        const bool Contact=Act==E::Hand ? C.Perception.HandSeen :
            Act!=E::Visit || (P && P->Visible && FVector::Dist2D(C.Feet,P->Point)<820.);
        C.Experience.Confirm(Now,Contact);
        C.Activity=C.Experience.Outcome;
        if (Act==E::Visit && Contact) C.Perception.Meet(Person,.16,Subject,Now);
    }
    RateUntil=Now+(Act==E::Visit ? 2. : 5.);
    if (Visited.Num()==6) Visited.RemoveAt(0);
    Visited.Add(C.Feet);
    NextPlan=Now+Random.FRandRange(1.45f,3.15f);
    if (Act==E::Forage)
    {
        BiteAt=Now+1.05;
        EatingUntil=NextPlan=Now+2.55;
        Watch(Subject,EatingUntil,.35);
    }
    else if (Act==E::Rest)
    {
        RestUntil=NextPlan=Now+Random.FRandRange(3.f,5.f);
        Watch(Subject,NextPlan,.05);
    }
    else if (Act==E::Home) NextPlan=Now+Random.FRandRange(2.f,5.f);
    else if (Act==E::Visit || Act==E::Hand)
        Watch(Subject+FVector(0,0,140.),NextPlan,.82);
    else InterestUntil=Now;
}

int32 FCalfMind::Bite(FEdenCalf& C,FVillageSimulation& S)
{
    if (BiteAt<=0. || C.Time<BiteAt) return 0;
    BiteAt=0.;
    auto& H=S.Supply;
    const double Distance=FVector::Dist2D(C.Feet,Subject);
    const double Turn=FMath::Abs(FMath::FindDeltaAngleDegrees(C.Yaw,(Subject-C.Feet).Rotation().Yaw));
    auto Miss=[&](){ if (C.Experience.Plan.Use==ECalfUse::Eat) C.Experience.Confirm(C.Time,false); return 0; };
    if (Distance<270. || Distance>355. || Turn>24. || C.Hunger<C.HungerThreshold) return Miss();
    for (int32 I=0;I<H.Piles.Num();++I)
    {
        auto& P=H.Piles[I];
        if (!P.Point.Equals(Subject,1.) || !CalfAI::Grain(S,P)) continue;
        const int32 Count=FMath::Min(P.Count,FMath::CeilToInt(C.Hunger*C.Digest*FMath::Min(.8,C.BodySize)));
        P.Count-=Count;
        if (P.Count==0)
        {
            if (H.Pile==I) { H.Pile=INDEX_NONE; H.HoverKind=EVillageResource::None; }
            else if (H.Pile==H.Piles.Num()-1) H.Pile=I;
            C.Perception.Remove({ECalfObject::Food,I,P.Point},C.Time,false,true);
            H.Piles.RemoveAtSwap(I);
        }
        return Count;
    }
    return Miss();
}

void FCalfMind::Choose(FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,FVector Hand,bool Offering)
{
    using namespace CalfAI;
    using E=ECalfAct;
    const double Now=C.Time;
    auto& Nav=C.Lead->Nav;
    TArray<FPlan,TInlineAllocator<16>> Options;
    using D=ECalfDrive;
    using U=ECalfUse;
    auto& M=C.Experience;
    const auto& P=C.Perception;
    const auto& Model=M.Model;
    M.Options.Reset();
    auto Offer=[&](E What,double Value,FVector Goal,FVector Point,int32 Id=INDEX_NONE,
        D Motive=D::Count,U Method=U::Count,double Need=0.,double Cue=0.,double Emotion=0.)
    {
        if (Now<Cooldown[int32(What)] && !(What==E::Forage && C.Hunger>.8)) return;
        if (Motive==D::Count)
        {
            if (What==E::Rest) { Motive=D::Rest; Method=U::Rest; Need=C.Fatigue; }
            else if (What==E::Home) { Motive=D::Safety; Method=U::Flee; Need=.75; }
            else { Motive=D::Move; Method=U::Explore; Need=.58; Cue=.52; Emotion=M.Joy; }
        }
        auto Cause=M.Causes(C,Motive,Need,Cue,Emotion);
        int32 Context=What==E::Forage ? CalfFeature::Grain|CalfFeature::Hungry :
            What==E::Visit ? CalfFeature::Person : What==E::Hand && Offering ? CalfFeature::Given : 0;
        Context|=FCalfExperience::Features(ECalfObject::None,0.,Point,C,S)&(64|128|256);
        if (Method==U::Guard) { Context|=CalfFeature::Injured; Cause.Known|=CalfFeature::Injured; }
        const auto Prediction=Model.Predict(Method,Context,Cause.Known,Motive);
        const double Drive=M.Drive(Cause);
        const double Cost=FVector::Dist2D(C.Feet,Goal)/18000.*(1.+C.Fatigue);
        const double CommitmentBonus=Paused==What && ResumeUntil>Now && FVector::Dist2D(ResumeAt,Point)<300. ? .38 : 0.;
        const double Score=Value*(1.+Bias[int32(What)])+Prediction.Utility(Drive)+CommitmentBonus-Cost;
        M.Offer({Method,Id,Drive,Value,Cost,Prediction.Score,Score,TEXT("goal")});
        Options.Add(FPlan{What,Score,Goal,Point,Id,Method,Cause,Context});
    };
    if (FVector::Dist2D(C.Feet,C.Home)>Roam*.78 || M.Fear>.62 || C.Damage>.42)
    {
        FVector Home;
        if (Nav.Project(C.Home,Home,500.f))
            Offer(E::Home,1.35+M.Fear,Home,C.Home,INDEX_NONE,D::Safety,U::Flee,FMath::Max(.72,C.Damage),M.Fear,M.Fear);
    }
    if (P.HandSeen && FVector::Dist2D(C.Feet,Hand)<Notice)
    {
        FVector Target;
        if (Approach(C,Hand,455.,Target))
        {
            if (Offering) Offer(E::Hand,1.7+C.Bond*.35,Target,Hand,INDEX_NONE,D::Bond,U::Ask,C.Hunger,1.,M.Attachment);
            else if (C.Hunger>.62 || M.Uncertainty>.34 || C.Bond>.3)
                Offer(E::Hand,.48+.4*C.Bond+.6*C.Hunger-.35*Model.Independence,Target,Hand,
                    INDEX_NONE,D::Approval,U::Ask,C.Hunger,M.Uncertainty,M.Attachment);
        }
    }
    if (C.Hunger>=C.HungerThreshold && (C.Hunger+C.Grain*.34>=.19 || C.Hunger>.72))
    {
        TArray<FVector> Food;
        P.FoodPoints(Food);
        for (const auto& Point:Food)
        {
            const double Dist=FVector::Dist2D(C.Feet,Point);
            FVector Near;
            if (Dist<Notice && Approach(C,Point,Muzzle,Near))
                Offer(E::Forage,2.+C.Hunger-Dist/Notice*.45,Near,Point,INDEX_NONE,D::Eat,U::Eat,C.Hunger,1.,M.Frustration);
        }
    }
    const double Searching=FMath::Clamp((C.Hunger-.5)*2.,0.,1.);
    if (Now>=Cooldown[int32(E::Visit)])
    {
        for (const auto& PersonView:P.People)
        {
            const double Dist=FVector::Dist2D(PersonView.Point,C.Feet);
            if (!PersonView.Known() || !PersonView.Available || Dist>Notice || Dist<650.) continue;
            const double Affinity=P.Affinity(PersonView.Id);
            const double Value=(PersonView.Active ? 1.49 : PersonView.Moving ? 1.34 : .78)*
                (1.-.4*Dist/20000.)+Random.FRand()*.09+.48*Affinity-.22*(1.-PersonView.Confidence);
            Offer(E::Visit,Value*(1.-.38*Searching),PersonView.Point,PersonView.Point,PersonView.Id,
                D::Social,U::Visit,.47,PersonView.Active ? .85 : .36,M.Joy);
            if (PersonView.Health<.75)
                Offer(E::Visit,1.2+Affinity*.6,PersonView.Point,PersonView.Point,PersonView.Id,
                    D::Defend,U::Guard,1.-PersonView.Health,.7,M.Attachment);
        }
    }
    if (Paused==E::Explore && ResumeUntil>Now && Nav.Walkable(ResumeAt))
        Offer(E::Explore,.96,ResumeAt,ResumeAt);
    // Rank a fan of reachable points. Prefer open ground, a view and
    // distance from recent stops, not a prescribed patrol circuit.
    for (int32 I=0;I<12;++I)
    {
        const FVector Dir=FRotator(0,C.Yaw+I*30.+Random.FRandRange(-13.f,13.f),0).Vector();
        const FVector Aim=C.Feet+Dir*Random.FRandRange(1050.f,2350.f);
        FVector Spot;
        if (FVector::Dist2D(Aim,C.Home)>Roam || !Nav.Project(Aim,Spot,230.f)) continue;
        double Fresh=1.;
        for (const auto& Past:Visited) Fresh=FMath::Min(Fresh,FVector::Dist2D(Spot,Past)/1250.);
        // Leave extra space for the turning head at an exploration stop.
        if (!Nav.Walkable(Spot+Dir*185.) || !Nav.Walkable(Spot-Dir*185.)) continue;
        const double View=FMath::Clamp((Spot.Z-C.Feet.Z)/500.,-.1,.12);
        const double Clear=Nav.Clear(C.Feet,Spot) ? .15 : 0.;
        Offer(E::Explore,.32+Fresh*(.38+.28*Searching)+View+Clear+Random.FRand()*.18+
            .22*P.RecallPlace(Spot)+.14*Model.Initiative,Spot,Spot,INDEX_NONE,
            Fresh>.85 ? D::Curiosity : D::Move,U::Explore,.56,Fresh,M.Curiosity);
    }
    if (Now>12.) Offer(E::Rest,.50+C.Fatigue+Random.FRand()*.51,C.Feet,C.Home+FVector(0,0,420.));
    Options.Sort([](const FPlan& A,const FPlan& B){return A.Score>B.Score;});
    int32 Tries=0,SightChecks=0;
    for (auto Plan:Options)
    {
        if (Plan.Action==E::Visit)
        {
            if (++SightChecks>5 || !Approach(C,Plan.Point,540.,Plan.Goal))
            {
                M.Note(FString::Printf(TEXT("reject=approach-or-budget person=%d"),Plan.Person));
                continue;
            }
        }
        if (FVector::Dist2D(C.Feet,Plan.Goal)>18.)
        {
            if (++Tries>4) { M.Note(TEXT("reject=path-budget")); break; }
            if (!Run(C,Plan.Goal))
            {
                for (auto& Row:M.Options)
                    if (Row.Use==Plan.Method && Row.Subject==Plan.Person && FMath::IsNearlyEqual(Row.Score,Plan.Score))
                        Row.Reason=TEXT("unreachable");
                M.Note(FString::Printf(TEXT("reject=route method=%d person=%d"),int32(Plan.Method),Plan.Person));
                continue;
            }
        }
        Priority=Plan.Score;
        Commitment=Now+1.25;
        if (Paused==Plan.Action && Now<ResumeUntil && FVector::Dist2D(Plan.Point,ResumeAt)<300.)
        {
            ++Resumed;
            M.Note(TEXT("resume=still-relevant"));
            Paused=E::Look;
        }
        if (Plan.Method==U::Guard)
            M.Note(TEXT("guard=approach-injured"));
        M.Decide(Plan.Action==E::Visit ? ECalfObject::Person : Plan.Action==E::Forage ?
            ECalfObject::Food : ECalfObject::None,Plan.Method,Plan.Context,Plan.Person,Plan.Point,Now,Plan.Cause,Plan.Score);
        C.Activity=M.Plan;
        Act=Plan.Action;
        Person=Plan.Person;
        Subject=Plan.Point;
        Deadline=Now+8.+FVector::Dist2D(C.Feet,Plan.Goal)/360.;
        RateUntil=Deadline;
        const double Wait=Act==E::Rest ? 35. : Act==E::Visit ? 9. : Act==E::Hand ? 5. : Act==E::Forage ? 4. : 3.;
        Cooldown[int32(Act)]=Now+Wait;
        Recent=Act==E::Visit || Act==E::Explore || Act==E::Hand ? Act : E::Look;
        Watch(Subject+FVector(0,0,Act==E::Explore ? 380. : 145.),Now+1.25,Act==E::Visit ? .95 : .7);
        if (!OwnsPath) Arrive(C);
        return;
    }
    Stop(C,.7);
}

void FCalfMind::Tick(FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island,FVector Hand,
    bool Offering,bool Playing,bool Busy)
{
    using namespace CalfAI;
    using E=ECalfAct;
    const double Now=C.Time;
    const auto& L=C.Lessons;
    auto& P=C.Perception;
    P.ScanVillage(C,S,Island,Hand,Offering,Playing);
    Offering=P.HandSeen && P.HandOffering;
    Playing=Playing && P.HandSeen;
    Hand=P.HandPoint;
    if (C.Attached || Now-L.CastAt<2.5 || (!C.Close && Now>=RateUntil)) ForgetAction();
    if (Busy || C.Attached || C.Input!=FEdenCalf::EInput::Idle || L.Focusing(Now) ||
        Now-L.FlashAt<3. || Now-L.CastAt<2.5 || C.ShowHint>0. || C.Selecting>0.)
    {
        if (OwnsPath && (Act==E::Explore || Act==E::Forage) && (C.Close || L.Focusing(Now)))
        {
            Paused=Act;
            ResumeUntil=Now+12.;
            ResumeAt=Subject;
        }
        Stop(C,C.Close ? 2. : .45);
        return;
    }
    if (C.Resting || C.Fatigue>=C.TiredThreshold)
    {
        if (OwnsPath) Stop(C,.7);
        Act=E::Rest;
        RestUntil=Now+.45;
        return;
    }
    if (Now<NextScan || (!OwnsPath && C.Path.IsValidIndex(C.Waypoint))) return;
    NextScan=Now+.2;
    if (Now<EatingUntil) return;
    if (OwnsPath && L.WantsToCast(C,S,Island))
    {
        Stop(C,.6);
        return;
    }
    if (C.Hovered && C.HoverTime<1.1 && Now>=HandUntil)
    {
        Stop(C,1.1);
        HandUntil=Now+3.;
        return;
    }
    if (!C.Lead->Nav.Walkable(C.Feet))
    {
        Stop(C,.3);
        FVector Exit;
        if (C.Lead->Nav.EscapeStep(C.Feet,Exit))
        {
            C.Path.Reset();
            C.Path.Add(Exit);
            C.Waypoint=0;
            C.Experience.Note(TEXT("interrupt=occupied-cell recovery=step-aside"));
        }
        return;
    }
    const auto* Friend=P.Person(Person);
    if (Act==E::Visit && (!Friend || !Friend->Known() || !Friend->Available)) Stop(C,.45);
    if (Act==E::Hand && !P.HandSeen) Stop(C,.45);
    if (Act==E::Forage && OwnsPath && !P.KnowsFood(Subject)) Stop(C,.25);
    if (OwnsPath && Act!=E::Forage && C.Hunger>.75)
    {
        TArray<FVector> Food;
        P.FoodPoints(Food);
        FVector Reachable;
        if (Food.ContainsByPredicate([&](FVector Point)
            { return FVector::Dist2D(C.Feet,Point)<Notice && Approach(C,Point,Muzzle,Reachable); })) Stop(C,0.);
    }
    if (OwnsPath && Now>Deadline) Stop(C,.4);
    if (OwnsPath && !C.Path.IsValidIndex(C.Waypoint))
    {
        if (C.Path.IsEmpty()) Stop(C,.5);
        else Arrive(C);
    }
    // A real food offering can interrupt curiosity, but a moving cursor
    // alone must never drag the animal around or cancel a player's action.
    if (Offering && Act!=E::Hand && Act!=E::Forage && Now>=Cooldown[int32(E::Hand)] &&
        FVector::Dist2D(C.Feet,Hand)<Notice && FVector::Dist2D(C.Home,Hand)<Roam)
    {
        if (OwnsPath && Act==E::Explore) { Paused=Act; ResumeAt=Subject; ResumeUntil=Now+12.; }
        Stop(C,0.);
    }
    if (!OwnsPath && Now>=NextPlan && Now>=RestUntil) Choose(C,S,Island,Hand,Offering);
    if (Act==E::Visit || Act==E::Hand)
    {
        const auto* Seen=P.Person(Person);
        if (Act==E::Visit && (!Seen || !Seen->Known())) { Stop(C,.35); return; }
        const FVector Point=Act==E::Visit ? Seen->Point : Hand;
        const double Reach=Act==E::Visit ? 540. : 455.;
        const double Distance=FVector::Dist2D(C.Feet,Point);
        if (Distance>Notice*1.25)
        {
            Stop(C,.35);
            return;
        }
        if (OwnsPath && Distance<=Reach) { C.Path.Reset(); Subject=Point; Arrive(C); }
        if (OwnsPath && Now>=NextPath && FVector::Dist2D(Point,Subject)>320.)
        {
            FVector Near;
            if (Approach(C,Point,Reach,Near) && Run(C,Near)) Subject=Point;
            else { Stop(C,.3); return; }
        }
        Watch(Point+FVector(0,0,Act==E::Hand ? 220. : 145.),Now+.35,.9);
    }
    else if (Act==E::Forage && OwnsPath) Watch(Subject+FVector(0,0,60.),Now+.4,.85);
    else if (Playing && Now>=HandUntil && FVector::Dist2D(C.Feet,Hand)<Notice && Now>=RestUntil)
    {
        HandUntil=Now+2.25;
        Watch(Hand+FVector(0,0,190.),Now+1.,.96);
    }
    else if (!Attending(Now))
    {
        if (P.AttentionUntil>Now) Watch(P.Attention,Now+.9,.66);
        else if (P.HeardUntil>Now) Watch(P.Sound,Now+.65,.7);
        else
        {
            const double Arc=OwnsPath ? 28. : 72.;
            const FVector Dir=FRotator(0,C.Yaw+Arc*(Random.FRand()*2.-1.),0).Vector();
            const FVector View=C.Feet+Dir*1400.+FVector(0,0,Random.FRandRange(130.f,750.f));
            Watch(View,Now+Random.FRandRange(.85f,1.65f),.25);
        }
    }
}

const TCHAR* FCalfMind::State(const FEdenCalf& C) const
{
    using E=ECalfAct;
    if (C.Experiment.Active()) return C.Experiment.State(C);
    if (C.Lessons.Casting!=EMiracle::None) return TEXT("Rzuca cud");
    if (C.Lessons.Focusing(C.Time)) return TEXT("Obserwuje cud");
    if (C.Resting || C.Time<RestUntil) return TEXT("Odpoczywa");
    if (C.Time<EatingUntil) return TEXT("Je zboże");
    if (C.Anchor>=0 && Attending(C.Time)) return C.Mode==0 ? TEXT("Śledzi pokaz") :
        C.Mode==1 ? TEXT("Wypatruje potrzebujących") : TEXT("Pilnuje okolicy");
    if (Act==E::Visit && C.Activity.Use==ECalfUse::Guard) return TEXT("Pilnuje rannego");
    if (Act==E::Visit) return OwnsPath ? TEXT("Biegnie do mieszkańca") : TEXT("Obserwuje mieszkańca");
    if (Act==E::Hand && !C.Perception.HandOffering) return TEXT("Szuka twojej uwagi");
    if (Act==E::Hand) return OwnsPath ? TEXT("Biegnie po smakołyk") : TEXT("Czeka na zboże");
    if (OwnsPath && Act==E::Forage) return TEXT("Szuka jedzenia");
    if (OwnsPath && Act==E::Home) return TEXT("Wraca do domu");
    if (OwnsPath && Act==E::Explore) return TEXT("Bada okolicę");
    if (C.Hunger>=C.HungerThreshold) return TEXT("Głodna");
    return TEXT("Rozgląda się");
}

const TCHAR* FCalfMind::Rating() const
{
    if (Recent==ECalfAct::Visit) return TEXT("Oceń wizytę");
    if (Recent==ECalfAct::Explore) return TEXT("Oceń wyprawę");
    if (Recent==ECalfAct::Hand) return TEXT("Oceń podejście");
    return TEXT("Twoja ocena");
}

bool FCalfMind::Assess(bool Reward)
{
    if (Recent==ECalfAct::Look) return false;
    double& Value=Bias[int32(Recent)];
    Value=FMath::Clamp(Value+(Reward ? .22 : -.22),-.6,.6);
    Recent=ECalfAct::Look;
    return true;
}
