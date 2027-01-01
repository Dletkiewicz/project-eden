#include "VillageSimulation.h"

namespace
{
bool OccupiedByGrain(const FHandSupply& Supply,FVector Point)
{
    return Supply.Piles.ContainsByPredicate([&](const FSupplyPile& Pile){
        return Pile.Kind==EVillageResource::Food &&
            FVector::DistSquared2D(Pile.Point,Point)<FMath::Square(FHandSupply::GrainRadius(Pile.Count)+30.);
    });
}
}

bool FVillager::FitForPrayer() const
{
    return bAlive && !bHeld && Life==EVillageLife::Adult && Due==0;
}

bool FVillageSimulation::IsWorshipSite(FVector Point) const
{
    return TempleTown>=0 && FVector::DistSquared2D(Point,WorshipCenter)<=FMath::Square(WorshipRadius);
}

int32 FVillageSimulation::WorshipFood() const
{
    int32 Count=0;
    for (const auto& Pile:Supply.Piles)
        if (Pile.Kind==EVillageResource::Food && IsWorshipSite(Pile.Point)) Count+=Pile.Count;
    return Count;
}

int32 FVillageSimulation::WorshipHungry() const
{
    int32 Count=0;
    for (const auto& P:People)
        if (P.bWorshipper && !P.bHeld && P.Hunger>=Rules.Starving) ++Count;
    return Count;
}

int32 FVillageSimulation::WorshipResting() const
{
    int32 Count=0;
    for (const auto& P:People)
        if (P.bWorshipper && !P.bHeld && (P.Energy<.2f || P.Task==EVillageTask::Rest || P.Task==EVillageTask::Sleep))
            ++Count;
    return Count;
}

void FVillageSimulation::ChangeDuty(FVillager& P,bool Enable)
{
    if (P.bWorshipper==Enable) return;
    P.bWorshipper=Enable;
    PrayerTarget+=Enable ? 1 : -1;
    P.bLeavingWorship=!Enable && !P.bHeld && (P.Task==EVillageTask::Pray || IsWorshipSite(P.Position));
    // A worker who has a meal or a load reserved finishes it first.
    if (P.Task==EVillageTask::Pray || P.bSiteMeal || (Enable && !P.Amount && !P.bMeal &&
        P.Task!=EVillageTask::Rest && P.Task!=EVillageTask::Sleep))
        Cancel(P,0);
}

bool FVillageSimulation::AssignPrayer(int32 Person,bool Enable)
{
    if (!People.IsValidIndex(Person)) return false;
    auto& P=People[Person];
    if (P.bWorshipper==Enable) return true;
    if (Enable && (!P.FitForPrayer() || P.Town!=TempleTown || PrayerTarget>=Magic.MaxDancers)) return false;
    ChangeDuty(P,Enable);
    SetPrayerTarget(PrayerTarget);
    return true;
}

void FVillageSimulation::SetPrayerTarget(int32 Count)
{
    bPercentDuty=false;
    FillWorship(Count);
    const int32 Population=Towns.IsValidIndex(TempleTown) ? Towns[TempleTown].Population : 0;
    WorshipPercent=PrayerTarget && Population ? FMath::Max(1,FMath::DivideAndRoundNearest(100*PrayerTarget,Population)) : 0;
}

void FVillageSimulation::SetWorshipPercent(int32 Percent)
{
    bPercentDuty=true;
    WorshipPercent=FMath::Clamp(Percent,0,100);
    const int32 Count=FMath::DivideAndRoundNearest(Towns[TempleTown].Population*WorshipPercent,100);
    FillWorship(WorshipPercent ? FMath::Max(1,Count) : 0);
}

void FVillageSimulation::RefreshWorship()
{
    // Keep the totem setting even if the village currently has too few adults.
    if (bPercentDuty && WorshipPercent>0) SetWorshipPercent(WorshipPercent);
    else if (!bPercentDuty && (PrayerTarget || WorshipPercent)) SetPrayerTarget(PrayerTarget);
    if (!PrayerTarget) return;
    RotateWorshippers(true);
    // A player can drop a new mound right on an occupied spot.
    if (Supply.Piles.Num())
        for (auto& P:People)
            if (P.Task==EVillageTask::Pray && OccupiedByGrain(Supply,P.Goal)) Cancel(P,0);
}

void FVillageSimulation::FillWorship(int32 Count)
{
    Count=FMath::Clamp(Count,0,Magic.MaxDancers);
    while (Count!=PrayerTarget)
    {
        const bool Add=Count>PrayerTarget;
        int32 Pick=INDEX_NONE;
        double Best=MAX_dbl;
        for (const auto& P:People)
        {
            if (P.Town!=TempleTown || P.bWorshipper==Add || (Add && !P.FitForPrayer())) continue;
            const double Distance=FVector::Dist2D(P.Position,WorshipCenter);
            const bool Busy=P.Amount || P.bMeal || P.Task==EVillageTask::Family ||
                P.Task==EVillageTask::Rest || P.Task==EVillageTask::Sleep || P.bLeavingWorship;
            const double Score=Add ? Distance+(Busy ? 1.e6 : 0.)+(P.bAssigned ? 1.e5 : 0.) :
                (P.bPraying ? 1.e6 : 0.)-Distance;
            if (Score<Best) { Pick=P.Id; Best=Score; }
        }
        if (Pick==INDEX_NONE) break;
        ChangeDuty(People[Pick],Add);
    }
}

