#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
struct FIslandGrid;

struct FHandGoods
{
    // HeldCount excludes the batch in flight. All positions are in world space.
    void Draw(AActor& Owner,bool bWood,int32 HeldCount,FVector Hand,double Size,
        FVector From,FVector To,double Progress,int32 MovingCount,FVector Right,FVector Forward,
        bool Harvest=false,const FIslandGrid* Bed=nullptr);

private:
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    FVector LastCenter=FVector::ZeroVector,LastRight=FVector::ZeroVector;
    int32 StillCount=0;
    double LastSize=0;
    FIntPoint LastShape{-1,-1};

    void Quad(FVector A,FVector B,FVector C,FVector D,FColor Color);
    void Straw(FVector A,FVector B,double Base,double Tip,FColor Tint);
    void Sheaf(FVector Hand,FVector Right,FVector Forward,double Size,FVector Source,
        double Gathering,double Pour,double Fill);
    void Mound(const FIslandGrid& Grid,FVector Foot,double Radius);
    void Plank(FVector Center,FVector X,FVector Y,double Scale,int32 Index);
    void Kernel(FVector Center,FVector X,FVector Y,double Scale,FColor Tint);
};
