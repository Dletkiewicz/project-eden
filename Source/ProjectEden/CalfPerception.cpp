#include "CalfPerception.h"
#include "CalfLead.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace CalfSenses
{
// Tuned for the first island. At most 4 people, 2 buildings, 3 supply
// sites, 3 props and the hand receive detailed sight tests at each scan.
// Up to four more rays can confirm an apparently empty remembered site.
constexpr double Period=1./6.,Near=3100.,Far=14500.;
constexpr int32 PileBudget=48;
using K=ECalfObject;
using Source=ECalfEvidence;

bool Matches(const FCalfObject& A,const FCalfObject& B)
{
    if (A.Kind!=B.Kind) return false;
    return A.Supply() ? FVector::DistSquared2D(A.Point,B.Point)<1. : A.Index==B.Index;
}

bool Facing(const FEdenCalf& C,FVector Point,double Range)
{
    const FVector Offset=Point-C.Feet;
    const double Distance=Offset.SizeSquared2D();
    if (Distance>Range*Range) return false;
    const double Angle=FMath::Abs(FMath::FindDeltaAngleDegrees(C.Yaw+C.Look*14.,Offset.Rotation().Yaw));
    return Distance<=180.*180. || Angle<=(Distance>Near*Near ? 85. : 120.);
}

bool Sight(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    FVector Point,int32& Rays,int32 Target=INDEX_NONE)
{
    const FVector Eye=C.Feet+FVector(0,0,440.*C.Scale);
    if (!S.WorshipVisible(Eye,Point)) return false;
    const FVector Ray=Point-Eye;
    const int32 Steps=FMath::Clamp(FMath::CeilToInt(Ray.Size2D()/160.),3,96);
    for (int32 I=1;I<Steps;++I)
    {
        const FVector P=Eye+Ray*(double(I)/Steps);
        if (C.Lead->Nav.Ground(P)>P.Z) return false;
    }
    double Depth=Ray.Size()-15.;
    if (Depth<=0.) return true;
    ++Rays;
    const int32 Hit=Island.TraceScenery(Eye,Ray.GetSafeNormal(),Depth);
    return Hit==INDEX_NONE || Hit==Target;
}

template<typename T>
void Decay(TArray<T>& Rows,double Now,double Lifetime)
{
    for (auto& Row:Rows)
    {
        Row.Visible=false;
        if (Row.Source<Source::Empty)
            Row.Confidence=FMath::Clamp(1.-(Now-Row.LastSeen)/Lifetime,0.,1.);
    }
    Rows.RemoveAll([&](const T& Row){return Now-Row.LastSeen>Lifetime;});
}

template<typename T,typename Key>
T& Acquire(TArray<T>& Rows,int32 Capacity,Key Match)
{
    if (auto* Existing=Rows.FindByPredicate(Match)) return *Existing;
    if (Rows.Num()<Capacity) return Rows.AddDefaulted_GetRef();
    int32 Worst=0;
    for (int32 I=1;I<Rows.Num();++I)
        if (Rows[I].Confidence<Rows[Worst].Confidence ||
            (Rows[I].Confidence==Rows[Worst].Confidence && Rows[I].LastSeen<Rows[Worst].LastSeen))
            Worst=I;
    Rows[Worst]=T{};
    return Rows[Worst];
}

void Seen(FCalfObservation& What,FVector Point,double Now)
{
    What.Point=Point;
    What.LastSeen=Now;
    What.Confidence=1.;
    What.Visible=true;
    What.Source=Source::Sight;
}

double Salience(const FCalfEpisode& E,double Now)
{
    return (.1+FMath::Abs(E.Emotion)+FMath::Abs(E.Rating)+.35*FMath::Abs(E.Outcome))/
        (1.+FMath::Max(0.,Now-E.When)/90.);
}
}

