#pragma once
#include "CoreMinimal.h"
#include "CalfObjects.h"

class AEdenIsland;
struct FEdenCalf;
struct FVillageSimulation;

enum class ECalfEvidence : uint8 { Sight, Contact, Empty, Destroyed };

// Coordinates in centimetres, times in seconds of the calf's simulation clock.
// Visible is temporary. Neither a saved location nor a sound counts as sight.
struct FCalfObservation
{
    FVector Point=FVector::ZeroVector;
    double LastSeen=0.,Confidence=0.;
    ECalfEvidence Source=ECalfEvidence::Sight;
    bool Visible=false;
    bool Known() const { return Confidence>=.2 && Source<ECalfEvidence::Empty; }
};

struct FCalfPerson : FCalfObservation
{
    int32 Id=INDEX_NONE;
    double Health=1.,Height=1.,Hunger=0.;
    int32 Amount=0;
    bool Wood=false,PuttingDown=false;
    bool Available=false,Active=false,Moving=false,CanLift=false;
};

struct FCalfStore : FCalfObservation
{
    int32 Index=INDEX_NONE,MapId=INDEX_NONE;
    double FoodNeed=0.,WoodNeed=0.;
    int32 FoodSpace=0,WoodSpace=0;
    static double FoodDeficit(const struct FVillageTown& Town);
    static double WoodDeficit(const struct FVillageTown& Town);
};

struct FCalfPlace : FCalfObservation
{
    // Rigid bodies retain scene IDs. A resource site is keyed by kind + ground
    // position because piles merge, split and change index during play.
    FCalfObject Object;
    double Ground=0.;
    int32 CheckedPiles=0,PileCount=0;
};

struct FCalfRelation
{
    int32 Id=INDEX_NONE;
    double Familiarity=0.,Trust=0.,Fear=0.,LastMet=0.;
};

enum class ECalfEvent : uint8 { Visit, Rescue, Gentle, Fright, Search, Shelter, Play };

struct FCalfEpisode
{
    ECalfEvent Event=ECalfEvent::Visit;
    int32 Id=INDEX_NONE;
    FVector Point=FVector::ZeroVector;
    double When=0.,Outcome=0.,Emotion=0.,Rating=0.;
    int32 Count=1;
};

struct FCalfPerception
{
    static constexpr int32 MaxPeople=18,MaxStores=8,MaxPlaces=32,MaxRelations=32,MaxEpisodes=32;
    TArray<FCalfPerson> People;
    TArray<FCalfStore> Stores;
    TArray<FCalfPlace> Places;
    TArray<FCalfRelation> Relations;
    TArray<FCalfEpisode> Episodes;
    bool HandSeen=false,HandOffering=false,Heard=false,Recall=true,Frozen=false;
    FVector HandPoint=FVector::ZeroVector,Attention=FVector::ZeroVector,Sound=FVector::ZeroVector;
    double AttentionUntil=0.,HeardUntil=0.;
    int32 Scans=0,RayCount=0,BodyChecks=0,PileChecks=0;

    FCalfPerception();
    void Scan(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
        AEdenCamera& Cam,FVector Hand,bool Offering,bool Playing);
    void ScanVillage(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
        FVector Hand,bool Offering,bool Playing);
    const FCalfPerson* Person(int32 Id) const;
    const FCalfStore* Store(int32 Index) const;
    const FCalfPlace* Place(const FCalfObject& What) const;
    void FoodPoints(TArray<FVector>& Out) const;
    bool KnowsFood(FVector Point) const;
    void Collect(TArray<FCalfObject>& Out,FVector Feet,double Range) const;
    bool Locate(FCalfObject& What) const;
    void Remove(const FCalfObject& What,double Now,bool Destroyed=false,bool Acquired=false);
    void Meet(int32 Id,double Value,FVector Point,double Now,ECalfEvent Event=ECalfEvent::Visit,double Rating=0.);
    double Affinity(int32 Id) const;
    double RecallPlace(FVector Point) const;
    void Remember(FCalfEpisode Episode);
    void Hear(FVector Feet,FVector Source,double Now);
    bool Stream(FArchive& Ar,double Now);
    SIZE_T AllocatedBytes() const;

private:
    bool AwaitingRoster=false;
    double Clock=0.,NextVillage=0.,NextProps=0.,NextSound=0.,NextHand=0.,Interest=0.;
    int32 PersonCursor=0,TownCursor=0,BodyCursor=0,EmptyCursor=0,PileCursor=0,SiteCursor=0;
    void Notice(FVector Point,double Value,double Now);
    void ObserveObject(const FCalfObject& Object,double Ground,double Now);
};

bool CheckCalfPerception(AEdenCamera& Cam,FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island);
