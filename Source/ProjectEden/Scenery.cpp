#include "EdenIsland.h"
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

UStaticMesh* MakeModel(const FDocument& Json, UMaterialInterface* Material)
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
        FVector Point(V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber());
        P.Add(Point);
        auto ID=Builder.AppendInstance(Builder.AppendVertex(Point*100.));
        Instances.Add(ID);
        FLinearColor Color=FLinearColor::FromSRGBColor(FColor(V[3]->AsNumber(),V[4]->AsNumber(),V[5]->AsNumber()));
        Builder.SetInstanceColor(ID,FVector4f(Color.R,Color.G,Color.B,1));
        Builder.SetInstanceUV(ID,V.Num()==8 ? FVector2D(V[6]->AsNumber(),V[7]->AsNumber()) : FVector2D(-1,Json->GetStringField(TEXT("name")).StartsWith(TEXT("MSH_")) ? 0. : FMath::Clamp(Point.Z*.1,0.,1.)));
    }
    N.SetNumZeroed(P.Num());
    const auto& Indices=Json->GetArrayField(TEXT("indices"));
    if (Indices.IsEmpty() || Indices.Num()%3) return nullptr;
    for (int32 I=0; I<Indices.Num(); I+=3)
    {
        int32 A=Indices[I]->AsNumber(), B=Indices[I+1]->AsNumber(), C=Indices[I+2]->AsNumber();
        if (!P.IsValidIndex(A) || !P.IsValidIndex(B) || !P.IsValidIndex(C)) return nullptr;
        FVector Face=((P[B]-P[A])^(P[C]-P[A])).GetSafeNormal();
        N[A]+=Face;
        N[B]+=Face;
        N[C]+=Face;
        Builder.AppendTriangle(Instances[A],Instances[C],Instances[B],Slot);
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
    auto Flora=ReadModels(TEXT("Flora.json")), Props=ReadModels(TEXT("Props.json"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove"));
    if (!Flora || !Props || !Paint)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN: missing scenery data or M_Grove"));
        return;
    }
    TMap<FString,TArray<FTransform>> Batches;
    auto Place=[&](FString Name,double X,double Y,double Yaw,double Size,double Height=0,double Rx=0,double Rz=0)
    {
        FQuat Rotation=FQuat(FVector::ForwardVector,Rx)*FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw))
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
    const auto& Trees=Props->GetArrayField(TEXT("trees"));
    const auto& Types=Props->GetArrayField(TEXT("treeTypes"));
    for (int32 I=0; I<Trees.Num(); ++I)
    {
        const auto& V=Trees[I]->AsArray();
        if (V.Num()!=4 || !Types.IsValidIndex(I)) continue;
        int32 Type=Types[I]->AsNumber();
        const TCHAR* Kind;
        double Height=10;
        switch (Type)
        {
        case 0: case 5: Kind=TEXT("tree"); Height=9.6268; break;
        case 1: Kind=TEXT("tree2"); Height=12.8369; break;
        case 3: Kind=TEXT("conifer"); break;
        case 4: Kind=TEXT("conifer2"); break;
        case 6: case 7: Kind=TEXT("tree3"); Height=8.6561; break;
        case 8: case 9: case 10: case 11: Kind=TEXT("palm"); Height=10.4082; break;
        case 12: Kind=TEXT("pine"); break;
        case 13: case 14: case 15: Kind=TEXT("shrub"); Height=1.4108; break;
        case 22: Kind=TEXT("burnt"); break;
        default: UE_LOG(LogTemp,Error,TEXT("Unsupported tree %d"),Type); continue;
        }
        Place(Kind,V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber(),V[3]->AsNumber()*10./Height);
    }
    int32 Total=0, Count=0;
    for (auto Set:{Props,Flora})
    for (const auto& Item:Set->GetArrayField(TEXT("meshes")))
    {
        const auto& Json=Item->AsObject();
        auto Name=Json->GetStringField(TEXT("name"));
        auto* Transforms=Batches.Find(Name);
        if (!Transforms) continue;
        auto* Model=MakeModel(Json,Paint);
        if (!Model) { UE_LOG(LogTemp,Error,TEXT("Invalid model %s"),*Name); continue; }
        auto* Group=NewObject<UInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Group->SetupAttachment(RootComponent);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetStaticMesh(Model);
        const bool bLoose=Name.Contains(TEXT("BOULDER")) || Name.Contains(TEXT("TOY_"));
        for (int32 I=0; I<Transforms->Num(); ++I)
        {
            FSceneItem& Entry=Items.AddDefaulted_GetRef();
            Entry.Group=Group;
            Entry.Index=I;
            Entry.Original=(*Transforms)[I];
            Entry.Bounds=Model->GetBoundingBox().TransformBy(Entry.Original.ToMatrixWithScale());
            Entry.bLoose=bLoose;
        }
        Group->AddInstances(*Transforms,false,false,false);
        Group->RegisterComponent();
        Total+=Transforms->Num();
        ++Count;
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_SCENERY %d batches, %d instances"),Count,Total);
}