FCalfPerception::FCalfPerception()
{
    Recall=!FParse::Param(FCommandLine::Get(),TEXT("EdenNoRecall"));
    Frozen=FParse::Param(FCommandLine::Get(),TEXT("EdenFreezeMind"));
}

// Estimate the deficit from visible stocks. Only PutStock has access to
// the authoritative reservation ledger (including out-of-sight carriers).
double FCalfStore::FoodDeficit(const FVillageTown& Town)
{
    const double Target=double(Town.MealBudget)*Town.FoodFactor;
    return Target>0. ? FMath::Square(FMath::Clamp(1.-Town.Food/Target,0.,1.)) : 0.;
}

double FCalfStore::WoodDeficit(const FVillageTown& Town)
{
    if (Town.WoodLow<=0.f || Town.WoodHigh<=0.f) return 0.;
    return FMath::Clamp(1.-double(Town.Wood)/Town.WoodLow,0.,1.)*
        FMath::Square(FMath::Clamp(1.-double(Town.Wood)/Town.WoodHigh,0.,1.));
}

void FCalfPerception::Notice(FVector Point,double Value,double Now)
{
    if (Now<AttentionUntil && Value<Interest+.15) return;
    Attention=Point;
    AttentionUntil=Now+FMath::Clamp(Value*.8,.3,1.35);
    Interest=Value;
}

void FCalfPerception::Hear(FVector Feet,FVector Source,double Now)
{
    if (Now<NextSound || FVector::DistSquared2D(Feet,Source)>1800.*1800.) return;
    // A work sound conveys a rough direction, never a hidden actor transform.
    const double Bearing=FMath::RoundToDouble((Source-Feet).Rotation().Yaw/30.)*30.;
    Sound=Feet+FRotator(0,Bearing,0).Vector()*950.+FVector(0,0,190.);
    Heard=true;
    HeardUntil=Now+.95;
    NextSound=Now+3.4;
    Notice(Sound,.64,Now);
}

void FCalfPerception::ObserveObject(const FCalfObject& Object,double Ground,double Now)
{
    auto& Row=CalfSenses::Acquire(Places,MaxPlaces,[&](const FCalfPlace& P)
        { return CalfSenses::Matches(P.Object,Object); });
    const bool Fresh=!Row.Known() || FVector::DistSquared2D(Row.Point,Object.Point)>150.*150.;
    if (Fresh) Notice(Object.Point,Object.Supply() ? 1.15 : .86,Now);
    Row.Object=Object;
    Row.CheckedPiles=0;
    Row.Ground=Ground;
    CalfSenses::Seen(Row,Object.Point,Now);
}

