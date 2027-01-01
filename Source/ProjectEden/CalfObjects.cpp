#include "CalfObjects.h"
#include "CalfLead.h"
#include "EdenCalf.h"
#include "EdenCamera.h"
#include "EdenIsland.h"
#include "HandGoods.h"
#include "VillageSimulation.h"
#include "Components/ShapeComponent.h"
#include "Engine/World.h"

namespace CalfCarry
{
using E=ECalfObject;
using R=EVillageResource;
constexpr double Reach=345.,MaxRadius=95.;
constexpr int32 Portion=220;

bool Pile(const FVillageSimulation& S,int32 I,FCalfObject& Out)
{
    const auto& H=S.Supply;
    if (!H.Piles.IsValidIndex(I)) return false;
    const auto& P=H.Piles[I];
    if (P.Count<=0 || S.IsWorshipSite(P.Point) || (P.Kind!=R::Food && P.Kind!=R::Wood)) return false;
    const bool Grain=P.Kind==R::Food;
    const double Height=Grain ? FHandSupply::GrainRadius(P.Count)*.245 : 55.;
    Out={Grain ? E::Food : E::Wood,I,P.Point+FVector(0,0,Height),Grain ? 55. : 65.,FMath::Min(P.Count,Portion)};
    return true;
}

bool FindPile(const FVillageSimulation& S,FCalfObject& What)
{
    // Piles can be merged, removed or swapped while the calf approaches.
    // Always check the original position, even when the index still exists.
    FCalfObject Found;
    for (int32 I=0;I<S.Supply.Piles.Num();++I)
    {
        if (!S.Supply.bFeeding && S.Supply.Pile!=I && Pile(S,I,Found) && Found.Kind==What.Kind &&
            FVector::DistSquared2D(Found.Point,What.Point)<1.)
        {
            What=Found;
            return true;
        }
    }
    return false;
}

void TakePile(FHandSupply& H,const FCalfObject& What)
{
    auto& P=H.Piles[What.Index];
    P.Count-=What.Count;
    if (P.Count>0) return;
    if (H.Pile==H.Piles.Num()-1) H.Pile=What.Index;
    H.Piles.RemoveAtSwap(What.Index);
}

FVector DepositPoint(const FVillageNavigation& Nav,const FVillageSimulation& S,
    FVector Aim,FVector Feet,FVector Source)
{
    FVector Floor;
    auto Safe=[&](FVector Point)
    {
        return Nav.Project(Point,Floor,320.f) && !S.IsWorshipSite(Floor) && S.StorageAt(Floor)<0;
    };
    if (Safe(Aim)) return Floor;
    // At a full granary the hand can be over the rim. Try the accessible
    // side beside the animal before falling back to the original pile.
    for (int32 I=0;I<8;++I)
        if (Safe(Feet+FRotator(0,I*45.,0).Vector()*285.)) return Floor;
    return Source;
}

bool Launch(const UWorld& World,const FVillageSimulation& S,const FVillageNavigation& Nav,
    FVector From,FVector To,double Radius,FVector& Velocity)
{
    const double D=FVector::Dist2D(From,To);
    if (D<160. || D>1400. || !Nav.Walkable(To) || S.IsWorshipSite(To) || S.StorageAt(To)>=0) return false;
    To.Z=Nav.Ground(To)+Radius+8.;
    // Solve a low arc from the actual release point. Chaos still handles
    // gravity, contacts and spin. Match the loose body's linear damping.
    const double T=FMath::Clamp(.48+D*.00048,.65,1.18);
    const FVector G(0,0,World.GetGravityZ());
    constexpr double Drag=.12;
    const double K=(1.-FMath::Exp(-Drag*T))/Drag;
    Velocity=(To-From-G*((T-K)/Drag))/K;
    if (Velocity.Size()>1650.) return false;
    for (const auto& Person:S.People)
    {
        if (!Person.bAlive || Person.bHeld) continue;
        const FVector2D Foot(Person.Position);
        const FVector2D Near=FMath::ClosestPointOnSegment2D(Foot,FVector2D(From),FVector2D(To));
        if ((Foot-Near).Size()<Radius+125.) return false;
    }
    FVector Last=From;
    constexpr int32 Segments=12;
    for (int32 I=1;I<=Segments;++I)
    {
        const double U=T*I/Segments;
        const double Step=(1.-FMath::Exp(-Drag*U))/Drag;
        const FVector P=From+Velocity*Step+G*((U-Step)/Drag);
        if (P.Z<Nav.Ground(P)+Radius || !S.WorshipVisible(Last,P) ||
            World.SweepTestByChannel(Last,P,FQuat::Identity,ECC_PhysicsBody,
                FCollisionShape::MakeSphere(Radius*.96))) return false;
        Last=P;
    }
    return true;
}

bool PassengerSite(const FVillageSimulation& S,const FVillager& Person,FVector Aim,FVector& Result)
{
    if (!S.Nav.Project(Aim,Result,145.f) || S.StorageAt(Result)>=0 || S.IsWorshipSite(Result) ||
        !S.Towns.IsValidIndex(Person.Town) || FVector::Dist2D(Result,S.Towns[Person.Town].Store)>32000.) return false;
    for (const auto& Other:S.People)
        if (Other.Id!=Person.Id && Other.bAlive && FVector::DistSquared2D(Result,Other.Position)<75.*75.) return false;
    return true;
}

void ReleasePassenger(FVillageSimulation& S,FVillager& P,FVector Point,bool Tossed)
{
    S.CalfHeld=INDEX_NONE;
    P.Position=P.Previous=Point;
    P.bHeld=false;
    S.Cancel(P,Tossed ? 1.4f : .45f);
    P.Reaction=Tossed ? 1.f : .35f;
    P.Reason=Tossed ? TEXT("landed") : TEXT("placed");
    S.Observe(EBeliefEvent::Creature,Point,1,P.Id);
}

// Villagers are agents, not Chaos rigid bodies. Use the same fall
// acceleration and reserve them until their feet actually reach the ground.
FVector Arc(FVector From,FVector To,double Seconds,double Duration,double Gravity)
{
    return FMath::Lerp(From,To,Seconds/Duration)+FVector(0,0,.5*Gravity*Seconds*(Seconds-Duration));
}

bool PassengerArc(const UWorld& World,const FVillageSimulation& S,const FVillager& P,FVector To,double& Duration)
{
    const FVector From=P.Position;
    const double Distance=FVector::Dist2D(From,To);
    if (Distance<180. || Distance>1300.) return false;
    Duration=FMath::Clamp(.66+Distance*.00045,.8,1.2);
    if (Distance/Duration>1150.) return false;
    const double Height=85.*P.Height;
    const FVector Up(0,0,Height);
    FVector Last=From+Up;
    for (int32 I=1;I<=12;++I)
    {
        const FVector Foot=Arc(From,To,Duration*I/12.,Duration,World.GetGravityZ());
        const FVector Center=Foot+Up;
        if (Foot.Z<S.Nav.Ground(Foot)-3. || !S.WorshipVisible(Last,Center) ||
            World.SweepTestByChannel(Last,Center,FQuat::Identity,ECC_PhysicsBody,
                FCollisionShape::MakeCapsule(35.f,float(Height*.91)))) return false;
        for (const auto& Q:S.People)
            if (Q.Id!=P.Id && Q.bAlive && FVector::DistSquared2D(Foot,Q.Position)<120.*120. &&
                Foot.Z<Q.Position.Z+180.) return false;
        Last=Center;
    }
    return true;
}
}

