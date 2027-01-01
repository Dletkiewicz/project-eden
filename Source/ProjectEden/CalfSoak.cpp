#include "EdenCamera.h"
#include "EdenCalf.h"
#include "CalfLead.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"

namespace CalfSoak
{
constexpr double Dt=FVillageSimulation::Step;
constexpr int32 Steps=int32(3600./Dt+.5);
static_assert(Steps==36000);

// Fixed sites selected once, before the first decision. Their positions,
// replenishment and quantity do not follow the calf or its hunger.
TArray<FVector> FoodSites(const FEdenCalf& C,const FVillageSimulation& S)
{
    TArray<FVector> Result;
    const auto& Nav=C.Lead->Nav;
    for (int32 I=0;I<36 && Result.Num()<3;++I)
    {
        FVector Site=C.Home+FRotator(0,148.+I*130.,0).Vector()*(930.+(I%3)*230.);
        Site.Z=Nav.Ground(Site);
        if (!Nav.Walkable(Site) || !Nav.Clear(C.Home,Site) || S.IsWorshipSite(Site) || S.StorageAt(Site)>=0)
            continue;
        if (Result.ContainsByPredicate([&](FVector Point){return FVector::Dist2D(Point,Site)<720.;})) continue;
        Result.Add(Site);
    }
    return Result;
}

int32 Units(const FEdenCalf& C,const FVillageSimulation& S)
{
    int32 Total=C.Eaten;
    for (const auto& Town:S.Towns) Total+=Town.HandFoodDelta;
    for (const auto& P:S.Supply.Piles) if (P.Kind==EVillageResource::Food) Total+=P.Count;
    if (C.Objects.Held.Kind==ECalfObject::Food) Total+=C.Objects.Held.Count;
    return Total;
}

uint64 MindBytes(const FEdenCalf& C)
{
    const auto& E=C.Experience;
    uint64 Bytes=sizeof(C)+C.Perception.AllocatedBytes()+E.Model.AllocatedBytes()+
        E.Options.GetAllocatedSize()+E.Selected.GetAllocatedSize()+E.Trace.GetAllocatedSize()+
        E.Samples.GetAllocatedSize()+C.Path.GetAllocatedSize()+C.Mind.AllocatedBytes()+
        C.Planner.Steps.GetAllocatedSize()+C.Profile.Tick.GetAllocatedSize()+C.Profile.Decisions.GetAllocatedSize();
    for (const auto& T:E.Trace) Bytes+=T.GetAllocatedSize();
    return Bytes;
}

// Keep probes out of the live planner. Route modifies its A* scratch arrays.
void DescribeStall(const FEdenCalf& C,int32 Number)
{
    const auto& P=C.Perception;
    const auto& E=C.Experience;
    const auto& X=C.Experiment;
    auto Nav=C.Lead->Nav;
    FVector Home;
    TArray<FVector> Probe,Food;
    P.FoodPoints(Food);
    int32 Neighbours=0,Open=0,Projected=0,Routes=0,Long=0,Visible=0,People=0;
    double Closest=-1.;
    for (const auto& Point:Food)
    {
        const double D=FVector::Dist2D(C.Feet,Point);
        if (Closest<0. || D<Closest) Closest=D;
    }
    for (const auto& Place:P.Places) Visible+=int32(Place.Visible);
    for (const auto& Person:P.People) People+=int32(Person.Visible);
    const bool Walk=Nav.Walkable(C.Feet);
    const bool ProjectedHome=Nav.Project(C.Home,Home,500.f);
    const bool RouteHome=ProjectedHome && Nav.Route(C.Feet,Home,Probe);
    for (int32 I=0;I<12;++I)
    {
        const FVector Dir=FRotator(0,I*30.,0).Vector();
        if (I%3==0) Neighbours+=int32(Nav.Walkable(C.Feet+Dir*80.));
        FVector Spot;
        if (!Nav.Project(C.Feet+Dir*1350.,Spot,230.f)) continue;
        ++Projected;
        if (Walk && Nav.Clear(C.Feet,Spot)) ++Open;
        if (!Nav.Route(C.Feet,Spot,Probe)) continue;
        ++Routes;
        FVector Last=C.Feet;
        double Distance=0.;
        for (const auto& Leg:Probe) { Distance+=FVector::Dist2D(Last,Leg); Last=Leg; }
        Long+=int32(Distance>FVector::Dist2D(C.Feet,Spot)*1.75+420.);
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_STALL n=%d t=%.1f feet=%.1f,%.1f,%.1f home_cm=%.1f act=%d input=%d hunger=%.4f threshold=%.4f fatigue=%.4f tired=%.4f resting=%d goal=%d use=%d phase=%d held=%d waiting=%d"),
        Number,C.Time,C.Feet.X,C.Feet.Y,C.Feet.Z,FVector::Dist2D(C.Feet,C.Home),int32(C.Mind.Act),int32(C.Input),
        C.Hunger,C.HungerThreshold,C.Fatigue,C.TiredThreshold,C.Resting,int32(X.Goal.Kind),int32(X.Use),int32(C.Grasp.Phase),int32(C.Objects.Held.Kind),X.Waiting);
    UE_LOG(LogTemp,Display,TEXT("EDEN_STALL_NAV travelling=%d waypoint=%d/%d walkable=%d neighbours=%d/4 projected_home=%d route_home=%d radial_projected=%d/12 clear=%d routes=%d excessive=%d"),
        C.Mind.Travelling(),C.Waypoint,C.Path.Num(),Walk,Neighbours,ProjectedHome,RouteHome,Projected,Open,Routes,Long);
    UE_LOG(LogTemp,Display,TEXT("EDEN_STALL_SENSE scans=%d hand=%d visible_places=%d/%d visible_people=%d/%d known_food=%d closest_food_cm=%.1f stores=%d options=%d last_pool=%d %s"),
        P.Scans,P.HandSeen,Visible,P.Places.Num(),People,P.People.Num(),Food.Num(),Closest,P.Stores.Num(),E.Options.Num(),E.Selected.Num(),*E.Describe());
    for (const auto& Place:P.Places)
    {
        const double D=FVector::Dist2D(C.Feet,Place.Point);
        if (D>550. && Place.Object.Kind!=ECalfObject::Food) continue;
        UE_LOG(LogTemp,Display,TEXT("EDEN_STALL_SITE kind=%d index=%d cm=%.1f visible=%d known=%d confidence=%.3f age=%.1f"),
            int32(Place.Object.Kind),Place.Object.Index,D,Place.Visible,Place.Known(),Place.Confidence,C.Time-Place.LastSeen);
    }
    for (const auto* Pool:{&E.Options,&E.Selected})
    for (int32 I=0;I<FMath::Min(Pool->Num(),4);++I)
    {
        const auto& V=(*Pool)[I];
        UE_LOG(LogTemp,Display,TEXT("EDEN_STALL_OPTION pool=%s rank=%d use=%d subject=%d drive=%.3f value=%.3f cost=%.3f opinion=%.3f score=%.3f reason=%s"),
            Pool==&E.Options ? TEXT("pending") : TEXT("last"),I+1,int32(V.Use),V.Subject,V.Drive,V.Value,V.Cost,V.Opinion,V.Score,V.Reason);
    }
    for (int32 I=FMath::Max(0,E.Trace.Num()-5);I<E.Trace.Num();++I)
        UE_LOG(LogTemp,Display,TEXT("EDEN_STALL_TRACE %s"),*E.Trace[I]);
}

struct FMeasures
{
    int32 Meals=0,Stops=0,Streak=0,Longest=0,Repeated=0,NearRepeat=0,Observed=0,Methods=0;
    int32 Counts[int32(ECalfUse::Count)]={};
    int32 Moving=0,Rest=0,Acting=0,Watching=0,Idle=0,Critical=0,Still=0,MaxStill=0;
    int32 Pauses=0,Interruptions=0,Returned=0,BeforeResume=0;
    FVector SuspendedTarget=FVector::ZeroVector;
    double PausedAt=0.,Due=0.,ReturnDelay=0.;
    double Distance=0.,Hunger=0.,Fatigue=0.;
    uint64 Peak=0;
    FCalfDecision Last;

