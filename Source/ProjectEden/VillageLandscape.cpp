#include "VillageLandscape.h"
#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "CitadelModel.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
struct FProduceGeometry
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;

    int32 Add(FVector V,FColor Color)
    {
        N.Add(FVector::ZeroVector);
        UV.Emplace(-1.,0.);
        Colors.Add(Color);
        return P.Add(V);
    }

    void Face(int32 A,int32 B,int32 C)
    {
        Indices.Append({A,B,C});
        const FVector Normal=((P[C]-P[A])^(P[B]-P[A])).GetSafeNormal();
        N[A]+=Normal;
        N[B]+=Normal;
        N[C]+=Normal;
    }

    // A profile of radius and colour along the local axis, including end caps.
    struct FRing { double Distance,Radius; FColor Color; };
    void Turn(FVector Base,FVector Axis,std::initializer_list<FRing> Rings,int32 Sides=10)
    {
        FVector X,Y;
        Axis.FindBestAxisVectors(X,Y);
        Y=Axis^X;
        int32 Last=-1;
        for (auto Ring=Rings.begin(); Ring!=Rings.end(); ++Ring)
        {
            const FVector Center=Base+Axis*Ring->Distance;
            const int32 Row=P.Num();
            for (int32 I=0;I<Sides;++I)
            {
                const double Angle=2*PI*I/Sides;
                Add(Center+(X*FMath::Cos(Angle)+Y*FMath::Sin(Angle))*Ring->Radius,Ring->Color);
            }
            if (Last>=0)
            {
                for (int32 I=0;I<Sides;++I)
                {
                    const int32 J=(I+1)%Sides;
                    Face(Last+I,Row+I,Last+J);
                    Face(Last+J,Row+I,Row+J);
                }
            }
            if (Last<0 || Ring+1==Rings.end())
            {
                const int32 C=Add(Center,Ring->Color);
                for (int32 I=0;I<Sides;++I)
                {
                    const int32 J=(I+1)%Sides;
                    if (Last<0) Face(C,Row+I,Row+J);
                    else Face(C,Row+J,Row+I);
                }
            }
            Last=Row;
        }
    }

    void Upload(UProceduralMeshComponent& Mesh)
    {
        if (P.IsEmpty()) { Mesh.ClearAllMeshSections(); return; }
        for (auto& V:N) if (!V.Normalize()) V=FVector::UpVector;
        Mesh.CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
    }
};

FColor MixCrop(FColor A,FColor B,double T)
{
    return FColor(uint8(FMath::Lerp(double(A.R),double(B.R),T)),
                  uint8(FMath::Lerp(double(A.G),double(B.G),T)),
                  uint8(FMath::Lerp(double(A.B),double(B.B),T)));
}

void Furrows(FProduceGeometry& G,const FIslandGrid& Grid,FVector Center,int32 Stage,int32 Seed)
{
    FRandomStream Random(Seed);
    auto Ground=[&](double X,double Y,double DZ)
    {
        const FVector2D XY=Grid.SourceXY(Center+FVector(X,Y,0));
        return FVector(X,Y,Grid.Ground(XY.X,XY.Y)*100.-Center.Z+DZ);
    };
    // Match the source terrain planes and leave a path between neighbouring plots.
    constexpr int32 Rows=12,Width=Rows*2+1;
    for (int32 J=0;J<Width;++J)
    for (int32 I=0;I<Width;++I)
    {
        const bool Ridge=(I&1) && J>0 && J<Width-1;
        const double X=37.5*I-450,Y=37.5*J-450;
        const double Rise=Ridge ? Random.FRandRange(10.f,15.f) : 3.;
        const int32 K=G.Add(Ground(X,Y,Rise),MixCrop(FColor(91,53,34),FColor(159,101,57),
            (Ridge ? .6 : .1)+Random.FRand()*.28));
        if (I && J)
        {
            G.Face(K-Width-1,K-1,K-Width);
            G.Face(K-Width,K-1,K);
        }
    }
    for (int32 I=0;I<Rows;++I)
    {
        const bool Cut=I < -Stage;
        const double Age=Cut ? 0. : Stage<0 ? 1. : Stage*.1;
        const double Ripe=FMath::SmoothStep(.52,1.,Age);
        const FColor Leaf=MixCrop(FColor(97,142,54),FColor(200,145,44),Ripe);
        const FColor Light=MixCrop(FColor(171,201,83),FColor(254,218,101),Ripe);
        const FColor Root=MixCrop(FColor(59,79,31),FColor(134,81,27),Ripe);
        for (int32 J=0;J<26;++J)
        {
            const double X=-412.5+75*I+Random.FRandRange(-6,6);
            const double Y=-400+32*J+Random.FRandRange(-7,7);
            const FVector Base=Ground(X,Y,7);
            // A sweep leaves short stubble behind, with ripe ears ahead of it.
            const double Height=(Cut ? 13. : 12.+Age*96)*Random.FRandRange(.82f,1.14f);
            const FColor Tip=MixCrop(Leaf,Light,.4+.6*Random.FRand());
            // Bent, fan-shaped tufts, with the largest head on the centre stem.
            for (int32 Blade=-1;Blade<=1;++Blade)
            {
                const double Angle=Random.FRand()*PI;
                const FVector Side=FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*(4+Age*6);
                const FVector Stem=Base+FVector(Blade*6,0,0);
                const FVector Top=Stem+FVector(Blade*Age*22+Random.FRandRange(-7,7),
                    Age*Random.FRandRange(-20,12),Height*(Blade==0 ? 1. : .78));
                const FVector Bend=FMath::Lerp(Stem,Top,.55)+FVector(0,0,Age*11);
                const int32 A=G.Add(Stem-Side*.42,Root);
                G.Add(Stem+Side*.42,Root);
                G.Add(Bend-Side,Leaf);
                G.Add(Bend+Side,Leaf);
                G.Add(Top,Tip);
                G.Face(A,A+2,A+1);
                G.Face(A+1,A+2,A+3);
                G.Face(A+2,A+4,A+3);
                if (Blade==0 && !Cut && (Stage<0 || Stage>=6))
                {
                    const FVector Mid=Top+FVector(2,-3,4)*Age;
                    const int32 B=G.Add(Top-FVector(0,0,12)*Age,Leaf);
                    G.Add(Mid+FVector(7,0,0)*Age,Tip);
                    G.Add(Mid+FVector(-4,6,0)*Age,Light);
                    G.Add(Mid+FVector(-4,-6,0)*Age,Tip);
                    G.Add(Mid+FVector(3,-4,16)*Age,Light);
                    for (int32 K=0;K<3;++K)
                    {
                        const int32 M=B+1+K,L=B+1+(K+1)%3;
                        G.Face(B,M,L);
                        G.Face(B+4,L,M);
                    }
                }
            }
        }
    }
}

