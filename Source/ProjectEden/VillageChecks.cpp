#include "VillageSimulation.h"
#include "EdenIsland.h"

bool FVillageSimulation::CheckScenarios(AEdenIsland& Island,bool Population)
{
    using Task=EVillageTask;
    using Life=EVillageLife;
    const TCHAR* Suite=Population ? TEXT("EDEN_POPULATION") : TEXT("EDEN_ECONOMY");
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("%s FAIL t=%.1f reason=%s births=%d grown=%d deaths=%d failures=%d"),
            Suite,Time,Reason,Births,AdultsGrown,Deaths,Failures);
        return false;
    };
    auto TickSecond=[&](int32 HandTree=-1)
    {
        Advance(Island,1.,HandTree);
        return Validate(Island);
    };
    if (Time!=0 || People.IsEmpty() || Towns.IsEmpty() || !Validate(Island)) return Fail(TEXT("invalid fixture"));
    // A cached detour from a prior search must never leak into a direct path.
    TArray<FVector> CheckPath;
    bool Detour=false;
    for (const auto& DockPoint:Towns[0].Docks)
    {
        if (Nav.Route(Towns[0].Docks[0],DockPoint,CheckPath) && CheckPath.Num()>1) { Detour=true; break; }
    }
    const FVector Local=Towns.Last().Docks[0];
    if (!Detour || !Nav.Route(Local,Local,CheckPath) || CheckPath.Num()!=1 || !CheckPath[0].Equals(Local,1.))
        return Fail(TEXT("reused detour on a direct path"));
    if (Population)
    {
        // A full house must not accept another family, even with ample food.
        TArray<int32> Beds;
        for (auto& H:Homes)
        {
            Beds.Add(H.Capacity);
            H.Capacity=H.Residents;
        }
        for (auto& T:Towns) T.Capacity=T.Population;
        for (auto& P:People)
            if (P.Life==Life::Adult && TryFamily(P)) return Fail(TEXT("family without beds"));
        if (!Validate(Island)) return Fail(TEXT("housing ledger"));
        for (int32 I=0;I<Homes.Num();++I)
        {
            auto& H=Homes[I];
            Towns[H.Town].Capacity+=Beds[I]-H.Capacity;
            H.Capacity=Beds[I];
        }
        // Exercise death with an actual reservation. Isolate the first second
        // so no other diner can take the same unloading slot before the check.
        for (auto& P:People) P.DecideAt=2.;
        const int32 Senior=People.IndexOfByPredicate([](const FVillager& P){return P.Life==Life::Adult;});
        if (Senior<0) return Fail(TEXT("missing adult"));
        auto& Elder=People[Senior];
        Elder.Age=Rules.DeathAge-.5f/Rules.YearSeconds;
        Elder.Life=Stage(Elder.Age);
        if (Elder.Life!=Life::Elder || !Start(Elder,Task::Eat,Elder.Position)) return Fail(TEXT("elder meal"));
        const int32 Slot=Elder.Slot,Residents=Homes[Elder.Home].Residents;
        if (!TickSecond() || Elder.bAlive || Deaths!=1 || Homes[Elder.Home].Residents!=Residents-1 ||
            Towns[Elder.Town].Owners[Slot]!=-1 || Towns[Elder.Town].Meals!=0) return Fail(TEXT("retained claim after death"));

        Rules.Gestation=8.f;
        bool Started=false;
        for (auto& P:People)
            if (TryFamily(P)) { Started=true; break; }
        if (!Started) return Fail(TEXT("no family after reopening homes"));
        const int32 Initial=People.Num();
        bool Pending=false;
        for (int32 I=0;I<300 && !Births;++I)
        {
            if (!TickSecond()) return Fail(TEXT("family ledger"));
            for (const auto& T:Towns) Pending|=T.Expected>0;
        }
        if (!Pending || !Births || People.Num()!=Initial+Births) return Fail(TEXT("no scheduled birth"));
        {
            const auto& Baby=People[Initial];
            if (Baby.Life!=Life::Child || Baby.Age!=0 || Baby.Job!=EVillageJob::General ||
                Baby.Name.IsEmpty() || !Baby.Position.Equals(Homes[Baby.Home].Door,1.)) return Fail(TEXT("invalid newborn"));
            const auto& Mother=People[Baby.Mother];
            const auto& Father=People[Baby.Father];
            auto Inherited=[](float Value,float A,float B,float Range=1.f)
            {
                return FMath::Abs(Value-.5f*(A+B))<=.0801f*Range;
            };
            if (!Mother.bFemale || Father.bFemale || Mother.Partner!=Father.Id || Mother.NextBirth<=Time ||
                Father.NextBirth<=Time || (Baby.Style!=Mother.Style && Baby.Style!=Father.Style) ||
                !Inherited(Baby.Height,Mother.Height,Father.Height,.28f) ||
                !Inherited(Baby.Build,Mother.Build,Father.Build,.4f) ||
                !Inherited(Baby.Hair,Mother.Hair,Father.Hair) || !Inherited(Baby.Skin,Mother.Skin,Father.Skin) ||
                !Inherited(Baby.Industry,Mother.Industry,Father.Industry) || !Inherited(Baby.Social,Mother.Social,Father.Social) ||
                !Inherited(Baby.Leisure,Mother.Leisure,Father.Leisure)) return Fail(TEXT("invalid inheritance or cooldown"));
        }
        // Accelerate the calendar, never the age of the subject alone.
        Rules.YearSeconds=2.f;
        const int32 Before=AdultsGrown;
        for (int32 I=0;I<FMath::CeilToInt(Rules.YearSeconds*Rules.AdultAge);++I)
            if (!TickSecond()) return Fail(TEXT("growth ledger"));
        if (AdultsGrown<=Before || People[Initial].Life!=Life::Adult || !People[Initial].bAlive)
            return Fail(TEXT("newborn did not grow up"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_POPULATION PASS fullHomes=1 pending=1 inheritance=1 newborn=%d births=%d grown=%d deaths=%d time=%.0f"),
            Initial,Births,AdultsGrown,Deaths,Time);
        return true;
    }

    auto& T=Towns[0];
    const int32 Worker=People.IndexOfByPredicate([](const FVillager& P){return P.Town==0 && P.Life==Life::Adult;});
    const int32 Field=Sites.IndexOfByPredicate([](const FVillageSite& S){return S.Town==0 && S.Task==Task::Harvest;});
    const int32 Tree=Sites.IndexOfByPredicate([](const FVillageSite& S){return S.Town==0 && S.Task==Task::Chop;});
    if (Worker<0 || Field<0 || Tree<0) return Fail(TEXT("missing work sites"));
    if (T.Food!=20000 || T.Wood!=30000 || T.FoodFill()!=1. || T.WoodFill()!=1. ||
        T.FoodDisplay!=15000 || T.WoodDisplay!=25000 || Sites[Field].HandYield()!=350 ||
        Sites[Field].Yield!=150 || Rules.WoodLoad!=250) return Fail(TEXT("Land1 raw resources"));
    if (T.MealBudget*T.FoodFactor!=20350 || T.WoodLow!=850 || T.WoodHigh!=8500 ||
        T.FoodNeed()>=.001f || T.WoodNeed()!=0) return Fail(TEXT("Land1 demand"));
    for (auto& P:People) P.DecideAt=3.;
    T.Food=T.InitialFood=T.MaxFood;
    T.Wood=T.InitialWood=T.MaxWood;
    if (Start(People[Worker],Task::Harvest,T.Store,Field) || Start(People[Worker],Task::Chop,T.Store,Tree) ||
        !TickSecond() || T.IncomingFood || T.IncomingWood) return Fail(TEXT("full storage accepted work"));

    using Goods=EVillageResource;
    if (PutStock(0,Goods::Food,1) || PutStock(0,Goods::Wood,1) ||
        TakeStock(0,Goods::None,1) || PutStock(0,Goods::Food,-1) ||
        !Start(People[Worker],Task::Eat,T.Store)) return Fail(TEXT("hand transfer fixture"));
    const int32 Meal=T.Meal(People[Worker]);
    if (TakeStock(0,Goods::Food,T.MaxFood)!=T.MaxFood-Meal || TakeStock(0,Goods::Food,1) ||
        T.Meals!=Meal || !Validate(Island)) return Fail(TEXT("hand took reserved meal"));
    Cancel(People[Worker]);
    const int32 Cargo=Sites[Field].Yield;
    if (!Start(People[Worker],Task::Harvest,T.Store,Field) ||
        PutStock(0,Goods::Food,T.MaxFood)!=T.MaxFood-Meal-Cargo ||
        !Validate(Island)) return Fail(TEXT("hand took incoming food capacity"));
    const int32 Grain=TakeCrop(Field);
    if (Grain!=Sites[Field].FullStock || Sites[Field].HandYield()!=0 || Sites[Field].Growth!=0 || Sites[Field].Owner!=-1 ||
        People[Worker].Site!=-1 || T.IncomingFood || TakeCrop(Field) || TakeCrop(Tree) ||
        PutStock(0,Goods::Food,Grain)!=Cargo || T.HandFoodDelta || !Validate(Island))
        return Fail(TEXT("hand harvest duplicated or leaked claims"));
    Sites[Field].Growth=1; // Reset the plot for the route failure scenario below.
    Sites[Field].Stock=Grain;
    Sites[Field].Yield=Cargo;
    T.Food=T.InitialFood=T.Wood=T.InitialWood=0;
    if (T.FoodNeed()<.999f || T.WoodNeed()<.999f) return Fail(TEXT("depleted storage demand"));
    People[Worker].Hunger=.81f;
    if (Start(People[Worker],Task::Eat,T.Store) || T.Meals) return Fail(TEXT("meal from empty storage"));
    const FVector Point=Sites[Field].Point;
    Sites[Field].Point=FVector(1000000,1000000,0);
    const int32 FailedBefore=Failures;
    const bool Accepted=Start(People[Worker],Task::Harvest,T.Store,Field);
    Sites[Field].Point=Point;
    if (Accepted || Failures!=FailedBefore+1 || People[Worker].Avoid.FindRef(Field)<=Time ||
        Sites[Field].Owner!=-1 || T.IncomingFood) return Fail(TEXT("failed route leaked claim"));

    int32 Reserved=-1;
    for (int32 Id:T.Sites)
        if (Sites[Id].Task==Task::Chop && Start(People[Worker],Task::Chop,T.Store,Id)) { Reserved=Id; break; }
    if (Reserved<0 || Sites[Reserved].Owner!=Worker || T.IncomingWood!=Sites[Reserved].Yield)
        return Fail(TEXT("tree reservation"));
    const int32 FreeWood=T.MaxWood-T.IncomingWood;
    if (PutStock(0,Goods::Wood,T.MaxWood)!=FreeWood || !Validate(Island) ||
        TakeStock(0,Goods::Wood,T.MaxWood)!=FreeWood || T.HandWoodDelta ||
        TakeStock(0,Goods::Wood,1) || !Validate(Island)) return Fail(TEXT("hand timber capacity"));
    // The worker can reserve a different site in the same second. Validate()
    // reconciles incoming stocks against the new reservations independently.
    if (!TickSecond(Sites[Reserved].Item) || Sites[Reserved].Owner!=-1 || !Sites[Reserved].bRemoved ||
        People[Worker].Site==Reserved || T.Wood || Blocked==0) return Fail(TEXT("tree reservation survived grab"));

    int32 Carrier=-1,Quantity=0,Before=0;
    bool Wood=false,Recovered=false;
    for (int32 I=0;I<600;++I)
    {
        if (!TickSecond()) return Fail(TEXT("economy ledger"));
        if (Carrier<0)
        {
            Carrier=People.IndexOfByPredicate([](const FVillager& P){
                return P.Town==0 && P.Task==Task::Deliver && P.State==EVillageState::Moving && P.Amount>0;
            });
            if (Carrier<0) continue;
            const auto& P=People[Carrier];
            const int32 DockId=P.Slot;
            Quantity=P.Amount;
            Wood=P.Cargo==EVillageResource::Wood;
            Before=Wood ? T.Chopped : T.Farmed+T.Fished;
            const int32 Incoming=Wood ? T.IncomingWood : T.IncomingFood;
            const FVector Ground=P.Position;
            Pickup(Carrier);
            if (!Validate(Island) || Held!=Carrier || T.Owners[DockId]!=-1 || P.Amount!=Quantity ||
                (Wood ? T.IncomingWood : T.IncomingFood)!=Incoming) return Fail(TEXT("pickup lost cargo or dock"));
            if (!Drop(Ground,false) || Held>=0 || P.Amount!=Quantity || !Validate(Island))
                return Fail(TEXT("drop lost cargo"));
        }
        if (!Recovered && !People[Carrier].Amount)
        {
            if ((Wood ? T.Chopped : T.Farmed+T.Fished)<Before+Quantity) return Fail(TEXT("missing interrupted delivery"));
            Recovered=true;
        }
        if (Recovered && T.Farmed+T.Fished>0 && T.Consumed>0 && T.Chopped>0) break;
    }
    if (!Recovered || T.Farmed+T.Fished<=0 || T.Consumed<=0 || T.Chopped<=0)
        return Fail(TEXT("no recovery from depletion"));
    UE_LOG(LogTemp,Display,TEXT("EDEN_ECONOMY PASS full=1 empty=1 inaccessible=1 lostTarget=1 resumed=%d quantity=%d crops=%d fish=%d wood=%d consumed=%d time=%.0f"),
        Carrier,Quantity,T.Farmed,T.Fished,T.Chopped,T.Consumed,Time);
    return true;
}
