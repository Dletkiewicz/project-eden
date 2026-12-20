#include "EdenIsland.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Async/Async.h"
#include "Engine/World.h"

AEdenIsland::AEdenIsland()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    auto* Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Afternoon"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-33,18,0));
    Sun->SetIntensity(4.0f);
    Sun->SetLightColor(FLinearColor(1.f,.89f,.72f));
    Sun->bAtmosphereSunLight=true;
    Sun->DynamicShadowDistanceMovableLight=90000;
    Sun->DynamicShadowCascades=4;
    auto* Sky=CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Air"));
    Sky->SetupAttachment(RootComponent);
    Sky->SetSkyLuminanceFactor(FLinearColor(2.2f,2.7f,3.2f));
    auto* Cloud=CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
    Cloud->SetupAttachment(RootComponent);
    auto* Fill=CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(.76f);
    Fill->SetRealTimeCapture(true);
    auto* Mist=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Sea mist"));
    Mist->SetupAttachment(RootComponent);
    Mist->SetFogDensity(.011f);
    Mist->SetFogHeightFalloff(.19f);
    Mist->SetStartDistance(9000);
}

void AEdenIsland::BeginPlay()
{
    Super::BeginPlay();
    Populate();
}

void AEdenIsland::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
#if WITH_EDITOR
    // Editor viewports need a preview even when realtime ticking is disabled.
    if (!IsRunningCommandlet() && !bReady && GetWorld() && GetWorld()->WorldType==EWorldType::Editor)
    {
        AsyncTask(ENamedThreads::GameThread,[Weak=TWeakObjectPtr<AEdenIsland>(this)]()
        {
            if (Weak.IsValid() && Weak->GetWorld()) Weak->Populate();
        });
    }
#endif
}

void AEdenIsland::Populate()
{
    if (bReady) return;
    bReady=true;
    if (!Grid.Read())
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN: missing or invalid Island.bin. Run Tools/terrain.py"));
        return;
    }
    Surface(false);
    Surface(true);
    Scenery();
    UE_LOG(LogTemp,Display,TEXT("EDEN_READY %dx%d"),Grid.Width,Grid.Height);
}

