#pragma once
#include "CalfExperience.h"
#include "CalfObjects.h"

struct FCalfExperiment
{
    FCalfObject Goal;
    ECalfUse Use=ECalfUse::Count;
    FVector Destination=FVector::ZeroVector,Landing=FVector::ZeroVector;
    int32 Context=0,Town=INDEX_NONE,WantedTown=INDEX_NONE;
    ECalfObject Wanted=ECalfObject::None;
    double WantedUntil=0.,WaitUntil=0.,AskAgain=0.,LastPerson=-40.,LastSwap=-40.;
    bool Waiting=false;
    double NextScan=1.15,NextTrip=23.,Deadline=0.,Started=0.,NextCheck=0.;
    int32 RecentItem=INDEX_NONE;
    FVector RecentPoint=FVector::ZeroVector;
    double RetryAt=0.,LastMeal=-100.;
    bool Active() const { return Goal.Kind!=ECalfObject::None; }
    const TCHAR* State(const struct FEdenCalf& C) const;
};
