#pragma once
#include "CoreMinimal.h"

// All sampling and placement uses metres in the source plane.
struct FIslandGrid
{
    static FVector World(double X, double Y, double Z)
    {
        return FVector(X - 2000, 2600 - Y, Z) * 100;
    }
    static FVector2D SourceXY(FVector P)
    {
        return FVector2D(P.X*.01+2000,2600-P.Y*.01);
    }
    bool Read();
    float Ground(double X, double Y) const;
    int32 Index(int32 X, int32 Y) const { return Y*Width+X; }

    int32 Width=0, Height=0;
    float Left=0, Top=0, Step=10, Sea=1;
    TArray<float> Heights;
    TArray<FColor> Layers;
    TArray<uint8> Splits;
};
