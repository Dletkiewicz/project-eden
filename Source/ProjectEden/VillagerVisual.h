#pragma once
#include "CoreMinimal.h"

struct FVillager;
struct FVillagerBatches;

// No actor or component per villager. Batches live only for the current island.
struct FVillagerVisual
{
    void Draw(AActor& Owner,const TArray<FVillager>& People,FVector Eye,FVector Forward,double Time,float Alpha);
    int32 Visible=0;
private:
    TSharedPtr<FVillagerBatches> Batches;
};
