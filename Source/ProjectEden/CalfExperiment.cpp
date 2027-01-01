#include "CalfExperiment.h"
#include "EdenCamera.h"
#include "EdenCalf.h"
#include "CalfLead.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "Components/ShapeComponent.h"

namespace EdenExperiment
{
using Grip=ECalfGrip;
using Use=ECalfUse;
using Kind=ECalfObject;

// Scene indices, villager IDs and supply indices occupy separate namespaces.
// Piles are compared by resource and site because their array indices change.
int32 RetryKey(const FCalfObject& Object)
{
    if (Object.Supply()) return Object.Kind==Kind::Food ? -2 : -3;
    return Object.Kind==Kind::Person ? -4-Object.Index : Object.Index;
}

bool Observes(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,FVector Point)
{
    if (!C.Attached || C.Mode!=0 || C.Close || C.Resting || C.Lessons.Focusing(C.Time) ||
        C.Hunger>.8 || FVector::Dist2D(C.Feet,Point)>4000.) return false;
    const FVector Eye=C.Feet+FVector(0,0,440.*C.Scale);
    const FVector Ray=Point-Eye;
    const double Angle=FMath::Abs(FMath::FindDeltaAngleDegrees(C.Yaw+C.Look*14.,Ray.Rotation().Yaw));
    double Depth=Ray.Size()-160.;
    return Angle<=120. && S.WorshipVisible(Eye,Point) && Island.TraceScenery(Eye,Ray.GetSafeNormal(),Depth)<0;
}

void Begin(FEdenCalf& C,Grip Next)
{
    C.Grasp.Phase=Next;
    C.Grasp.Alpha=0.;
    C.Experiment.Started=C.Time;
}

double Duration(Grip Phase,bool Throwing)
{
    // Bcow.CBN clip totals. The instant the palms close or open is tuned
    // to the procedural forearms. See Docs/CreatureGrasp.md.
    switch (Phase)
    {
        case Grip::Reach: return .8;
        case Grip::Lift: return .727;
        case Grip::Inspect: return 2.766;
        case Grip::Place: return 1.16;
        case Grip::Toss: return 1.72;
        case Grip::Recover: return Throwing ? 1.28 : .84;
        default: return 1.;
    }
}

bool ClearGrip(FEdenCalf& C,const AEdenIsland& Island,const FCalfObject& Object,FVector From)
{
    const FVector Start=From+FVector(0,0,250.);
    const FVector Arm=Object.Point-Start;
    double Depth=Arm.Size()-Object.Radius*.6;
    const int32 Hit=Island.TraceScenery(Start,Arm.GetSafeNormal(),Depth);
    return FMath::Abs(From.Z-C.Lead->Nav.Ground(Object.Point))<95. &&
        (Hit<0 || (!Object.Supply() && Object.Kind!=Kind::Person && Hit==Object.Index));
}

bool PathTo(FEdenCalf& C,FVector Goal,TArray<FVector>& Route)
{
    auto& Nav=C.Lead->Nav;
    if (!Nav.Walkable(Goal) || !Nav.Route(C.Feet,Goal,Route)) return false;
    double Length=0.;
    FVector From=C.Feet;
    for (const FVector& To:Route)
    {
        Length+=FVector::Dist2D(From,To);
        From=To;
    }
    return Length<2.*FVector::Dist2D(C.Feet,Goal)+850.;
}

bool Approach(FEdenCalf& C,const AEdenIsland& Island,const FCalfObject& Object,FVector& Result,TArray<FVector>& Route)
{
    auto& Nav=C.Lead->Nav;
    const FVector Out=(C.Feet-Object.Point).GetSafeNormal2D(1.e-6,FVector::ForwardVector);
    int32 Tried=0;
    for (double Reach:{235.,272.,303.,333.})
    for (int32 I=0;I<18;++I)
    {
        const double Angle=(I%2 ? -1. : 1.)*((I+1)/2)*20.;
        FVector Candidate=Object.Point+FRotator(0,Angle,0).RotateVector(Out)*Reach;
        if (!Nav.Walkable(Candidate)) continue;
        Candidate.Z=Nav.Ground(Candidate);
        if (!ClearGrip(C,Island,Object,Candidate)) continue;
        if (++Tried>4) return false;
        if (!PathTo(C,Candidate,Route)) continue;
        Result=Candidate;
        return true;
    }
    return false;
}

bool ThrowSite(const FEdenCalf& C,const FVillageSimulation& S,FVector& Target)
{
    // Choose only an open strip with space to roll out. Check again at release.
    const auto& Nav=C.Lead->Nav;
    for (double Offset:{0.,35.,-35.,75.,-75.,115.,-115.,170.})
    {
        const FVector Axis=FRotator(0,C.Yaw+Offset,0).Vector();
        const FVector End=C.Feet+Axis*1160.;
        if (!Nav.Walkable(End) || !Nav.Clear(C.Feet,End) || S.IsWorshipSite(End)) continue;
        bool People=false;
        // Plan against remembered positions. Launch and PassengerArc still
        // veto an unsafe release against everyone physically present.
        for (const auto& P:C.Perception.People)
        {
            if (P.Known() && P.Available && FMath::PointDistToSegment(P.Point,C.Feet,End)<475.) {People=true; break;}
        }
        if (People) continue;
        Target=C.Feet+Axis*780.;
        Target.Z=Nav.Ground(Target);
        if (Nav.Walkable(Target) && FMath::Abs(Target.Z-C.Feet.Z)<165.) return true;
    }
    return false;
}

bool Destination(FEdenCalf& C,FVector Around,bool Store,FVector& Result,TArray<FVector>& Route)
{
    const FVector From=(C.Feet-Around).GetSafeNormal2D(1.e-6,FVector::ForwardVector);
    for (double Angle:{0.,30.,-30.,65.,-65.,90.,-90.,160.})
    {
        const FVector Dir=FRotator(0,Angle,0).RotateVector(From);
        FVector Candidate;
        if (!C.Lead->Nav.Project(Around+Dir*(Store ? 1810. : 350.),Candidate,275.f)) continue;
        if (Store && FVector::Dist2D(Around,Candidate)>2110.) continue;
        if (!PathTo(C,Candidate,Route)) continue;
        Result=Candidate;
        return true;
    }
    return false;
}

FVector PutDown(FEdenCalf& C,FVector Aim)
{
    const auto& Nav=C.Lead->Nav;
    for (double Angle:{0.,35.,-35.,70.,-70.,110.,-110.,180.})
    {
        FVector P=C.Feet+FRotator(0,Aim.Rotation().Yaw+Angle,0).Vector()*238.;
        P.Z=Nav.Ground(P);
        if (Nav.Walkable(P) && Nav.Clear(C.Feet,P) && FMath::Abs(P.Z-C.Feet.Z)<87.) return P;
    }
    // A freshly picked item may still occupy its cell until the next nav refresh.
    return C.Feet+Aim.GetSafeNormal2D()*228.;
}
}

