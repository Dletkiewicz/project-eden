#include "EdenIsland.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshAttributes.h"
#include "MeshDescriptionBuilder.h"
#include "Serialization/JsonSerializer.h"
#include "Materials/MaterialInterface.h"

namespace
{
using FDocument=TSharedPtr<FJsonObject>;
FDocument ReadModels(const TCHAR* Filename)
{
    FString Text;
    FDocument Document;
    if (FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Local")/Filename)))
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Document);
    return Document;
}

UStaticMesh* MakeModel(const FDocument& Json, UMaterialInterface* Material, FTreePickModel* Pick,
    FScenerySurface* Surface)
{
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    FMeshDescriptionBuilder Builder;
    Builder.SetMeshDescription(&Description);
    Builder.SetNumUVLayers(1);
    auto Slot=Builder.AppendPolygonGroup(TEXT("Paint"));
    TArray<FVector> P,N;
    TArray<FVertexInstanceID> Instances;
    for (const auto& Vertex:Json->GetArrayField(TEXT("vertices")))
    {
        const auto& V=Vertex->AsArray();
        if (V.Num()!=6 && V.Num()!=8) return nullptr;
        FVector Point(V[0]->AsNumber(),-V[1]->AsNumber(),V[2]->AsNumber());
        if (Pick && V.Num()!=8) return nullptr;
        P.Add(Point);
        if (Surface) Surface->Positions.Add(Point*100.);
        auto ID=Builder.AppendInstance(Builder.AppendVertex(Point*100.));
        Instances.Add(ID);
        FLinearColor Color=FLinearColor::FromSRGBColor(FColor(V[3]->AsNumber(),V[4]->AsNumber(),V[5]->AsNumber()));
        const double Bend=Pick ? FMath::Clamp(Point.Z/Json->GetNumberField(TEXT("height")),0.,1.) : 0.;
        Builder.SetInstanceColor(ID,FVector4f(Color.R,Color.G,Color.B,Bend));
        if (Pick) Pick->Vertices.Add({Point*100.,FVector2D(V[6]->AsNumber(),V[7]->AsNumber()),Bend});
        Builder.SetInstanceUV(ID,V.Num()==8 ? FVector2D(V[6]->AsNumber(),V[7]->AsNumber()) : FVector2D(-1,Json->GetStringField(TEXT("name")).StartsWith(TEXT("MSH_")) ? 0. : FMath::Clamp(Point.Z*.1,0.,1.)));
    }
    N.SetNumZeroed(P.Num());
    const auto& Indices=Json->GetArrayField(TEXT("indices"));
    if (Indices.IsEmpty() || Indices.Num()%3) return nullptr;
    for (int32 I=0; I<Indices.Num(); I+=3)
    {
        int32 A=Indices[I]->AsNumber(), B=Indices[I+1]->AsNumber(), C=Indices[I+2]->AsNumber();
        if (!P.IsValidIndex(A) || !P.IsValidIndex(B) || !P.IsValidIndex(C)) return nullptr;
        FVector Face=-((P[B]-P[A])^(P[C]-P[A])).GetSafeNormal();
        N[A]+=Face;
        N[B]+=Face;
        N[C]+=Face;
        if (Pick) Pick->Indices.Append({A,B,C});
        if (Surface) Surface->Indices.Append({A,B,C});
        Builder.AppendTriangle(Instances[A],Instances[B],Instances[C],Slot);
    }
    for (int32 I=0; I<P.Num(); ++I)
    {
        FVector T,S;
        if (!N[I].Normalize()) N[I]=FVector::UpVector;
        N[I].FindBestAxisVectors(T,S);
        Builder.SetInstanceTangentSpace(Instances[I],N[I],T,1.f);
    }
    UStaticMesh* Model=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    FStaticMaterial Paint(Material,TEXT("Paint"));
    // Runtime fast builds skip the editor's texture streaming data pass.
    Paint.UVChannelData=FMeshUVChannelInfo(8000.f);
    Model->GetStaticMaterials().Add(Paint);
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bCommitMeshDescription=false;
    Params.bMarkPackageDirty=false;
    return Model->BuildFromMeshDescriptions({&Description},Params) ? Model : nullptr;
}
}