void FCalfPerception::ScanVillage(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    FVector Hand,bool Offering,bool Playing)
{
    using namespace CalfSenses;
    const double Now=C.Time;
    if (Now+1.e-7<NextVillage) return;
    Clock=Now;
    NextVillage=Now+Period;
    if (AwaitingRoster && !S.People.IsEmpty() && !S.Towns.IsEmpty() && !Island.Items.IsEmpty())
    {
        // The current save stores the mind only. On loading a fresh island
        // its append-only birth IDs can be reassigned to unrelated people.
        // Only reconcile at registration, never on a lost sighting or stream-out.
        const int32 Population=S.People.Num()-S.Births;
        const auto OutsideRoster=[&](const auto& Row){return Row.Id>=Population;};
        People.RemoveAll(OutsideRoster);
        Relations.RemoveAll(OutsideRoster);
        Episodes.RemoveAll(OutsideRoster);
        // Split rocks append fragments to the scene and reuse these IDs on
        // the next island. Keep original IDs and anonymous supply sites only.
        Places.RemoveAll([&](const FCalfPlace& PlaceRow)
        {
            if (PlaceRow.Object.Supply()) return false;
            const int32 Index=PlaceRow.Object.Index;
            if (!Island.Items.IsValidIndex(Index)) return true;
            const int32 Parent=Island.Items[Index].RockParent;
            return Parent!=INDEX_NONE && Parent!=Index;
        });
        for (auto& StoreRow:Stores)
            StoreRow.Index=S.Towns.IndexOfByPredicate([&](const FVillageTown& Town)
                {return Town.MapId==StoreRow.MapId;});
        Stores.RemoveAll([](const FCalfStore& T){return T.Index==INDEX_NONE;});
        AwaitingRoster=false;
    }
    ++Scans;
    RayCount=BodyChecks=PileChecks=0;
    Decay(People,Now,14.);
    Decay(Stores,Now,220.);
    Decay(Places,Now,150.);
    Heard=HeardUntil>Now;
    HandSeen=HandOffering=false;
    if (C.Resting || C.Close || !C.Lead) return;
    const bool Studying=C.Attached && C.Mode==0;
    const FVector Tip=Hand+FVector(0,0,190.);
    if (Facing(C,Tip,Studying ? 4500. : Near) && Sight(C,S,Island,Tip,RayCount))
    {
        const bool Moved=FVector::DistSquared2D(HandPoint,Hand)>120.*120.;
        HandPoint=Hand;
        HandSeen=true;
        HandOffering=Offering;
        if ((Playing || Offering) && Now>=NextHand && (Moved || Offering || Studying))
        {
            Notice(Tip,Studying ? 1.75 : Offering ? 1.3 : .68,Now);
            NextHand=Now+(Studying ? .35 : 2.);
        }
    }

    int32 Buildings=0;
    for (int32 J=0;J<FMath::Min(8,S.Towns.Num()) && Buildings<2;++J)
    {
        const int32 I=TownCursor%S.Towns.Num();
        TownCursor=(I+1)%S.Towns.Num();
        const auto& T=S.Towns[I];
        if (!Island.Items.IsValidIndex(T.StorageItem) || !Facing(C,T.Store,5400.)) continue;
        const auto& Building=Island.Items[T.StorageItem];
        ++Buildings;
        const FVector Rim=Building.Original.TransformPosition(FVector(0.,0.,460.));
        if (!Sight(C,S,Island,Rim,RayCount,T.StorageItem)) continue;
        if (Building.bHarvested)
        {
            if (auto* Old=Stores.FindByPredicate([&](const FCalfStore& Known){return Known.MapId==T.MapId;}))
            {
                Old->Source=ECalfEvidence::Destroyed;
                Old->Confidence=0.;
            }
            continue;
        }
        auto& Row=Acquire(Stores,MaxStores,[&](const FCalfStore& Known){return Known.MapId==T.MapId;});
        Row.MapId=T.MapId;
        Row.Index=I;
        Seen(Row,T.Store,Now);
        Row.FoodNeed=FCalfStore::FoodDeficit(T);
        Row.WoodNeed=FCalfStore::WoodDeficit(T);
        Row.FoodSpace=FMath::Max(0,T.MaxFood-T.Food);
        Row.WoodSpace=FMath::Max(0,T.MaxWood-T.Wood);
    }

    // Interleave checks fairly. A current subject receives the first slot.
    const int32 N=S.People.Num();
    int32 Checked=0,Inspected=0;
    auto ObservePerson=[&](const FVillager& P)
    {
        // Retirement leaves an invisible row in the simulation. Its final
        // transform cannot supply evidence of death or a new location.
        if (!P.bAlive || P.bHeld) return;
        const bool Active=P.State==EVillageState::Working || P.State==EVillageState::Pickup ||
            P.State==EVillageState::Putdown || P.Amount>0;
        if (P.State==EVillageState::Working &&
            (P.Task==EVillageTask::Chop || P.Task==EVillageTask::Harvest)) Hear(C.Feet,P.Position,Now);
        const FVector Face=P.Position+FVector(0,0,145.*P.Height);
        if (!Facing(C,Face,Near)) return;
        ++Checked;
        if (!Sight(C,S,Island,Face,RayCount)) return;
        auto& Row=Acquire(People,MaxPeople,[&](const FCalfPerson& Other){return Other.Id==P.Id;});
        const bool Changed=!Row.Known() || (Active && !Row.Active) || Row.Health>P.Health+.1;
        if (Changed) Notice(Face,P.Health<.6 ? 1.4 : Active ? .87 : .44,Now);
        Seen(Row,P.Position,Now);
        Row.Id=P.Id;
        Row.Health=FMath::Clamp(double(P.Health),0.,1.);
        Row.Height=P.Height;
        Row.Hunger=P.Hunger;
        Row.Amount=P.Amount;
        Row.Wood=P.Cargo==EVillageResource::Wood;
        Row.PuttingDown=P.State==EVillageState::Putdown;
        Row.Active=Active;
        Row.Moving=P.State==EVillageState::Moving;
        Row.Available=!P.bPraying;
        Row.CanLift=FCalfObjects::CanLift(P);
    };
    const int32 Priority=C.Experiment.Goal.Kind==K::Person && !C.Objects.Holding() && !C.Objects.InFlight() ?
        C.Experiment.Goal.Index :
        C.Mind.Act==ECalfAct::Visit ? C.Activity.Subject : INDEX_NONE;
    if (S.People.IsValidIndex(Priority) && S.People[Priority].Id==Priority) ObservePerson(S.People[Priority]);
    const int32 Worker=C.Lessons.WatchingWorker();
    if (Worker!=Priority && S.People.IsValidIndex(Worker) && S.People[Worker].Id==Worker)
        ObservePerson(S.People[Worker]);
    while (Inspected<FMath::Min(96,N) && Checked<4)
    {
        const int32 I=PersonCursor%N;
        PersonCursor=(I+1)%N;
        ++Inspected;
        if (I!=Priority && I!=Worker) ObservePerson(S.People[I]);
    }
    // At arm's length the old location can be checked even if the person
    // moved to an occluded spot. Neither a missing row nor a held person
    // discloses a destination, and neither is recorded as a death.
    if (Priority>=0)
    {
        auto* Old=People.FindByPredicate([&](const FCalfPerson& P){return P.Id==Priority;});
        if (Old && !Old->Visible && Old->Known() && Facing(C,Old->Point,840.) &&
            Sight(C,S,Island,Old->Point+FVector(0,0,125.),RayCount))
        {
            Old->Source=ECalfEvidence::Empty;
            Old->Confidence=.09;
            Old->Available=Old->CanLift=false;
            Old->LastSeen=Now;
            Notice(Old->Point+FVector(120.,210.,120.),.78,Now);
        }
    }

    const auto& Piles=S.Supply.Piles;
    int32 Supplies=0;
    while (PileChecks<FMath::Min(PileBudget,Piles.Num()) && Supplies<3)
    {
        const int32 J=PileCursor%Piles.Num();
        PileCursor=(J+1)%Piles.Num();
        ++PileChecks;
        FCalfObject O;
        if (!FCalfObjects::DescribePile(S,J,O) || !Facing(C,O.Point,Near)) continue;
        ++Supplies;
        if (Sight(C,S,Island,O.Point,RayCount)) ObserveObject(O,Piles[J].Point.Z,Now);
    }
    // Absence must be verified by looking at the remembered site itself.
    // Hover, temporarily reserved stock and an occluded site are not absence.
    int32 Verified=0;
    for (int32 I=0;I<Places.Num() && Verified<2;++I)
    {
        auto& Row=Places[SiteCursor%Places.Num()];
        SiteCursor=(SiteCursor+1)%Places.Num();
        if (!Row.Object.Supply() || !Row.Known() || Row.Visible) continue;
        if (!Facing(C,Row.Point,1800.)) { Row.CheckedPiles=0; continue; }
        ++Verified;
        if (!Sight(C,S,Island,Row.Point,RayCount)) { Row.CheckedPiles=0; continue; }
        // RemoveAtSwap may have replaced a slot examined on the last pass.
        if (Row.PileCount!=Piles.Num()) Row.CheckedPiles=0;
        Row.PileCount=Piles.Num();
        const auto Resource=Row.Object.Kind==K::Food ? EVillageResource::Food : EVillageResource::Wood;
        const int32 End=FMath::Min(Piles.Num(),Row.CheckedPiles+PileBudget);
        bool Present=false;
        while (Row.CheckedPiles<End)
        {
            const auto& P=Piles[Row.CheckedPiles++];
            ++PileChecks;
            if (P.Kind==Resource && P.Count>0 && FVector::DistSquared2D(P.Point,Row.Point)<1.)
            {
                Row.CheckedPiles=0;
                Present=true;
                break;
            }
        }
        if (!Present && Row.CheckedPiles>=Piles.Num()) Remove(Row.Object,Now);
    }
}

