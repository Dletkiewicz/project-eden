#include "CalfLearning.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "VillageSimulation.h"

namespace
{
constexpr double RestSeconds=120.;

bool Alert(const FEdenCalf& C,const FVillageSimulation& S,bool AllowHungry=false)
{
    return !C.Grasp.Active() && C.Time>=C.Mind.EatingUntil && !C.Close && !S.Supply.bFeeding &&
        !C.Resting && C.Fatigue<C.TiredThreshold && (AllowHungry || C.Hunger<1.-C.LowEnergy);
}

// See Docs/CreatureLearningData.md. UE positions are in centimetres.
double Sight(const FEdenCalf& C)
{
    const double Odd=2.*FMath::FloorToDouble(FMath::Sqrt(160.+60.*C.BodySize)*.5)+1.;
    return Odd*Odd*100.;
}

bool Facing(const FEdenCalf& C,FVector Point)
{
    const FVector Offset=Point-C.Feet;
    return Offset.Size2D()<250. ||
        FMath::Abs(FMath::FindDeltaAngleDegrees(C.Yaw+C.Look*14.,Offset.Rotation().Yaw))<=120.;
}

bool Visible(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,FVector Point,int32 Store,
    bool Wood=false)
{
    if (FVector::Dist2D(C.Feet,Point)>Sight(C)) return false;
    const FVector Eye=C.Feet+FVector(0,0,440.*C.Scale);
    const int32 Building=S.Towns.IsValidIndex(Store) ? S.Towns[Store].StorageItem : INDEX_NONE;
    if (Store>=0 && (!Island.Items.IsValidIndex(Building) || Island.Items[Building].bHarvested ||
        FVector::Dist2D(S.Towns[Store].Store,Point)>2000.)) return false;
    const FVector End=Island.Items.IsValidIndex(Building) ?
        Island.Items[Building].Original.TransformPosition(S.Towns[Store].StockTop(Wood)) : Point+FVector(0,0,130.);
    const FVector Ray=End-Eye;
    if (!S.WorshipVisible(Eye,End)) return false;
    const int32 Steps=FMath::Clamp(FMath::CeilToInt(Ray.Size2D()/160.),3,112);
    for (int32 I=1;I<Steps;++I)
    {
        const FVector P=Eye+Ray*(double(I)/Steps);
        if (S.Nav.Ground(P)>P.Z) return false;
    }
    double Depth=Ray.Size()-40.;
    const int32 Hit=Island.TraceScenery(Eye,Ray.GetSafeNormal(),Depth);
    return Hit==INDEX_NONE || Hit==Building;
}

double Cost(const FVillageSimulation& S,EMiracle Kind)
{
    return (Kind==EMiracle::Food ? S.Magic.FoodCost : S.Magic.HealCost)/10000.;
}

ECalfMeans MethodOf(EMiracle Kind)
{
    return Kind==EMiracle::Food ? ECalfMeans::Cornucopia : ECalfMeans::Healing;
}

int32 NearbyFood(const FVillageSimulation& S,FVector Point,const FEdenCalf* C=nullptr,const AEdenIsland* Island=nullptr)
{
    int32 Amount=0;
    for (const auto& P:S.Supply.Piles)
    {
        if (P.Kind!=EVillageResource::Food || FVector::Dist2D(P.Point,Point)>=640.) continue;
        if (C && (!Island || !Facing(*C,P.Point) || !Visible(*C,S,*Island,P.Point,INDEX_NONE))) continue;
        Amount+=P.Count;
    }
    return Amount;
}

bool HungryWitness(const FEdenCalf& C,const FVillageSimulation& S)
{
    for (const auto& Person:C.Perception.People)
        if (Person.Visible && S.IsWorshipSite(Person.Point) && Person.Hunger>=S.Rules.Hungry) return true;
    return false;
}
}

FCalfLessons::FCalfLessons() : Classic(FParse::Param(FCommandLine::Get(),TEXT("EdenClassicLearning"))) {}