void StoreGoods(FProduceGeometry& G,FIntPoint Count)
{
    const FColor Cut(227,176,101),Heart(167,101,51),Twine(94,57,38);
    // Alternate layer offsets to stack timber in a stable triangular section.
    int32 Logs=Count.Y;
    int32 Width=1;
    while (Width*(Width+1)/2<Logs) ++Width;
    for (int32 Level=0;Level<Width && Logs>0;++Level)
    {
        const int32 Row=FMath::Min(Logs,Width-Level);
        for (int32 I=0;I<Row;++I)
        {
            const FVector Base(-548+(I-(Width-Level-1)*.5)*103,0,51+Level*89);
            const FColor Bark=MixCrop(FColor(95,50,27),FColor(151,88,49),((I+3*Level)%5)*.24);
            // Keep the ends inside the curved wall and clear of the entrance.
            const double L=FMath::Min(940.,FMath::Sqrt(1060.*1060.-Base.X*Base.X))
                -((I*19+Level*23)%35);
            G.Turn(Base,FVector::RightVector,{{-L,27,Heart},{-L+1,45,Cut},{-L+5,51,Bark},
                {L-5,51,Bark},{L-1,45,Cut},{L,27,Heart}});
        }
        Logs-=Row;
    }
    // The fallback fills the semicircle from the middle outwards. Shorter
    // outer rows follow the wall without pushing bags through the gate.
    constexpr int32 BagsPerLayer=49;
    int32 Bags=FMath::DivideAndRoundUp(Count.X*BagsPerLayer,16);
    auto CenterOut=[](int32 I){return I%2 ? (I+1)/2 : -I/2;};
    for (int32 Level=0;Level<4 && Bags>0;++Level)
    for (int32 Row=0;Row<11 && Bags>0;++Row)
    for (int32 Column=0;Column<5 && Bags>0;++Column)
    {
        const int32 Offset=CenterOut(Column);
        if (Row>=11+2*FMath::Min(0,Offset)) continue;
        const int32 I=Column+Row*5+Level*55;
        const FVector Base(550-Offset*161,CenterOut(Row)*160+(Level%2)*18,Level*151);
        --Bags;
        const FColor Linen=MixCrop(FColor(181,129,67),FColor(244,215,151),((I*7)%13)/13.);
        const FColor Shade=MixCrop(Linen,Twine,.4);
        G.Turn(Base,FVector::UpVector,{{0,51,Shade},{19,71,Linen},{73,78,Linen},
            {118,67,Linen},{147,26,Shade},{150,25,Twine},{160,25,Twine},
            {163,24,Shade},{180,37,Linen},{186,18,Shade}});
    }
}

