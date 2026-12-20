#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IslandGrid.h"
#include "EdenIsland.generated.h"

UCLASS()
class AEdenIsland : public AActor
{
    GENERATED_BODY()
public:
    AEdenIsland();
    virtual void BeginPlay() override;
    virtual void PostRegisterAllComponents() override;
    FIslandGrid Grid;
private:
    void Populate();
    void Surface(bool bWater);
    void Scenery();
    bool bReady=false;
};