int32 FVillageSimulation::RotateWorshippers(bool TiredOnly)
{
    TArray<int32,TInlineAllocator<24>> Leaving,Relief;
    for (const auto& P:People)
    {
        if (P.Town!=TempleTown || !P.FitForPrayer()) continue;
        if (P.bWorshipper && (!TiredOnly || P.Energy<.08f)) Leaving.Add(P.Id);
        else if (!P.bWorshipper && !P.bLeavingWorship && !P.Amount && !P.bMeal &&
                 P.Task!=EVillageTask::Sleep && P.Task!=EVillageTask::Rest && P.Task!=EVillageTask::Family &&
                 P.Energy>=.52f && P.Hunger<Rules.Starving) Relief.Add(P.Id);
    }
    const int32 Count=FMath::Min(Leaving.Num(),Relief.Num());
    if (!Count) return 0;
    auto Readiness=[&](int32 Id){ return People[Id].Energy-People[Id].Hunger; };
    Leaving.Sort([&](int32 A,int32 B){return Readiness(A)<Readiness(B);});
    Relief.Sort([&](int32 A,int32 B){return Readiness(A)>Readiness(B);});
    for (int32 I=0;I<Count;++I)
    {
        ChangeDuty(People[Leaving[I]],false);
        ChangeDuty(People[Relief[I]],true);
    }
    return Count;
}

bool FVillageSimulation::StartPrayer(FVillager& P)
{
    if (!P.bWorshipper || !P.FitForPrayer() || P.Town!=TempleTown || P.Amount) return false;
    // Space arrivals around the altar. Reserve only after routing succeeds.
    const int32 Slots=Magic.MaxDancers;
    const double Spacing=360./Slots;
    const double Heading=180.+Spacing*FMath::RoundToDouble(FMath::Fmod(P.Id*137.508,360.)/Spacing);
    for (int32 I=0;I<Slots;++I)
    {
        const int32 Offset=I%2 ? (I+1)/2 : -I/2;
        const FVector Desired=WorshipCenter+FRotator(0,Heading+Spacing*Offset,0).Vector()*PrayerRadius;
        FVector Point;
        if (!Nav.Project(Desired,Point,PrayerTolerance) || People.ContainsByPredicate([&](const FVillager& Other){
            return Other.Task==EVillageTask::Pray && FVector::DistSquared2D(Other.Goal,Point)<FMath::Square(165.);
        })) continue;
        if (OccupiedByGrain(Supply,Point)) continue;
        if (Start(P,EVillageTask::Pray,Point)) return true;
    }
    return false;
}

bool FVillageSimulation::StartSiteMeal(FVillager& P)
{
    FVector Goal=FVector::ZeroVector;
    double Best=MAX_dbl;
    for (const auto& Pile:Supply.Piles)
    {
        if (Pile.Kind!=EVillageResource::Food || Pile.Count<=0 || !IsWorshipSite(Pile.Point)) continue;
        const double D=FVector::DistSquared2D(Pile.Point,P.Position);
        if (D>=Best) continue;
        // Approach the edge from the nearest free angle. Even a large mound
        // remains a physical target, and several people can share its rim.
        const double Radius=FHandSupply::GrainRadius(Pile.Count);
        const double Heading=(P.Position-Pile.Point).Rotation().Yaw;
        for (int32 J=0;J<12;++J)
        {
            const int32 Offset=J%2 ? (J+1)/2 : -J/2;
            const FVector Beside=Pile.Point+FRotator(0,Heading+30.*Offset,0).Vector()*(Radius+36.);
            FVector Point;
            if (!Nav.Project(Beside,Point,100.f) || !IsWorshipSite(Point)) continue;
            const double Gap=FVector::Dist2D(Pile.Point,Point)-Radius;
            if (Gap<0. || Gap>100. || People.ContainsByPredicate([&](const FVillager& Other){
                return Other.bSiteMeal && FVector::DistSquared2D(Other.Goal,Point)<FMath::Square(98.);
            })) continue;
            Best=D;
            Goal=Point;
            break;
        }
    }
    return Best<MAX_dbl && Start(P,EVillageTask::Eat,Goal,INDEX_NONE,true);
}

bool FVillageSimulation::EatAtSite(FVillager& P)
{
    // A pile may have moved, merged or been picked up since the walk began.
    // The only debit is made in this arrival step, never against the town store.
    for (int32 I=0;I<Supply.Piles.Num();++I)
    {
        auto& Pile=Supply.Piles[I];
        if (Pile.Kind!=EVillageResource::Food || Pile.Count<=0 || !IsWorshipSite(Pile.Point) ||
            FVector::DistSquared2D(Pile.Point,P.Position)>FMath::Square(FHandSupply::GrainRadius(Pile.Count)+102.)) continue;
        P.Yaw=(Pile.Point-P.Position).Rotation().Yaw;
        const int32 Meal=Towns[P.Town].Appetite(P);
        if (Meal==0) return false;
        const int32 Taken=FMath::Min(Meal,Pile.Count);
        Pile.Count-=Taken;
        if (!Pile.Count)
        {
            if (Supply.Pile==I) { Supply.Pile=INDEX_NONE; Supply.HoverKind=EVillageResource::None; }
            else if (Supply.Pile==Supply.Piles.Num()-1) Supply.Pile=I;
            Supply.Piles.RemoveAtSwap(I);
        }
        ++WorshipMeals;
        P.Hunger*=1.f-float(Taken)/Meal;
        return true;
    }
    return false;
}
