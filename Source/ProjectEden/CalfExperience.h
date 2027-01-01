#pragma once
#include "CalfOpinion.h"

enum class ECalfObject : uint8;

// A decision is not a training example until a gesture actually labels it.
struct FCalfDecision
{
    uint64 Id=0;
    ECalfObject Kind{};
    ECalfUse Use=ECalfUse::Count;
    int32 Context=0,Subject=INDEX_NONE;
    FCalfCredit Credit;
    FVector Point=FVector::ZeroVector;
    double At=0.,Expected=0.,Predicted=0.;
    bool Executed=false,Success=false;
};

struct FCalfChoice
{
    ECalfUse Use;
    int32 Subject;
    double Drive,Value,Cost,Opinion,Score;
    const TCHAR* Reason;
};

struct FCalfHabit
{
    int32 Attempts=0,Successes=0,Rewards=0,Scolds=0,Examples=0;
};

struct FCalfExample
{
    int32 Features=0,Action=0,Value=0;
};

// Persistent experience is independent of respawned item indices.
// Activity labels and the current feedback window last one session.
struct FCalfExperience
{
    FCalfHabit Habits[5][5]={};
    FCalfOpinion Model;
    FCalfDecision Plan,Outcome,Pin,LastObject;
    TArray<FCalfChoice> Options,Selected;
    TArray<FString> Trace;
    double Joy=0.,Fear=0.,Frustration=0.,Attachment=0.,Uncertainty=0.,Curiosity=0.,Temper=0.;
    double Before=0.,After=0.,LastLesson=0.;
    int32 Decisions=0;
    bool Tracing=false,Debug=false;
    void Note(const FString& Line);
    void Offer(FCalfChoice Choice);
    void Decide(ECalfObject Kind,ECalfUse Use,int32 Context,int32 Subject,FVector Point,
        double Now,FCalfCredit Credit,double Expected);
    void TickEmotion(double Dt);
    bool Announced() const { return Plan.Id && Plan.Use>ECalfUse::Pick && Plan.Use<=ECalfUse::Deliver; }
    void PinObject(double Now);
    void Confirm(double Now,bool Success,double Relief=0.);
    void Cancel(const TCHAR* Reason);
    bool Teach(const FCalfDecision& Choice,double SignedStrength);
    void React(double SignedStrength,bool Durable);
    static FCalfCredit Causes(const struct FEdenCalf& C,ECalfDrive Drive,double Need,double Cue,double Emotion);
    double Drive(const FCalfCredit& Credit) const;
    FString Describe() const;
    TArray<FCalfExample> Samples;
    static constexpr int32 Capacity=96;
    static int32 Family(ECalfObject Kind);
    static int32 Features(ECalfObject Kind,double Radius,const FVector& Point,
        const struct FEdenCalf& C,const struct FVillageSimulation& S);
    const FCalfHabit& Habit(ECalfObject Kind,ECalfUse Use) const;
    double Opinion(ECalfObject Kind,ECalfUse Use,int32 Context,const FCalfCredit& Cause={}) const;
    double Interest(ECalfObject Kind,ECalfUse Use,int32 Context,const FCalfCredit& Cause={}) const;
    void Demonstrate(ECalfObject Kind,ECalfUse Use);
    void Record(ECalfObject Kind,ECalfUse Use,int32 Context,bool Success,double Now);
    bool Ready(double Now) const { return LastUse!=ECalfUse::Count && Now<RateUntil; }
    void Forget() { LastUse=ECalfUse::Count; }
    bool Assess(bool Reward,double Strength=1.);
    FString Label() const;
    int32 Total() const;
    double RateUntil=0.,LastAt=-100.;
    ECalfObject LastKind{};
    ECalfUse LastUse=ECalfUse::Count;
    int32 LastContext=0;
    bool InContact=false;
};
