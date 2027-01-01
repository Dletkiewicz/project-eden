#include "CalfPlanner.h"
#include "EdenCalf.h"
#include "CalfLead.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"

bool FCalfPlanner::Search(bool Source,bool KnowsMake,bool Store,int32 Limit,FString& States)
{
    using E=EStep;
    enum : uint8 { Loose=1, CanCast=2, Near=4, Held=8, Fed=16, Delivered=32, Receiver=64 };
    struct FOp { E Op; uint8 Needs,Remove,Add; int32 Cost; };
    // These are preconditions and effects, not recipes. No action gets
    // credit merely for changing a predicted bit during a search.
    constexpr FOp Operators[]={
        {E::Bite,Near|Loose,Loose,Fed,1}, {E::Supply,Held|Receiver,Held,Delivered,3},
        {E::Collect,Near|Loose,Loose,Held,2}, {E::Make,CanCast,CanCast,Loose,4},
        {E::Approach,Loose,0,Near,2}};
    struct FNode { uint8 State; int32 Parent,Cost,Depth; E Action; bool Closed=false; };
    TArray<FNode,TInlineAllocator<24>> Nodes;
    const uint8 Goal=Store ? Delivered : Fed;
    const uint8 Initial=(Source ? Loose : 0)|(KnowsMake ? CanCast : 0)|(Store ? Receiver : 0);
    Nodes.Add(FNode{Initial,-1,0,0,E::Count});
    Steps.Reset();
    Cursor=0;
    States.Reset();
    if (!Enabled) return false;
    const double Begin=FPlatformTime::Seconds();
    ++Searches;
    for (int32 I=0;I<FMath::Min(Limit,18);++I)
    {
        if (FPlatformTime::Seconds()-Begin>.00045) break;
        int32 Pick=INDEX_NONE;
        for (int32 J=0;J<Nodes.Num();++J)
            if (!Nodes[J].Closed && (Pick<0 || Nodes[J].Cost<Nodes[Pick].Cost)) Pick=J;
        if (Pick<0) break;
        Nodes[Pick].Closed=true;
        const FNode N=Nodes[Pick];
        ++Expanded;
        States+=FString::Printf(TEXT(" %02x"),N.State);
        if (N.State&Goal)
        {
            for (int32 J=Pick;J>0;J=Nodes[J].Parent) Steps.Insert(Nodes[J].Action,0);
            break;
        }
        if (N.Depth>=5) continue;
        for (auto Op:Operators)
        {
            if ((Op.Needs&N.State)!=Op.Needs || (Op.Add&N.State)==Op.Add) continue;
            const uint8 NextState=(N.State&~Op.Remove)|Op.Add;
            const int32 Cost=N.Cost+Op.Cost;
            const int32 Seen=Nodes.IndexOfByPredicate([&](const FNode& A){return A.State==NextState;});
            FNode Child{NextState,Pick,Cost,N.Depth+1,Op.Op};
            if (Seen<0 && Nodes.Num()<24) Nodes.Add(Child);
            else if (Seen>=0 && !Nodes[Seen].Closed && Cost<Nodes[Seen].Cost) Nodes[Seen]=Child;
        }
    }
    Microseconds+=(FPlatformTime::Seconds()-Begin)*1.e6;
    return Active();
}

void FCalfPlanner::Abort(FEdenCalf& C,const TCHAR* Why)
{
    if (!Active()) return;
    C.Lessons.PlanPile=false;
    C.Experience.Note(FString::Printf(TEXT("goap=abort step=%d reason=%s"),int32(Current()),Why));
    Steps.Reset();
    ++Aborted;
    Next=C.Time+5.;
}

void FCalfPlanner::Advance(FEdenCalf& C,EStep Step)
{
    if (Current()!=Step) return;
    C.Experience.Note(FString::Printf(TEXT("goap=confirmed step=%d t=%.2f"),int32(Step),C.Time));
    ++Cursor;
    C.Lessons.PlanPile=false;
    Deadline=C.Time+16.;
    if (!Active()) { ++Completed; Next=C.Time+10.; }
}

