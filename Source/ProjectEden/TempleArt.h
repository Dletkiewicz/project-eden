#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/Texture2D.h"

class AEdenIsland;
class UProceduralMeshComponent;
class UPointLightComponent;

struct FTempleArt
{
    void Draw(AEdenIsland& Island,FVector Center,double PowerFraction,double Seconds,int32 Worshippers);
    void DrawBeacon(class AHUD& Hud,class APlayerController& PC);
    UTexture2D* Aura();
    void Clear();

private:
    TWeakObjectPtr<UProceduralMeshComponent> Shrine;
    TWeakObjectPtr<UPointLightComponent> Light;
    TStrongObjectPtr<UTexture2D> Radiance;
    bool bImported=false;
    double BeaconZ=3710.;
    double Brightness=0;
    float LastIntensity=-1;
};
