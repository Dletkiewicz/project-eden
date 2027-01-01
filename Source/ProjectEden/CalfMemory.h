#pragma once
#include "CoreMinimal.h"

struct FEdenCalf;

// An unopened memory is inert, including in deterministic gameplay tests.
struct FCalfMemory
{
    bool Open(FEdenCalf& C,bool Test);
    bool Save(const FEdenCalf& C);
    bool Enabled() const { return !Path.IsEmpty() && !bFailed; }
    bool Failed() const { return bFailed; }
    bool Recovered() const { return bRecovered; }

private:
    struct FKnowledge;
    FString Path;
    TArray<uint8> Last,Original;
    bool bFailed=false,bRecovered=false,bRepair=false;
    bool Fail(const TCHAR* Reason);
};
