#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "Components/InstancedStaticMeshComponent.h"

bool FVillageSimulation::Validate(const AEdenIsland& Island) const
{
    using Task=EVillageTask;
    using State=EVillageState;
    using Resource=EVillageResource;
    auto Fail=[&](const TCHAR* Reason,int32 Id)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_VILLAGE_INVARIANT t=%.1f id=%d %s"),Time,Id,Reason);
        return false;
    };
    // Reconstruct ledgers from individuals and sites without using the
    // simulation's counters as input. A claim belongs to a site OR a carrier.
    struct FLedger
    {
        int32 People=0,Beds=0,Babies=0,Meals=0,MealBudget=0,Food=0,Wood=0;
        int32 Working[VillageTaskCount]={};
    };
    TArray<FLedger> Totals;
    Totals.SetNum(Towns.Num());
    TArray<int32> Residents,Expected;
    Residents.Init(0,Homes.Num());
    Expected.Init(0,Homes.Num());
    int32 Dead=0,Assigned=0,Chanting=0;
    if (Held!=-1 && (!People.IsValidIndex(Held) || !People[Held].bHeld)) return Fail(TEXT("invalid held person"),Held);
    if (CalfHeld!=-1 && (!People.IsValidIndex(CalfHeld) || !People[CalfHeld].bHeld || CalfHeld==Held))
        return Fail(TEXT("invalid calf passenger"),CalfHeld);
    for (int32 I=0;I<People.Num();++I)
    {
        const auto& P=People[I];
        if (P.Id!=I || !Towns.IsValidIndex(P.Town) || !Homes.IsValidIndex(P.Home) || Homes[P.Home].Town!=P.Town)
            return Fail(TEXT("invalid resident ID or household"),I);
        if (!P.bAlive)
        {
            ++Dead;
            if (P.Site!=-1 || P.Slot!=-1 || P.bMeal || P.bSiteMeal || P.Amount || P.bHeld || P.Due>0 || P.bWorshipper || P.bPraying)
                return Fail(TEXT("dead resident retains a claim"),I);
            continue;
        }
        auto& Sum=Totals[P.Town];
        const auto& T=Towns[P.Town];
        ++Sum.People;
        Sum.MealBudget+=T.Meal(P);
        ++Residents[P.Home];
        if (P.Age<0 || !FMath::IsFinite(P.Age) || Stage(P.Age)!=P.Life ||
            P.Position.ContainsNaN() || P.Goal.ContainsNaN() || P.Previous.ContainsNaN())
            return Fail(TEXT("invalid age, stage or coordinates"),I);
        if (P.Life==EVillageLife::Child && (!People.IsValidIndex(P.Mother) || !People.IsValidIndex(P.Father) ||
            P.Mother==P.Father || P.Site>=0 || P.Amount || P.Task==Task::Family))
            return Fail(TEXT("child without guardians or performing adult task"),I);
        if (P.Partner!=-1 && (!People.IsValidIndex(P.Partner) || !People[P.Partner].bAlive ||
            People[P.Partner].Partner!=I || P.Partner==I || People[P.Partner].Town!=P.Town))
            return Fail(TEXT("invalid partnership"),I);
        if (P.Due>0)
        {
            if (!P.bFemale || P.Partner<0 || !Homes.IsValidIndex(P.FamilyHome) || Homes[P.FamilyHome].Town!=P.Town)
                return Fail(TEXT("birth without a reserved home or partner"),I);
            ++Expected[P.FamilyHome];
            ++Sum.Babies;
        }
        if (P.Task==Task::Family && (!People.IsValidIndex(P.FriendId) || People[P.FriendId].FriendId!=I ||
            People[P.FriendId].Task!=Task::Family || !Homes.IsValidIndex(P.FamilyHome)))
            return Fail(TEXT("orphaned family meeting"),I);
        if (P.bHeld!=(Held==I || CalfHeld==I) || P.bHeld!=(P.State==State::Held) ||
            (P.bHeld && (P.Site>=0 || P.Slot>=0 || P.bMeal || P.bSiteMeal))) return Fail(TEXT("invalid hand state"),I);
        if (P.bWorshipper)
        {
            if (P.Town!=TempleTown || P.Life!=EVillageLife::Adult || P.Due>0)
                return Fail(TEXT("invalid worshipper"),I);
            ++Assigned;
        }
        if (P.Task==Task::Pray && (!P.bWorshipper || P.Amount || P.bHeld ||
            (P.State!=State::Moving && P.State!=State::Working)))
            return Fail(TEXT("invalid prayer assignment"),I);
        if (P.bPraying!=(P.Task==Task::Pray && P.State==State::Working))
            return Fail(TEXT("incorrect prayer state"),I);
        if (P.bPraying)
        {
            const double Distance=FVector::Dist2D(P.Position,WorshipCenter);
            if (FMath::Abs(Distance-PrayerRadius)>PrayerTolerance+2. || FVector::Dist2D(P.Goal,P.Position)>2.)
                return Fail(TEXT("chant outside prayer circle"),I);
            ++Chanting;
        }
        if (P.State==State::Moving)
        {
            if (!P.Path.IsValidIndex(P.Waypoint) || !P.Path.Last().Equals(P.Goal,1.) ||
                P.Stuck>15 || Time-P.Started>900 || P.Task==Task::Idle)
                return Fail(TEXT("missing or stalled route"),I);
            for (const FVector& Point:P.Path)
                if (Point.ContainsNaN()) return Fail(TEXT("invalid waypoint"),I);
        }
        else if (P.State==State::Idle && (P.Task!=Task::Idle || !FMath::IsFinite(P.DecideAt) ||
            Time-P.DecideAt>5 || P.DecideAt-Time>60))
            return Fail(TEXT("idle decision stalled"),I);
        else if (!P.bHeld && !P.bPraying && P.State!=State::Idle && (!(P.Remaining>0) || Time-P.Started>900))
            return Fail(TEXT("task timer stalled"),I);
        if (int32(P.Task)>=int32(UE_ARRAY_COUNT(Sum.Working))) return Fail(TEXT("unknown task"),I);
        ++Sum.Working[int32(P.Task)];
        const bool Source=P.Task==Task::Chop || P.Task==Task::Harvest || P.Task==Task::Fish;
        if (Source!=(P.Site!=-1) || (Source && (!Sites.IsValidIndex(P.Site) ||
            Sites[P.Site].Owner!=I || Sites[P.Site].Task!=P.Task || Sites[P.Site].Town!=P.Town || P.Amount)))
            return Fail(TEXT("invalid work reservation"),I);
        if (P.bSiteMeal && (!P.bWorshipper || P.bMeal || P.Task!=Task::Eat || !IsWorshipSite(P.Goal)))
            return Fail(TEXT("invalid worship meal"),I);
        if ((P.Task==Task::Deliver || P.bMeal)!=(P.Slot!=-1) ||
            (P.Slot!=-1 && (!T.Owners.IsValidIndex(P.Slot) || T.Owners[P.Slot]!=I)) ||
            (P.bMeal || P.bSiteMeal)!=(P.Task==Task::Eat)) return Fail(TEXT("orphaned storage reservation"),I);
        if (P.bMeal) Sum.Meals+=T.Meal(P);
        if (P.Amount<0 || (P.Amount==0)!=(P.Cargo==Resource::None) ||
            (P.bCatch && P.Cargo!=Resource::Food) || (P.Task==Task::Deliver && !P.Amount))
            return Fail(TEXT("invalid load"),I);
        (P.Cargo==Resource::Wood ? Sum.Wood : Sum.Food)+=P.Amount;
    }
    if (Assigned!=PrayerTarget || Assigned>Magic.MaxDancers || Praying!=Chanting ||
        WorshipPercent<0 || WorshipPercent>100 || WorshipMeals<0)
        return Fail(TEXT("prayer count mismatch"),Assigned);
    if (Dead!=Deaths || Births<0 || Births>People.Num()) return Fail(TEXT("population ledger mismatch"),Dead);
    // At this point Food and Wood contain only physical cargo. A reservation
    // for a future harvest must not hide a lost or duplicated delivery.
    for (int32 I=0;I<Towns.Num();++I)
    {
        const auto& T=Towns[I];
        if (T.CollectedFood!=T.Farmed+T.Fished+Totals[I].Food ||
            T.CollectedWood!=T.Chopped+Totals[I].Wood)
            return Fail(TEXT("collected goods do not match deliveries plus cargo"),I);
    }
    for (int32 I=0;I<Homes.Num();++I)
    {
        const auto& H=Homes[I];
        if (!Towns.IsValidIndex(H.Town) || Residents[I]!=H.Residents || Expected[I]!=H.Expected ||
            H.Residents+H.Expected>H.Capacity) return Fail(TEXT("invalid housing occupancy"),I);
        Totals[H.Town].Beds+=H.Capacity;
    }
    for (int32 I=0;I<Sites.Num();++I)
    {
        const auto& S=Sites[I];
        if (!Towns.IsValidIndex(S.Town) || !(S.Growth>=0 && S.Growth<=1) || S.Point.ContainsNaN())
            return Fail(TEXT("invalid work site"),I);
        const int32 Carry=S.Task==Task::Chop ? Rules.WoodLoad : Rules.FoodLoad;
        if (S.Stock<0 || S.Stock>S.FullStock || S.Yield!=FMath::Min(S.Stock,Carry) ||
            (S.Growth>=1)!=(S.Stock>0)) return Fail(TEXT("site stock or carry limit mismatch"),I);
        if (S.Owner!=-1)
        {
            if (!People.IsValidIndex(S.Owner) || People[S.Owner].Site!=I || !People[S.Owner].bAlive ||
                S.bRemoved || S.Growth<1 || S.Yield<=0) return Fail(TEXT("stale site reservation"),I);
            auto& Sum=Totals[S.Town];
            (S.Task==Task::Chop ? Sum.Wood : Sum.Food)+=S.Yield;
        }
        if (S.Task!=Task::Chop) continue;
        const int32* Site=TreeSites.Find(S.Item);
        if (!Island.Items.IsValidIndex(S.Item) || !Site || *Site!=I) return Fail(TEXT("missing tree target"),I);
        const auto& Tree=Island.Items[S.Item];
        FTransform Pose;
        if (!Tree.bTree || !Tree.Group.IsValid() || !Tree.Group->GetInstanceTransform(Tree.Index,Pose) ||
            Tree.bHarvested!=Pose.GetScale3D().IsNearlyZero()) return Fail(TEXT("tree mesh mismatch"),S.Item);
        if ((Tree.bHarvested && (!S.bRemoved || S.Growth>=1 || Tree.bUprooted)) ||
            (!Tree.bHarvested && S.Growth<1) || (Tree.bUprooted && S.Owner!=-1))
            return Fail(TEXT("tree availability mismatch"),S.Item);
    }
    for (int32 I=0;I<Towns.Num();++I)
    {
        const auto& T=Towns[I];
        const auto& Sum=Totals[I];
        if (T.Population!=Sum.People || T.MealBudget!=Sum.MealBudget || T.Capacity!=Sum.Beds || T.Expected!=Sum.Babies ||
            T.Population+T.Expected>T.Capacity) return Fail(TEXT("incorrect town census"),I);
        if (T.Food<T.Meals || T.Wood<0 || T.Food+Sum.Food>T.MaxFood || T.PendingTimber<0 || T.Wood+T.IncomingWood>T.MaxWood ||
            T.IncomingFood!=Sum.Food || T.IncomingWood!=Sum.Wood+T.PendingTimber || T.Meals!=Sum.Meals)
            return Fail(TEXT("stock capacity or incoming claims mismatch"),I);
        if (T.Food!=T.InitialFood+T.Farmed+T.Fished-T.Consumed+T.HandFoodDelta ||
            T.Wood!=T.InitialWood+T.Chopped+T.Gifted+T.HandWoodDelta)
            return Fail(TEXT("storage balance mismatch"),I);
        if (T.Docks.Num()!=T.Owners.Num() || !Island.Items.IsValidIndex(T.StorageItem))
            return Fail(TEXT("invalid storage"),I);
        for (int32 K=0;K<T.Owners.Num();++K)
        {
            const int32 Id=T.Owners[K];
            if (Id!=-1 && (!People.IsValidIndex(Id) || People[Id].Slot!=K || People[Id].Town!=I))
                return Fail(TEXT("stale dock reservation"),Id);
        }
        for (int32 K=1;K<int32(UE_ARRAY_COUNT(Sum.Working));++K)
            if (Sum.Working[K]!=T.Working[K]) return Fail(TEXT("incorrect worker count"),K);
    }
    return true;
}
