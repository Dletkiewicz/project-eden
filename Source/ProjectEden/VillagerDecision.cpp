#include "VillageSimulation.h"

void FVillageSimulation::Needs(FVillager& P,float Dt)
{
    const bool Working=P.State==EVillageState::Moving || P.Site>=0 || P.bPraying;
    P.Hunger=FMath::Min(1.f,P.Hunger+float(Dt/Step)*Rules.FoodLoss);
    P.Energy=FMath::Max(0.f,P.Energy-Dt*(Working ? .00265f : .00135f));
    // While chanting, TickPrayerPower accounts for the health cost.
    P.Health=FMath::Clamp(P.Health+Dt*(P.Hunger>Rules.Starving ? -.004f : P.bPraying ? 0.f : .0015f),.1f,1.f);
    P.Happiness=FMath::Clamp(P.Happiness-Dt*(P.Hunger>Rules.Starving ? .004f : .00055f),0.f,1.f);
    const auto& T=Towns[P.Town];
    // Committed tasks have a switch cost. Only emergencies override a reservation.
    if (P.Task!=EVillageTask::Idle && P.Task!=EVillageTask::Eat &&
        P.Task!=EVillageTask::Rest && P.Task!=EVillageTask::Sleep && !P.Amount &&
        ((P.Hunger>=Rules.Starving && (T.Food-T.Meals>=T.Meal(P) || P.Task==EVillageTask::Pray)) || P.Energy<.075f))
        Cancel(P,0);
}

