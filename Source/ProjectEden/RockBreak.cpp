#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/StaticMesh.h"

void AEdenCamera::ArmRockThrow(int32 Index)
{
    auto* Body=Bodies.FindRef(Index).Get();
    if (!Body) return;
    auto& Item=Island->Items[Index];
    const double Speed=Body->GetPhysicsLinearVelocity().Size();
    Item.ThrowSpeed=Item.bRock && Speed>=1800. ? Speed : 0.;
    Item.bImpact=false;
}

void AEdenCamera::RockHit(UPrimitiveComponent* HitComponent,AActor* OtherActor,
    UPrimitiveComponent* OtherComp,FVector NormalImpulse,const FHitResult& Hit)
{
    // Physics callbacks only flag the hit. Defer resizing and instance creation
    // until the next game tick, after water and pickup checks.
    for (const auto& Pair:Bodies)
    {
        if (Pair.Value.Get()!=HitComponent || Pair.Key==Held) continue;
        auto& Item=Island->Items[Pair.Key];
        if (Soundscape && HitComponent->IsSimulatingPhysics())
        {
            const float Speed=NormalImpulse.Size()/FMath::Max(.01f,HitComponent->GetMass());
            const double Radius=HalfHeight(Pair.Value.Get());
            auto Cue=Item.bFence ? EEdenCue::Fence : Item.bTree ?
                (Radius>500 ? EEdenCue::Trunk : EEdenCue::Branches) :
                Radius>92 ? EEdenCue::RockL : Radius>45 ? EEdenCue::RockM : EEdenCue::RockS;
            if (Speed>=110 && Item.bRock && OtherComp)
                for (const auto& Other:Bodies)
                    if (Other.Value.Get()==OtherComp && Island->Items[Other.Key].bRock)
                    { Cue=Radius<45 ? EEdenCue::Pebbles : EEdenCue::Rocks; break; }
            Soundscape->Impact(Pair.Key,Cue,HitComponent->GetComponentLocation(),Speed);
        }
        if (Item.ThrowSpeed>0 && NormalImpulse.Size()>=500.*HitComponent->GetMass())
            Item.bImpact=true;
        return;
    }
}