void FishMarker(FProduceGeometry& G,const FIslandGrid& Grid,FVector Bank)
{
    const FColor Red(207,64,33),White(246,227,168),Pole(113,64,42);
    // Some original fish coordinates lie inland. Mark the reachable shore instead.
    FVector WaterDir=FVector::ForwardVector;
    double Deepest=TNumericLimits<double>::Max();
    for (int32 I=0;I<16;++I)
    {
        const FVector D=FRotator(0,I*22.5,0).Vector();
        const auto XY=Grid.SourceXY(Bank+D*430);
        const double Z=Grid.Ground(XY.X,XY.Y);
        if (Z<Deepest) { Deepest=Z; WaterDir=D; }
    }
    const FVector Side=FVector::UpVector^WaterDir;
    const FVector Post=Side*95;
    G.Turn(Post,FVector::UpVector,{{-65,9,Pole},{119,7,Pole},{121,8,White},{143,8,White},
        {146,7,Red},{163,6,Red}});
    const int32 Flag=G.Add(Post+FVector(0,0,155),Red);
    G.Add(Post+FVector(0,0,117),Red);
    G.Add(Post+Side*78+FVector(0,0,125)+WaterDir*16,White);
    G.Face(Flag,Flag+1,Flag+2);
    if (Deepest<Grid.Sea)
    {
        const FVector Buoy=WaterDir*430+FVector(0,0,Grid.Sea*100-Bank.Z);
        G.Turn(Buoy,FVector::UpVector,{{-24,24,Red},{6,37,Red},{13,35,White},{26,28,White},
            {29,26,Red},{42,12,Red},{45,5,Pole},{80,4,Pole}});
    }
}
}

void FVillageLandscape::Draw(AActor& Owner,const FVillageSimulation& Sim,const AEdenIsland& Island)
{
    if (LastStep==Sim.Steps) return;
    LastStep=Sim.Steps;
    int32 Used=0;
    auto Batch=[&](FTransform Pose,FIntPoint Key,auto Build,UProceduralMeshComponent* Template=nullptr)
    {
        if (Used==Batches.Num()) Batches.AddDefaulted();
        auto& Entry=Batches[Used++];
        auto* Mesh=Entry.Mesh.Get();
        if (!Mesh)
        {
            Mesh=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
            Mesh->SetWorldTransform(Pose);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            if (Template)
            {
                Mesh->SetMaterial(0,Template->GetMaterial(0));
                Mesh->SetProcMeshSection(0,*Template->GetProcMeshSection(0));
            }
            else Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
            Mesh->RegisterComponent();
            Entry.Mesh=Mesh;
        }
        else if (Entry.State==Key && Mesh->GetComponentTransform().Equals(Pose)) return;
        else Mesh->SetWorldTransform(Pose);
        Entry.State=Key;
        if (Template)
        {
            Mesh->SetVisibility(Key.Y>0);
            return;
        }
        FProduceGeometry G;
        Build(G);
        G.Upload(*Mesh);
    };
    for (const auto& Town:Sim.Towns)
    {
        const FIntPoint Count(FMath::CeilToInt32(Town.FoodFill()*64),FMath::CeilToInt32(Town.WoodFill()*36));
        const auto& Base=Island.Items[Town.StorageItem].Original;
        if (Island.Citadel && Island.Citadel->HasCasting())
        {
            auto Stock=[&](int32 Part,int32 Level,double Fill)
            {
                FTransform Pose=Base;
                Pose.MultiplyScale3D(FVector(1.,1.,FMath::Max(.01,Fill)));
                Batch(Pose,FIntPoint(Part,Level),[](auto&){},Island.Citadel->Parts[Part].Get());
            };
            Stock(FCitadelModel::PitFood,Count.X,Town.FoodFill());
            Stock(FCitadelModel::PitWood,Count.Y,FMath::Sqrt(Town.WoodFill()));
        }
        else Batch(Base,Count,[&](auto& G){ StoreGoods(G,Count); });
    }
    for (int32 I=0;I<Sim.Sites.Num();++I)
    {
        const auto& Site=Sim.Sites[I];
        if (Site.Task==EVillageTask::Harvest)
        {
            int32 Stage=FMath::Clamp(FMath::FloorToInt(Site.Growth*10.f),0,10);
            if (Stage==10 || Sim.Supply.Harvest==I)
            {
                const double Left=Sim.Supply.Harvest==I ? Sim.Supply.Moving*(1.-FMath::SmoothStep(.02,.91,Sim.Supply.Progress())) : Site.Stock;
                const int32 CutRows=FMath::RoundToInt32(12.*(1.-Left/Site.FullStock));
                Stage=CutRows ? -CutRows : 10;
            }
            Batch(FTransform(Site.Source),FIntPoint(I,Stage),[&](auto& G){ Furrows(G,Island.Grid,Site.Source,Stage,I+8917); });
        }
        else if (Site.Task==EVillageTask::Fish)
            Batch(FTransform(Site.Point),FIntPoint(I,11),[&](auto& G){ FishMarker(G,Island.Grid,Site.Point); });
    }
    while (Batches.Num()>Used)
    {
        auto BatchToRemove=Batches.Pop();
        if (BatchToRemove.Mesh.IsValid()) BatchToRemove.Mesh->DestroyComponent();
    }
}