void FCalfPerception::Scan(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
    AEdenCamera& Cam,FVector Hand,bool Offering,bool Playing)
{
    using namespace CalfSenses;
    ScanVillage(C,S,Island,Hand,Offering,Playing);
    if (C.Time+1.e-7<NextProps || C.Resting || C.Close || !C.Lead || C.Objects.Holding()) return;
    NextProps=C.Time+Period;
    TArray<FCalfObject> Props;
    BodyChecks=C.Objects.CollectWorld(Cam,Props,Far,&BodyCursor);
    int32 Checked=0;
    for (int32 I=0;I<Props.Num() && Checked<3;++I)
    {
        const auto& O=Props[I];
        if (O.Supply() || !Facing(C,O.Point,Far)) continue;
        ++Checked;
        if (Sight(C,S,Island,O.Point,RayCount,O.Index)) ObserveObject(O,C.Lead->Nav.Ground(O.Point),C.Time);
    }
    for (int32 I=0;I<Places.Num();++I)
    {
        auto& Row=Places[EmptyCursor%Places.Num()];
        EmptyCursor=(EmptyCursor+1)%Places.Num();
        const auto& O=Row.Object;
        if (O.Supply() || !Row.Known() || Row.Visible || !Facing(C,Row.Point,1250.)) continue;
        if (Sight(C,S,Island,Row.Point,RayCount,O.Index) && !C.Objects.AtRememberedSite(Cam,O))
            Remove(O,C.Time);
        break;
    }
}

