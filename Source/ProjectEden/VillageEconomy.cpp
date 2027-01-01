#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

float FVillageTown::FoodNeed() const
{
    const float Target=MealBudget*FoodFactor;
    if (Target<=0) return 0.f;
    // The first pass counts physical cargo. The second includes pending trips,
    // using the actual size of each reservation, including partial harvests.
    const int32 Carry=CollectedFood-Farmed-Fished;
    const float Shortfall=FMath::Max(0.f,1.f-(Food+Carry+.0001f)/(Target+.0001f));
    const float Pending=FMath::Max(0.f,1.f-(Food+IncomingFood+.0001f)/(Target+.0001f));
    return Shortfall*Pending;
}

float FVillageTown::WoodNeed() const
{
    // Stock component only. Building projects and disciple bonuses are separate.
    const int32 Carry=CollectedWood-Chopped;
    const float Low=FMath::Max(0.f,1.f-(Wood+Carry)/WoodLow);
    const float High=FMath::Max(0.f,1.f-(Wood+Carry)/WoodHigh);
    const float Pending=FMath::Max(0.f,1.f-(Wood+IncomingWood)/WoodHigh);
    return Low*High*Pending;
}

int32 FVillageRules::Timber(const FSceneItem& Item) const
{
    // The mesh slot is sparse. The Tree_N key preserves CREATE_NEW_TREE's type.
    int32 Type=-1;
    if (!Item.bTree || !Item.ModelName.StartsWith(TEXT("Tree_")) ||
        !LexTryParseString(Type,*Item.ModelName+5) || Type<0 || Type>=int32(UE_ARRAY_COUNT(TreeWood))) return 0;
    return FMath::FloorToInt32(TreeWood[Type]*Item.Original.GetScale3D().Z);
}

int32 FVillageSimulation::Dock(const FVillager& P) const
{
    const auto& T=Towns[P.Town];
    double Best=MAX_dbl;
    int32 Slot=-1;
    for (int32 I=0;I<T.Docks.Num();++I)
    {
        if (T.Owners[I]>=0 || !Nav.Walkable(T.Docks[I]) || P.Avoid.FindRef(-2-I)>Time) continue;
        const double D=FVector::DistSquared2D(T.Docks[I],P.Position);
        if (D<Best) { Best=D; Slot=I; }
    }
    return Slot;
}

void FVillageSimulation::SetTree(AEdenIsland& Island,int32 Item,bool Removed)
{
    auto& Scene=Island.Items[Item];
    auto Pose=Scene.Original;
    Scene.bHarvested=Removed;
    Scene.bUprooted=false;
    if (Removed) Pose.SetScale3D(FVector::ZeroVector);
    Scene.Group->UpdateInstanceTransform(Scene.Index,Pose,false,true,true);
    Scene.Bounds=Scene.Group->GetStaticMesh()->GetBoundingBox().TransformBy(Pose.ToMatrixWithScale());
}

void FVillageSimulation::LoseTree(int32 Item)
{
    if (const int32* Index=TreeSites.Find(Item))
    {
        auto& S=Sites[*Index];
        if (S.Owner>=0) { Cancel(People[S.Owner]); ++Blocked; }
        S.bRemoved=true;
    }
}

int32 FVillageSimulation::TakeCrop(int32 Site)
{
    if (!Sites.IsValidIndex(Site)) return 0;
    auto& S=Sites[Site];
    if (S.Task!=EVillageTask::Harvest || S.bRemoved || S.Growth<1 || S.Yield<=0) return 0;
    // Cancel releases both the plot and its incoming storage reservation.
    if (S.Owner>=0) Cancel(People[S.Owner]);
    const int32 Grain=S.HandYield();
    S.Stock=S.Yield=0;
    S.Growth=0;
    return Grain;
}