void AEdenIsland::Surface(bool bWater)
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> Tri;
    TArray<FColor> Colors;
    const int32 Pad=bWater ? 11 : 0;
    const int32 W=Grid.Width+2*Pad;
    auto H=[&](int32 X,int32 Y) {
        return Grid.Heights[Grid.Index(FMath::Clamp(X,0,Grid.Width-1),FMath::Clamp(Y,0,Grid.Height-1))];
    };
    for (int32 Y=-Pad; Y<Grid.Height+Pad; ++Y)
    for (int32 X=-Pad; X<Grid.Width+Pad; ++X)
    {
        const int32 A=P.Num(), B=A+1, C=A+W, D=C+1;
        const bool bIn=X>=0 && X<Grid.Width && Y>=0 && Y<Grid.Height;
        const int32 I=bIn ? Grid.Index(X,Y) : 0;
        double U=Grid.Left+Grid.Step*X, V=Grid.Top+Grid.Step*Y;
        if (X==-Pad && Pad) U-=30000;
        if (Y==-Pad && Pad) V-=30000;
        if (X==Grid.Width+Pad-1 && Pad) U+=30000;
        if (Y==Grid.Height+Pad-1 && Pad) V+=30000;
        P.Add(Grid.World(U,V,bWater ? Grid.Sea : H(X,Y)));
        N.Add(bWater ? FVector::UpVector : FVector(H(X-1,Y)-H(X+1,Y), H(X,Y+1)-H(X,Y-1),2*Grid.Step).GetSafeNormal());
        UV.Emplace(U-2000,V-2600);
        if (bWater)
        {
            // Search a narrow band around the shoreline for shallows and surf.
            float Dist=10;
            // Continue the distance field beyond the LND rectangle. Only
            // source vertices count as land, even for an offshore sample.
            for (int32 J=FMath::Max(-9,-Y); J<=FMath::Min(9,Grid.Height-1-Y); ++J)
            for (int32 K=FMath::Max(-9,-X); K<=FMath::Min(9,Grid.Width-1-X); ++K)
                if (H(X+K,Y+J)>=Grid.Sea) Dist=FMath::Min(Dist,FMath::Sqrt(float(K*K+J*J)));
            Colors.Emplace(uint8(255*FMath::Max(0.f,1-Dist/9)),uint8(255*FMath::Max(0.f,1-Dist*.56f)),0,255);
        }
        else Colors.Add(Grid.Layers[I]);
        if (X+1>=Grid.Width+Pad || Y+1>=Grid.Height+Pad) continue;
        if (bIn && Grid.Splits[I]) Tri.Append({A,B,C, B,D,C});
        else Tri.Append({A,D,C, A,B,D});
    }
    if (!bWater)
    {
        // Split shared edges once. The reference mode keeps the exact LND planes.
        const bool bSmooth=FParse::Param(FCommandLine::Get(),TEXT("EdenSmooth"));
        TMap<FIntPoint,int32> Edges;
        double MaxShift=0;
        auto Middle=[&](int32 A,int32 B)
        {
            FIntPoint Key(FMath::Min(A,B),FMath::Max(A,B));
            if (const int32* Found=Edges.Find(Key)) return *Found;
            const int32 Id=P.Num();
            Edges.Add(Key,Id);
            FVector M=(P[A]+P[B])*.5;
            if (bSmooth)
            {
                // Hermite midpoint from endpoint gradients, bounded in centimetres.
                auto Grade=[&](int32 I){ return -FVector::DotProduct(FVector(N[I].X,N[I].Y,0),P[B]-P[A])/N[I].Z; };
                double Shift=FMath::Clamp((Grade(A)-Grade(B))*.125,-35.,35.);
                double Limit=FMath::Min(FMath::Abs(P[B].Z-P[A].Z)*.5,FMath::Abs(M.Z-Grid.Sea*100.)*.5);
                Shift=FMath::Clamp(Shift,-Limit,Limit);
                MaxShift=FMath::Max(MaxShift,FMath::Abs(Shift));
                M.Z+=Shift;
            }
            P.Add(M);
            UV.Add((UV[A]+UV[B])*.5);
            N.Add((N[A]+N[B]).GetSafeNormal());
            const FColor L=Colors[A], R=Colors[B];
            Colors.Emplace((L.R+R.R)/2,(L.G+R.G)/2,(L.B+R.B)/2,(L.A+R.A)/2);
            return Id;
        };
        TArray<int32> Fine;
        Fine.Reserve(Tri.Num()*4);
        for (int32 I=0; I<Tri.Num(); I+=3)
        {
            int32 A=Tri[I], B=Tri[I+1], C=Tri[I+2];
            int32 AB=Middle(A,B), BC=Middle(B,C), CA=Middle(C,A);
            Fine.Append({A,AB,CA, AB,B,BC, CA,BC,C, AB,BC,CA});
        }
        Tri=MoveTemp(Fine);
        UE_LOG(LogTemp,Display,TEXT("EDEN_SURFACE triangles=%d maxShiftCm=%.3f"),Tri.Num()/3,MaxShift);
    }
    auto* Mesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetCastShadow(!bWater);
    const bool bSolid=!bWater && GetWorld()->IsGameWorld();
    Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    if (bSolid)
    {
        Mesh->bUseComplexAsSimpleCollision=true;
        Mesh->SetCollisionObjectType(ECC_WorldStatic);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
    }
    Mesh->CreateMeshSection(0,P,Tri,N,UV,Colors,{},bSolid);
    Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,bWater ?
        TEXT("/Game/Generated/M_Lagoon.M_Lagoon") : TEXT("/Game/Generated/M_Highlands.M_Highlands")));
    Mesh->RegisterComponent();
}