const FCalfPerson* FCalfPerception::Person(int32 Id) const
{
    return People.FindByPredicate([&](const FCalfPerson& P){return P.Id==Id && P.Known();});
}

const FCalfStore* FCalfPerception::Store(int32 Index) const
{
    return Stores.FindByPredicate([&](const FCalfStore& T){return T.Index==Index && T.Known();});
}

const FCalfPlace* FCalfPerception::Place(const FCalfObject& What) const
{
    return Places.FindByPredicate([&](const FCalfPlace& P){return CalfSenses::Matches(P.Object,What);});
}

void FCalfPerception::FoodPoints(TArray<FVector>& Out) const
{
    Out.Reset();
    for (const auto& Row:Places)
        if (Row.Known() && Row.Object.Kind==ECalfObject::Food)
            Out.Emplace(Row.Point.X,Row.Point.Y,Row.Ground);
}

bool FCalfPerception::KnowsFood(FVector Point) const
{
    const auto* Row=Place(FCalfObject{ECalfObject::Food,INDEX_NONE,Point});
    return Row && Row->Known();
}

bool FCalfPerception::Locate(FCalfObject& What) const
{
    if (What.Kind==ECalfObject::Person)
    {
        const auto* Row=Person(What.Index);
        if (!Row || !Row->CanLift || !Row->Available) return false;
        What.Point=Row->Point+FVector(0,0,85.*Row->Height);
        What.Radius=85.*Row->Height;
        What.Count=1;
        return true;
    }
    const auto* Row=Place(What);
    if (!Row || !Row->Known()) return false;
    What=Row->Object;
    return true;
}