void AEdenCamera::ShowObjectUse(int32 Index,bool Thrown)
{
    if (!Calf || !Village || !Island->Items.IsValidIndex(Index)) return;
    auto& C=*Calf;
    const auto Kind=FCalfObjects::KindOf(Island->Items[Index]);
    const auto* Body=Bodies.FindRef(Index).Get();
    if (!Body || Kind==ECalfObject::None || !EdenExperiment::Observes(C,*Village,*Island,Body->GetComponentLocation())) return;
    C.Experience.Demonstrate(Kind,ECalfUse::Pick);
    C.Experience.Demonstrate(Kind,Thrown ? ECalfUse::Toss : ECalfUse::Place);
    Village->Report(Thrown ? TEXT("Krowa widziała rzut") : TEXT("Krowa widziała odłożenie przedmiotu"));
}

void AEdenCamera::ShowSupplyUse(bool Food,bool Stored,FVector Point)
{
    if (!Calf || !Village || !EdenExperiment::Observes(*Calf,*Village,*Island,Point)) return;
    const auto Kind=Food ? ECalfObject::Food : ECalfObject::Wood;
    Calf->Experience.Demonstrate(Kind,ECalfUse::Pick);
    Calf->Experience.Demonstrate(Kind,Stored ? ECalfUse::Deliver : ECalfUse::Place);
    Village->Report(Stored ? TEXT("Krowa widziała dostawę") : TEXT("Krowa widziała odłożenie zapasów"));
}

