#pragma once
#include "CoreMinimal.h"
#include "VillageNavigation.h"

class AEdenIsland;
class UProceduralMeshComponent;
struct FCalfLeadGeometry;

class FCalfLead
{
public:
    FVillageNavigation Nav;
    FVector Approach=FVector::ZeroVector;
    double Minimum=0, Length=0, NextRoute=0, NextRefresh=0;
    double StartLength=0, DragDepth=0, ClickLength=0;
    FVector DragStart=FVector::ZeroVector, DragAxis=FVector::ZeroVector;
    bool Returning=false, Dragged=false;
    TArray<FVector> Curve;
    void Draw(AEdenIsland& Island,const struct FEdenCalf& C,FVector End);
    bool Pick(FVector Eye,FVector Ray,double MaxDepth,double Tolerance,FVector& Hit,double& FromKnot) const;
    void Clear();

private:
    TWeakObjectPtr<UProceduralMeshComponent> Collar,Line;
    TSharedPtr<FCalfLeadGeometry> Geometry;
    FVector LaggedEnd=FVector::ZeroVector;
    double LastTime=-1.;
    int32 CollarStyle=-1,LineStyle=-1;
};