void FCalfPerception::Collect(TArray<FCalfObject>& Out,FVector Feet,double Range) const
{
    Out.Reset();
    for (const auto& Row:Places)
        if (Row.Known() && FVector::DistSquared2D(Row.Point,Feet)<=Range*Range)
            Out.Add(Row.Object);
    for (const auto& Row:People)
    {
        if (!Row.Visible || !Row.CanLift || !Row.Available || FVector::DistSquared2D(Row.Point,Feet)>Range*Range)
            continue;
        if (Episodes.ContainsByPredicate([&](const FCalfEpisode& E)
            {return E.Id==Row.Id && Clock-E.When<45. && (E.Event==ECalfEvent::Gentle || E.Event==ECalfEvent::Fright);}))
            continue;
        FCalfObject O{ECalfObject::Person,Row.Id};
        if (Locate(O)) Out.Add(O);
    }
}

void FCalfPerception::Remove(const FCalfObject& What,double Now,bool Destroyed,bool Acquired)
{
    if (What.Kind==ECalfObject::Person)
    {
        if (auto* P=People.FindByPredicate([&](const FCalfPerson& Row){return What.Index==Row.Id;}))
        {
            P->CanLift=P->Available=P->Visible=false;
            P->Source=Destroyed ? ECalfEvidence::Destroyed : ECalfEvidence::Contact;
            P->Confidence=Destroyed ? 0. : 1.;
            P->LastSeen=Now;
        }
        return;
    }
    auto* P=Places.FindByPredicate([&](const FCalfPlace& Row){return CalfSenses::Matches(Row.Object,What);});
    if (!P || !P->Known()) return;
    P->Visible=false;
    P->Source=Destroyed ? ECalfEvidence::Destroyed : ECalfEvidence::Empty;
    P->Confidence=Destroyed ? 0. : .09;
    P->LastSeen=Now;
    if (Destroyed || Acquired) return;
    Remember({ECalfEvent::Search,INDEX_NONE,P->Point,Now,-.45,-.28});
    // Glance beside the former site. This point depends on the memory only.
    Notice(P->Point+FVector(245.,-145.,80.),1.2,Now);
}

void FCalfPerception::Remember(FCalfEpisode Episode)
{
    if (Frozen) return;
    Clock=FMath::Max(Clock,Episode.When);
    Episode.Outcome=FMath::Clamp(Episode.Outcome,-1.,1.);
    Episode.Emotion=FMath::Clamp(Episode.Emotion,-1.,1.);
    Episode.Rating=FMath::Clamp(Episode.Rating,-1.,1.);
    // Merge repetitions, never collapse a counterexample into its precedent.
    for (auto& E:Episodes)
    {
        if (E.Event!=Episode.Event || E.Id!=Episode.Id || FVector::DistSquared2D(E.Point,Episode.Point)>380.*380. ||
            E.Outcome*Episode.Outcome<0. || E.Rating*Episode.Rating<0. || Episode.When-E.When>28.) continue;
        Episode.Count=FMath::Min(E.Count+1,9999);
        if (Episode.Rating==0.) Episode.Rating=E.Rating;
        if (Episode.Outcome==0.) Episode.Outcome=E.Outcome;
        E=Episode;
        return;
    }
    if (Episodes.Num()==MaxEpisodes)
    {
        int32 Weakest=0;
        for (int32 I=1;I<Episodes.Num();++I)
            if (CalfSenses::Salience(Episodes[I],Clock)<CalfSenses::Salience(Episodes[Weakest],Clock)) Weakest=I;
        Episodes.RemoveAtSwap(Weakest);
    }
    Episodes.Add(Episode);
}