bool AEdenCamera::ConsiderObjects()
{
    using namespace EdenExperiment;
    auto& C=*Calf;
    auto& X=C.Experiment;
    if (C.Time<X.NextScan || C.Time<C.Mind.EatingUntil || C.Time<C.Mind.RestUntil ||
        C.Hovered || C.SpellUntil>0. || C.Time-C.Lessons.CastAt<4. || C.Time-C.Lessons.FlashAt<3. ||
        Village->Magic.Selected!=EMiracle::None || Village->Supply.Busy() || Held>=0 || Village->Held>=0 ||
        C.Hunger>=C.HungerThreshold || !C.Lead->Nav.Walkable(C.Feet) ||
        (C.Path.IsValidIndex(C.Waypoint) && !C.Mind.Travelling())) return false;
    X.NextScan=C.Time+.45;
    if (C.Mind.Travelling() && C.Time<C.Mind.Commitment) return false;
    if (C.Lessons.WantsToCast(C,*Village,*Island)) return false;

    const bool Scout=C.Time>=X.NextTrip && FVector::Dist2D(C.Feet,C.Home)<4000.;
    TArray<FCalfObject> Options;
    C.Objects.Collect(*this,Options,Scout ? 14500. : 3000.);
    auto& M=C.Experience;
    M.Options.Reset();
    struct FCandidate { FCalfObject Item; double Score; int32 Context,Town; FCalfCredit Cause; };
    TArray<FCandidate> Candidates;
    for (const auto& O:Options)
    {
        const double D=FVector::Dist2D(O.Point,C.Feet);
        if (C.Planner.Active() && (O.Kind!=Kind::Food || FVector::Dist2D(O.Point,C.Planner.Site)>200.)) continue;
        if (C.Time<X.RetryAt && X.RecentItem==RetryKey(O) &&
            (!O.Supply() || FVector::Dist2D(X.RecentPoint,O.Point)<350.)) continue;
        if (O.Supply() && (D>3000. || Village->IsWorshipSite(O.Point) || C.Time-X.LastMeal<28.)) continue;
        if (D>3000. && (!Scout || FVector::Dist2D(O.Point,C.Home)>13000.)) continue;
        if (O.Kind==Kind::Person && (C.Time-X.LastPerson<48. || D>1800. || C.Time<15.)) continue;
        int32 Context=FCalfExperience::Features(O.Kind,O.Radius,O.Point,C,*Village);
        const auto& H=M.Habit(O.Kind,Use::Pick);
        const bool Food=O.Kind==Kind::Food;
        const double Novelty=1./FMath::Sqrt(1.+H.Attempts);
        int32 Town=INDEX_NONE;
        double Need=0.,Best=-1.e9;
        if (O.Supply())
        {
            Context&=~512;
            for (const auto& T:C.Perception.Stores)
            {
                if (!T.Known() || (Food ? T.FoodSpace : T.WoodSpace)<=0) continue;
                const double Deficit=(Food ? T.FoodNeed : T.WoodNeed)*T.Confidence;
                const double Priority=Deficit+.15*T.Confidence-FVector::Dist2D(T.Point,O.Point)/30000.;
                if (Priority>Best) { Town=T.Index; Need=Deficit; Best=Priority; }
            }
            if (Town<0 && !C.Perception.Stores.IsEmpty()) continue;
            if (Need>0.) Context|=512;
        }
        const bool Reminder=X.Wanted==O.Kind && X.WantedUntil>C.Time && Town==X.WantedTown;
        const double Mentor=O.Supply() ? C.Lessons.Mentor.DeliveryBias(Food,Need) : 0.;
        auto Cause=M.Causes(C,O.Supply() ? ECalfDrive::Help : ECalfDrive::Curiosity,
            O.Supply() ? Need : Novelty,O.Supply() ? Mentor : Novelty,M.Curiosity);
        const double Activation=M.Drive(Cause);
        const double Desire=M.Interest(O.Kind,Use::Pick,Context,Cause);
        const double Appeal=O.Kind==Kind::Teddy || O.Kind==Kind::Die ? 1.65 :
            O.Kind==Kind::Person ? .18+.24*C.Perception.Affinity(O.Index)+.22*M.Model.Risk : 1.;
        const double Cost=D/26000.*(1.+C.Fatigue)+.18*M.Frustration;
        const double Value=Appeal+Desire+.26*Activation+Mentor+(Reminder ? .5 : 0.)+
            .12*M.Model.Initiative+.14*C.Perception.RecallPlace(O.Point);
        const double Score=Value-Cost;
        const double Gate=C.Mind.Travelling() ? C.Mind.Priority+.16 : .35;
        const double Opinion=M.Opinion(O.Kind,Use::Pick,Context,Cause);
        M.Offer({Use::Pick,O.Index,Activation,Value,Cost,Opinion,Score,Score>Gate ? TEXT("candidate") : TEXT("commit")});
        if (Score>Gate && Opinion>-.72)
            Candidates.Add(FCandidate{O,Score,Context,Town,Cause});
    }
    Candidates.Sort([](const FCandidate& A,const FCandidate& B){return A.Score>B.Score;});
    if (Scout) X.NextTrip=C.Time+55.;
    int32 Count=0;
    for (const auto& Option:Candidates)
    {
        if (++Count>6) break;
        TArray<FVector> Path;
        FVector Goal;
        if (!Approach(C,*Island,Option.Item,Goal,Path))
        {
            X.RetryAt=C.Time+4.;
            X.RecentPoint=Option.Item.Point;
            X.RecentItem=RetryKey(Option.Item);
            M.Note(TEXT("reject=unreachable"));
            continue;
        }
        C.Mind.Stop(C,1.);
        C.Mind.ForgetAction();
        X.Goal=Option.Item;
        X.Town=Option.Town;
        if (X.Goal.Kind==Kind::Person) X.LastPerson=C.Time;
        if (X.Goal.Supply() && X.Town>=0)
        {
            X.Wanted=X.Goal.Kind;
            X.WantedTown=X.Town;
            X.WantedUntil=C.Time+65.;
        }
        M.Decide(X.Goal.Kind,Use::Pick,Option.Context,X.Goal.Index,X.Goal.Point,C.Time,Option.Cause,Option.Score);
        X.Context=Option.Context;
        X.Use=Use::Pick;
        X.Destination=Goal;
        X.Deadline=C.Time+10.+FVector::Dist2D(C.Feet,Goal)/320.;
        X.NextCheck=0.;
        C.Path=MoveTemp(Path);
        C.Waypoint=0;
        UE_LOG(LogTemp,Display,TEXT("EDEN_OBJECT approach kind=%d index=%d distance=%.1f score=%.2f"),
            int32(X.Goal.Kind),X.Goal.Index,FVector::Dist2D(C.Feet,Goal),Option.Score);
        return true;
    }
    return false;
}