    void Pause(const FEdenCalf& C)
    {
        ++Pauses;
        if (C.Mind.Paused!=ECalfAct::Explore || C.Mind.ResumeUntil<=C.Time) return;
        ++Interruptions;
        SuspendedTarget=C.Mind.ResumeAt;
        Due=C.Mind.ResumeUntil;
        PausedAt=C.Time;
        BeforeResume=C.Mind.Resumed;
    }

    void Track(const FEdenCalf& C,double Travel)
    {
        const auto& E=C.Experience;
        // Distinguish the interrupted destination from later, unrelated
        // resumptions after food, spell demonstrations or another contact.
        if (!C.Close && C.Time<Due && C.Mind.Resumed>BeforeResume &&
            C.Mind.Act==ECalfAct::Explore && C.Activity.Use==ECalfUse::Explore &&
            FVector::Dist2D(C.Activity.Point,SuspendedTarget)<300.)
        {
            ++Returned;
            ReturnDelay+=C.Time-PausedAt;
            Due=0.;
        }
        const auto& Current=E.Plan.Id>E.Outcome.Id ? E.Plan : E.Outcome;
        if (Current.Id>Last.Id && Current.Use<ECalfUse::Count)
        {
            ++Observed;
            if (!Counts[int32(Current.Use)]++) ++Methods;
            const bool Same=Last.Use==Current.Use;
            Repeated+=int32(Same);
            Streak=Same ? Streak+1 : 1;
            Longest=FMath::Max(Longest,Streak);
            if (Same && Last.Kind==Current.Kind && Current.Subject==Last.Subject &&
                FVector::Dist2D(Last.Point,Current.Point)<300.) ++NearRepeat;
            Last=Current;
        }
        Distance+=Travel;
        Hunger=FMath::Max(Hunger,C.Hunger);
        Fatigue=FMath::Max(Fatigue,C.Fatigue);
        Critical+=int32(C.Hunger>=.95);
        if (Travel>.1) { ++Moving; Still=0; }
        else if (C.Resting || C.Time<C.Mind.RestUntil) { ++Rest; Still=0; }
        else if (C.Close || C.Time<C.Mind.EatingUntil || C.Lessons.Focusing(C.Time) ||
            (C.Grasp.Active() && C.Grasp.Phase!=ECalfGrip::Carry && C.Time-C.Experiment.Started<5.))
        {
            ++Acting;
            Still=0;
        }
        else
        {
            // A sequence of ambient head turns cannot reset a stalled path.
            ++Still;
            if (Still==150) ++Stops;
            MaxStill=FMath::Max(MaxStill,Still);
            if (Still<=35 && (C.Mind.Attending(C.Time) || C.Experiment.Waiting ||
                C.Path.IsValidIndex(C.Waypoint) || C.Mind.Act!=ECalfAct::Look)) ++Watching;
            else ++Idle;
        }
    }
};
}