ECalfObject FCalfObjects::KindOf(const FSceneItem& Item)
{
    if (!Item.bLoose || Item.bHarvested) return ECalfObject::None;
    if (Item.bRock) return ECalfObject::Rock;
    if (Item.ModelName==TEXT("MSH_O_TOY_DIE")) return ECalfObject::Die;
    if (Item.ModelName==TEXT("MSH_O_TOY_CUDDLY")) return ECalfObject::Teddy;
    return ECalfObject::None;
}

bool FCalfObjects::CanLift(const FVillager& Person)
{
    return Person.bAlive && !Person.bHeld && Person.Life==EVillageLife::Adult &&
        !Person.bPraying && !Person.bWorshipper && !Person.bLeavingWorship && !Person.Amount &&
        Person.Due==0. && Person.Site<0 && Person.Slot<0 && Person.Health>=.65f &&
        (Person.State==EVillageState::Idle || Person.Task==EVillageTask::Wander ||
            Person.Task==EVillageTask::Social) && Person.State!=EVillageState::Moving;
}

bool FCalfObjects::DescribePile(const FVillageSimulation& S,int32 Index,FCalfObject& Out)
{
    return CalfCarry::Pile(S,Index,Out);
}

int32 FCalfObjects::CollectWorld(AEdenCamera& Cam,TArray<FCalfObject>& Out,double Range,int32* Cursor) const
{
    Out.Reset();
    if (Holding() || !Cam.Calf || !Cam.Village || !Cam.Island) return 0;
    const FVector Here=Cam.Calf->Feet;
    const auto& Goal=Cam.Calf->Experiment.Goal;
    const int32 Priority=Cursor && Goal.Kind!=ECalfObject::None && Goal.Kind!=ECalfObject::Person &&
        !Goal.Supply() ? Goal.Index : INDEX_NONE;
    if (Priority>=0)
    {
        FCalfObject Tracked=Goal;
        if (Resolve(Cam,Tracked) && FVector::DistSquared2D(Here,Tracked.Point)<=Range*Range) Out.Add(Tracked);
    }
    // An index into the sparse map is only a cursor. Never retain a handle
    // across frames or infer absence from a body omitted by the scan budget.
    const int32 N=Cam.Bodies.GetMaxIndex();
    int32 Position=Cursor ? *Cursor : 0;
    int32 Inspected=0;
    while (Inspected<(Cursor ? FMath::Min(BodyBudget,N) : N))
    {
        const auto Slot=FSetElementId::FromInteger(Position%N);
        Position=(Position+1)%N;
        ++Inspected;
        if (!Cam.Bodies.IsValidId(Slot)) continue;
        const auto& Pair=Cam.Bodies.Get(Slot);
        if (Pair.Key==Priority) continue;
        if (!Pair.Value.IsValid() || !Cam.Island->Items.IsValidIndex(Pair.Key) ||
            FVector::DistSquared2D(Here,Pair.Value->GetComponentLocation())>Range*Range) continue;
        FCalfObject What{KindOf(Cam.Island->Items[Pair.Key]),Pair.Key};
        if (What.Kind!=ECalfObject::None && Resolve(Cam,What)) Out.Add(What);
        // Stop at the sight budget itself. Advancing beyond it would skip
        // the same bodies forever when the full sweep wraps on a batch edge.
        if (Cursor && Out.Num()>=3) break;
    }
    if (Cursor) *Cursor=Position;
    return Inspected;
}

