#pragma once
#include "CoreMinimal.h"

class AEdenCamera;
struct FSceneItem;

enum class ECalfObject : uint8 { None, Rock, Die, Teddy, Food, Wood, Person, Count };

struct FCalfObject
{
    ECalfObject Kind=ECalfObject::None;
    // Scene item for rigid bodies, persistent villager ID, transient supply index.
    int32 Index=INDEX_NONE;
    FVector Point=FVector::ZeroVector;
    double Radius=0.;
    int32 Count=0;
    bool Supply() const { return Kind==ECalfObject::Food || Kind==ECalfObject::Wood; }
};

struct FCalfObjects
{
    FCalfObject Held;
    bool Holding() const { return Held.Kind!=ECalfObject::None; }
    static ECalfObject KindOf(const FSceneItem& Item);
    static bool CanLift(const struct FVillager& Person);
    static bool DescribePile(const struct FVillageSimulation& S,int32 Index,FCalfObject& Out);
    // Sensor input or fixture staging only. Choices must use Collect / Locate.
    // A non-null cursor requests just one bounded sweep. The unbounded form
    // exists for choosing the fixture rock before the first simulation tick.
    static constexpr int32 BodyBudget=48;
    int32 CollectWorld(AEdenCamera& Cam,TArray<FCalfObject>& Out,double Range,int32* Cursor=nullptr) const;
    bool AtRememberedSite(AEdenCamera& Cam,const FCalfObject& What) const;
    void Collect(AEdenCamera& Cam,TArray<FCalfObject>& Out,double Range) const;
    bool Locate(AEdenCamera& Cam,FCalfObject& What) const;
    bool Pick(AEdenCamera& Cam,FCalfObject What);
    void Move(AEdenCamera& Cam,FVector Point,FRotator Rotation);
    // Target is on the ground. Even a failed throw/delivery releases the object.
    bool Drop(AEdenCamera& Cam,FVector Target,bool Throw=false,bool Store=false,int32 Town=0);
    void Interrupt(AEdenCamera& Cam);
    void TickFlight(AEdenCamera& Cam);
    bool InFlight() const { return FlightPerson!=INDEX_NONE; }
private:
    bool Resolve(AEdenCamera& Cam,FCalfObject& What) const;
    bool Release(AEdenCamera& Cam,FVector Target,bool Throw,bool Store,int32 Town,bool Interrupted);
    int32 FlightPerson=INDEX_NONE;
    double ReleasedAt=0.,FlightTime=0.;
    FVector LaunchPoint=FVector::ZeroVector,Landing=FVector::ZeroVector;
    TSharedPtr<struct FHandGoods> Goods;
    FQuat StartingRotation=FQuat::Identity;
    FVector PickedAt=FVector::ZeroVector;
};