int32 FVillageSimulation::TakeStock(int32 Town,EVillageResource Kind,int32 Count)
{
    if (!Towns.IsValidIndex(Town) || Count<=0) return 0;
    auto& T=Towns[Town];
    const bool Food=Kind==EVillageResource::Food;
    if (!Food && Kind!=EVillageResource::Wood) return 0;
    const int32 Taken=FMath::Clamp(Food ? T.Food-T.Meals : T.Wood,0,Count);
    (Food ? T.Food : T.Wood)-=Taken;
    (Food ? T.HandFoodDelta : T.HandWoodDelta)-=Taken;
    return Taken;
}

int32 FVillageSimulation::PutStock(int32 Town,EVillageResource Kind,int32 Count)
{
    if (!Towns.IsValidIndex(Town) || Count<=0) return 0;
    auto& T=Towns[Town];
    const bool Food=Kind==EVillageResource::Food;
    if (!Food && Kind!=EVillageResource::Wood) return 0;
    const int32 Space=Food ? T.MaxFood-T.Food-T.IncomingFood : T.MaxWood-T.Wood-T.IncomingWood;
    const int32 Accepted=FMath::Clamp(Space,0,Count);
    (Food ? T.Food : T.Wood)+=Accepted;
    (Food ? T.HandFoodDelta : T.HandWoodDelta)+=Accepted;
    if (Accepted>0) T.LastDelivery=Time;
    return Accepted;
}

int32 FVillageSimulation::StorageAt(FVector Point) const
{
    return Towns.IndexOfByPredicate([&](const auto& T){return FVector::Dist2D(T.Store,Point)<1580.;});
}

int32 FVillageSimulation::OfferTree(AEdenIsland& Island,int32 Item,int32 Town)
{
    if (!Towns.IsValidIndex(Town) || !Island.Items.IsValidIndex(Item)) return 0;
    auto& Scene=Island.Items[Item];
    if (!Scene.bTree || !Scene.bUprooted || Scene.bHarvested) return 0;
    auto& T=Towns[Town];
    const int32* Index=TreeSites.Find(Item);
    const int32 Value=Index ? Sites[*Index].Stock : Rules.Timber(Scene);
    if (Value<=0) return 0;
    if (T.Wood+T.IncomingWood+Value>T.MaxWood)
    {
        Report(TEXT("Brak miejsca na całe drzewo"));
        return 0;
    }
    if (!Index)
    {
        FVillageSite Extra;
        Extra.Item=Item;
        Extra.Source=Scene.Original.GetLocation();
        Extra.Task=EVillageTask::Chop;
        Extra.Town=Town;
        Extra.FullStock=Value;
        TreeSites.Add(Item,Sites.Add(Extra));
    }
    LoseTree(Item);
    auto& Site=Sites[TreeSites[Item]];
    Site.Growth=0;
    Site.Yield=Site.Stock=0;
    SetTree(Island,Item,true);
    // Reserve room while the trunk is being processed. No spendable wood yet.
    T.IncomingWood+=Value;
    T.PendingTimber+=Value;
    return Value;
}

void FVillageSimulation::Resources(AEdenIsland& Island,int32 HandTree)
{
    for (auto& S:Sites)
    {
        if (S.Item>=0)
        {
            const auto& Scene=Island.Items[S.Item];
            if (S.Item==HandTree || Scene.bUprooted)
            {
                if (!S.bRemoved) LoseTree(S.Item);
                continue;
            }
            if (S.Growth>=1) { S.bRemoved=false; continue; }
        }
        if (S.Growth>=1) continue;
        const float Duration=S.Item>=0 ? 360.f : S.Task==EVillageTask::Harvest ? Rules.CropSeconds : 48.f;
        S.Growth=FMath::Min(1.f,S.Growth+.1f/Duration);
        if (S.Growth<1) continue;
        S.Stock=S.FullStock;
        S.Yield=FMath::Min(S.Stock,S.Item>=0 ? Rules.WoodLoad : Rules.FoodLoad);
        if (S.Item>=0)
        {
            SetTree(Island,S.Item,false);
            S.bRemoved=false;
        }
    }
}