void AEdenCamera::ChooseObjectUse()
{
    using namespace EdenExperiment;
    auto& C=*Calf;
    auto& X=C.Experiment;
    auto& G=C.Grasp;
    const auto& O=X.Goal;
    const double Home=FVector::Dist2D(C.Feet,C.Home);
    auto& M=C.Experience;
    const bool Person=O.Kind==Kind::Person;
    const auto* Town=C.Perception.Store(X.Town);
    const bool Food=O.Kind==Kind::Food;
    const double Need=Town ? (Food ? Town->FoodNeed : Town->WoodNeed)*Town->Confidence : 0.;
    const double Risk=Person ? .42 : O.Radius/1200.;
    const double Affinity=Person ? C.Perception.Affinity(O.Index) : 0.;
    M.Options.Reset();
    const auto MakeCause=[&](Use Action)
    {
        if (Action==Use::Deliver) return M.Causes(C,ECalfDrive::Help,Need,.8,M.Attachment);
        if (Action==Use::Bring) return M.Causes(C,ECalfDrive::Bond,Home/8000.,.75,M.Attachment);
        if (Action==Use::Toss && Person && (M.Frustration>.35 || M.Model.Risk>.2))
            return M.Causes(C,ECalfDrive::Aggression,M.Frustration,.6,M.Fear);
        return M.Causes(C,ECalfDrive::Play,.55,.72,M.Joy);
    };
    auto Score=[&](Use Action,double Value,double Cost)
    {
        const auto Cause=MakeCause(Action);
        const double Drive=M.Drive(Cause);
        const double Opinion=M.Opinion(O.Kind,Action,X.Context,Cause);
        const double Total=M.Interest(O.Kind,Action,X.Context,Cause)+Value-Cost+.24*Drive;
        M.Offer({Action,O.Index,Drive,Value,Cost,Opinion,Total,TEXT("method")});
        return Total;
    };
    X.Use=Use::Place;
    double Best=Score(Use::Place,Person ? .13*Affinity : 0.,0.);
    if (!O.Supply())
    {
        const double Play=Score(Use::Toss,.19+(Person ? .13 : 0.),Risk*(.7-M.Model.Risk*.45+M.Fear*.2));
        if (Play>Best && ThrowSite(C,*Village,X.Landing))
        {
            X.Use=Use::Toss;
            Best=Play;
        }
    }
    const auto Carry=O.Supply() ? Use::Deliver : Use::Bring;
    const double Priority=O.Supply() ? .34+.55*Need+C.Lessons.Mentor.DeliveryBias(Food,Need) : Home>3900. ? .76 : .07;
    const bool Allowed=O.Supply() ? Town && Town->Known() && (Food ? Town->FoodSpace : Town->WoodSpace)>0 :
        !Person && Home>1050.;
    TArray<FVector> Path;
    const double CarryScore=Allowed ? Score(Carry,Priority,FVector::Dist2D(C.Feet,O.Supply() ? Town->Point : C.Home)/48000.) : -1.e9;
    if (CarryScore>Best && Destination(C,O.Supply() ? Town->Point : C.Home,O.Supply(),X.Destination,Path))
    {
        X.Use=Carry;
        Best=CarryScore;
        X.Deadline=C.Time+9.+FVector::Dist2D(C.Feet,X.Destination)/320.;
        C.Path=MoveTemp(Path);
        C.Waypoint=0;
        Begin(C,Grip::Carry);
    }
    else if (X.Use==Use::Toss)
    {
        G.Target=X.Landing;
        Begin(C,Grip::Toss);
    }
    else
    {
        X.Landing=PutDown(C,O.Point-C.Feet);
        G.Target=X.Landing+FVector(0,0,G.Radius);
        Begin(C,Grip::Place);
    }
    M.Decide(O.Kind,X.Use,X.Context,O.Index,O.Point,C.Time,MakeCause(X.Use),Best);
    const double Doubt=M.Uncertainty+.65*M.Fear-.6*M.Model.Independence-.28*M.Model.Risk;
    X.Waiting=C.Time>X.AskAgain && X.Use==Use::Toss && (Person || (Doubt>1.12 && C.Perception.HandSeen));
    if (X.Waiting)
    {
        X.WaitUntil=C.Time+(Person ? 2.25 : 1.);
        X.AskAgain=C.Time+18.;
        M.LastUse=X.Use;
        M.LastKind=O.Kind;
        M.LastContext=X.Context;
        M.RateUntil=X.WaitUntil;
        M.LastAt=C.Time;
        CalfSound(0);
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_OBJECT choose kind=%d use=%d prior=%d score=%.2f"),
        int32(O.Kind),int32(X.Use),C.Experience.Habit(O.Kind,X.Use).Attempts,Best);
}