bool FCalfObjects::AtRememberedSite(AEdenCamera& Cam,const FCalfObject& What) const
{
    const auto* Body=Cam.Bodies.FindRef(What.Index).Get();
    return Body && Cam.Island->Items.IsValidIndex(What.Index) &&
        KindOf(Cam.Island->Items[What.Index])==What.Kind &&
        FVector::DistSquared2D(Body->GetComponentLocation(),What.Point)<=40.*40.;
}

void FCalfObjects::Collect(AEdenCamera& Cam,TArray<FCalfObject>& Out,double Range) const
{
    Out.Reset();
    if (Holding() || InFlight() || !Cam.Calf) return;
    Cam.Calf->Perception.Collect(Out,Cam.Calf->Feet,Range);
}

bool FCalfObjects::Locate(AEdenCamera& Cam,FCalfObject& What) const
{
    return Cam.Calf && Cam.Calf->Perception.Locate(What);
}

bool FCalfObjects::Resolve(AEdenCamera& Cam,FCalfObject& What) const
{
    if (What.Supply()) return CalfCarry::FindPile(*Cam.Village,What);
    const int32 I=What.Index;
    if (What.Kind==ECalfObject::Person)
    {
        const auto& S=*Cam.Village;
        if (S.CalfHeld>=0 || S.Held==I || S.Hover==I || !S.People.IsValidIndex(I)) return false;
        const auto& P=S.People[I];
        if (P.Id!=I || !CanLift(P)) return false;
        What.Point=P.Position+FVector(0,0,85.*P.Height);
        What.Radius=85.*P.Height;
        What.Count=1;
        return true;
    }
    if (What.Kind==ECalfObject::None || I==Cam.Held || I==Cam.TapRock || !Cam.Island->Items.IsValidIndex(I)) return false;
    const auto& Item=Cam.Island->Items[I];
    auto* Body=Cam.Bodies.FindRef(I).Get();
    if (!Body || Item.bCarriedByCalf || KindOf(Item)!=What.Kind || Item.bImpact ||
        (Body->IsSimulatingPhysics() && Body->RigidBodyIsAwake())) return false;
    const double Radius=Cam.HalfHeight(Body);
    const FVector Point=Body->GetComponentLocation();
    const auto& Nav=Cam.Calf->Lead->Nav;
    FVector Near;
    // In Land1 the four toys begin inside the nursery. They become
    // available once the hand moves them out onto accessible ground.
    if (Radius>CalfCarry::MaxRadius || FMath::Abs(Point.Z-Nav.Ground(Point))>Radius+100. ||
        !Nav.Project(Point,Near,CalfCarry::Reach+55.)) return false;
    What.Point=Point;
    What.Radius=FMath::Max(24.,Radius);
    What.Count=1;
    return true;
}

