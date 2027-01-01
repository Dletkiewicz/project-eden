#pragma once
#include "CoreMinimal.h"

struct FEdenCalf;
struct FVillageSimulation;
class AEdenIsland;

enum class ECalfAct : uint8 { Look, Explore, Visit, Hand, Forage, Rest, Home, Count };

// Short-lived attention can move independently of the destination of a run.
struct FCalfMind
{
    ECalfAct Act=ECalfAct::Look;
    FVector Interest=FVector::ZeroVector;
    double InterestUntil=0.,EatingUntil=0.,RestUntil=0.,Excitement=0.;
    bool Attending(double Now) const { return Now<InterestUntil; }
    bool Travelling() const { return OwnsPath; }
    SIZE_T AllocatedBytes() const { return Visited.GetAllocatedSize(); }
    void SetSeed(int32 Seed) { Random.Initialize(Seed); }
    void Suspend(FEdenCalf& C);
    void Stop(FEdenCalf& C,double Delay);
    void Tick(FEdenCalf& C,FVillageSimulation& S,const AEdenIsland& Island,FVector Hand,
        bool Offering,bool Playing,bool Busy);
    int32 Bite(FEdenCalf& C,FVillageSimulation& S);
    const TCHAR* State(const FEdenCalf& C) const;
    const TCHAR* Rating() const;
    bool Assess(bool Reward);
    bool Rateable(double Now) const { return Recent!=ECalfAct::Look && Now<RateUntil; }
    double Commitment=0.,Priority=0.;
    ECalfAct Paused=ECalfAct::Look;
    FVector ResumeAt=FVector::ZeroVector;
    double ResumeUntil=0.;
    int32 Resumed=0;
    void ForgetAction() { Recent=ECalfAct::Look; }

private:
    friend struct FCalfMemory;
    // The village owns people and piles. Remember an index or a position,
    // never a pointer into an array that can be reallocated between turns.
    bool OwnsPath=false;
    int32 Person=INDEX_NONE;
    FVector Subject=FVector::ZeroVector;
    double RateUntil=0.;
    double NextScan=0.,NextPlan=1.6,NextPath=0.,Deadline=0.,BiteAt=0.,HandUntil=0.;
    double Cooldown[int32(ECalfAct::Count)]={};
    double Bias[int32(ECalfAct::Count)]={};
    ECalfAct Recent=ECalfAct::Look;
    TArray<FVector> Visited;
    FRandomStream Random{35471};
    void Watch(FVector Point,double Until,double Energy);
    void Arrive(FEdenCalf& C);
    bool Run(FEdenCalf& C,FVector Goal);
    void Choose(FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,FVector Hand,bool Offering);
};