void FCalfPerception::Meet(int32 Id,double Value,FVector Point,double Now,ECalfEvent Event,double Rating)
{
    if (Frozen || Id<0) return;
    auto* R=Relations.FindByPredicate([&](const FCalfRelation& Row){return Id==Row.Id;});
    if (!R)
    {
        if (Relations.Num()==MaxRelations)
        {
            int32 Oldest=0;
            for (int32 I=1;I<Relations.Num();++I)
                if (Relations[I].LastMet<Relations[Oldest].LastMet) Oldest=I;
            Relations.RemoveAtSwap(Oldest);
        }
        R=&Relations.AddDefaulted_GetRef();
        R->Id=Id;
    }
    Value=FMath::Clamp(Value,-1.,1.);
    Rating=FMath::Clamp(Rating,-1.,1.);
    // A player's endorsement of a rough action does not make the villager
    // less frightened. Their actual response and appraisal remain separate.
    R->Familiarity+=.18*(1.-R->Familiarity);
    if (Value!=0.)
    {
        R->Trust=FMath::Lerp(R->Trust,Value,.31);
        R->Fear=FMath::Lerp(R->Fear,FMath::Max(-Value,0.),.41);
    }
    R->LastMet=Now;
    Remember({Event,Id,Point,Now,Value,.4*Value+.6*Rating,Rating});
}

double FCalfPerception::Affinity(int32 Id) const
{
    const auto* R=Relations.FindByPredicate([&](const FCalfRelation& Row){return Row.Id==Id;});
    const double Relationship=R ? .19*R->Familiarity+.5*R->Trust-.44*R->Fear : 0.;
    double Value=0.,Weight=0.;
    if (Recall) for (const auto& E:Episodes)
    {
        if (E.Id!=Id || Id<0) continue;
        const double W=1./FMath::Square(1.+FMath::Max(0.,Clock-E.When)/45.);
        Value+=W*(.55*E.Outcome+.45*E.Rating);
        Weight+=W;
    }
    // Pure query. Recall biases a decision, it does not reapply a lesson.
    return FMath::Clamp(Relationship+.44*Value/FMath::Max(1.,Weight),-1.,1.);
}

double FCalfPerception::RecallPlace(FVector Point) const
{
    if (!Recall) return 0.;
    double Value=0.,Weight=0.;
    for (const auto& E:Episodes)
    {
        if (E.Id>=0) continue;
        const double W=FMath::Max(0.,1.-FVector::Dist2D(E.Point,Point)/980.)/
            (1.+FMath::Max(0.,Clock-E.When)/45.);
        Value+=W*(.7*E.Outcome+.3*E.Emotion);
        Weight+=W;
    }
    return Value/FMath::Max(1.,Weight);
}

SIZE_T FCalfPerception::AllocatedBytes() const
{
    return Places.GetAllocatedSize()+Stores.GetAllocatedSize()+People.GetAllocatedSize()+
        Episodes.GetAllocatedSize()+Relations.GetAllocatedSize();
}

