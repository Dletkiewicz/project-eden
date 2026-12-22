#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Components/SphereComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "DrawDebugHelpers.h"

namespace
{
void PoseItem(FSceneItem& Item,const FTransform& Pose)
{
    if (Item.Group->UpdateInstanceTransform(Item.Index,Pose,false,true,true))
        Item.Bounds=Item.Group->GetStaticMesh()->GetBoundingBox().TransformBy(Pose.ToMatrixWithScale());
}

FVector Center(const FSceneItem& Item)
{
    return Item.Original.TransformPosition(Item.Group->GetStaticMesh()->GetBoundingBox().GetCenter());
}

}

void AEdenCamera::InitHand()
{
    // One invisible proxy per loose instance. Leave every initial transform untouched.
    for (int32 I=0; I<Island->Items.Num(); ++I)
        if (Island->Items[I].bLoose) AddLooseBody(I);
    UE_LOG(LogTemp,Display,TEXT("EDEN_HAND bodies=%d"),Bodies.Num());
}

void AEdenCamera::AddLooseBody(int32 Index)
{
    const auto& Item=Island->Items[Index];
    auto* Body=NewObject<USphereComponent>(Island,NAME_None,RF_Transient);
    Body->InitSphereRadius(FMath::Max(10.,Item.Bounds.GetExtent().Z));
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetWorldLocationAndRotation(Center(Item),Item.Original.GetRotation());
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetCollisionObjectType(ECC_PhysicsBody);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Body->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
    Body->SetGenerateOverlapEvents(false);
    if (Item.bRock)
    {
        Body->SetNotifyRigidBodyCollision(true);
        Body->OnComponentHit.AddDynamic(this,&AEdenCamera::RockHit);
    }
    Body->RegisterComponent();
    Body->SetUseCCD(true);
    Body->SetAngularDamping(1.7f);
    Body->SetLinearDamping(.12f);
    Bodies.Add(Index,Body);
}

void AEdenCamera::HandView()
{
    Release(false,true);
    for (const auto& Item:Island->Items)
    {
        if (!Item.bLoose || Item.Bounds.GetCenter().Z<Island->Grid.Sea*100) continue;
        Focus=DesiredFocus=FIslandGrid::SourceXY(Item.Bounds.GetCenter());
        Offset=Gesture=FVector2D::ZeroVector;
        Arm=DesiredArm=32;
        Tilt=DesiredTilt=42;
        Azimuth=DesiredAzimuth=-165;
        TargetHeight=Item.Bounds.GetCenter().Z*.01-Island->Grid.Ground(Focus.X,Focus.Y);
        Lift=0;
        CenterPointer();
        SetPointer(FVector2D(.5,.5));
        UpdatePose(0);
        return;
    }
}

FVector2D AEdenCamera::HandPoint() const
{
    return Focus+Offset;
}

void AEdenCamera::Grab(int32 Index)
{
    if (Held!=INDEX_NONE || !Bodies.FindRef(Index).IsValid()) return;
    auto* Body=Bodies[Index].Get();
    const auto& Grid=Island->Grid;
    FVector P=Body->GetComponentLocation();
    const FVector2D XY=Grid.SourceXY(P);
    const double MinZ=100.*Grid.Ground(XY.X,XY.Y)+Body->GetScaledSphereRadius()+2;
    if (P.Z<MinZ)
    {
        P.Z=MinZ;
        Body->SetWorldLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
    }
    Flying=INDEX_NONE;
    Held=Index;
    Island->Items[Index].ThrowSpeed=0;
    Island->Items[Index].bImpact=false;
    Gesture=FVector2D::ZeroVector;
    CarryHeight=3;
    Body->SetSimulatePhysics(true);
    Body->SetEnableGravity(false);
    Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
    Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
    Body->WakeAllRigidBodies();
}

void AEdenCamera::Aim(float Seconds,FVector2D Delta)
{
    if (Seconds<=0) return;
    const FVector2D Before=Offset;
    Offset+=Delta;
    // Mouse velocity alone drives flicks. Camera panning should never launch a rock.
    Gesture+=((Offset-Before)/Seconds-Gesture)*(1.-FMath::Exp(-Seconds/.085));
    if (Held==INDEX_NONE) return;
    auto* Body=Bodies[Held].Get();
    const auto& Grid=Island->Grid;
    const FVector2D XY=HandPoint();
    const double Floor=FMath::Max(Grid.Sea,Grid.Ground(XY.X,XY.Y));
    FVector Target=Grid.World(XY.X,XY.Y,Floor+CarryHeight);
    Target.Z+=Body->GetScaledSphereRadius();
    // Only the second held action has follow-through. Keep the unfiltered
    // gesture above for launch velocity, even on a short, fast flick.
    if (bSwing)
        Target=FMath::Lerp(Body->GetComponentLocation(),Target,1.-FMath::Exp(-Seconds/.045));
    // Sweep both modes. Update the visible instance in this tick instead
    // of displaying the previous physics step until SyncBodies runs.
    Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
    Body->SetWorldLocation(Target,true,nullptr,ETeleportType::TeleportPhysics);
    UpdateLooseMesh(Held);
}

