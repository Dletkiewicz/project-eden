#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IslandGrid.h"
#include "EdenIsland.generated.h"

struct FSceneItem
{
    TWeakObjectPtr<class UInstancedStaticMeshComponent> Group;
    int32 Index=0;
    FTransform Original;
    FBox Bounds;
    bool bLoose=false;
    bool bRock=false;
    uint8 RockLevel=0;
    int32 RockParent=INDEX_NONE;
    float ThrowSpeed=0;
    bool bImpact=false;
};

UCLASS()
class AEdenIsland : public AActor
{
    GENERATED_BODY()
public:
    AEdenIsland();
    virtual void BeginPlay() override;
    virtual void PostRegisterAllComponents() override;
    FIslandGrid Grid;
    TArray<FSceneItem> Items;
    TMap<int32,FTransform> IntactRocks;
private:
    void Populate();
    void Surface(bool bWater);
    void Scenery();
    bool bReady=false;
};