bool FCalfPlanner::Tick(FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,bool Busy)
{
    using E=EStep;
    auto& M=C.Experience;
    const bool Interrupted=Busy || C.Attached || C.Resting || C.Input!=FEdenCalf::EInput::Idle;
    if (Active() && (Interrupted || C.Time>Deadline)) Abort(C,Interrupted ? TEXT("interrupted") : TEXT("timeout"));
    if (Interrupted) return false;
    if (Active() && Town>=0)
    {
        const auto* T=C.Perception.Store(Town);
        if (!T || !T->Known() || !T->FoodSpace || !T->FoodNeed) Abort(C,TEXT("recipient-changed"));
    }
    if (!Active())
    {
        if (!Enabled || C.Time<Next || C.Experiment.Active() || C.Time<C.Mind.EatingUntil ||
            C.Lessons.Focusing(C.Time) || C.Mind.Act==ECalfAct::Forage || C.Lessons.Casting!=EMiracle::None) return false;
        Next=C.Time+.5;
        Town=INDEX_NONE;
        if (C.Hunger<C.HungerThreshold)
        {
            for (const auto& T:C.Perception.Stores)
                if (T.Known() && T.FoodSpace>0 && T.FoodNeed>0. &&
                    C.Lessons.Mentor.DeliveryBias(true,T.FoodNeed)>.2) { Town=T.Index; break; }
            if (Town<0) return false;
        }
        TArray<FVector> Food;
        C.Perception.FoodPoints(Food);
        if (Food.ContainsByPredicate([&](FVector Point){return FVector::Dist2D(C.Feet,Point)<2900.;}) ||
            C.Perception.HandOffering || C.Lessons.WantsToCast(C,S,Island)) return false;
        if (!C.Lessons.CanMakePile(C,S,Island))
        {
            if (C.Time>=C.Experiment.AskAgain && C.Hunger>.64)
            {
                C.Experiment.AskAgain=C.Time+24.;
                C.NextMoo=C.Time;
                M.Note(TEXT("no-source=seek-help"));
            }
            return false;
        }
        const auto& Nav=C.Lead->Nav;
        bool Found=false;
        for (double Angle:{0.,35.,-35.,65.,-65.})
        {
            FVector P=C.Feet+FRotator(0,C.Yaw+Angle,0).Vector()*940.;
            if (!Nav.Project(P,Site,180.f) || !Nav.Clear(C.Feet,Site) || S.IsWorshipSite(Site) ||
                S.StorageAt(Site)>=0 || FVector::Dist2D(C.Home,Site)>3200.) continue;
            C.Lessons.PlanSite=Site;
            TGuardValue<bool> Check(C.Lessons.PlanPile,true);
            if (C.Lessons.CanMakePile(C,S,Island)) {Found=true; break;}
        }
        if (!Found) return false;
        FString States;
        const bool Solved=Search(false,true,Town>=0,Budget,States);
        FString Path;
        for (const E Op:Steps) Path+=FString::Printf(TEXT(" %d"),int32(Op));
        M.Note(FString::Printf(TEXT("goap=%s reject=no-known-pile,no-offer,no-direct-cast states=%s path=%s us=%.2f"),
            Solved ? TEXT("found") : TEXT("budget"),*States,*Path,Microseconds));
        Next=C.Time+6.;
        if (!Solved) return false;
        C.Mind.Stop(C,.1);
        StartMeal=C.Eaten;
        Deadline=C.Time+5.;
        C.Lessons.PlanPile=true;
        C.Mind.Interest=Site;
        C.Mind.InterestUntil=C.Time+1.;
    }
    // Use normal executors. A successful cast must be followed by actual
    // sight, a valid approach and finally a real bite or a committed transfer.
    if (Current()==E::Make)
    {
        if (!C.Lessons.CanMakePile(C,S,Island)) { Abort(C,TEXT("lost-cast-site")); return false; }
        return true;
    }
    if (Current()==E::Approach)
    {
        if (Town<0 && C.Mind.Act==ECalfAct::Forage && C.Time<C.Mind.EatingUntil) Advance(C,E::Approach);
        if (Town>=0 && C.Grasp.Phase==ECalfGrip::Reach) Advance(C,E::Approach);
    }
    if (Current()==E::Bite && C.Eaten>StartMeal) Advance(C,E::Bite);
    if (Current()==E::Collect && C.Objects.Held.Kind==ECalfObject::Food) Advance(C,E::Collect);
    return false;
}