FVector AEdenCamera::LaunchVelocity(bool bForward) const
{
    if (bForward) return FRotator(26,-Azimuth,0).Vector()*1550;
    if (Gesture.Size()<4.) return FVector::ZeroVector;
    const double Speed=FMath::Clamp(Gesture.Size()*95.,550.,2450.);
    return FVector(Gesture.X,-Gesture.Y,Gesture.Size()*FMath::Clamp(Gesture.Size()*.032,.16,.78)).GetSafeNormal()*Speed;
}

void AEdenCamera::Release(bool bForward,bool bGentle)
{
    if (Held==INDEX_NONE) return;
    auto* Body=Bodies[Held].Get();
    const FVector V=bGentle ? FVector::ZeroVector : LaunchVelocity(bForward);
    Flying=V.IsNearlyZero() ? INDEX_NONE : Held;
    ThrowTime=0;
    bSwing=false;
    Body->SetEnableGravity(true);
    Body->SetPhysicsLinearVelocity(V);
    Body->SetPhysicsAngularVelocityInRadians((FVector::UpVector^V)*(.35/Body->GetScaledSphereRadius()));
    Body->WakeAllRigidBodies();
    if (!V.IsNearlyZero()) ArmRockThrow(Held);
    Held=INDEX_NONE;
    Gesture=FVector2D::ZeroVector;
}

void AEdenCamera::ResetBody(int32 Index)
{
    auto* Body=Bodies[Index].Get();
    auto& Item=Island->Items[Index];
    Item.ThrowSpeed=0;
    Item.bImpact=false;
    if (Flying==Index) Flying=INDEX_NONE;
    Body->SetSimulatePhysics(false);
    Body->SetEnableGravity(true);
    Body->SetWorldLocationAndRotation(Center(Item),Item.Original.GetRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    PoseItem(Item,Item.Original);
}

void AEdenCamera::Restore()
{
    Held=INDEX_NONE;
    CenterPointer();
    Flying=INDEX_NONE;
    Gesture=Offset=FVector2D::ZeroVector;
    RestoreRocks();
    for (const auto& Pair:Bodies) ResetBody(Pair.Key);
}

void AEdenCamera::UpdateLooseMesh(int32 Index)
{
    const auto* Body=Bodies[Index].Get();
    auto& Item=Island->Items[Index];
    FTransform Pose(Body->GetComponentQuat(),Body->GetComponentLocation(),Item.Original.GetScale3D());
    Pose.AddToTranslation(-Pose.TransformVector(Item.Group->GetStaticMesh()->GetBoundingBox().GetCenter()));
    PoseItem(Item,Pose);
}

void AEdenCamera::SyncBodies()
{
    TArray<int32,TInlineAllocator<4>> Impacts;
    for (const auto& Pair:Bodies)
    {
        auto* Body=Pair.Value.Get();
        if (!Body || !Body->IsSimulatingPhysics()) continue;
        const FVector P=Body->GetComponentLocation();
        const auto& Grid=Island->Grid;
        const FVector2D XY=Grid.SourceXY(P);
        const double Sea=100.*Grid.Sea;
        if (Pair.Key!=Held && (P.Z<Sea-200 || (P.Z-Body->GetScaledSphereRadius()<Sea &&
            Grid.Ground(XY.X,XY.Y)<Grid.Sea)))
        {
            DrawDebugSphere(GetWorld(),FVector(P.X,P.Y,Sea),Body->GetScaledSphereRadius(),12,FColor::Cyan,false,.35f);
            ResetBody(Pair.Key);
            continue;
        }
        auto& Item=Island->Items[Pair.Key];
        if (Item.bImpact && Item.ThrowSpeed>0 && Pair.Key!=Held)
            Impacts.Add(Pair.Key);
        else if (Pair.Key==Held || !Body->RigidBodyIsAwake())
        {
            Item.ThrowSpeed=0;
            Item.bImpact=false;
        }
        UpdateLooseMesh(Pair.Key);
        if (Pair.Key!=Held && !Body->RigidBodyIsAwake()) Body->SetSimulatePhysics(false);
    }
    // Both scene items and the body map can grow during a split.
    for (int32 Index:Impacts) SplitRock(Index);
}