void AEdenIsland::Scenery()
{
    auto Flora=ReadModels(TEXT("Trees.json")), Props=ReadModels(TEXT("Props.json"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove"));
    auto* Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Land1Trees.M_Land1Trees"));
    if (!Flora || !Props || !Paint || !Leaves)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN: missing scenery data or M_Grove"));
        return;
    }
    if (!FFileHelper::LoadFileToArray(TreeAlpha,*(FPaths::ProjectContentDir()/TEXT("Local/TreeAlpha.bin"))) ||
        TreeAlpha.Num()!=AtlasSize*AtlasSize)
    {
        TreeAlpha.Reset();
        UE_LOG(LogTemp,Warning,TEXT("EDEN: missing tree alpha, using triangle hits. Run Tools/trees.py and repackage."));
    }
    TMap<FString,TArray<FTransform>> Batches;
    auto Place=[&](FString Name,double X,double Y,double Yaw,double Size,double Height=0,double Rx=0,double Rz=0)
    {
        FQuat Rotation=FQuat(FVector::ForwardVector,-Rx)*FQuat(FVector::UpVector,FMath::DegreesToRadians(-Yaw))
            *FQuat(FVector::RightVector,Rz);
        Batches.FindOrAdd(Name).Emplace(Rotation,Grid.World(X,Y,Grid.Ground(X,Y)+Height),FVector(Size));
    };
    const auto& Models=Props->GetArrayField(TEXT("meshes"));
    for (const auto& Row:Props->GetArrayField(TEXT("instances")))
    {
        const auto& V=Row->AsArray();
        if ((V.Num()!=5 && V.Num()!=8) || !Models.IsValidIndex(V[0]->AsNumber())) continue;
        Place(Models[int32(V[0]->AsNumber())]->AsObject()->GetStringField(TEXT("name")),
            V[1]->AsNumber(),V[2]->AsNumber(),V[3]->AsNumber(),V[4]->AsNumber(),
            V.Num()==8 ? V[5]->AsNumber() : 0,V.Num()==8 ? V[6]->AsNumber() : 0,V.Num()==8 ? V[7]->AsNumber() : 0);
    }
    TMap<FString,double> Heights;
    for (const auto& Row:Flora->GetArrayField(TEXT("meshes")))
        Heights.Add(Row->AsObject()->GetStringField(TEXT("name")),Row->AsObject()->GetNumberField(TEXT("height")));
    const auto& Trees=Props->GetArrayField(TEXT("trees"));
    const auto& Types=Props->GetArrayField(TEXT("treeTypes"));
    for (int32 I=0; I<Trees.Num(); ++I)
    {
        const auto& V=Trees[I]->AsArray();
        if (V.Num()!=4 || !Types.IsValidIndex(I)) continue;
        int32 Type=Types[I]->AsNumber();
        const FString Kind=FString::Printf(TEXT("Tree_%d"),Type);
        double Height=Heights.FindRef(Kind);
        if (Height<=0) { UE_LOG(LogTemp,Error,TEXT("Unsupported tree %d"),Type); continue; }
        Place(Kind,V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber(),V[3]->AsNumber()*10./Height);
    }
    int32 Total=0, Count=0, Blockers=0;
    for (auto Set:{Props,Flora})
    for (const auto& Item:Set->GetArrayField(TEXT("meshes")))
    {
        const auto& Json=Item->AsObject();
        auto Name=Json->GetStringField(TEXT("name"));
        auto* Transforms=Batches.Find(Name);
        if (!Transforms) continue;
        const int32 PickIndex=Set==Flora ? PickModels.AddDefaulted() : INDEX_NONE;
        const int32 Surface=Set==Props ? Surfaces.AddDefaulted() : INDEX_NONE;
        auto* Model=MakeModel(Json,Set==Flora ? Leaves : Paint,Set==Flora ? &PickModels[PickIndex] : nullptr,
            Set==Props ? &Surfaces[Surface] : nullptr);
        if (!Model) { UE_LOG(LogTemp,Error,TEXT("Invalid model %s"),*Name); continue; }
        auto* Group=NewObject<UInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Group->SetupAttachment(RootComponent);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetStaticMesh(Model);
        const bool bFence=Name.StartsWith(TEXT("MSH_B_CELT_FENCE_"));
        // Targetable architecture is independent of the boxes used by loose bodies.
        const bool bStructure=(Name.StartsWith(TEXT("MSH_B_")) && !bFence &&
            !Name.EndsWith(TEXT("_BARREL")) && Name!=TEXT("MSH_B_CAMPFIRE")) ||
            Name.StartsWith(TEXT("MSH_O_GATE_TOTEM_"));
        const bool bLoose=bFence || Set==Flora || Name.Contains(TEXT("BOULDER")) || Name.Contains(TEXT("TOY_"));
        const bool bSolid=GetWorld()->IsGameWorld() && !bLoose && Set==Props &&
            (Name.StartsWith(TEXT("MSH_B_")) || Name.Contains(TEXT("ROCK")) || Name.Contains(TEXT("PILAR"))) &&
            !Name.Contains(TEXT("GATE")) && !Name.Contains(TEXT("ENTRANCE")) &&
            !Name.Contains(TEXT("GRAVEYARD")) && !Name.Contains(TEXT("STORAGE_PIT"));
        if (Set==Flora) Group->InstancingRandomSeed=1009+PickIndex;
        FRandomStream Wind(Group->InstancingRandomSeed);
        for (int32 I=0; I<Transforms->Num(); ++I)
        {
            FSceneItem& Entry=Items.AddDefaulted_GetRef();
            Entry.ModelName=Name;
            Entry.Group=Group;
            Entry.Index=I;
            Entry.Original=(*Transforms)[I];
            Entry.Bounds=Model->GetBoundingBox().TransformBy(Entry.Original.ToMatrixWithScale());
            Entry.bTree=Set==Flora;
            Entry.TreeModel=PickIndex;
            Entry.Surface=Surface;
            if (Entry.bTree || bStructure) Entry.AnchorItem=Items.Num()-1;
            if (Entry.bTree) Entry.WindPhase=Wind.GetFraction();
            Entry.bFence=bFence;
            Entry.PickExtent=Model->GetBoundingBox().GetExtent()*Entry.Original.GetScale3D().GetAbs();
            // Exclude cliff-sized outcrops and scripted spell markers.
            Entry.bRock=Name.Contains(TEXT("BOULDER")) ||
                (Name.StartsWith(TEXT("MSH_O_")) && Name.EndsWith(TEXT("ROCK_LIMESTONE")) &&
                 Entry.PickExtent.GetMax()<=500.);
            Entry.bLoose=bLoose || Entry.bRock;
            if (bSolid && !Entry.bLoose)
            {
                // Keep the box aligned with the mesh, especially for diagonal fences.
                const FBox Local=Model->GetBoundingBox();
                auto* Box=NewObject<UBoxComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
                Box->SetupAttachment(RootComponent);
                Box->InitBoxExtent(Local.GetExtent().ComponentMax(FVector(5.)));
                Box->SetRelativeTransform(FTransform(Entry.Original.GetRotation(),
                    Entry.Original.TransformPosition(Local.GetCenter()),Entry.Original.GetScale3D()));
                Box->SetHiddenInGame(true);
                Box->SetGenerateOverlapEvents(false);
                Box->SetCollisionObjectType(ECC_WorldStatic);
                Box->SetCollisionResponseToAllChannels(ECR_Ignore);
                Box->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
                Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                Box->RegisterComponent();
                ++Blockers;
            }
        }
        Group->AddInstances(*Transforms,false,false,false);
        Group->RegisterComponent();
        Total+=Transforms->Num();
        ++Count;
    }
    // Statues and totems standing on an imported compound share its hitch.
    // Isolated monuments remain independently selectable.
    for (FSceneItem& Piece:Items)
    {
        if (!Piece.ModelName.EndsWith(TEXT("_STATUE")) && !Piece.ModelName.StartsWith(TEXT("MSH_O_GATE_TOTEM_"))) continue;
        double Best=300.*300.;
        for (const FSceneItem& Structure:Items)
        {
            if (Structure.AnchorItem<0 || Structure.bTree || Structure.ModelName.EndsWith(TEXT("_STATUE")) ||
                Structure.ModelName.StartsWith(TEXT("MSH_O_GATE_TOTEM_"))) continue;
            const FVector Local=Structure.Original.InverseTransformPosition(Piece.Original.GetLocation());
            const double D=Structure.Group->GetStaticMesh()->GetBoundingBox().ComputeSquaredDistanceToPoint(Local);
            if (D<Best) { Best=D; Piece.AnchorItem=Structure.AnchorItem; }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_SCENERY %d batches, %d instances, %d blockers"),Count,Total,Blockers);
}

bool AEdenIsland::TraceSurface(const FSceneItem& Item,FVector Eye,FVector Ray,double& Best) const
{
    if (!Item.Group.IsValid() || Item.bHarvested) return false;
    if (Item.bTree) return TraceTree(Item,Eye,Ray,Best);
    if (!Surfaces.IsValidIndex(Item.Surface)) return false;
    const FScenerySurface& S=Surfaces[Item.Surface];
    FTransform Pose=Item.Original;
    if (Item.bLoose && !Item.Group->GetInstanceTransform(Item.Index,Pose,true)) return false;
    const FVector Origin=Pose.InverseTransformPosition(Eye);
    // Keep Ray unnormalized in mesh space to preserve world-space distances.
    const FVector Dir=Pose.InverseTransformVector(Ray);
    bool Found=false;
    for (int32 I=0;I<S.Indices.Num();I+=3)
    {
        const FVector A=S.Positions[S.Indices[I]];
        const FVector AB=S.Positions[S.Indices[I+1]]-A;
        const FVector AC=S.Positions[S.Indices[I+2]]-A;
        const FVector H=Dir^AC;
        const double Det=AB|H;
        if (FMath::Abs(Det)<1.e-9) continue;
        const FVector V=Origin-A;
        const double U=(V|H)/Det;
        if (U<0. || U>1.) continue;
        const FVector Q=V^AB;
        const double W=(Dir|Q)/Det;
        if (W<0. || U+W>1.) continue;
        const double D=(AC|Q)/Det;
        if (D>1. && D<Best) { Best=D; Found=true; }
    }
    return Found;
}

int32 AEdenIsland::TraceScenery(FVector Eye,FVector Ray,double& Best) const
{
    int32 Index=INDEX_NONE;
    for (int32 I=0;I<Items.Num();++I)
    {
        const auto& Item=Items[I];
        if (Item.bHarvested || !FMath::LineBoxIntersection(Item.bTree ? Item.Bounds.ExpandBy(25.) : Item.Bounds,
            Eye,Eye+Ray*Best,Ray*Best)) continue;
        if (TraceSurface(Item,Eye,Ray,Best)) Index=I;
    }
    return Index;
}