bool FCalfObjects::Pick(AEdenCamera& Cam,FCalfObject What)
{
    const FVector Expected=What.Point;
    if (Holding() || InFlight() || !Resolve(Cam,What) ||
        FVector::Dist2D(Expected,What.Point)>40. || FVector::Dist2D(Cam.Calf->Feet,What.Point)>CalfCarry::Reach)
        return false;
    if (What.Kind==ECalfObject::Person)
    {
        auto& S=*Cam.Village;
        auto& P=S.People[What.Index];
        PickedAt=P.Position;
        S.Cancel(P);
        S.CalfHeld=P.Id;
        P.bHeld=true;
        P.State=EVillageState::Held;
        P.Reaction=1.f;
        P.Reason=TEXT("calf");
        S.Observe(EBeliefEvent::Creature,P.Position,1,P.Id);
    }
    else if (What.Supply())
    {
        auto& H=Cam.Village->Supply;
        PickedAt=H.Piles[What.Index].Point;
        CalfCarry::TakePile(H,What);
        if (!Goods) Goods=MakeShared<FHandGoods>();
    }
    else
    {
        const int32 I=What.Index;
        auto& Item=Cam.Island->Items[I];
        auto* Body=Cam.Bodies.FindRef(I).Get();
        Item.bCarriedByCalf=true;
        Item.ThrowSpeed=0;
        Item.bImpact=false;
        if (Cam.Flying==I) Cam.Flying=INDEX_NONE;
        if (Cam.Hover==I) Cam.Hover=INDEX_NONE;
        StartingRotation=Body->GetComponentQuat();
        Body->SetSimulatePhysics(false);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Cam.Calf->Lead->Nav.Refresh(*Cam.Island,&Cam.Calf->Feet);
    }
    Held=What;
    Cam.Calf->Perception.Remove(What,Cam.Calf->Time,false,true);
    if (Cam.Soundscape) Cam.Soundscape->Play(EEdenCue::Lift,What.Point,.75f);
    return true;
}

