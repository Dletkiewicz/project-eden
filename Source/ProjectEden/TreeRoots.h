#pragma once
#include "CoreMinimal.h"

class AActor;
struct FSceneItem;

namespace TreeRoots
{
void Create(AActor* Owner,FSceneItem& Item);
void Pose(FSceneItem& Item,const FTransform& TreePose);
void Clear(FSceneItem& Item);
}
