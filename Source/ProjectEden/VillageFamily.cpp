#include "VillageSimulation.h"

EVillageLife FVillageSimulation::Stage(float Age) const
{
    if (Age<Rules.AdultAge) return EVillageLife::Child;
    return Age<Rules.ElderAge ? EVillageLife::Adult : EVillageLife::Elder;
}

void FVillageSimulation::SeedFamilies()
{
    // The map records households but no genealogy. Keep guardianship stable
    // for siblings, with a nearby foster parent when a household has no adults.
    for (FVillager& Child:People)
    {
        if (Child.Life!=EVillageLife::Child) continue;
        double Best[2]={MAX_dbl,MAX_dbl};
        for (const FVillager& Adult:People)
        {
            if (!Adult.bAlive || Adult.Town!=Child.Town || Adult.Life==EVillageLife::Child) continue;
            const int32 Side=Adult.bFemale ? 1 : 0;
            const double Score=FVector::Dist2D(Homes[Adult.Home].Door,Homes[Child.Home].Door)
                +(Adult.Home==Child.Home ? 0. : 100000.)
                +(Adult.Age-Child.Age>=Rules.AdultAge ? 0. : 1000000.);
            if (Score>=Best[Side]) continue;
            Best[Side]=Score;
            (Adult.bFemale ? Child.Mother : Child.Father)=Adult.Id;
        }
    }
}

namespace VillageFamily
{
// Include the person, parents and grandparents, also after a relative's death.
static bool Related(const TArray<FVillager>& People,const FVillager& A,const FVillager& B)
{
    auto Lineage=[&](const FVillager& P)
    {
        TArray<int32,TInlineAllocator<7>> Ids;
        Ids.Add(P.Id);
        for (int32 Id:{P.Mother,P.Father})
        {
            if (!People.IsValidIndex(Id)) continue;
            Ids.Add(Id);
            if (People[Id].Mother>=0) Ids.Add(People[Id].Mother);
            if (People[Id].Father>=0) Ids.Add(People[Id].Father);
        }
        return Ids;
    };
    const auto First=Lineage(A);
    for (int32 Id:Lineage(B))
        if (First.Contains(Id)) return true;
    return false;
}

static bool Ready(const FVillager& P,double Now)
{
    return !P.bWorshipper && P.bAlive && P.Life==EVillageLife::Adult && !P.bHeld && P.Amount==0 &&
        P.Due==0 && P.NextBirth<=Now && P.Health>=.65f && P.Hunger<=.78f && P.Energy>=.22f;
}

static bool Supported(const FVillageTown& Town)
{
    return Town.Population+Town.Expected<Town.Capacity &&
        Town.Food-Town.Meals>=(FMath::Max(2,Town.Population/6)+Town.Expected)*FMath::Max(Town.MealFemale,Town.MealMale);
}
}

bool FVillageSimulation::TryFamily(FVillager& P)
{
    if (!VillageFamily::Ready(P,Time) || !VillageFamily::Supported(Towns[P.Town]) ||
        P.State!=EVillageState::Idle) return false;
    int32 Match=-1,Home=-1;
    double Best=MAX_dbl;
    for (const FVillager& Q:People)
    {
        if (Q.Town!=P.Town || Q.bFemale==P.bFemale || Q.State!=EVillageState::Idle ||
            (P.Partner!=-1 && P.Partner!=Q.Id) || (Q.Partner!=-1 && Q.Partner!=P.Id) ||
            !VillageFamily::Ready(Q,Time) || VillageFamily::Related(People,P,Q)) continue;
        for (int32 Id:{P.Home,Q.Home})
        {
            const FVillageHome& House=Homes[Id];
            if (House.Residents+House.Expected>=House.Capacity) continue;
            const double Cost=FVector::Dist2D(P.Position,House.Door)+FVector::Dist2D(Q.Position,House.Door)
                -Q.Social*800.-(Q.Job==EVillageJob::Family ? 3000. : 0.);
            if (Cost<Best) { Best=Cost; Match=Q.Id; Home=Id; }
        }
    }
    if (Match<0) return false;
    FVillager& Q=People[Match];
    const FVector Door=Homes[Home].Door;
    // One visitor steps aside to leave a clear approach to the entrance.
    FVector Beside=Door;
    Nav.Project(Door+FVector(90.,0.,0.),Beside,150.f);
    if (!Start(P,EVillageTask::Family,Door)) return false;
    if (!Start(Q,EVillageTask::Family,Beside))
    {
        Cancel(P);
        return false;
    }
    P.FriendId=Q.Id;
    Q.FriendId=P.Id;
    P.FamilyHome=Q.FamilyHome=Home;
    P.DecideAt=Q.DecideAt=0;
    Q.Reason=TEXT("Family invitation");
    return true;
}

void FVillageSimulation::BreakMeeting(FVillager& P)
{
    const int32 Other=P.FriendId;
    P.FriendId=-1;
    if (P.Due==0) P.FamilyHome=-1;
    if (!People.IsValidIndex(Other)) return;
    FVillager& Q=People[Other];
    if (Q.Task!=EVillageTask::Family || Q.FriendId!=P.Id) return;
    Q.FriendId=-1;
    Cancel(Q);
}