void FCalfObjects::Move(AEdenCamera& Cam,FVector Point,FRotator Rotation)
{
    if (!Holding()) return;
    if (Held.Kind==ECalfObject::Person)
    {
        auto& S=*Cam.Village;
        if (S.CalfHeld!=Held.Index || !S.People.IsValidIndex(Held.Index)) return;
        auto& P=S.People[Held.Index];
        Point.Z=FMath::Max(Point.Z,double(S.Nav.Ground(Point))+Held.Radius);
        P.Position=P.Previous=Point-FVector(0,0,Held.Radius);
        P.Yaw=float(Rotation.Yaw+180.);
        Held.Point=Point;
        return;
    }
    if (Held.Supply())
    {
        const FVector Right=FRotator(0,Rotation.Yaw+90.,0).Vector();
        const double Size=Held.Kind==ECalfObject::Food ? Held.Radius*1.65 : Held.Radius;
        Goods->Draw(*Cam.Island,Held.Kind==ECalfObject::Wood,Held.Count,Point,Size,
            Point,Point,0.,0,Right,Right^FVector::UpVector);
        Held.Point=Point;
        return;
    }
    auto* Body=Cam.Bodies.FindRef(Held.Index).Get();
    if (!Body) return;
    const auto& Nav=Cam.Calf->Lead->Nav;
    const double Radius=Cam.HalfHeight(Body);
    Point.Z=FMath::Max(Point.Z,Nav.Ground(Point)+Radius+2.);
    // The hand controls a kinematic body. Sweep it explicitly to avoid
    // tunnelling through buildings, including on a low frame rate.
    FHitResult Hit;
    if (Cam.GetWorld()->SweepSingleByChannel(Hit,Held.Point,Point,FQuat::Identity,ECC_PhysicsBody,
        FCollisionShape::MakeSphere(Radius*.92)) && !Hit.bStartPenetrating)
        Point=Hit.Location;
    Body->SetWorldLocationAndRotation(Point,Rotation.Quaternion()*StartingRotation,false,nullptr,ETeleportType::TeleportPhysics);
    Cam.UpdateLooseMesh(Held.Index);
    Held.Point=Point;
}

bool FCalfObjects::Drop(AEdenCamera& Cam,FVector Target,bool Throw,bool Store,int32 Town)
{
    return Release(Cam,Target,Throw,Store,Town,false);
}

void FCalfObjects::Interrupt(AEdenCamera& Cam)
{
    if (Holding()) Release(Cam,Held.Point,false,false,INDEX_NONE,true);
}

