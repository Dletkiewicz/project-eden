#pragma once
#include "CoreMinimal.h"

enum class ECalfGrip : uint8 { None, Reach, Lift, Inspect, Carry, Place, Toss, Recover };

struct FCalfGrasp
{
    // The behaviour owns the phase and its normalized clock. Target is
    // the object's centre during pickup/placement and the landing aim on a toss.
    ECalfGrip Phase=ECalfGrip::None;
    double Alpha=0.,Radius=55.;
    FVector Target=FVector::ZeroVector;

    // MoveCalf solves the centre once in world centimetres for the paired
    // arms and for the object that the camera updates after drawing the calf.
    FVector Center=FVector::ZeroVector;
    double Weight=0.,Crouch=0.,Inspect=0.,Windup=0.,Release=0.;
    FVector Contact=FVector::ZeroVector;
    bool Throwing=false;
    bool Active() const { return Phase!=ECalfGrip::None; }
};
