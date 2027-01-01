#pragma once
#include "CoreMinimal.h"

struct FVillageSimulation;
class AEdenIsland;
class UProceduralMeshComponent;

struct FVillageLandscape
{
    void Invalidate() { LastStep=-1; }
    void Draw(AActor& Owner,const FVillageSimulation& Sim,const AEdenIsland& Island);

private:
    struct FBatch
    {
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        FIntPoint State{-1,-1};
    };
    TArray<FBatch> Batches;
    int32 LastStep=-1;
};