bool FCalfObjects::Release(AEdenCamera& Cam,FVector Target,bool Throw,bool Store,int32 Town,bool Interrupted)
{
    if (!Holding()) return false;
    const auto What=Held;
    Held={};
    auto& S=*Cam.Village;
    auto& Nav=Cam.Calf->Lead->Nav;
    if (What.Kind==ECalfObject::Person)
    {
        if (S.CalfHeld!=What.Index || !S.People.IsValidIndex(What.Index)) return false;
        auto& P=S.People[What.Index];
        if (Throw && !Store && CalfCarry::PassengerSite(S,P,Target,Landing) &&
            CalfCarry::PassengerArc(*Cam.GetWorld(),S,P,Landing,FlightTime))
        {
            FlightPerson=P.Id;
            LaunchPoint=P.Position;
            ReleasedAt=Cam.Calf->Time;
            P.Reason=TEXT("airborne");
            return true;
        }
        FVector Foot;
        const bool Close=!Throw && !Store && FVector::Dist2D(Target,What.Point)<=CalfCarry::Reach;
        if (!CalfCarry::PassengerSite(S,P,Close ? Target : What.Point,Foot))
        {
            bool Found=false;
            for (int32 I=0;I<12 && !Found;++I)
                Found=CalfCarry::PassengerSite(S,P,Cam.Calf->Feet+FRotator(0,30.*I,0).Vector()*270.,Foot);
            if (!Found) Foot=PickedAt;
        }
        CalfCarry::ReleasePassenger(S,P,Foot,false);
        if (!Interrupted && !Throw && !Store)
            Cam.Calf->Perception.Meet(P.Id,.23,Foot,Cam.Calf->Time,ECalfEvent::Gentle);
        return !Throw && !Store;
    }
    if (What.Supply())
    {
        const bool Wood=What.Kind==ECalfObject::Wood;
        const auto Resource=Wood ? EVillageResource::Wood : EVillageResource::Food;
        Goods->Draw(*Cam.Island,Wood,0,What.Point,0.,What.Point,What.Point,0.,0,FVector::RightVector,FVector::ForwardVector);
        const int32 Building=S.Towns.IsValidIndex(Town) ? S.Towns[Town].StorageItem : INDEX_NONE;
        const bool AtStore=Store && Cam.Island->Items.IsValidIndex(Building) &&
            !Cam.Island->Items[Building].bHarvested && S.StorageAt(Target)==Town &&
            FVector::Dist2D(Cam.Calf->Feet,S.Towns[Town].Store)<=2200.;
        const int32 Accepted=AtStore ? S.PutStock(Town,Resource,What.Count) : 0;
        if (Accepted>0)
        {
            S.Observe(EBeliefEvent::Creature,Target,Accepted);
            if (Cam.Soundscape) Cam.Soundscape->Play(Wood ? EEdenCue::Wood : EEdenCue::Food,Target,.75f);
        }
        // Never debit more than the store can actually receive.
        if (Accepted<What.Count)
        {
            const FVector Aim=Store || FVector::Dist2D(Target,What.Point)>CalfCarry::Reach ? What.Point : Target;
            const FVector Floor=CalfCarry::DepositPoint(Nav,S,Aim,Cam.Calf->Feet,PickedAt);
            S.Supply.AddPile(Floor,Resource,What.Count-Accepted);
            if (Cam.Soundscape && !Accepted) Cam.Soundscape->Play(Wood ? EEdenCue::Wood : EEdenCue::Food,Floor,.65f);
        }
        return Store ? Accepted>0 : !Throw;
    }

    auto* Body=Cam.Bodies.FindRef(What.Index).Get();
    if (!Body || !Cam.Island->Items.IsValidIndex(What.Index)) return false;
    auto& Item=Cam.Island->Items[What.Index];
    Item.bCarriedByCalf=false;
    const double Radius=Cam.HalfHeight(Body);
    FVector Velocity=FVector::ZeroVector;
    const bool Toss=Throw && !Store && CalfCarry::Launch(*Cam.GetWorld(),S,Nav,What.Point,Target,Radius,Velocity);
    if (!Toss) Velocity=FVector::ZeroVector;
    // No rock-break impulse or player flight steering is armed by a calf.
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetSimulatePhysics(true);
    Body->SetEnableGravity(true);
    Body->SetPhysicsLinearVelocity(Velocity);
    Body->SetPhysicsAngularVelocityInRadians((FVector::UpVector^Velocity)*(.35/Radius));
    Body->WakeAllRigidBodies();
    if (Toss) Cam.Calf->Perception.Remember({ECalfEvent::Play,INDEX_NONE,Cam.Calf->Feet,Cam.Calf->Time,.45,.5});
    return !Store && (!Throw || Toss);
}

void FCalfObjects::TickFlight(AEdenCamera& Cam)
{
    if (!InFlight() || !Cam.Village || !Cam.Calf) return;
    auto& S=*Cam.Village;
    if (S.CalfHeld!=FlightPerson || !S.People.IsValidIndex(FlightPerson))
    {
        if (S.CalfHeld==FlightPerson) S.CalfHeld=INDEX_NONE;
        FlightPerson=INDEX_NONE;
        return;
    }
    auto& P=S.People[FlightPerson];
    const double T=FMath::Clamp(Cam.Calf->Time-ReleasedAt,0.,FlightTime);
    if (T<FlightTime)
    {
        P.Position=P.Previous=CalfCarry::Arc(LaunchPoint,Landing,T,FlightTime,Cam.GetWorld()->GetGravityZ());
        return;
    }
    FVector Foot;
    if (!CalfCarry::PassengerSite(S,P,Landing,Foot))
    {
        // A bystander can walk onto the landing point during the flight.
        // Recheck the nearest open cell, including the original restrictions.
        bool Found=false;
        for (int32 I=0;I<16 && !Found;++I)
            Found=CalfCarry::PassengerSite(S,P,Landing+FRotator(0,45.*I,0).Vector()*(115.+(I/8)*115.),Foot);
        if (!Found) Foot=PickedAt;
    }
    CalfCarry::ReleasePassenger(S,P,Foot,true);
    Cam.Calf->Perception.Meet(P.Id,-.68,Foot,Cam.Calf->Time,ECalfEvent::Fright);
    FlightPerson=INDEX_NONE;
}
