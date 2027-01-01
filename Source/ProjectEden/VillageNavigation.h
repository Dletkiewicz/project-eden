#pragma once

#include "CoreMinimal.h"

class AEdenIsland;
struct FIslandGrid;

// All positions and tolerances are in UE world centimetres. The island owns the
// height field. Only a route's waypoints belong to the caller.
struct FVillageNavigation
{
    void Init(const AEdenIsland& Island,const TArray<FVector>& Centers,bool ForCalf=false);
    void Refresh(const AEdenIsland& Island,const FVector* Escape=nullptr);
    bool Project(FVector Point,FVector& Result,float Radius=1800.f) const;
    bool Shore(FVector Point,FVector& Result) const;
    bool Route(FVector From,FVector To,TArray<FVector>& Path);
    bool Walkable(FVector Point) const;
    bool EscapeStep(FVector Feet,FVector& Result) const;
    bool LeavingOccupiedCell(FVector Feet,FVector Next) const;
    float Ground(FVector Point) const;
    bool Clear(FVector Start,FVector End) const;

private:
    bool bCalf=false;
    static constexpr int32 Cell=80;
    enum ECell : uint8 { Blocked,Water,Dry,Reachable,Occupied };
    struct FFrontier
    {
        int32 Index,Cost,Priority;
        bool operator<(const FFrontier& Other) const
        {
            return Priority==Other.Priority ? Cost>Other.Cost : Priority<Other.Priority;
        }
    };

    const FIslandGrid* Terrain=nullptr;
    int32 Width=0,Height=0;
    FVector Origin=FVector::ZeroVector;
    TArray<uint8> Cells;
    TArray<int32> Coast,Overlay;
    // Reuse scratch space and clear only the part touched by the last query.
    TArray<int32> Parent,Cost,Touched,Reverse;
    TArray<FFrontier> Open;

    int32 Index(FVector Point) const;
    FVector Center(int32 I) const;
    void Footprints(const AEdenIsland& Island,bool bMovable,const FVector* Escape=nullptr);

};
