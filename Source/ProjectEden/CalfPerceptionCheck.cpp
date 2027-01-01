#include "CalfPerception.h"
#include "CalfLead.h"
#include "EdenCalf.h"
#include "EdenCamera.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

bool CheckCalfPerception(AEdenCamera& Cam,FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island)
{
    // Keep references bound to the camera's live objects. Restore the complete
    // fixture (including stock, workers and jobs) before returning to gameplay.
    auto Backup=MakeUnique<FEdenCalf>(C);
    auto World=MakeUnique<FVillageSimulation>(S);
    bool Ok=true,Passed=true;
    int32 Checks=0;
    auto Verify=[&](bool Valid,const TCHAR* Label)
    {
        ++Checks;
        if (!Valid) UE_LOG(LogTemp,Error,TEXT("EDEN_SENSE check=%s"),Label);
        Passed&=Valid;
        Ok&=Valid;
    };
    auto& Nav=C.Lead->Nav;
    auto& Eyes=C.Perception;
    C.Time=4.;
    C.Look=0.;
    C.Hunger=.72;
    C.Path.Reset();
    C.Mind=FCalfMind{};
    Eyes=FCalfPerception{};
    Eyes.Frozen=false;
    Eyes.Recall=true;
    S.Supply=FHandSupply{};
    const FVector Origin=C.Feet;
    FVector A=Origin,B=Origin,Dir=FVector::ForwardVector;
    bool Clear=false;
    for (int32 I=0;I<36;++I)
    {
        Dir=FRotator(0,148.+I*10.,0).Vector();
        A=Origin+Dir*920.;
        B=Origin+Dir*1470.;
        A.Z=Nav.Ground(A);
        B.Z=Nav.Ground(B);
        if (!Nav.Walkable(A) || !Nav.Walkable(B) || !Nav.Clear(Origin,B) || S.IsWorshipSite(A) ||
            S.IsWorshipSite(B) || !S.Nav.Walkable(A) || !S.Nav.Walkable(B) ||
            S.StorageAt(A)>=0 || S.StorageAt(B)>=0) continue;
        Clear=true;
        break;
    }
    Verify(Clear,TEXT("two open sites on original island"));
    C.Yaw=Dir.Rotation().Yaw;
    S.Supply.AddPile(A,EVillageResource::Food,186);
    Eyes.ScanVillage(C,S,Island,A,false,false);
    Verify(Eyes.KnowsFood(A) && !Eyes.KnowsFood(B),TEXT("first observation"));
    auto Witness=MakeUnique<FEdenCalf>(C);
    S.Supply.Piles[0].Point=B;
    C.Time+=.4;
    C.Yaw+=180.;
    Eyes.ScanVillage(C,S,Island,B,true,true);
    Verify(Eyes.KnowsFood(A) && !Eyes.KnowsFood(B) && !Eyes.HandSeen,TEXT("hidden move cannot supply new coordinates"));
    C.Mind.Tick(C,S,Island,B,true,true,false);
    const double OldRoute=C.Path.IsEmpty() ? -1. : FVector::Dist2D(C.Path.Last(),A);
    Verify(C.Mind.Act==ECalfAct::Forage && OldRoute>=0. && OldRoute<410.,TEXT("walk to last known grain"));
    Witness->Time=C.Time;
    Witness->Perception.ScanVillage(*Witness,S,Island,B,false,false);
    Witness->Mind.Tick(*Witness,S,Island,B,false,false,false);
    const double NewRoute=Witness->Path.IsEmpty() ? -1. : FVector::Dist2D(Witness->Path.Last(),B);
    Verify(Witness->Perception.KnowsFood(B) && !Witness->Perception.KnowsFood(A) &&
        Witness->Mind.Act==ECalfAct::Forage && NewRoute>=0. && NewRoute<410.,TEXT("witness takes updated route"));
    if (!C.Path.IsEmpty()) C.Feet=C.Path.Last();
    C.Yaw=Dir.Rotation().Yaw;
    C.Time+=1.2;
    Eyes.ScanVillage(C,S,Island,B,false,false);
    const auto* Old=Eyes.Place(FCalfObject{ECalfObject::Food,INDEX_NONE,A});
    Verify(Old && !Old->Known() && Old->Source==ECalfEvidence::Empty &&
        Eyes.KnowsFood(B) && Eyes.RecallPlace(A)<0.,TEXT("empty site disproved and alternative noticed"));
    Verify(Eyes.RayCount<=15,TEXT("bounded visibility tests"));
    FCalfPerception Audio;
    Audio.Hear(Origin,B,C.Time);
    Verify(Audio.Heard && !Audio.KnowsFood(B) && Audio.People.IsEmpty() && !Audio.Sound.Equals(B,5.),
        TEXT("a sound gives direction only"));
    UE_LOG(LogTemp,Display,TEXT("EDEN_SENSE T05 %s old_route_offset_cm=%.1f witness_offset_cm=%.1f old_conf=%.3f rays=%d"),
        Passed ? TEXT("PASS") : TEXT("FAIL"),OldRoute,NewRoute,Old ? Old->Confidence : -1.,Eyes.RayCount);

    Passed=true;
    C.Feet=Origin;
    C.Hunger=0.;
    C.Path.Reset();
    S.Supply=FHandSupply{};
    int32 First=INDEX_NONE,Second=INDEX_NONE;
    for (auto& P:S.People)
    {
        if (!FCalfObjects::CanLift(P) || P.Town!=0) continue;
        if (First==INDEX_NONE) First=P.Id;
        else {Second=P.Id;break;}
    }
    Verify(Second!=INDEX_NONE,TEXT("two free adult residents"));
    if (Second!=INDEX_NONE)
    {
        auto& P=S.People[First];
        auto& Q=S.People[Second];
        const float FirstHealth=P.Health,SecondHealth=Q.Health;
        P.Position=P.Previous=A;
        Q.Position=Q.Previous=B;
        // The same urgent need for both makes a protective visit attractive.
        // No spell is available. The only differential is travel and memory.
        P.Health=Q.Health=.4f;
        Eyes.Meet(P.Id,0.,A,C.Time,ECalfEvent::Visit,1.);
        Eyes.Meet(Q.Id,0.,B,C.Time,ECalfEvent::Visit,-1.);
        auto Preferred=[&]()
        {
            auto Probe=MakeUnique<FEdenCalf>(C);
            Probe->Mind=FCalfMind{};
            Probe->Activity={};
            Probe->Experience=FCalfExperience{};
            Probe->Experience.Model.Frozen=true;
            Probe->Mind.Tick(*Probe,S,Island,B,false,false,false);
            return Probe->Mind.Act==ECalfAct::Visit && Probe->Mind.Travelling() ?
                Probe->Activity.Subject : INDEX_NONE;
        };
        auto ScanPair=[&]()
        {
            for (int32 I=0;I<12;++I)
            {
                C.Time+=.2;
                Eyes.ScanVillage(C,S,Island,B,false,false);
                const auto* AP=Eyes.Person(First);
                const auto* BP=Eyes.Person(Second);
                if (AP && BP && AP->Point.Equals(P.Position,1.) && BP->Point.Equals(Q.Position,1.)) return true;
            }
            return false;
        };
        Verify(ScanPair() && Preferred()==First,TEXT("prefer familiar person"));
        Swap(P.Position,Q.Position);
        P.Previous=P.Position;
        Q.Previous=Q.Position;
        Verify(ScanPair(),TEXT("both swapped bodies visible"));
        const int32 Seen=Preferred();
        Verify(Seen==First,TEXT("follow resident identity after swap"));
        const double With=Eyes.Affinity(First);
        const int32 Count=Eyes.Episodes.Num();
        Eyes.Recall=false;
        const double Without=Eyes.Affinity(First);
        const int32 Control=Preferred();
        Verify(Control==Second && With>Without,TEXT("turning recall off changes choice"));
        Eyes.Recall=true;
        for (int32 I=0;I<50;++I) Eyes.Affinity(First);
        Verify(Count==Eyes.Episodes.Num() && With==Eyes.Affinity(First),TEXT("recall never trains its own prediction"));
        TArray<uint8> Data;
        FMemoryWriter Save(Data,true);
        auto PreviousIsland=Eyes;
        const int32 Absent=S.People.Num()+1;
        PreviousIsland.Meet(Absent,1.,A,C.Time);
        const FCalfObject Fragment{ECalfObject::Rock,Island.Items.Num()+1,A,60.,1};
        auto& FragmentSite=PreviousIsland.Places.AddDefaulted_GetRef();
        FragmentSite.Object=Fragment;
        FragmentSite.Point=A;
        FragmentSite.LastSeen=C.Time;
        FragmentSite.Confidence=1.;
        Verify(PreviousIsland.Stream(Save,C.Time),TEXT("save perceptions"));
        FMemoryReader Load(Data,true);
        FCalfPerception Restored;
        const bool Loaded=Restored.Stream(Load,0.);
        Restored.Recall=true;
        Verify(Loaded && Restored.Person(First) && !Restored.Person(First)->Visible &&
            FMath::IsNearlyEqual(Restored.Affinity(First),With,1.e-6),TEXT("restored position has no sight privilege"));
        Verify(Restored.Affinity(Absent)>0. && Restored.Place(Fragment),
            TEXT("old roster retained until a new world is registered"));
        Restored.ScanVillage(C,S,Island,A,false,false);
        Verify(Restored.Affinity(Absent)==0. && Restored.Affinity(First)>0. && !Restored.Place(Fragment),
            TEXT("newborns and split rocks cannot inherit a different identity"));
        {
            // A retired villager is retained in the population ledger, but
            // has no visible body. Do not query their invisible final pose.
            TGuardValue<bool> Retired(P.bAlive,false);
            TGuardValue<FCalfObject> Follow(C.Experiment.Goal,FCalfObject{ECalfObject::Person,First});
            TGuardValue<double> Later(C.Time,C.Time+.25);
            Restored.ScanVillage(C,S,Island,A,false,false);
            Verify(Restored.Person(First) && !Restored.Person(First)->Visible,
                TEXT("hidden retirement cannot announce itself"));
            TGuardValue<FVector> Approach(C.Feet,A);
            C.Time+=.25;
            Restored.ScanVillage(C,S,Island,A,false,false);
            Verify(!Restored.Person(First) && Restored.People.ContainsByPredicate([&](const FCalfPerson& Row)
                {return Row.Id==First && Row.Source==ECalfEvidence::Empty && Row.Point.Equals(B,1.);}),
                TEXT("arrival confirms absence at old site only"));
        }
        for (int32 I=0;I<4;++I)
        {
            C.Time+=1.;
            Eyes.Meet(First,-.7,B,C.Time,ECalfEvent::Fright,-1.);
            Eyes.Meet(Second,.7,A,C.Time,ECalfEvent::Rescue,1.);
        }
        const int32 Revised=Preferred();
        Verify(Revised==Second,TEXT("counterexamples reverse preference"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_SENSE T10 %s first=%d second=%d choice=%d control=%d revised=%d recall=%.4f disabled=%.4f reversed=%.4f bytes=%d"),
            Passed ? TEXT("PASS") : TEXT("FAIL"),First,Second,Seen,Control,Revised,With,Without,Eyes.Affinity(First),Data.Num());

        Passed=true;
        P.Health=FirstHealth;
        Q.Health=SecondHealth;
        const auto Job=P.Job;
        const int32 Home=P.Home;
        const FVector Grab=Origin+Dir*235.;
        auto Lift=[&]()
        {
            P.Position=Grab;
            P.Position.Z=S.Nav.Ground(Grab);
            P.Previous=P.Position;
            FCalfObject Adult{ECalfObject::Person,P.Id,P.Position};
            return C.Objects.Pick(Cam,Adult);
        };
        Verify(Lift(),TEXT("real resident pickup"));
        S.Pickup(First);
        Verify(S.Held==INDEX_NONE && S.CalfHeld==First && P.bHeld && S.Validate(Island),
            TEXT("reserved passenger cannot be taken by hand"));
        C.Objects.Move(Cam,Grab+FVector(0,0,290.),FRotator(0,C.Yaw,0));
        Verify(P.Position.Z>Grab.Z+100.,TEXT("passenger follows grip"));
        const double BeforeCancel=Eyes.Affinity(First);
        C.Objects.Interrupt(Cam);
        Verify(BeforeCancel==Eyes.Affinity(First) && !P.bHeld && P.Job==Job && P.Home==Home &&
            !C.Objects.Drop(Cam,Grab) && S.Validate(Island),TEXT("interrupt returns person exactly once"));
        Verify(Lift() && C.Objects.Drop(Cam,Grab) && !P.bHeld && S.Validate(Island) &&
            Eyes.Affinity(First)>BeforeCancel,TEXT("intentional gentle release, positive interaction"));
        Verify(Lift(),TEXT("reacquire adult"));
        C.Objects.Move(Cam,Grab+FVector(0,0,338.),FRotator(0,C.Yaw,0));
        const FVector Start=P.Position;
        const bool Launched=C.Objects.Drop(Cam,B,true);
        Verify(Launched && C.Objects.InFlight() && P.bHeld,TEXT("launch real passenger"));
        C.Time+=.45;
        C.Objects.TickFlight(Cam);
        const double Air=FVector::Dist2D(Start,P.Position);
        Verify(Air>90. && FVector::Dist2D(P.Position,B)>90. && P.Position.Z>S.Nav.Ground(P.Position)+45.,
            TEXT("continuous ballistic arc"));
        C.Time+=1.;
        C.Objects.TickFlight(Cam);
        Verify(!C.Objects.InFlight() && !P.bHeld && S.CalfHeld<0 && P.Job==Job && P.Home==Home &&
            FVector::Dist2D(P.Position,B)<155. && S.Validate(Island),TEXT("landing releases reservation"));
        const double LandingError=FVector::Dist2D(P.Position,B);
        Verify(Lift(),TEXT("second throw setup"));
        C.Objects.Move(Cam,Grab+FVector(0,0,338.),FRotator(0,C.Yaw,0));
        Verify(C.Objects.Drop(Cam,B,true),TEXT("clear at release"));
        Q.Position=Q.Previous=B;
        C.Time+=1.3;
        C.Objects.TickFlight(Cam);
        const double Separation=FVector::Dist2D(P.Position,Q.Position);
        Verify(!C.Objects.InFlight() && !P.bHeld && S.CalfHeld<0 && Separation>=75. &&
            Separation<400. && S.Validate(Island),TEXT("avoid a bystander that moved during the flight"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_PASSENGER %s id=%d air_travel_cm=%.1f landing_error_cm=%.1f clearance_cm=%.1f"),
            Passed ? TEXT("PASS") : TEXT("FAIL"),First,Air,LandingError,Separation);
    }
    // The last pile in a large collection must be reached without ever
    // inspecting the whole collection or disclosing the hidden piles.
    S.Supply=FHandSupply{};
    Eyes=FCalfPerception{};
    for (int32 I=0;I<96;++I) S.Supply.AddPile(Origin-Dir*(4000.+I*150.),EVillageResource::Wood,42);
    S.Supply.AddPile(A,EVillageResource::Food,186);
    int32 BodyPeak=0,PilePeak=0,RayPeak=0;
    for (int32 I=0;I<6;++I)
    {
        C.Time+=.2;
        Eyes.Scan(C,S,Island,Cam,B,false,false);
        BodyPeak=FMath::Max(BodyPeak,Eyes.BodyChecks);
        PilePeak=FMath::Max(PilePeak,Eyes.PileChecks);
        RayPeak=FMath::Max(RayPeak,Eyes.RayCount);
    }
    Verify(Eyes.KnowsFood(A) && !Eyes.Places.ContainsByPredicate([](const FCalfPlace& Row)
        {return Row.Object.Kind==ECalfObject::Wood;}),TEXT("rotating sensor fairness"));
    Verify(BodyPeak>0 && BodyPeak<=FCalfObjects::BodyBudget && PilePeak<=144 && RayPeak<=17,
        TEXT("bounded body, supply and ray counts"));
    UE_LOG(LogTemp,Display,TEXT("EDEN_SENSE_BUDGET scans=%d body_peak=%d piles=%d pile_peak=%d ray_peak=%d"),
        Eyes.Scans,BodyPeak,S.Supply.Piles.Num(),PilePeak,RayPeak);

    // Both sites are in physical reach. Reusing an array slot must not grant
    // access to the replacement or to a pile reserved by the player's hand.
    Passed=true;
    S.Supply=FHandSupply{};
    constexpr int32 Units=313,Free=41;
    S.Supply.AddPile(A,EVillageResource::Food,80);
    S.Supply.AddPile(B,EVillageResource::Food,Units);
    C.Feet=(A+B)*.5;
    auto& Piles=S.Supply.Piles;
    const FCalfObject Lost{ECalfObject::Food,0,A};
    const FCalfObject Grain{ECalfObject::Food,0,B};
    Piles.RemoveAtSwap(0);
    auto Stock=[&]()
    {
        int32 Amount=0;
        for (const auto& P:Piles) if (P.Kind==EVillageResource::Food) Amount+=P.Count;
        return Amount;
    };
    Verify(!C.Objects.Pick(Cam,Lost) && Stock()==Units,TEXT("replacement at same index cannot be taken"));
    S.Supply.Pile=0;
    Verify(!C.Objects.Pick(Cam,Grain) && Stock()==Units,TEXT("reserved pile cannot be taken"));
    S.Supply.Pile=INDEX_NONE;
    Verify(C.Objects.Pick(Cam,Grain) && C.Objects.Held.Count==220 && Stock()==Units-220,
        TEXT("carry limit preserves excess grain"));
    C.Objects.Interrupt(Cam);
    C.Objects.Interrupt(Cam);
    Verify(!C.Objects.Holding() && Stock()==Units,TEXT("interrupted load returned exactly once"));
    Verify(S.Towns.IsValidIndex(1),TEXT("second village"));
    if (S.Towns.IsValidIndex(1))
    {
        auto& Receiver=S.Towns[1];
        const int32 Other=S.Towns[0].Food,Before=Receiver.Food,Ledger=Receiver.HandFoodDelta;
        // Stage arrival at the second store. Only the authoritative capacity
        // changes en route. The release runs the normal stock and spill code.
        for (int32 Space:{0,Free})
        {
            Verify(C.Objects.Pick(Cam,Grain),TEXT("load for second village"));
            C.Feet=Receiver.Store+Dir*1810.;
            C.Feet.Z=Nav.Ground(C.Feet);
            C.Objects.Held.Point=C.Feet+FVector(0,0,245.);
            Receiver.MaxFood=Before+Receiver.IncomingFood+Space;
            const bool Accepted=C.Objects.Drop(Cam,Receiver.Store,false,true,1);
            Verify(Accepted==(Space>0) && !C.Objects.Holding() && S.Towns[0].Food==Other &&
                Receiver.Food==Before+Space && Receiver.HandFoodDelta==Ledger+Space &&
                Stock()==Units-Space && S.Validate(Island),TEXT("full or partially full second granary"));
            // Return the unaccepted grain to the same staging site for the
            // next attempt, preserving the measured remainder.
            if (!Space)
            {
                const int32 Returned=Stock();
                Piles.Reset();
                S.Supply.AddPile(B,EVillageResource::Food,Returned);
                C.Feet=(A+B)*.5;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("EDEN_SENSE T08 %s units=%d accepted=%d remainder=%d receiver=%d first_delta=%d"),
            Passed ? TEXT("PASS") : TEXT("FAIL"),Units,Receiver.Food-Before,Stock(),Receiver.MapId,S.Towns[0].Food-Other);
    }
    C=MoveTemp(*Backup);
    S=MoveTemp(*World);
    UE_LOG(LogTemp,Display,TEXT("EDEN_SENSE %s checks=%d"),Ok ? TEXT("PASS") : TEXT("FAIL"),Checks);
    return Ok;
}