bool FCalfLessons::StreamExtra(FArchive& Ar,double Now)
{
    if (!Mentor.Stream(Ar)) return false;
    Ar<<Power;
    if (!FMath::IsFinite(Power) || Power<0. || Power>1.) return false;
    for (auto* L:{&Food,&Heal})
    {
        uint8 Practice=uint8(L->Practice && !L->Known());
        double Remaining=FMath::Max(0.,L->NextUse-Now);
        Ar<<Practice<<Remaining;
        if (Practice>1 || (Practice && (!L->Points || L->Known())) ||
            !FMath::IsFinite(Remaining) || Remaining<0. || Remaining>RestSeconds*1.6+.01) return false;
        if (Ar.IsLoading())
        {
            L->Practice=bool(Practice);
            L->NextUse=Now+Remaining;
        }
    }
    return !Ar.IsError();
}

FCalfWitness FCalfLessons::Witness(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    EMiracle Kind,FVector Point,int32 Store,bool Wood,int32 PatientId) const
{
    using B=ECalfBenefit;
    FCalfWitness Frame;
    if (!Alert(C,S) || Casting!=EMiracle::None) return Frame;
    if (Kind==EMiracle::Heal && FVector::Dist(C.Feet,Point)<=S.Magic.Radius+90.)
        Frame.See(B::Creature,1.-C.Damage,C.Damage);
    if (!Facing(C,Point) || !Visible(C,S,Island,Point,Store,Wood)) return Frame;
    if (Kind==EMiracle::Heal)
    {
        double Nearest=MAX_dbl;
        for (const auto& P:S.People)
        {
            if (!P.bAlive || P.bHeld || (PatientId>=0 ? PatientId!=P.Id : P.Health>=1.f)) continue;
            const double D=FVector::Dist(P.Position,Point);
            if (D>=Nearest || D>S.Magic.Radius+30.*P.Height || !Facing(C,P.Position) ||
                !Visible(C,S,Island,P.Position,INDEX_NONE)) continue;
            Nearest=D;
            Frame.See(B::Villager,P.Health,1.-P.Health,P.Id);
        }
    }
    else if (S.Towns.IsValidIndex(Store))
    {
        const auto& T=S.Towns[Store];
        if (Wood) Frame.See(B::StoredWood,T.Wood,FCalfStore::WoodDeficit(T),T.MapId);
        else Frame.See(B::StoredFood,T.Food,FCalfStore::FoodDeficit(T),T.MapId);
    }
    else if (!Wood)
    {
        const bool Court=S.IsWorshipSite(Point);
        Frame.See(Court ? B::Worship : B::LooseFood,NearbyFood(S,Point,&C,&Island),Court && HungryWitness(C,S) ? 1. : 0.);
    }
    return Frame;
}

void FCalfLessons::TrackHand(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    FVector Point,int32 Store,bool Wood)
{
    if (!C.Attached || C.Mode!=0 || C.Time<NextHand || !Alert(C,S) || Casting!=EMiracle::None) return;
    NextHand=C.Time+.13;
    if (!Visible(C,S,Island,Point,Store,Wood)) return;
    Focus=Point;
    LookUntil=C.Time+.42;
}

