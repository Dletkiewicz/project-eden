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
    {
        const auto& Item=Island->Items[I];
        if (!Item.bLoose) continue;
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
        Body->RegisterComponent();
        Body->SetUseCCD(true);
        Body->SetAngularDamping(1.7f);
        Body->SetLinearDamping(.12f);
        Bodies.Add(I,Body);
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_HAND bodies=%d"),Bodies.Num());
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
    const FVector Error=Target-Body->GetComponentLocation();
    // Critically damped spring with an implicit step for long frames.
    const double K=14.;
    const FVector V=Body->GetPhysicsLinearVelocity();
    FVector Next=(V+Error*(K*K*Seconds))/FMath::Square(1.+K*Seconds);
    Body->SetPhysicsLinearVelocity(Next.GetClampedToMaxSize(3600.));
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
    Held=INDEX_NONE;
    Gesture=FVector2D::ZeroVector;
}

void AEdenCamera::ResetBody(int32 Index)
{
    auto* Body=Bodies[Index].Get();
    auto& Item=Island->Items[Index];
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
    for (const auto& Pair:Bodies) ResetBody(Pair.Key);
}

void AEdenCamera::SyncBodies()
{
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
        FTransform Pose(Body->GetComponentQuat(),P,Item.Original.GetScale3D());
        Pose.AddToTranslation(-Pose.TransformVector(Item.Group->GetStaticMesh()->GetBoundingBox().GetCenter()));
        PoseItem(Item,Pose);
        if (Pair.Key!=Held && !Body->RigidBodyIsAwake()) Body->SetSimulatePhysics(false);
    }
}