void AEdenCamera::CancelExperiment()
{
    if (!Calf || !Calf->Experiment.Active()) return;
    auto& C=*Calf;
    auto& X=C.Experiment;
    // The player gets the route immediately. Release the real cargo once,
    // before any player command can replace this autonomous path.
    if (C.Objects.Holding()) C.Objects.Interrupt(*this);
    C.Experience.Cancel(TEXT("object-interrupt"));
    X.Waiting=false;
    C.Path.Reset();
    C.Waypoint=0;
    X.RecentPoint=X.Goal.Point;
    X.RecentItem=EdenExperiment::RetryKey(X.Goal);
    X.RetryAt=C.Time+(X.Goal.Supply() ? 18. : 10.);
    X.NextScan=C.Time+4.;
    X.Goal={};
    X.Use=ECalfUse::Count;
    C.Grasp={};
    C.Mind.Stop(C,1.5);
}

bool AEdenCamera::TickExperiment(bool Busy)
{
    using namespace EdenExperiment;
    auto& C=*Calf;
    auto& X=C.Experiment;
    auto& G=C.Grasp;
    if (Busy || C.Attached || C.Resting || C.Fatigue>=C.TiredThreshold || C.ShowHint>0. ||
        C.Input!=FEdenCalf::EInput::Idle || C.Lessons.Focusing(C.Time))
    {
        CancelExperiment();
        return false;
    }
    if (!X.Active() && !ConsiderObjects()) return false;
    if (!G.Active() && C.Time>=X.NextCheck)
    {
        X.NextCheck=C.Time+.25;
        const FVector Point=X.Goal.Point;
        if (!C.Objects.Locate(*this,X.Goal) ||
            C.Lessons.WantsToCast(C,*Village,*Island))
        {
            CancelExperiment();
            return false;
        }
        if (FVector::Dist2D(Point,X.Goal.Point)>40.)
        {
            TArray<FVector> Route;
            if (C.Time-X.LastSwap<.45 || !Approach(C,*Island,X.Goal,X.Destination,Route))
            { CancelExperiment(); return false; }
            X.LastSwap=C.Time;
            C.Path=MoveTemp(Route);
            C.Waypoint=0;
            C.Experience.Note(TEXT("replan=moved-in-sight"));
        }
    }
    if (X.Waiting)
    {
        X.Started=C.Time;
        X.Waiting=C.Time<X.WaitUntil;
        if (X.Waiting) return true;
    }
    if (!G.Active() || G.Phase==Grip::Carry)
    {
        if (C.Time>X.Deadline || (!C.Path.IsValidIndex(C.Waypoint) && FVector::Dist2D(C.Feet,X.Destination)>25.))
        {
            CancelExperiment();
            return false;
        }
        if (!C.Path.IsValidIndex(C.Waypoint))
        {
            if (!G.Active())
            {
                if (!C.Objects.Locate(*this,X.Goal) || !ClearGrip(C,*Island,X.Goal,C.Feet))
                {
                    CancelExperiment();
                    return false;
                }
                G.Radius=X.Goal.Radius;
                G.Target=X.Goal.Point;
                Begin(C,Grip::Reach);
            }
            else
            {
                const bool Store=X.Use==Use::Deliver;
                const auto* Town=C.Perception.Store(X.Town);
                if (Store && (!Town || !Town->Known())) { CancelExperiment(); return false; }
                const FVector Direction=(Store ? Town->Point : C.Home)-C.Feet;
                X.Landing=Store ? C.Feet+Direction.GetSafeNormal2D()*235. : PutDown(C,Direction);
                X.Landing.Z=C.Lead->Nav.Ground(X.Landing);
                G.Target=X.Landing+FVector(0,0,G.Radius);
                Begin(C,Grip::Place);
            }
        }
    }
    C.Mind.Interest=G.Active() ? (G.Phase==Grip::Carry ? X.Destination : G.Target) : X.Goal.Point;
    C.Mind.InterestUntil=C.Time+.3;
    C.Mind.Excitement=.9;
    if (G.Active()) G.Alpha=FMath::Clamp((C.Time-X.Started)/Duration(G.Phase,G.Throwing),0.,1.);
    return true;
}

