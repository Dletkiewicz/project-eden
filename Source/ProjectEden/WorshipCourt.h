#pragma once
#include "CoreMinimal.h"

class AEdenIsland;
class UProceduralMeshComponent;
class UPointLightComponent;
struct FVillageSimulation;

namespace WorshipGround
{
    constexpr double Radius=1620.;
    constexpr double Offset=3300.;
    inline FVector Center(FVector Tower) { return Tower-FVector(Offset,0,0); }
    inline FVector Direction(double Angle) { return FRotator(0.,Angle,0.).Vector(); }
    inline bool Blocked(FVector FromTower)
    {
        if (FromTower.SizeSquared2D()<=FMath::Square(1710.)) return true;
        const FVector D=FromTower+FVector(Offset,0,0);
        const double D2=D.SizeSquared2D();
        if (D2<FMath::Square(238.)) return true;
        if (D2<FMath::Square(Radius-160.) || D2>FMath::Square(Radius+160.)) return false;
        // Leave the west approach open between the gate posts.
        return D.X>=0. || FMath::Abs(D.Y)>-D.X*.62;
    }
}

struct FWorshipCourt
{
    void Draw(AEdenIsland& Island,const FVillageSimulation& Sim,FVector Eye,double Now);
private:
    TWeakObjectPtr<UProceduralMeshComponent> Wall,Bowl,Totem,Signs[4],Pennants[2];
    TWeakObjectPtr<UPointLightComponent> Fire;
};