void FVillageSimulation::Families(float Dt)
{
    for (FVillager& P:People)
    {
        if (!P.bAlive) continue;
        P.Age+=Dt/FMath::Max(.01f,Rules.YearSeconds);
        const EVillageLife Before=P.Life;
        P.Life=Stage(P.Age);
        if (P.bWorshipper && P.Life!=EVillageLife::Adult) ChangeDuty(P,false);
        if (Before==EVillageLife::Child && P.Life!=Before)
        {
            P.Age=FMath::Max(P.Age,18.f);
            ++AdultsGrown;
        }

        // Defer retirement of a carrier until the reserved delivery finishes.
        if (P.Age<Rules.DeathAge || P.bHeld || P.Amount>0 || P.Due>0 ||
            (P.Partner>=0 && People[P.Partner].Due>0)) continue;
        Cancel(P);
        if (P.Partner>=0) People[P.Partner].Partner=-1;
        P.Partner=-1;
        P.bAlive=false;
        if (Hover==P.Id) Hover=-1;
        --Homes[P.Home].Residents;
        --Towns[P.Town].Population;
        Towns[P.Town].MealBudget-=Towns[P.Town].Meal(P);
        ++Deaths;
    }
    for (FVillager& P:People)
    {
        if (!P.bAlive || P.Task!=EVillageTask::Family) continue;
        if (!People.IsValidIndex(P.FriendId)) { Cancel(P); continue; }
        FVillager& Q=People[P.FriendId];
        FVillageTown& Town=Towns[P.Town];
        if (Q.Task!=P.Task || Q.FriendId!=P.Id || Time-P.Started>150 ||
            !VillageFamily::Ready(P,Time) || !VillageFamily::Ready(Q,Time) ||
            !VillageFamily::Supported(Town) || !Homes.IsValidIndex(P.FamilyHome))
        {
            Cancel(P);
            continue;
        }
        if (!P.bFemale || P.State!=EVillageState::Working || Q.State!=EVillageState::Working) continue;
        FVillageHome& House=Homes[P.FamilyHome];
        if (House.Residents+House.Expected>=House.Capacity) { Cancel(P); continue; }
        if (P.DecideAt==0) P.DecideAt=Time+4.;
        if (Time<P.DecideAt) continue;
        ++House.Expected;
        ++Town.Expected;
        P.Partner=Q.Id;
        Q.Partner=P.Id;
        P.Due=Time+Rules.Gestation;
        P.NextBirth=Q.NextBirth=P.Due+Rules.BirthInterval;
        // Cancel releases both routes and job counters. Keep the bed until birth.
        Cancel(P);
    }

    // Append only after the ranged loops. People.Add can invalidate parent references.
    const int32 Count=People.Num();
    for (int32 I=0; I<Count; ++I)
    {
        FVillager& Mother=People[I];
        if (!Mother.bAlive || Mother.Due<=0 || Mother.Due>Time) continue;
        const FVillager& Father=People[Mother.Partner];
        FVillageTown& Town=Towns[Mother.Town];
        FVillageHome& House=Homes[Mother.FamilyHome];
        FVillager Baby;
        Baby.Id=People.Num();
        Baby.Town=Mother.Town;
        Baby.Home=Mother.FamilyHome;
        Baby.Mother=Mother.Id;
        Baby.Father=Father.Id;
        Baby.Life=EVillageLife::Child;
        Baby.bFemale=Random.FRand()<.5f;
        Baby.Style=Random.FRand()<.5f ? Mother.Style : Father.Style;
        Baby.Phase=Random.FRand();
        auto Trait=[&](float A,float B,float Low=0.f,float High=1.f)
        {
            return FMath::Clamp((A+B)*.5f+Random.FRandRange(-.08f,.08f)*(High-Low),Low,High);
        };
        Baby.Height=Trait(Mother.Height,Father.Height,.86f,1.14f);
        Baby.Build=Trait(Mother.Build,Father.Build,.80f,1.2f);
        Baby.Hair=Trait(Mother.Hair,Father.Hair);
        Baby.Skin=Trait(Mother.Skin,Father.Skin);
        Baby.Industry=Trait(Mother.Industry,Father.Industry);
        Baby.Social=Trait(Mother.Social,Father.Social);
        Baby.Leisure=Trait(Mother.Leisure,Father.Leisure);
        Baby.Position=Baby.Previous=Baby.Goal=House.Door;
        Baby.DecideAt=Time+1.;
        NamePerson(Baby);
        Mother.Due=0;
        Mother.FamilyHome=-1;
        --House.Expected;
        --Town.Expected;
        ++House.Residents;
        ++Town.Population;
        Town.MealBudget+=Town.Meal(Baby);
        ++Births;
        Town.LastBirth=Time;
        Town.BirthPoint=Baby.Position;
        People.Add(MoveTemp(Baby));
    }
}