void AEdenCamera::AdvanceExperiment()
{
    using namespace EdenExperiment;
    auto& C=*Calf;
    auto& X=C.Experiment;
    auto& G=C.Grasp;
    if (!G.Active()) return;
    if (C.Objects.Holding())
    {
        const double Roll=G.Inspect*FMath::Sin(G.Alpha*2.*UE_DOUBLE_PI);
        C.Objects.Move(*this,G.Center,FRotator(-9.*G.Inspect,C.Yaw+Roll*32.,Roll*18.));
    }
    if (G.Alpha<1.) return;
    if (G.Phase==Grip::Reach)
    {
        if (!C.Objects.Pick(*this,X.Goal)) { CancelExperiment(); return; }
        // Bind feedback to the actual pickup, with the people and supplies
        // now in reach, rather than to what was visible before the run.
        C.Lessons.CloseRating();
        C.MealTime=-100.;
        X.Context=FCalfExperience::Features(X.Goal.Kind,X.Goal.Radius,X.Goal.Point,C,*Village);
        C.Experience.Record(X.Goal.Kind,Use::Pick,X.Context,true,C.Time);
        Begin(C,Grip::Lift);
        UE_LOG(LogTemp,Display,TEXT("EDEN_OBJECT pick kind=%d index=%d units=%d reach=%.0f"),
            int32(X.Goal.Kind),X.Goal.Index,C.Objects.Held.Count,FVector::Dist2D(C.Feet,X.Goal.Point));
    }
    else if (G.Phase==Grip::Lift) Begin(C,Grip::Inspect);
    else if (G.Phase==Grip::Inspect) ChooseObjectUse();
    else if (G.Phase==Grip::Place || G.Phase==Grip::Toss)
    {
        const bool Store=X.Use==Use::Deliver;
        const auto* Town=C.Perception.Store(X.Town);
        const bool Valid=Store && Town && Town->Known();
        const bool Released=C.Objects.Drop(*this,Valid ? Town->Point : X.Landing,X.Use==Use::Toss,Valid,X.Town);
        const bool Success=Released && (!Store || Valid);
        if (Store)
        {
            C.Lessons.Mentor.Practice(ECalfMeans::Carry,Success);
            if (Success) { C.Planner.Advance(C,FCalfPlanner::EStep::Supply); X.Wanted=Kind::None; X.WantedUntil=0.; }
            else C.Experience.Note(TEXT("transfer=refused-reconsider"));
        }
        C.Experience.Record(X.Goal.Kind,X.Use,X.Context,Success,C.Time);
        if (!Success) C.Experience.Forget();
        C.Lead->Nav.Refresh(*Island,&C.Feet);
        Begin(C,Grip::Recover);
        UE_LOG(LogTemp,Display,TEXT("EDEN_OBJECT release kind=%d use=%d success=%d"),
            int32(X.Goal.Kind),int32(X.Use),Success);
    }
    else if (G.Phase==Grip::Recover)
    {
        const FVector Point=X.Landing;
        const bool Thrown=X.Use==Use::Toss;
        CancelExperiment();
        C.Mind.Interest=Point;
        C.Mind.InterestUntil=C.Time+1.5;
        C.Mind.Excitement=Thrown ? 1. : .45;
    }
}

const TCHAR* FCalfExperiment::State(const FEdenCalf& C) const
{
    using Phase=ECalfGrip;
    const auto P=C.Grasp.Phase;
    if (Waiting) return TEXT("Waha się i szuka wzroku");
    if (P==Phase::None && Goal.Kind==ECalfObject::Person) return TEXT("Podchodzi do mieszkańca");
    if (P==Phase::None) return Goal.Supply() ? TEXT("Biegnie po zapasy") :
        Goal.Kind==ECalfObject::Rock ? TEXT("Biegnie do kamienia") : TEXT("Biegnie po zabawkę");
    if (P==Phase::Reach || P==Phase::Lift) return TEXT("Podnosi przedmiot");
    if (P==Phase::Inspect) return TEXT("Ogląda znalezisko");
    if (P==Phase::Toss) return TEXT("Bierze zamach");
    if (P==Phase::Recover) return TEXT("Patrzy na efekt");
    if (Use==ECalfUse::Deliver) return TEXT("Dostarcza zapasy");
    if (P==Phase::Carry) return TEXT("Niesie do domu");
    return TEXT("Odkłada przedmiot");
}
