#pragma once
#include "CoreMinimal.h"

class FJsonObject;

// Local rigid skin from the neutral L3D. All animation stays in source space
// until the last step. The pointer and ground solver own the root transform.
struct FEdenHandRig
{
    static constexpr int32 JointCount=22;
    struct FClip
    {
        TArray<FTransform> Keys;
        double Duration=0;
        FTransform Sample(int32 Joint,double Phase) const;
    };
    struct FVertex
    {
        FVector Position;
        int32 Joint;
    };
    TArray<FVertex> Skin;
    int32 Parents[JointCount];
    FClip Idle, Across, Along, Point, Hover, Drag, DragAcross, DragAlong, Grip, Rotate, Pitch, Zoom;

    bool Load(const FJsonObject& Data);
    void Evaluate(double Time, FVector2D Motion, double HoverWeight, double DragWeight,
        double GripWeight, FVector CameraWeights, TArray<FVector>& Vertices) const;
};
