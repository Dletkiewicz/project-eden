#pragma once
#include "CoreMinimal.h"

class AEdenIsland;
struct FEdenCalf;
struct FVillageSimulation;

// GOAP operators are independent of actor pointers and motion callbacks.
struct FCalfPlanner
{
    enum class EStep:uint8 { Make, Approach, Bite, Collect, Supply, Count };
    TArray<EStep> Steps;
    int32 Cursor=0,Searches=0,Expanded=0,Completed=0,Aborted=0;
    double Next=0.,Deadline=0.,Microseconds=0.;
    int32 Budget=18,StartMeal=0,Town=INDEX_NONE;
    FVector Site=FVector::ZeroVector;
    bool Enabled=true;
    EStep Current() const { return Steps.IsValidIndex(Cursor) ? Steps[Cursor] : EStep::Count; }
    bool Active() const {return Current()!=EStep::Count;}
    bool Search(bool Source,bool KnowsMake,bool Store,int32 Limit,FString& States);
    bool Tick(FEdenCalf& C,const FVillageSimulation& S,const AEdenIsland& Island,bool Busy);
    void Abort(FEdenCalf& C,const TCHAR* Why);
    void Advance(FEdenCalf& C,EStep Step);
};