bool AEdenCamera::CheckCalfSoak(bool Resources)
{
    using namespace CalfSoak;
    if (!Calf || !Village || !Island || !Calf->Lead || Calf->Memory.Enabled() || Calf->Attached)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_SOAK FAIL reason=invalid-or-nonisolated-world"));
        return false;
    }
    auto& C=*Calf;
    auto& S=*Village;
    auto& E=C.Experience;
    auto& P=C.Perception;
    TGuardValue<TSharedPtr<FEdenAudio>> Quiet(Soundscape,TSharedPtr<FEdenAudio>());
    TGuardValue<bool> NoMesh(C.bSoak,true);
    TGuardValue<bool> QuietTrace(E.Tracing,false);
    const auto Sites=FoodSites(C,S);
    const int32 CountAtStart=E.Decisions,StepsAtStart=S.Steps,InitialUnits=Units(C,S),BeforeMeals=C.Eaten;
    const int64 TurnsAtStart=C.BodyTurns;
    const uint64 Before=MindBytes(C);
    const double WallStart=FPlatformTime::Seconds();
    FMeasures Q;
    int32 Replenished=0,NextPause=900,ExitFrame=INDEX_NONE,Frames=0;
    bool Valid=!Resources || !Sites.IsEmpty();
    MouseStep=FVector2D::ZeroVector;

    // This is the live autonomous loop and village simulation on FirstIsland.
    // Chaos does not advance between substeps. Ballistic landings and rendering
    // are tested separately in ordinary game frames, never inferred here.
    for (int32 I=0;I<Steps;++I)
    {
        if (Resources && I%900==0)
        {
            for (const auto& Site:Sites)
            {
                if (S.Supply.Piles.ContainsByPredicate([&](const FSupplyPile& Pile)
                    {return Pile.Kind==EVillageResource::Food && Pile.Count>=140 &&
                        FVector::DistSquared2D(Pile.Point,Site)<200.*200.;})) continue;
                if (S.Supply.AddPile(Site,EVillageResource::Food,240)!=INDEX_NONE) Replenished+=240;
            }
        }
        if (I>=NextPause && Q.Pauses<8 && I<Steps-180 && !C.Close && !C.Experiment.Active() &&
            C.Mind.Travelling() && C.Mind.Act==ECalfAct::Explore && C.Speed>200.)
        {
            // The same close-up and release as PPM, without praise or scolding.
            // Whether the old objective is resumed is decided by normal utility.
            BeginContact();
            Q.Pause(C);
            NextPause=I+3600;
            ExitFrame=I+10;
        }
        if (C.Close) ContactFrame(Dt,I==ExitFrame,false);
        S.Advance(*Island,Dt,Held);
        const FVector Previous=C.Feet;
        const int32 Meal=C.Eaten;
        TickCalf(Dt);
        ++Frames;
        Q.Meals+=int32(C.Eaten>Meal);
        const double Travel=FVector::Dist2D(C.Feet,Previous);
        Q.Track(C,Travel);
        if (Q.Still==150 && Q.Stops<=5) DescribeStall(C,Q.Stops);
        if (C.Feet.ContainsNaN() || !(Travel<=1000.*Dt) || !(C.Hunger>=0. && C.Hunger<=1.) ||
            !(C.Fatigue>=0. && C.Fatigue<=1.) || P.People.Num()>P.MaxPeople || P.Stores.Num()>P.MaxStores ||
            P.Places.Num()>P.MaxPlaces || P.Episodes.Num()>P.MaxEpisodes || P.Relations.Num()>P.MaxRelations ||
            E.Trace.Num()>96 || E.Options.Num()>10 || E.Selected.Num()>10 ||
            E.Samples.Num()>E.Capacity || C.Attached || E.Model.LastRatedId()!=0 ||
            Units(C,S)!=InitialUnits+Replenished)
        {
            UE_LOG(LogTemp,Error,TEXT("EDEN_SOAK invariant frame=%d travel=%.3f hunger=%.4f fatigue=%.4f expected=%d actual=%d"),
                Frames,Travel,C.Hunger,C.Fatigue,InitialUnits+Replenished,Units(C,S));
            Valid=false;
            break;
        }
        Q.Peak=FMath::Max(Q.Peak,MindBytes(C));
        if (Frames%6000==0)
        {
            Valid&=S.Validate(*Island);
            UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK_SAMPLE seconds=%.0f decisions=%d methods=%d meals=%d hunger=%.4f fatigue=%.4f memory_bytes=%llu episodes=%d relations=%d"),
                Frames*Dt,E.Decisions-CountAtStart,Q.Methods,Q.Meals,C.Hunger,C.Fatigue,MindBytes(C),P.Episodes.Num(),P.Relations.Num());
        }
    }
    const int32 Decisions=E.Decisions-CountAtStart;
    const bool Sustained=Resources ? (Replenished>0 && Q.Meals>0 && Q.Critical<Steps/10) :
        (Replenished==0 && Q.Meals==0 && Q.Hunger>=.95);
    const bool Complete=Frames==Steps && S.Steps-StepsAtStart==Steps && C.BodyTurns-TurnsAtStart==Steps &&
        Q.Moving+Q.Rest+Q.Acting+Q.Watching+Q.Idle==Steps;
    const bool Progress=Decisions>=90 && Q.Moving>1800 && Q.Methods>=3 && Q.Stops==0 &&
        Q.Idle<=Steps/20 && Q.Interruptions>0 && Q.Returned>0 && Q.Peak<256*1024;
    const bool OK=Valid && Complete && Sustained && Progress;
    UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK_TIME moving_s=%.1f rest_s=%.1f acting_s=%.1f watching_s=%.1f idle_s=%.1f stalls=%d max_still_s=%.1f distance_m=%.1f"),
        Dt*Q.Moving,Dt*Q.Rest,Dt*Q.Acting,Dt*Q.Watching,Dt*Q.Idle,Q.Stops,Dt*Q.MaxStill,.01*Q.Distance);
    UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK_CHOICES decisions=%d sampled=%d methods=%d same_method=%d same_target=%d streak=%d contacts=%d suspended=%d resumed=%d"),
        Decisions,Q.Observed,Q.Methods,Q.Repeated,Q.NearRepeat,Q.Longest,Q.Pauses,Q.Interruptions,C.Mind.Resumed);
    auto Count=[&](ECalfUse Use){ return Q.Counts[int32(Use)]; };
    using U=ECalfUse;
    UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK_METHODS pick=%d place=%d toss=%d bring=%d deliver=%d eat=%d visit=%d explore=%d ask=%d cast=%d rest=%d flee=%d guard=%d charge=%d"),
        Count(U::Pick),Count(U::Place),Count(U::Toss),Count(U::Bring),Count(U::Deliver),Count(U::Eat),Count(U::Visit),
        Count(U::Explore),Count(U::Ask),Count(U::Cast),Count(U::Rest),Count(U::Flee),Count(U::Guard),Count(U::Charge));
    UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK_PLANS searches=%d complete=%d aborted=%d returned_after_contact=%d mean_resume_s=%.2f"),
        C.Planner.Searches,C.Planner.Completed,C.Planner.Aborted,Q.Returned,Q.Returned ? Q.ReturnDelay/Q.Returned : 0.);
    UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK_NEEDS sites=%d replenished=%d meals=%d eaten=%d peak_hunger=%.4f peak_fatigue=%.4f critical_s=%.1f end_hunger=%.4f end_fatigue=%.4f"),
        Resources ? Sites.Num() : 0,Replenished,Q.Meals,C.Eaten-BeforeMeals,Q.Hunger,Q.Fatigue,Dt*Q.Critical,C.Hunger,C.Fatigue);
    UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK_MEMORY start_bytes=%llu peak_bytes=%llu end_bytes=%llu episodes=%d places=%d relations=%d trace=%d"),
        Before,Q.Peak,MindBytes(C),P.Episodes.Num(),P.Places.Num(),P.Relations.Num(),E.Trace.Num());
    UE_LOG(LogTemp,Display,TEXT("EDEN_SOAK %s resources=%d ticks=%d seconds=%.1f village_ticks=%d valid=%d sustained=%d progress=%d wall_s=%.2f"),
        OK ? TEXT("PASS") : TEXT("FAIL"),Resources,Frames,Frames*Dt,S.Steps-StepsAtStart,Valid,Sustained,Progress,FPlatformTime::Seconds()-WallStart);
    return OK;
}