void FCalfLessons::Delivery(const FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island,
    FVector Point,int32 Store,bool Wood,const FCalfWitness& Before)
{
    using B=ECalfBenefit;
    const B Benefit=Wood ? B::StoredWood : B::StoredFood;
    if (Before.Facts[int32(Benefit)].Value<0.) return;
    const auto After=Witness(C,S,Island,EMiracle::None,Point,Store,Wood);
    if (After.Facts[int32(Benefit)].Value<0.) return;
    if (Mentor.Watch(Mentor.NextEvent(),ECalfTeacher::Player,ECalfMeans::Carry,Before,After,C.Attached && C.Mode==0))
    {
        Focus=Point;
        LookUntil=C.Time+.8;
        if (C.Attached && C.Mode==0) S.Report(TEXT("Krowa widziała dostawę"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_MENTOR delivery %s"),*Mentor.Describe());
    }
}

void FCalfLessons::WatchWorkers(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island)
{
    if (C.Time<NextWorker || Mentor.Frozen) return;
    NextWorker=C.Time+.25;
    // Follow at most one visible load. A worker putting something down
    // is not a delivery unless the same visible stock actually increases.
    if (Carrier>=0)
    {
        const auto* Person=C.Perception.Person(Carrier);
        const auto* Store=C.Perception.Store(Depot);
        if (Person && Person->Visible && Store && Store->Visible &&
            FVector::Dist2D(Person->Point,Store->Point)<2400.)
        {
            if (Person->PuttingDown && Person->Amount>0) return;
            if (!Person->Amount)
            {
                const auto After=Witness(C,S,Island,EMiracle::None,Store->Point,Depot,Timber);
                Mentor.Watch(Mentor.NextEvent(),ECalfTeacher::Worker,ECalfMeans::Carry,Cargo,After,false);
            }
        }
        Carrier=INDEX_NONE;
    }
    for (const auto& Person:C.Perception.People)
    {
        if (!Person.Visible || Person.Amount<=0 || !Person.PuttingDown) continue;
        for (const auto& Store:C.Perception.Stores)
        {
            if (!Store.Visible || FVector::Dist2D(Person.Point,Store.Point)>2400.) continue;
            Timber=Person.Wood;
            Cargo=Witness(C,S,Island,EMiracle::None,Store.Point,Store.Index,Timber);
            Carrier=Person.Id;
            Depot=Store.Index;
            return;
        }
    }
}

bool FCalfLesson::Record(int64 Turn,bool Training)
{
    if (WaitTurns(Turn)>0) return false;
    SeenTurn=Turn;
    if (Known()) return false;
    Points+=Training ? 3 : 1;
    if (Training) Practice=!Known();
    return true;
}

void FCalfLessons::Learn(FEdenCalf& C,const FVillageSimulation& S,EMiracle Kind,FVector Point,int32 Store,bool Self,
    const FCalfWitness& Before,const FCalfWitness& After)
{
    const bool Training=C.Attached && C.Mode==0;
    auto& Lesson=Kind==EMiracle::Food ? Food : Heal;
    if (Lesson.WaitTurns(C.BodyTurns)>0 || !Mentor.Watch(Mentor.NextEvent(),ECalfTeacher::Player,
        MethodOf(Kind),Before,After,Training)) return;
    const bool Advanced=Lesson.Record(C.BodyTurns,Training);
    if (Training)
    {
        if (Kind==EMiracle::Food)
        {
            // A late glance can support one imitation at a visible destination.
            // Only a before-and-after pair contributes evidence of a shortage.
            FoodUse=S.Towns.IsValidIndex(Store) ? ERecipient::Store :
                S.IsWorshipSite(Point) ? ERecipient::Court : ERecipient::Ground;
            FoodStore=Store;
            FoodSite=Point;
            RepeatFood=true;
        }
        else if (Self) HealUse=ERecipient::Self;
        else if (Mentor.KnowsUse(ECalfBenefit::Villager)) HealUse=ERecipient::Person;
    }
    if (!Advanced) return;
    Flash=Kind;
    FlashAt=C.Time;
    C.NextIdle=FMath::Max(C.NextIdle,C.Time+3.);
    UE_LOG(LogTemp,Display,TEXT("EDEN_LESSON spell=%s turn=%lld training=%d points=%d percent=%d"),
        Kind==EMiracle::Food ? TEXT("Food") : TEXT("Heal"),C.BodyTurns,Training,Lesson.Points,Lesson.Percent());
    UE_LOG(LogTemp,Display,TEXT("EDEN_MENTOR observe %s"),*Mentor.Describe());
}

void FCalfLessons::Observe(FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    EMiracle Kind,FVector Point,int32 Store,bool Self,const FCalfWitness* Before)
{
    if (Before)
    {
        double& Last=Kind==EMiracle::Food ? LastFoodDemo : LastHealDemo;
        if (Last>=S.Magic.CastAt) return;
        Last=S.Magic.CastAt;
    }
    Pending=EMiracle::None;
    if (Kind==EMiracle::None || !Alert(C,S) || Casting!=EMiracle::None ||
        (!Self && !Visible(C,S,Island,Point,Store))) return;
    const bool Training=C.Attached && C.Mode==0;
    if (Training)
    {
        Focus=Point;
        LookUntil=C.Time+1.6;
        // A quick click may come before the head has finished turning.
        // Allow a look at the live impact, never at an expired effect.
        if (!Self && !Facing(C,Point))
        {
            Pending=Kind;
            PendingUntil=C.Time+1.;
            PendingPoint=Point;
            PendingStore=Store;
            return;
        }
    }
    if (Self || Facing(C,Point))
    {
        const auto Prior=Before ? *Before : FCalfWitness{};
        const auto After=Witness(C,S,Island,Kind,Point,Store,false,Prior.Facts[int32(ECalfBenefit::Villager)].Subject);
        Learn(C,S,Kind,Point,Store,Self,Prior,After);
    }
}

bool FCalfLessons::PatientInReach(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    int32 Index) const
{
    if (Index==INDEX_NONE) return C.Damage>0.;
    if (!S.People.IsValidIndex(Index)) return false;
    const auto& P=S.People[Index];
    return P.bAlive && !P.bHeld && P.Health<1.f && Facing(C,P.Position) &&
        Visible(C,S,Island,P.Position,INDEX_NONE);
}

bool FCalfLessons::CanCast(const FEdenCalf& C,const FVillageSimulation& S) const
{
    return !C.Holding() && C.Input==FEdenCalf::EInput::Idle &&
        S.Magic.Selected==EMiracle::None && C.SpellUntil<=0. && C.Time>=LookUntil &&
        C.Time-FlashAt>=3. && C.Time-CastAt>=10.;
}

bool FCalfLessons::WantsToCast(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island) const
{
    // The caller owns the route. Only an autonomous walk may yield to a cast.
    return Casting==EMiracle::None && C.Time>=NextChoice && Alert(C,S,PlanPile) && CanCast(C,S) &&
        Choose(C,S,Island).Kind!=EMiracle::None;
}

bool FCalfLessons::CanMakePile(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island) const
{
    if (!Food.Known() || (FoodUse!=ERecipient::Ground && !Mentor.KnowsUse(ECalfBenefit::LooseFood)) ||
        C.Time<Food.NextUse || Power<Cost(S,EMiracle::Food) || !Alert(C,S,true) || !CanCast(C,S) ||
        (Casting!=EMiracle::None && !PlannedCast)) return false;
    if (!PlanPile) return true;
    FVector Projected;
    return Facing(C,PlanSite) && Visible(C,S,Island,PlanSite,INDEX_NONE) &&
        S.Nav.Project(PlanSite,Projected,180.f) && FVector::Dist2D(PlanSite,Projected)<181.;
}

FCalfLessons::FAim FCalfLessons::Choose(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    FCalfExperience* Trace) const
{
    using B=ECalfBenefit;
    FAim Choice;
    double Best=0.;
    bool First=true;
    auto Offer=[&](FAim Aim,double Need,double Affinity,bool Imitate,bool Planned=false)
    {
        const bool Self=Aim.Use==B::Creature,Healing=Aim.Kind==EMiracle::Heal;
        const bool Survival=Planned && C.Hunger>=C.HungerThreshold;
        const bool Helping=!Self && !Survival;
        const bool Emergency=Healing && Need>=.88;
        if (C.Attached && C.Mode==2 && Helping && !Emergency) return;
        const double Value=Mentor.CastPriority(Aim.Use,Need,Affinity,Imitate);
        if (!Planned && Value<=0.) return;
        auto& Why=Aim.Credit;
        Why=FCalfExperience::Causes(C,Self ? ECalfDrive::Safety : Survival ? ECalfDrive::Eat :
            Imitate && Need<=0. ? ECalfDrive::Curiosity : ECalfDrive::Help,
            Need,Imitate ? 1. : Mentor.KnowsUse(Aim.Use) ? .65 : .25,
            Self ? C.Experience.Fear : C.Experience.Attachment);
        if (Imitate) Why.Object=Why.Method=ECalfOrigin::Suggested;
        Why.Known=CalfFeature::Grain|CalfFeature::Injured|CalfFeature::Person|CalfFeature::NearStore|
            CalfFeature::Shortage|CalfFeature::Hungry|CalfFeature::Bystander;
        Aim.Context=Healing ? CalfFeature::Injured|(Self ? 0 : CalfFeature::Person) :
            CalfFeature::Grain|(Aim.Use==B::StoredFood ? CalfFeature::NearStore : 0)|
            (Aim.Use==B::Worship ? CalfFeature::Bystander : 0)|(Need>0. && Helping ? CalfFeature::Shortage : 0);
        if (C.Hunger>=C.HungerThreshold) Aim.Context|=CalfFeature::Hungry;
        const double Activation=C.Experience.Drive(Why);
        const auto Opinion=C.Experience.Model.Predict(ECalfUse::Cast,Aim.Context,Why.Known,Why.Drive);
        // The recipient gets the main share of feedback. The general model
        // contributes a small contextual correction, not a second full vote.
        const double Utility=Planned ? 3. : Value*(.82+.18*Activation);
        const double Leash=C.Attached && C.Mode==1 && Helping ? .22*Need : 0.;
        const double Expense=.10*Cost(S,Aim.Kind)+.03*FVector::Dist2D(C.Feet,Aim.Point)/Sight(C);
        const double Score=Utility+Leash-Expense+.08*Opinion.Score;
        Aim.Expected=Value;
        if (Trace)
        {
            if (First) { Trace->Options.Reset(); First=false; }
            Trace->Offer({ECalfUse::Cast,Aim.Person>=0 ? Aim.Person : Aim.Store,Activation,Utility+Leash,
                Expense,Opinion.Score,Score,Planned ? TEXT("planned-pile") : Imitate ? TEXT("imitate") :
                Self ? TEXT("self-heal") : Healing ? TEXT("heal") : TEXT("food")});
        }
        if (Score>Best) { Best=Score; Choice=Aim; }
    };
    auto Ready=[&](const FCalfLesson& Lesson,EMiracle Kind)
    {
        return (Lesson.Known() || (Lesson.Practice && Lesson.Points>=Lesson.Required*.5f)) &&
            C.Time>=Lesson.NextUse && Power>=Cost(S,Kind);
    };
    const bool Hungry=C.Hunger>=1.-C.LowEnergy;
    if (!Hungry && Ready(Heal,EMiracle::Heal))
    {
        const bool Transfer=Mentor.KnowsUse(B::Villager) || Mentor.KnowsUse(B::Creature);
        if ((Transfer || HealUse==ERecipient::Self) && C.Damage>0.)
            Offer({EMiracle::Heal,C.Feet,INDEX_NONE,INDEX_NONE,B::Creature},C.Damage,0.,false);
        if (Transfer || HealUse==ERecipient::Person)
        {
            for (const auto& P:C.Perception.People)
            {
                if (!P.Visible || P.Health>=1. || !PatientInReach(C,S,Island,P.Id)) continue;
                Offer({EMiracle::Heal,P.Point,P.Id,INDEX_NONE,B::Villager},1.-P.Health,
                    C.Perception.Affinity(P.Id),false);
            }
        }
    }
    if (!Ready(Food,EMiracle::Food)) return Choice;
    if (PlanPile && CanMakePile(C,S,Island))
        Offer({EMiracle::Food,PlanSite,INDEX_NONE,INDEX_NONE,B::LooseFood},C.Hunger,0.,false,true);
    if (Hungry) return Choice;
    // When the purpose is clear but the horn is not mastered, yield to the
    // physical planner only if both a source and a deficit are actually known.
    if (!Food.Known() && C.Perception.Places.ContainsByPredicate([&](const FCalfPlace& P)
        { return P.Visible && P.Object.Kind==ECalfObject::Food &&
            FVector::Dist2D(C.Feet,P.Point)<3000. && !S.IsWorshipSite(P.Point); }))
    {
        for (const auto& T:C.Perception.Stores)
            if (T.Known() && T.FoodSpace>0 && Mentor.DeliveryBias(true,T.FoodNeed)*T.Confidence>.18) return Choice;
    }
    // Visible stores can compete across towns. A remembered demonstration
    // supplies one imitation, never a permanent instruction to fill that store.
    if (FoodUse==ERecipient::Store || Mentor.KnowsUse(B::StoredFood))
    {
        for (const auto& T:C.Perception.Stores)
        {
            if (!T.Visible || T.FoodSpace<=0 || T.FoodNeed<=0. || !Facing(C,T.Point) ||
                !Visible(C,S,Island,T.Point,T.Index)) continue;
            Offer({EMiracle::Food,T.Point,INDEX_NONE,T.Index,B::StoredFood},T.FoodNeed,0.,false);
        }
    }
    if (RepeatFood && FoodUse==ERecipient::Store && FVector::Dist2D(C.Feet,FoodSite)<=Sight(C))
    {
        const auto* T=C.Perception.Store(FoodStore);
        if (!T || !T->Visible || T->FoodSpace>0)
            Offer({EMiracle::Food,FoodSite,INDEX_NONE,FoodStore,B::StoredFood},
                T && T->Visible ? T->FoodNeed : 0.,0.,true);
    }
    if ((FoodUse==ERecipient::Ground || FoodUse==ERecipient::Court) &&
        Facing(C,FoodSite) && Visible(C,S,Island,FoodSite,INDEX_NONE))
    {
        const bool Court=FoodUse==ERecipient::Court;
        const bool Need=Court && HungryWitness(C,S) && !NearbyFood(S,FoodSite,&C,&Island);
        Offer({EMiracle::Food,FoodSite,INDEX_NONE,INDEX_NONE,Court ? B::Worship : B::LooseFood},
            Need ? 1. : 0.,0.,RepeatFood);
    }
    return Choice;
}

bool FCalfLessons::Release(FEdenCalf& C,FVillageSimulation& S)
{
    auto& Lesson=Casting==EMiracle::Food ? Food : Heal;
    const bool Imitating=RepeatFood && CastStore==FoodStore;
    if (Casting==EMiracle::Food) RepeatFood=false;
    if (!Lesson.Known())
    {
        // Practice consumes one demonstration. Only observing a cast grants points.
        Lesson.Practice=false;
        S.Report(TEXT("Krowa próbuje powtórzyć cud. Pokaż go jeszcze raz."));
        return false;
    }
    if (Casting==EMiracle::Heal)
    {
        if (!S.ApplyHealing(Target,&C)) return false;
        if (Patient>=0) C.Perception.Meet(Patient,.35,Target,C.Time,ECalfEvent::Rescue);
    }
    else
    {
        if (CastStore>=0)
        {
            if (!S.Towns.IsValidIndex(CastStore)) return false;
            const auto& T=S.Towns[CastStore];
            if (!T.Store.Equals(Target,1.) || T.Food+T.IncomingFood>=T.MaxFood ||
                (!Imitating && T.FoodNeed()<=0.f)) return false;
        }
        else
        {
            FVector Land;
            if (!S.Nav.Project(Target,Land,180.f)) return false;
            Target=Land;
        }
        const int32 Before=CastStore>=0 ? S.Towns[CastStore].Food : NearbyFood(S,Target);
        S.DeliverMiracleFood(Target,CastStore,S.Magic.FoodUnits);
        const int32 After=CastStore>=0 ? S.Towns[CastStore].Food : NearbyFood(S,Target);
        if (After<=Before) return false;
    }
    S.Observe(EBeliefEvent::Creature,Target,1);
    Power=FMath::Max(0.,Power-Cost(S,Casting));
    Lesson.NextUse=C.Time+RestSeconds*(1.-Lesson.Preference);
    ReleaseHand=CastHand;
    LastCast=Casting;
    LastUse=CastUse;
    CastAt=C.Time;
    Rated=false;
    S.Report(Casting==EMiracle::Food ? TEXT("Krowa przywołała jedzenie") : TEXT("Krowa rzuciła cud leczenia"));
    return true;
}

bool FCalfLessons::Assess(double Now,bool Reward,double Strength)
{
    if (!CanAssess(Now)) return false;
    Rated=true;
    if (Mentor.Frozen) return true;
    auto& Lesson=LastCast==EMiracle::Food ? Food : Heal;
    const double Weight=FMath::Clamp(Strength,0.,1.);
    Mentor.Rate(LastUse,Reward,Weight*.75);
    Lesson.Preference=FMath::Clamp(Lesson.Preference+Weight*(Reward ? .05 : -.05),-.6,.6);
    Lesson.NextUse=CastAt+RestSeconds*(1.-Lesson.Preference);
    return true;
}

EMiracle FCalfLessons::Tick(FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island,bool Busy,double Seconds)
{
    const bool Awake=!Busy && Alert(C,S);
    auto& E=C.Experience;
    auto Abort=[&](const TCHAR* Reason)
    {
        if (CastingId && E.Plan.Id==CastingId) E.Cancel(Reason);
        CastingId=0;
        Casting=EMiracle::None;
        PlannedCast=false;
        return EMiracle::None;
    };
    const bool Training=C.Attached && C.Mode==0;
    const auto& M=S.Magic;
    if (Awake && M.Selected==EMiracle::None && Casting==EMiracle::None) WatchWorkers(C,S,Island);
    else Carrier=INDEX_NONE;
    if (!Awake || !Training || C.Time>PendingUntil) Pending=EMiracle::None;
    if (Pending!=EMiracle::None && Facing(C,PendingPoint))
    {
        if (Visible(C,S,Island,PendingPoint,PendingStore))
            Learn(C,S,Pending,PendingPoint,PendingStore,false,{},{});
        Pending=EMiracle::None;
    }
    if (Awake && Training && M.Selected!=EMiracle::None && Pending==EMiracle::None)
    {
        // Throttle the HUD ray only. Observe always checks the live target.
        if (C.Time>=NextSight)
        {
            const bool Clear=Visible(C,S,Island,M.Aim,M.Selected==EMiracle::Food ? S.StoreHover : INDEX_NONE);
            if (Clear) { Focus=M.Aim; LookUntil=C.Time+.35; }
            Watching=Clear && Facing(C,M.Aim);
            NextSight=C.Time+S.Step;
        }
    }
    else { Watching=false; NextSight=0.; }
    // Hunger should not permanently lock out a known way of making food.
    // It still prevents studying, casual imitation and casting for others.
    if (!Busy && Alert(C,S,true)) Power=FMath::Min(1.,Power+Seconds/RestSeconds);
    if ((!Awake && (Busy || !PlanPile || !CanMakePile(C,S,Island))) ||
        C.Path.IsValidIndex(C.Waypoint) || !CanCast(C,S)) return Abort(TEXT("cast-interrupted"));
    if (CastingId && E.Plan.Id!=CastingId) return Abort(TEXT("cast-replaced"));
    if (Casting==EMiracle::None)
    {
        if (C.Time<NextChoice || (Food.Points==0 && Heal.Points==0)) return EMiracle::None;
        NextChoice=C.Time+.5;
        const auto Aim=Choose(C,S,Island,&E);
        if (Aim.Kind==EMiracle::None) return EMiracle::None;
        Casting=Aim.Kind;
        Patient=Aim.Person;
        CastStore=Aim.Store;
        CastUse=Aim.Use;
        Target=Aim.Point;
        PlannedCast=PlanPile && CastUse==ECalfBenefit::LooseFood && Target.Equals(PlanSite,1.);
        if (E.Plan.Id) E.Cancel(TEXT("cast-priority"));
        E.Decide(Casting==EMiracle::Food ? ECalfObject::Food : Patient>=0 ? ECalfObject::Person : ECalfObject::None,
            ECalfUse::Cast,Aim.Context,Patient>=0 ? Patient : CastStore,Target,C.Time,Aim.Credit,Aim.Expected);
        CastingId=E.Plan.Id;
        CastStart=C.Time;
        C.NextIdle=C.Time+Windup+2.;
    }
    if (PlannedCast && (!PlanPile || !Target.Equals(PlanSite,1.) || !CanMakePile(C,S,Island)))
        return Abort(TEXT("pile-plan-invalid"));
    if (Casting==EMiracle::Heal)
    {
        if (!PatientInReach(C,S,Island,Patient)) return Abort(TEXT("patient-lost-or-healthy"));
        Target=Patient<0 ? C.Feet : S.People[Patient].Position;
    }
    if (C.Time-CastStart<Windup) return EMiracle::None;
    const bool Contact=CastUse==ECalfBenefit::Creature ||
        (Facing(C,Target) && Visible(C,S,Island,Target,CastStore));
    const bool Success=Contact && Release(C,S);
    if (Contact)
    {
        Mentor.Practice(MethodOf(Casting),Success);
        E.Confirm(C.Time,Success);
        if (Success) C.Spell=E.Outcome;
    }
    else
    {
        if (Casting==EMiracle::Food) RepeatFood=false;
        E.Cancel(TEXT("impact-out-of-view"));
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_MENTOR cast=%d recipient=%d target=%d visible=%d success=%d power=%.2f"),
        int32(Casting),int32(CastUse),Patient>=0 ? Patient : CastStore,Contact,Success,Power);
    if (Success && Casting==EMiracle::Food && S.Towns.IsValidIndex(CastStore))
    {
        const auto& T=S.Towns[CastStore];
        if (Island.Items.IsValidIndex(T.StorageItem))
            Target=Island.Items[T.StorageItem].Original.TransformPosition(T.StockTop(false));
    }
    Casting=EMiracle::None;
    CastingId=0;
    PlannedCast=false;
    NextChoice=C.Time+3.;
    return Success ? LastCast : EMiracle::None;
}
