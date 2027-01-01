#pragma once
#include "CoreMinimal.h"

class AEdenIsland;
class UProceduralMeshComponent;
class UPointLightComponent;

struct FMiracleArt
{
    void Draw(AEdenIsland& Island,FVector Center,bool Food,bool Aiming,double Age,double RadiusCm,double Time);
    void Clear();

private:
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TWeakObjectPtr<UPointLightComponent> Light;
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    int32 Uploaded=0;
    bool Active=false;
    void Quad(FVector A,FVector B,FVector C,FVector D,FColor Core,FColor Edge);
    void Gem(FVector At,FVector Axis,double Width,double Head,double Trail,FColor Core,FColor Edge);
};