bool AEdenCamera::SplitRock(int32 Index)
{
    auto* Source=Bodies.FindRef(Index).Get();
    if (!Source || Index==Held || Island->Items[Index].bCarriedByCalf) return false;
    auto& Item=Island->Items[Index];
    const bool Impact=Item.bImpact;
    Item.bImpact=false;
    Item.ThrowSpeed=0;
    // Halving a uniform solid's volume scales all axes by the cube root of 1/2.
    constexpr double Factor=.793700526;
    const double Radius=HalfHeight(Source)*Factor;
    if (!Item.bRock || Item.RockLevel>=3 || Radius<20.) return false;
    if (Item.RockParent==INDEX_NONE)
    {
        Island->IntactRocks.Add(Index,Item.Original);
        Item.RockParent=Index;
    }
    if (Flying==Index) Flying=INDEX_NONE;
    if (Hover==Index) Hover=INDEX_NONE;
    // Tapping an untouched rock starts from a kinematic proxy. Its mass
    // is only available after the proxy enters the solver.
    if (!Source->IsSimulatingPhysics()) Source->SetSimulatePhysics(true);
    const FVector Origin=Source->GetComponentLocation();
    const FVector Scale=Item.Original.GetScale3D()*Factor;
    const FVector Travel=Source->GetPhysicsLinearVelocity().GetClampedToMaxSize(350.);
    const FQuat Rotation=Source->GetComponentQuat();
    const float Mass=Source->GetMass()*.5f;
    const FVector Across=GetActorRightVector().GetSafeNormal2D().RotateAngleAxis(
        Item.RockLevel*90.,FVector::UpVector);
    auto* Group=Item.Group.Get();
    const FBox Model=Group->GetStaticMesh()->GetBoundingBox();
    const auto& Grid=Island->Grid;
    ++Item.RockLevel;
    const int32 Child=Island->Items.Num();
    // Instances are only appended. Copy the whole scene record before Add
    // since TArray may reallocate, invalidating Item.
    const FSceneItem Copy=Item;
    Island->Items.Add(Copy);
    for (int32 Slot:{Index,Child})
    {
        auto& Piece=Island->Items[Slot];
        const double Side=Slot==Index ? -1. : 1.;
        FVector P=Origin+Across*(Side*(Radius+2.));
        const auto XY=Grid.SourceXY(P);
        P.Z=FMath::Max(P.Z,100.*FMath::Max(Grid.Sea,Grid.Ground(XY.X,XY.Y))+Radius+3.);
        const FQuat Spin=FQuat(FVector::UpVector,Side*.47)*Rotation;
        Piece.Original=FTransform(Spin,P,Scale);
        Piece.Original.AddToTranslation(-Piece.Original.TransformVector(Model.GetCenter()));
        Piece.Bounds=Model.TransformBy(Piece.Original.ToMatrixWithScale());
        if (Slot==Child)
        {
            Piece.Index=Group->AddInstance(Piece.Original);
            AddLooseBody(Child);
        }
        else Group->UpdateInstanceTransform(Piece.Index,Piece.Original,false,true,true);
        auto* Body=Bodies[Slot].Get();
        CastChecked<USphereComponent>(Body)->SetSphereRadius(Radius,false);
        Body->SetWorldLocationAndRotation(P,Spin,false,nullptr,ETeleportType::TeleportPhysics);
        Body->SetSimulatePhysics(true);
        Body->SetEnableGravity(true);
        Body->SetMassOverrideInKg(NAME_None,Mass);
        Body->SetPhysicsLinearVelocity(Travel+Across*(Side*(Impact ? 210. : 75.))+
            FVector::UpVector*(Impact ? 190. : 95.));
        Body->SetPhysicsAngularVelocityInRadians((FVector::UpVector^Across)*(Side*2.));
        Body->WakeAllRigidBodies();
    }
    if (Soundscape && !Impact) Soundscape->Play(EEdenCue::Tap,Origin);
    UE_LOG(LogTemp,Display,TEXT("EDEN_ROCK_SPLIT parent=%d child=%d level=%d radiusCm=%.1f impact=%d"),
        Index,Child,int32(Copy.RockLevel),Radius,Impact);
    return true;
}

void AEdenCamera::RestoreRocks()
{
    auto& Items=Island->Items;
    // Remove appended children in reverse order. Their instance indices
    // are always at the end of their respective mesh batches.
    while (!Items.IsEmpty() && Items.Last().RockParent!=INDEX_NONE &&
           Items.Last().RockParent!=Items.Num()-1)
    {
        const int32 Index=Items.Num()-1;
        Bodies[Index]->DestroyComponent();
        Bodies.Remove(Index);
        Items.Last().Group->RemoveInstance(Items.Last().Index);
        Items.Pop(EAllowShrinking::No);
    }
    for (const auto& Entry:Island->IntactRocks)
    {
        auto& Item=Items[Entry.Key];
        Item.Original=Entry.Value;
        Item.RockParent=INDEX_NONE;
        Item.RockLevel=0;
        const FBox Model=Item.Group->GetStaticMesh()->GetBoundingBox();
        Item.Bounds=Model.TransformBy(Entry.Value.ToMatrixWithScale());
        auto* Body=Bodies[Entry.Key].Get();
        Body->SetSimulatePhysics(false);
        CastChecked<USphereComponent>(Body)->SetSphereRadius(FMath::Max(10.,Item.Bounds.GetExtent().Z),false);
        Body->SetMassOverrideInKg(NAME_None,0.f,false);
    }
    Island->IntactRocks.Reset();
}