void FVillageSimulation::Arrive(FVillager& P)
{
    P.Speed=0;
    P.State=EVillageState::Working;
    if (P.Site>=0) P.Yaw=(Sites[P.Site].Source-P.Position).Rotation().Yaw;
    switch (P.Task)
    {
    case EVillageTask::Deliver: P.State=EVillageState::Putdown; P.Remaining=.85f; break;
    case EVillageTask::Family: P.Remaining=1000.f; break;
    case EVillageTask::Chop: P.Remaining=6.f; break;
    case EVillageTask::Harvest: P.Remaining=4.f; break;
    case EVillageTask::Fish: P.Remaining=9.f; break;
    case EVillageTask::Sleep: P.Remaining=Rules.SleepSeconds; break;
    case EVillageTask::Rest: P.Remaining=8.f; break;
    case EVillageTask::Eat: P.Remaining=3.f; break;
    case EVillageTask::Social:
    case EVillageTask::Care:
        if (People.IsValidIndex(P.FriendId)) P.Yaw=(People[P.FriendId].Position-P.Position).Rotation().Yaw;
        P.Remaining=4.f;
        break;
    default: P.Remaining=Random.FRandRange(1.5f,4.5f); break;
    }
}

void FVillageSimulation::Finish(FVillager& P)
{
    auto& T=Towns[P.Town];
    if (P.Site>=0)
    {
        auto& S=Sites[P.Site];
        if (S.bRemoved || S.Growth<1 || S.Owner!=P.Id) { Cancel(P); return; }
        if (P.State!=EVillageState::Pickup)
        {
            P.State=EVillageState::Pickup;
            P.Remaining=.75f;
            return;
        }
        P.Cargo=S.Task==EVillageTask::Chop ? EVillageResource::Wood : EVillageResource::Food;
        P.Amount=S.Yield;
        (P.Cargo==EVillageResource::Wood ? T.CollectedWood : T.CollectedFood)+=P.Amount;
        P.bCatch=S.Task==EVillageTask::Fish;
        // A trip takes one load. The balance remains available on the same site.
        S.Stock-=P.Amount;
        S.Yield=FMath::Min(S.Stock,S.Item>=0 ? Rules.WoodLoad : Rules.FoodLoad);
        if (!S.Stock)
        {
            S.Growth=0;
            S.bRemoved=S.Item>=0;
        }
        S.Owner=-1;
        P.Site=-1; // The incoming reservation follows the carrier.
        Cancel(P,.1f);
        return;
    }
    switch (P.Task)
    {
    case EVillageTask::Deliver:
        if (P.Cargo==EVillageResource::Wood)
        {
            T.Wood+=P.Amount;
            T.IncomingWood-=P.Amount;
            T.Chopped+=P.Amount;
        }
        else
        {
            T.Food+=P.Amount;
            T.IncomingFood-=P.Amount;
            (P.bCatch ? T.Fished : T.Farmed)+=P.Amount;
        }
        T.LastDelivery=Time;
        P.Amount=0;
        P.Cargo=EVillageResource::None;
        P.bCatch=false;
        break;
    case EVillageTask::Eat:
        if (P.bMeal)
        {
            const int32 Eaten=T.Appetite(P);
            T.Food-=Eaten;
            T.Consumed+=Eaten;
            P.Hunger=0;
        }
        break;
    case EVillageTask::Sleep: P.Energy=1.f; break;
    case EVillageTask::Rest: P.Energy=FMath::Min(1.f,P.Energy+.49f); break;
    case EVillageTask::Social:
    case EVillageTask::Care: P.Happiness=FMath::Min(1.f,P.Happiness+.28f); break;
    default: break;
    }
    Cancel(P,Random.FRandRange(.45f,2.4f));
}
