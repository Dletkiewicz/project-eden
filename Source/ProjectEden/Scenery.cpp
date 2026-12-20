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
        Builder.SetInstanceUV(ID,V.Num()==8 ? FVector2D(V[6]->AsNumber(),V[7]->AsNumber()) : FVector2D(-1,-1));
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
    auto Place=[&](FString Name,double X,double Y,double Yaw,double Size)
    {
        const bool bRock=Name.StartsWith(TEXT("rock"));
        double Height=Grid.Ground(X,Y);
        FVector Scale(Size);
        FRotator Rotation(0,Yaw,0);
        if (bRock)
        {
            Height-=Size*.38;
            Scale.X*=1.6;
            Rotation.Pitch=FMath::Sin(X)*23;
            Rotation.Roll=FMath::Cos(Y)*22;
        }
        Batches.FindOrAdd(Name).Emplace(Rotation,Grid.World(X,Y,Height),Scale);
    };
    const auto& Models=Props->GetArrayField(TEXT("meshes"));
    for (const auto& Row:Props->GetArrayField(TEXT("instances")))
    {
        const auto& V=Row->AsArray();
        if (V.Num()!=5 || !Models.IsValidIndex(V[0]->AsNumber())) continue;
        Place(Models[int32(V[0]->AsNumber())]->AsObject()->GetStringField(TEXT("name")),
            V[1]->AsNumber(),V[2]->AsNumber(),V[3]->AsNumber(),V[4]->AsNumber());
    }
    FRandomStream Dice(20010327);
    auto Roll=[&](double A,double B){return Dice.FRandRange(A,B);};
    const auto& Trees=Props->GetArrayField(TEXT("trees"));
    const auto& Types=Props->GetArrayField(TEXT("treeTypes"));
    const TCHAR* Oaks[]={TEXT("tree"),TEXT("tree2"),TEXT("tree3")};
    const TCHAR* Rocks[]={TEXT("rock"),TEXT("rock2"),TEXT("rock3")};
    for (int32 I=0; I<Trees.Num(); ++I)
    {
        const auto& V=Trees[I]->AsArray();
        if (V.Num()!=4 || !Types.IsValidIndex(I)) continue;
        int32 Type=Types[I]->AsNumber();
        bool bShrub=Type>=13 && Type<=15;
        const TCHAR* Kind=bShrub ? TEXT("shrub") : (Type>=8 && Type<=11 ? TEXT("palm") : Oaks[Dice.RandRange(0,2)]);
        Place(Kind,V[0]->AsNumber(),V[1]->AsNumber(),V[2]->AsNumber(),V[3]->AsNumber()*(bShrub ? 5. : 1.));
    }
    // Clusters on the original land. Keep extra fine detail near the Norse settlement.
    for (int32 I=0; I<13000; ++I)
    {
        bool Local=I>=10000;
        double X=Local ? Roll(1650,1930) : Roll(Grid.Left,Grid.Left+(Grid.Width-1)*Grid.Step);
        double Y=Local ? Roll(2530,2790) : Roll(Grid.Top,Grid.Top+(Grid.Height-1)*Grid.Step);
        double Z=Grid.Ground(X,Y);
        if (Z<Grid.Sea+.4) continue;
        double Slope=FMath::Abs(Grid.Ground(X+2,Y)-Z)+FMath::Abs(Grid.Ground(X,Y+2)-Z);
        if ((!Local && (Slope>1.3 || Z<4) && Dice.FRand()<.21) || (Local && Dice.FRand()<.006))
        {
            for (int J=0; J<3; ++J)
            {
                // Consume the same random samples on steep walls to keep the
                // surrounding grove layout independent of this rejection.
                double Size=Roll(.35,Local ? 1.05 : 2.8);
                double Yaw=Roll(0,360), PY=Y+Roll(-3,3), PX=X+Roll(-3,3);
                int32 Type=Dice.RandRange(0,2);
                if (Slope<1.6 && Z<65 && Grid.Ground(PX,PY)>Grid.Sea)
                    Place(Rocks[Type],PX,PY,Yaw,Size);
            }
            continue;
        }
        if (Z<3 || Slope>1.5) continue;
        if (!Local)
        {
            if (Dice.FRand()<.61)
                Place(Z<6 ? TEXT("palm") : Oaks[Dice.RandRange(0,2)],X,Y,Roll(0,360),Roll(.7,1.35));
            else Place(TEXT("shrub"),X,Y,Roll(0,360),Roll(.75,1.7));
            continue;
        }
        if (Dice.FRand()<.09) Place(TEXT("shrub"),X,Y,Roll(0,360),Roll(.54,1.15));
        for (int J=0; J<7; ++J)
            Place(Dice.FRand()<.12 ? TEXT("flowers") : TEXT("grass"),X+Roll(-2,2),Y+Roll(-2,2),Roll(0,360),Roll(.65,1.45));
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
        if (Name==TEXT("grass") || Name==TEXT("flowers"))
        {
            Group->SetCullDistances(7500,11500);
            Group->SetCastShadow(false);
        }
        else if (Name==TEXT("shrub")) Group->SetCullDistances(30000,45000);
        Group->AddInstances(*Transforms,false,false,false);
        Group->RegisterComponent();
        Total+=Transforms->Num();
        ++Count;
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_SCENERY %d batches, %d instances"),Count,Total);
}