bool FCalfPerception::Stream(FArchive& Ar,double Now)
{
    const bool Load=Ar.IsLoading();
    if (Load)
    {
        *this=FCalfPerception();
        Clock=Now;
        AwaitingRoster=true;
    }
    const auto Size=[&](auto& Rows,int32 Limit)
    {
        int32 Count=Rows.Num();
        Ar<<Count;
        if (Ar.IsError() || Count<0 || Count>Limit) return false;
        if (Load) Rows.SetNum(Count);
        return true;
    };
    const auto Age=[&](double& At)
    {
        // A dormant profile does not age on the wall clock.
        double Elapsed=FMath::Clamp(Now-At,0.,1.e8);
        Ar<<Elapsed;
        if (!(Elapsed>=0. && Elapsed<=1.e8)) return false;
        if (Load) At=Now-Elapsed;
        return true;
    };
    const auto Point=[&](FVector& P)
    {
        Ar<<P.X<<P.Y<<P.Z;
        return FMath::Abs(P.X)<=1.e6 && FMath::Abs(P.Y)<=1.e6 && FMath::Abs(P.Z)<=1.e6;
    };
    const auto Unit=[](double Value){return Value>=0. && Value<=1.;};
    const auto Observation=[&](FCalfObservation& Row)
    {
        uint8 Evidence=uint8(Row.Source);
        Ar<<Evidence<<Row.Confidence;
        if (Ar.IsError() || Evidence>uint8(ECalfEvidence::Destroyed) ||
            !Unit(Row.Confidence) || !Point(Row.Point) || !Age(Row.LastSeen)) return false;
        Row.Source=ECalfEvidence(Evidence);
        if (Load) Row.Visible=false;
        return true;
    };
    if (!Size(Places,MaxPlaces)) return false;
    for (auto& Row:Places)
    {
        if (!Observation(Row)) return false;
        auto& O=Row.Object;
        uint8 Kind=uint8(O.Kind);
        int32 Id=O.Supply() ? INDEX_NONE : O.Index;
        Ar<<Kind<<Id<<O.Radius<<O.Count<<Row.Ground;
        if (Ar.IsError() || Kind<=uint8(ECalfObject::None) || Kind>=uint8(ECalfObject::Person) ||
            !(O.Radius>0. && O.Radius<=100.) || O.Count<=0 || O.Count>1000000 ||
            !(FMath::Abs(Row.Ground)<=1.e6)) return false;
        O.Kind=ECalfObject(Kind);
        if (O.Supply() ? Id!=INDEX_NONE : Id<0 || Id>10000000) return false;
        if (Load) { O.Index=Id; O.Point=Row.Point; }
    }
    if (!Size(Stores,MaxStores)) return false;
    for (auto& Row:Stores)
    {
        if (!Observation(Row)) return false;
        Ar<<Row.Index<<Row.MapId<<Row.FoodNeed<<Row.WoodNeed<<Row.FoodSpace<<Row.WoodSpace;
        if (Ar.IsError() || Row.Index<0 || Row.Index>255 || Row.MapId<0 || !Unit(Row.FoodNeed) ||
            !Unit(Row.WoodNeed) || Row.FoodSpace<0 || Row.WoodSpace<0) return false;
    }
    if (!Size(People,MaxPeople)) return false;
    for (auto& Row:People)
    {
        if (!Observation(Row)) return false;
        Ar<<Row.Id<<Row.Health<<Row.Height;
        if (Ar.IsError() || Row.Id<0 || Row.Id>1000000 || !Unit(Row.Health) ||
            !(Row.Height>.1 && Row.Height<=3.)) return false;
        // Reconfirm participation and liftability after world registration.
        if (Load) Row.Available=Row.Active=Row.Moving=Row.CanLift=false;
    }
    if (!Size(Relations,MaxRelations)) return false;
    for (auto& Row:Relations)
    {
        Ar<<Row.Id<<Row.Familiarity<<Row.Trust<<Row.Fear;
        if (Ar.IsError() || Row.Id<0 || Row.Id>1000000 || !Unit(Row.Familiarity) ||
            !Unit(FMath::Abs(Row.Trust)) || !Unit(Row.Fear) || !Age(Row.LastMet)) return false;
    }
    if (!Size(Episodes,MaxEpisodes)) return false;
    for (auto& Row:Episodes)
    {
        uint8 Event=uint8(Row.Event);
        Ar<<Event<<Row.Id<<Row.Count<<Row.Emotion<<Row.Outcome<<Row.Rating;
        if (Ar.IsError() || Event>uint8(ECalfEvent::Play) || Row.Id<INDEX_NONE || Row.Id>1000000 ||
            Row.Count<1 || Row.Count>9999 || !Unit(FMath::Abs(Row.Emotion)) || !Unit(FMath::Abs(Row.Outcome)) ||
            !Unit(FMath::Abs(Row.Rating)) || !Point(Row.Point) || !Age(Row.When)) return false;
        Row.Event=ECalfEvent(Event);
    }
    return !Ar.IsError();
}
