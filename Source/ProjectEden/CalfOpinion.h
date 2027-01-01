#pragma once
#include "CoreMinimal.h"

enum class ECalfUse : uint8 { Pick, Place, Toss, Bring, Deliver, Eat, Visit, Explore, Ask, Cast, Rest, Flee, Guard, Charge, Count };
enum class ECalfDrive : uint8
{
    Eat, Rest, Safety, Curiosity, Move, Play, Bond, Approval, Social, Help, Defend, Aggression, Count
};
enum class ECalfOrigin : uint8 { Self, Suggested, Forced };

// The first ten flags are the legacy observation format. An unset bit only
// means "false" when it is also in Known. Never pass an actor or a map ID.
namespace CalfFeature
{
    constexpr int32 Rock=1, Toy=2, Grain=4, Wood=8, Teddy=16, Large=32, Bystander=64;
    constexpr int32 NearStore=128, Hungry=256, Shortage=512, Person=1024, Own=2048;
    constexpr int32 Defended=4096, Tribe=8192, Given=16384, Injured=32768, Stolen=65536;
    constexpr int32 OtherFood=131072, Guarded=1<<18, TribeB=1<<19, TribeC=1<<20, TribeD=1<<21;
    constexpr int32 All=(1<<22)-1;
}

// Snapshot of distal causes and agency at decision time, before any movement.
struct FCalfCredit
{
    ECalfDrive Drive=ECalfDrive::Count;
    double Need=0.,Cue=0.,Emotion=0.;
    ECalfOrigin Goal=ECalfOrigin::Self,Object=ECalfOrigin::Self,Method=ECalfOrigin::Self;
    int32 Known=CalfFeature::All;
};

struct FCalfPrediction
{
    double Score=0.,Confidence=0.,LocalShare=0.;
    int32 SplitMask=0,Examples=0;
    double Success=.5,Relief=0.;
    int32 Trials=0;
    // Shared by autonomous goal selection and the controlled upbringing exam.
    // Route cost and changes to the world are supplied by the caller.
    double Utility(double Drive) const { return .44*(Drive-.5)+.72*Score+.12*(Success-.5); }
};

// No world access, timers or RNG. Assess consumes a single pinned decision;
// Observe accepts only confirmed world outcomes. Inspecting a prediction is pure.
struct FCalfOpinion
{
    uint64 NextDecisionId() { return ++Serial; }
    uint64 LastRatedId() const { return LastRated; }
    FCalfPrediction Predict(ECalfUse Use,int32 Context,int32 Known=CalfFeature::All,
        ECalfDrive Drive=ECalfDrive::Count) const;
    bool Assess(uint64 DecisionId,ECalfUse Use,int32 Context,double SignedStrength,const FCalfCredit& Credit={});
    void Observe(ECalfUse Use,int32 Context,bool Success,double Relief=0.);
    double Desire(ECalfDrive Drive,double Need,double Cue=0.,double Emotion=0.) const;
    void Import(int32 Context,int32 Action,int32 Value);
    bool Stream(FArchive& Ar);
    int32 AllocatedBytes() const;
    static bool Check();

    double Initiative=0.,Independence=0.,Risk=0.;
    bool Frozen=false;

private:
    struct FRow
    {
        int32 Context=0,Known=0;
        float Label=0.f,Weight=0.f;
    };
    struct FNode
    {
        int32 Bit=0,Child[2]={};
        double Mean=0.,Confidence=0.;
        int32 Support=0;
    };
    struct FTrack
    {
        TArray<FRow> Rows;
        TArray<FNode> Tree;
        void Learn(int32 Context,int32 Known,double Value,double Credit,int32 Limit);
        bool Consistent(int32 Context,double Value) const;
        FCalfPrediction Forecast(int32 Context,int32 Known) const;
        void Rebuild();
        int32 Grow(uint32 Set,int32 Depth);
    };
    struct FFact
    {
        int32 Key=0;
        uint16 Trials=0,Successes=0;
        float Relief=0.f;
    };
    uint64 Serial=0,LastRated=0;
    float Learned[int32(ECalfDrive::Count)][3]={};
    TArray<FTrack> Tracks;
    TArray<FFact> Facts;
};
