#include "VillageSimulation.h"

void FVillageSimulation::Cancel(FVillager& P,float Delay)
{
    auto& T=Towns[P.Town];
    if (P.bPraying) { P.bPraying=false; --Praying; }
    if (P.Task==EVillageTask::Family) BreakMeeting(P);
    if (P.Task!=EVillageTask::Idle) --T.Working[int(P.Task)];
    if (P.Site>=0)
    {
        auto& S=Sites[P.Site];
        if (S.Owner==P.Id)
        {
            (S.Task==EVillageTask::Chop ? T.IncomingWood : T.IncomingFood)-=S.Yield;
            S.Owner=-1;
        }
    }
    if (P.bMeal) T.Meals-=T.Meal(P);
    if (P.Slot>=0) T.Owners[P.Slot]=-1;
    P.Site=P.Slot=P.FriendId=-1;
    P.bMeal=P.bSiteMeal=false;
    P.Path.Reset();
    P.LastTask=P.Task;
    P.State=EVillageState::Idle;
    P.Task=EVillageTask::Idle;
    P.Speed=P.Remaining=P.Stuck=0;
    P.Waypoint=P.Retries=0;
    P.Goal=P.Position;
    P.DecideAt=Time+Delay;
}

bool FVillageSimulation::Start(FVillager& P,EVillageTask Task,FVector Goal,int32 Site,bool SiteMeal)
{
    if (P.State!=EVillageState::Idle || P.bHeld || !P.bAlive) return false;
    auto& T=Towns[P.Town];
    if (SiteMeal && (Task!=EVillageTask::Eat || !P.bWorshipper || !IsWorshipSite(Goal))) return false;
    const bool Meal=Task==EVillageTask::Eat && !SiteMeal;
    int32 Slot=-1;
    if (Meal || Task==EVillageTask::Deliver)
    {
        Slot=Dock(P);
        if (Slot<0 || (Meal && T.Food-T.Meals<T.Meal(P)) || (!Meal && !P.Amount)) return false;
        Goal=T.Docks[Slot];
    }
    if (Site>=0)
    {
        const auto& S=Sites[Site];
        const bool Wood=S.Task==EVillageTask::Chop;
        if (P.Life==EVillageLife::Child || P.Amount || S.Owner>=0 || S.Growth<1 || S.bRemoved ||
            S.Town!=P.Town || S.Task!=Task || S.Yield>(Wood ? T.MaxWood-T.Wood-T.IncomingWood : T.MaxFood-T.Food-T.IncomingFood)) return false;
        Goal=S.Point;
    }
    const double Begin=FPlatformTime::Seconds();
    const bool Success=Nav.Route(P.Position,Goal,P.Path);
    NavSeconds+=FPlatformTime::Seconds()-Begin;
    if (!Success)
    {
        if (Site>=0 || Slot>=0) P.Avoid.Add(Site>=0 ? Site : -2-Slot,Time+24);
        ++Failures;
        if (Failures<=15) UE_LOG(LogTemp,Display,TEXT("EDEN_ROUTE rejected t=%.1f id=%d task=%d site=%d from=%s to=%s"),
            Time,P.Id,int(Task),Site,*P.Position.ToString(),*Goal.ToString());
        return false;
    }
    if (Site>=0)
    {
        auto& S=Sites[Site];
        S.Owner=P.Id;
        (Task==EVillageTask::Chop ? T.IncomingWood : T.IncomingFood)+=S.Yield;
    }
    if (Slot>=0) T.Owners[Slot]=P.Id;
    if (Meal) T.Meals+=T.Meal(P);
    P.bMeal=Meal;
    P.bSiteMeal=SiteMeal;
    P.Task=Task;
    P.Site=Site;
    P.Slot=Slot;
    P.Started=Time;
    ++T.Working[int(Task)];
    P.Waypoint=0;
    P.State=EVillageState::Moving;
    P.Goal=P.Path.Last();
    return true;
}

