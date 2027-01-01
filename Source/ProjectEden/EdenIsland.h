#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IslandGrid.h"
#include "EdenIsland.generated.h"

struct FTreePickModel
{
    struct FVertex { FVector Position; FVector2D UV; double Bend; };
    TArray<FVertex> Vertices;
    TArray<int32> Indices;
};

struct FScenerySurface
{
    TArray<FVector> Positions;
    TArray<int32> Indices;
};

struct FSceneItem
{
    FString ModelName;
    bool bHarvested=false;
    TWeakObjectPtr<class UInstancedStaticMeshComponent> Group;
    int32 Index=0;
    FTransform Original;
    FBox Bounds;
    bool bLoose=false;
    bool bCarriedByCalf=false;
    bool bTree=false;
    int32 TreeModel=INDEX_NONE;
    int32 Surface=INDEX_NONE;
    int32 AnchorItem=INDEX_NONE;
    float WindPhase=0;
    bool bUprooted=false;
    TWeakObjectPtr<class UProceduralMeshComponent> RootMesh, SoilMesh;
    bool bFence=false;
    FVector PickExtent=FVector::ZeroVector;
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
    FVector TempleCenter=FVector::ZeroVector;
    TSharedPtr<struct FCitadelModel> Citadel;
    bool bTriedCitadel=false;
    TArray<FSceneItem> Items;
    bool TraceTree(const FSceneItem& Item,FVector Eye,FVector Ray,double& Best) const;
    bool TraceSurface(const FSceneItem& Item,FVector Eye,FVector Ray,double& Best) const;
    int32 TraceScenery(FVector Eye,FVector Ray,double& Best) const;
    TMap<int32,FTransform> IntactRocks;
private:
    TArray<FTreePickModel> PickModels;
    TArray<FScenerySurface> Surfaces;
    TArray<uint8> TreeAlpha;
    static constexpr int32 AtlasSize=1024;
    void Populate();
    void Surface(bool bWater);
    void Scenery();
    bool bReady=false;
};