void FVillageSimulation::Choose(FVillager& P)
{
    const auto& T=Towns[P.Town];
    const bool Child=P.Life==EVillageLife::Child;
    const bool Adult=P.Life==EVillageLife::Adult;
    int32 Targets[VillageTaskCount];
    for (int32 I=0;I<VillageTaskCount;++I) { Targets[I]=-1; P.Scores[I]=-1; }
    auto Score=[&](EVillageTask Task,float Value,int32 Id=-1)
    {
        const int32 K=int(Task);
        if (P.LastTask!=Task) Value-=.04f;
        if (Value>P.Scores[K]) { P.Scores[K]=Value; Targets[K]=Id; }
    };
    for (auto It=P.Avoid.CreateIterator();It;++It) if (It.Value()<=Time) It.RemoveCurrent();
    const bool MealAvailable=T.Food-T.Meals>=T.Meal(P);
    const float Scarcity=T.FoodNeed(),Timber=T.WoodNeed();
    if (P.Amount) Score(EVillageTask::Deliver,6.f);
    if (P.Hunger>=Rules.Hungry && MealAvailable) Score(EVillageTask::Eat,P.Hunger>=Rules.Starving ? 5.f : P.Hunger*2.7f-.35f);
    if (P.Energy<.52f)
    {
        Score(EVillageTask::Rest,P.Energy<.08f ? 4.2f : 1.05f-P.Energy+P.Leisure*.35f);
        Score(EVillageTask::Sleep,1.52f-2*P.Energy+P.Leisure*.25f);
    }
    if (P.bWorshipper && !P.Amount)
    {
        if (P.Hunger>=Rules.Starving)
        {
            if (WorshipFood() && (IsWorshipSite(P.Position) || !MealAvailable))
                Score(EVillageTask::Eat,5.f);
            else if (IsWorshipSite(P.Position) && !MealAvailable)
                Score(EVillageTask::Home,4.f);
        }
        else Score(EVillageTask::Pray,4.f);
    }
    if (P.bLeavingWorship && !P.Amount)
    {
        P.bLeavingWorship=false;
        if (P.Energy<.08f) Score(EVillageTask::Sleep,4.7f);
        else Score(EVillageTask::Home,4.f);
    }
    if (!Child && !P.Amount && !P.bWorshipper)
    {
        for (int32 Id:T.Sites)
        {
            const auto& S=Sites[Id];
            if (S.Owner>=0 || S.Growth<1 || S.bRemoved || P.Avoid.Contains(Id)) continue;
            const bool Wood=S.Task==EVillageTask::Chop;
            if (S.Yield>(Wood ? T.MaxWood-T.Wood-T.IncomingWood : T.MaxFood-T.Food-T.IncomingFood)) continue;
            const int32 K=int(S.Task);
            const bool Preferred=(Wood && P.Job==EVillageJob::Wood) || (S.Task==EVillageTask::Harvest && P.Job==EVillageJob::Farm)
                || (S.Task==EVillageTask::Fish && P.Job==EVillageJob::Fish);
            const double Distance=FVector::Dist2D(P.Position,S.Point)+FVector::Dist2D(T.Store,S.Point)*.55;
            const float Cost=FMath::Min(.49f,float(Distance/76000.));
            const float Demand=Wood ? Timber : Scarcity;
            float Value=.39f+Demand*.91f+P.Industry*.19f+(Preferred ? (P.bAssigned ? 1.65f : .34f) : 0.f)
                +(P.Job==EVillageJob::Porter ? .2f : 0.f)-Cost-.099f*T.Working[K];
            if (T.Working[K]==0) Value+=.29f;
            if (!Wood && !T.Food) Value+=.4f;
            if (S.Task==EVillageTask::Fish) Value+=.09f;
            Score(S.Task,Value,Id);
        }
        if (Adult && P.NextBirth<=Time && Time-P.LastFamilyTry>(P.bAssigned && P.Job==EVillageJob::Family ? 5. : 34.) && T.Capacity>T.Population+T.Expected && T.Food-T.Meals>=2*T.Meal(P))
            Score(EVillageTask::Family,(P.Job==EVillageJob::Family ? (P.bAssigned ? 3.4f : 2.2f) : .78f+P.Social*.36f)-T.Working[10]*.16f);
    }
    const FVector Home=Homes[P.Home].Door;
    Score(EVillageTask::Wander,Child ? .49f : .20f);
    Score(EVillageTask::Home,FVector::Dist2D(P.Position,Home)>1600 ? Random.FRandRange(.1f,.57f) : .01f);
    if (P.LastTask!=EVillageTask::Rest) Score(EVillageTask::Rest,Random.FRandRange(.08f,.32f)+P.Leisure*.16f);
    if (P.LastTask!=EVillageTask::Social && !P.Amount)
    {
        for (const auto& Q:People)
        {
            if (Q.Id==P.Id || Q.Town!=P.Town || !Q.bAlive || Q.bHeld) continue;
            const double Dist=FVector::Dist2D(Q.Position,P.Position);
            if (Dist>900.) continue;
            if (Q.State==EVillageState::Idle && !Q.Amount && !Q.bWorshipper)
                Score(EVillageTask::Social,.28f+P.Social*.36f+(1-P.Happiness)*.26f-Dist*.0002f,Q.Id);
            if (Q.Life==EVillageLife::Child && (Q.Mother==P.Id || Q.Father==P.Id) && P.LastTask!=EVillageTask::Care)
                Score(EVillageTask::Care,.44f+P.Social*.25f,Q.Id);
        }
    }
    static const TCHAR* Reasons[]={TEXT("idle"),TEXT("hunger"),TEXT("fatigue"),TEXT("sleep debt"),TEXT("timber demand"),
        TEXT("ripe crop"),TEXT("open fishery"),TEXT("reserved cargo"),TEXT("home distance"),TEXT("company"),TEXT("family readiness"),TEXT("child nearby"),TEXT("explore"),TEXT("worship")};
    static_assert(UE_ARRAY_COUNT(Reasons)==VillageTaskCount);
    bool Tried[VillageTaskCount]={};
    for (int32 Attempt=1;Attempt<VillageTaskCount;++Attempt)
    {
        int32 K=0;
        for (int32 I=1;I<VillageTaskCount;++I) if (!Tried[I] && P.Scores[I]>P.Scores[K]) K=I;
        if (K==0 || P.Scores[K]<0) break;
        Tried[K]=true;
        const auto Task=EVillageTask(K);
        P.Reason=Reasons[K];
        if (Task==EVillageTask::Eat && P.bWorshipper &&
            (IsWorshipSite(P.Position) || !MealAvailable) && StartSiteMeal(P)) return;
        if (Task==EVillageTask::Pray) { if (StartPrayer(P)) return; continue; }
        if (Task==EVillageTask::Family) { P.LastFamilyTry=Time; if (TryFamily(P)) return; continue; }
        if (Task==EVillageTask::Social || Task==EVillageTask::Care)
        {
            auto& Q=People[Targets[K]];
            const FVector Beside=Q.Position+(P.Position-Q.Position).GetSafeNormal2D()*105;
            if (Start(P,Task,Beside))
            {
                P.FriendId=Q.Id;
                if (Task==EVillageTask::Social && Start(Q,Task,Q.Position))
                {
                    Q.FriendId=P.Id;
                    Q.Reason=TEXT("conversation");
                    Q.Yaw=(P.Position-Q.Position).Rotation().Yaw;
                }
                return;
            }
            continue;
        }
        FVector Goal=P.Position;
        if (Task==EVillageTask::Wander)
        {
            const FVector Center=Child ? T.Nursery : Home;
            const FVector Wanted=Center+FRotator(0,Random.FRand()*360,0).Vector()*Random.FRandRange(300,1500);
            if (!Nav.Project(Wanted,Goal)) continue;
        }
        if (Task==EVillageTask::Home || Task==EVillageTask::Sleep) Goal=Home;
        if (Start(P,Task,Goal,Targets[K])) return;
        if (P.Amount) break;
    }
    P.DecideAt=Time+.5+P.Phase;
    P.Reason=TEXT("waiting for access");
}