void FVillageSimulation::Move(FVillager& P)
{
    const FVector Target=P.Path[P.Waypoint];
    const FVector To=Target-P.Position;
    const double Dist=To.Size2D();
    const FVector Dir=To.GetSafeNormal2D();
    const bool Hurry=P.Life==EVillageLife::Child || P.Hunger>Rules.Starving;
    const bool Wood=P.Cargo==EVillageResource::Wood;
    const float Load=float(P.Amount)/(Wood ? Rules.WoodLoad : Rules.FoodLoad);
    const float Pace=(Hurry ? 306.f : 221.f)*FMath::Lerp(1.f,Wood ? Rules.WoodWorkSpeed : Rules.FoodWorkSpeed,Load)
        *(.88f+.22f*P.Industry)
        *(P.Life==EVillageLife::Elder ? .81f : 1.f);
    FVector Avoid=FVector::ZeroVector;
    const auto Key=Cell(P.Position);
    if (Dist>65.)
    for (int32 X=-1;X<=1;++X)
    for (int32 Y=-1;Y<=1;++Y)
    for (auto It=Nearby.CreateConstKeyIterator(Key+FIntPoint(X,Y)); It; ++It)
    {
        const auto& Q=People[It.Value()];
        if (Q.Id==P.Id) continue;
        const FVector Delta=P.Position-Q.Position;
        const double Gap=Delta.Size2D();
        if (Gap>=105. || (Delta|Dir)>20.) continue;
        const FVector Side(-Dir.Y,Dir.X,0.);
        Avoid+=Side*((Delta|Side)<-1. ? -1. : 1.)*((105.-Gap)/60.);
    }
    const float OldSpeed=P.Speed;
    const double Length=FMath::Min(Dist,FMath::Min(Pace,OldSpeed+82.f)*Step);
    FVector Next=P.Position+(Dir+Avoid.GetClampedToMaxSize(1.)).GetSafeNormal2D()*Length;
    if (Dist<60. || !Nav.Walkable(Next) || (!Avoid.IsNearlyZero() && !Nav.Clear(Next,Target))) Next=P.Position+Dir*Length;
    if (Nav.Walkable(Next) || !Nav.Walkable(P.Position))
    {
        Next.Z=Nav.Ground(Next);
        const FVector Delta=Next-P.Position;
        P.Speed=Delta.Size2D()/Step;
        P.Travel+=Delta.Size2D();
        if (P.Speed>1) P.Yaw=FMath::FixedTurn(P.Yaw,float(Delta.Rotation().Yaw),36.f);
        P.Position=Next;
        P.Stuck=0;
        if (FVector::Dist2D(Target,Next)<2. && ++P.Waypoint>=P.Path.Num())
        {
            if (P.bSiteMeal && !EatAtSite(P)) { Cancel(P); return; }
            if (P.Task!=EVillageTask::Pray) { Arrive(P); return; }
            P.State=EVillageState::Working;
            P.Speed=0;
            P.Yaw=(WorshipCenter-P.Position).Rotation().Yaw;
            P.Started=Time;
            P.bPraying=true;
            ++Praying;
        }
    }
    else
    {
        P.Speed=0;
        P.Stuck+=float(Step);
        if (P.Stuck<.65f) return;
        P.Stuck=0;
        // Re-select an unoccupied place on the circle if the destination
        // itself is now blocked. A generic detour can project it off the ring.
        if (P.Task==EVillageTask::Pray && !Nav.Walkable(P.Goal)) { Cancel(P); return; }
        const double Begin=FPlatformTime::Seconds();
        bool Found=++P.Retries<=3 && Nav.Route(P.Position,P.Goal,P.Path);
        NavSeconds+=FPlatformTime::Seconds()-Begin;
        P.Waypoint=0;
        if (Found) { P.Goal=P.Path.Last(); return; }
        ++Failures;
        ++Blocked;
        if (Blocked<=12) UE_LOG(LogTemp,Display,TEXT("EDEN_ROUTE stuck t=%.1f id=%d task=%d site=%d from=%s to=%s"),
            Time,P.Id,int(P.Task),P.Site,*P.Position.ToString(),*Target.ToString());
        if (P.Site>=0 || P.Slot>=0) P.Avoid.Add(P.Site>=0 ? P.Site : -2-P.Slot,Time+24);
        Cancel(P,1.f);
    }
}
