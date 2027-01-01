#pragma once
#include "Miracles.h"
#include "CalfMentor.h"
#include "CalfOpinion.h"

struct FEdenCalf;
struct FVillageSimulation;
class AEdenIsland;

// The spell and the circumstances in which it was useful are learned separately.
struct FCalfLesson
{
    FCalfLesson(int32 Base,bool Classic) : Required(Classic ? Base*2.2f : 6.f),Interval(Classic ? 51 : 10) {}
    float Required;
    int64 Interval;
    int32 Points=0;
    int64 SeenTurn=-100;
    double Preference=0.,NextUse=0.;
    bool Practice=false;
    bool Known() const { return Points>=Required; }
    int32 Percent() const { return Known() ? 100 : FMath::FloorToInt32(100.f*Points/Required); }
    int64 WaitTurns(int64 Turn) const { return FMath::Max<int64>(0,Interval-(Turn-SeenTurn)); }
    bool Record(int64 Turn,bool Training);
};

struct FCalfLessons
{
    FCalfLessons();
    bool Classic;
    FCalfLesson Food{12,Classic},Heal{15,Classic};
    FCalfMentor Mentor;
    bool StreamExtra(FArchive& Ar,double Now);
    EMiracle Flash=EMiracle::None,Casting=EMiracle::None,LastCast=EMiracle::None;
    double FlashAt=-100.,CastStart=-100.,CastAt=-100.;
    FVector CastHand=FVector::ZeroVector,ReleaseHand=FVector::ZeroVector,Target=FVector::ZeroVector;
    bool Watching=false;
    static constexpr double Windup=1.2;
    double Power=1.;
    FCalfWitness Witness(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
        EMiracle Kind,FVector Point,int32 Store,bool Wood=false,int32 PatientId=INDEX_NONE) const;
    void Observe(FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
        EMiracle Kind,FVector Point,int32 Store,bool Self,const FCalfWitness* Before=nullptr);
    void TrackHand(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
        FVector Point,int32 Store,bool Wood);
    void Delivery(const FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island,
        FVector Point,int32 Store,bool Wood,const FCalfWitness& Before);
    int32 WatchingWorker() const { return Carrier; }
    bool WantsToCast(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island) const;
    bool CanMakePile(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island) const;
    bool PlanPile=false;
    FVector PlanSite=FVector::ZeroVector;
    void EndImitation() { RepeatFood=false; }
    EMiracle Tick(FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island,bool Busy,double Seconds);
    bool CanAssess(double Now) const { return !Rated && LastCast!=EMiracle::None && Now-CastAt<10.; }
    bool Assess(double Now,bool Reward,double Strength=1.);
    void CloseRating() { Rated=true; }
    bool Focusing(double Now) const { return Casting!=EMiracle::None || Now<LookUntil; }
    FVector Gaze() const { return Casting!=EMiracle::None ? Target : Focus; }

private:
    friend struct FCalfMemory;
    // Keep the older slot's last example as a fallback for first imitation.
    enum class ERecipient : uint8 { None,Store,Court,Ground,Person,Self };
    ERecipient FoodUse=ERecipient::None,HealUse=ERecipient::None;
    int32 FoodStore=INDEX_NONE,Patient=INDEX_NONE,CastStore=INDEX_NONE;
    ECalfBenefit CastUse=ECalfBenefit::Count,LastUse=ECalfBenefit::Count;
    FVector FoodSite=FVector::ZeroVector,Focus=FVector::ZeroVector;
    double LookUntil=-1.,NextChoice=0.,NextSight=0.;
    bool RepeatFood=false,Rated=false,PlannedCast=false;
    uint64 CastingId=0;
    EMiracle Pending=EMiracle::None;
    int32 PendingStore=INDEX_NONE;
    double PendingUntil=0.;
    double LastFoodDemo=-1.,LastHealDemo=-1.;
    FVector PendingPoint=FVector::ZeroVector;
    double NextWorker=0.,NextHand=0.;
    int32 Carrier=INDEX_NONE,Depot=INDEX_NONE;
    bool Timber=false;
    FCalfWitness Cargo;
    void WatchWorkers(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island);
    void Learn(FEdenCalf& C,const FVillageSimulation& S,EMiracle Kind,FVector Point,int32 Store,bool Self,
        const FCalfWitness& Before,const FCalfWitness& After);
    bool PatientInReach(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,int32 Index) const;
    struct FAim
    {
        EMiracle Kind=EMiracle::None;
        FVector Point=FVector::ZeroVector;
        int32 Person=INDEX_NONE,Store=INDEX_NONE;
        ECalfBenefit Use=ECalfBenefit::Count;
        int32 Context=0;
        FCalfCredit Credit;
        double Expected=0.;
    };
    bool CanCast(const FEdenCalf& C,const FVillageSimulation& S) const;
    FAim Choose(const FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,
        struct FCalfExperience* Trace=nullptr) const;
    bool Release(FEdenCalf& C,FVillageSimulation& S);
};
