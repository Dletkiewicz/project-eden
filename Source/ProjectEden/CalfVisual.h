#pragma once

#include "CoreMinimal.h"

class AEdenIsland;
struct FCalfSurface;
struct FEdenCalf;

class FCalfVisual
{
public:
    FVector Draw(AEdenIsland& Island,const FEdenCalf& Calf,double Voice);
    // Test the last submitted pose. Both the input limit and the result are in world cm.
    bool Hit(FVector Eye,FVector Ray,double& Depth,bool& Pettable) const;
    void Clear();
private:
    TSharedPtr<FCalfSurface> Surface;
};
