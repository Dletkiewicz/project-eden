#include "MiracleArt.h"
#include "EdenIsland.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void FMiracleArt::Clear()
{
    if (Mesh.IsValid()) Mesh->DestroyComponent();
    if (Light.IsValid()) Light->DestroyComponent();
    Mesh.Reset();
    Light.Reset();
    Uploaded=0;
    Active=false;
}

void FMiracleArt::Quad(FVector A,FVector B,FVector C,FVector D,FColor Core,FColor Edge)
{
    const int32 I=P.Num();
    const FVector Normal=((D-B)^(C-A)).GetSafeNormal();
    P.Append({A,B,C,D});
    N.Append({Normal,Normal,Normal,Normal});
    Colors.Append({Core,Edge,Edge,Core});
    Indices.Append({I,I+1,I+2,I,I+2,I+3});
}

void FMiracleArt::Gem(FVector At,FVector Axis,double Width,double Head,double Trail,FColor Core,FColor Edge)
{
    FVector X,Y;
    Axis.FindBestAxisVectors(X,Y);
    const FVector Points[]={X*Width,Y*Width,-X*Width,-Y*Width};
    for (int32 I=0;I<4;++I)
        Quad(At+Points[(I+1)%4],At-Axis*Trail,At+Points[I],At+Axis*Head,Core,Edge);
}

void FMiracleArt::Draw(AEdenIsland& Island,FVector Center,bool Food,bool Aiming,double Age,double RadiusCm,double Time)
{
    const double Duration=Food ? 4.6 : 2.;
    if (!Aiming && (Age<0. || Age>=Duration))
    {
        if (Active && Mesh.IsValid()) Mesh->SetVisibility(false);
        if (Active && Light.IsValid()) Light->SetVisibility(false);
        Active=false;
        return;
    }
    if (!Mesh.IsValid() || !Light.IsValid() || Mesh->GetOwner()!=&Island)
    {
        Clear();
        Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
        Mesh->RegisterComponent();
        Light=NewObject<UPointLightComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetUseInverseSquaredFalloff(false);
        Light->SetLightFalloffExponent(3.f);
        Light->SetCastShadows(false);
        Light->RegisterComponent();
    }
    if (!Active)
    {
        Mesh->SetVisibility(true);
        Light->SetVisibility(true);
        Active=true;
    }
    P.Reset();
    N.Reset();
    Colors.Reset();
    Indices.Reset();
    const FColor Core=Food ? FColor(255,244,154) : FColor(211,255,247);
    const FColor Edge=Food ? FColor(245,124,17) : FColor(16,202,137);
    const FVector Up=FVector::UpVector;
    constexpr double Tau=2.*UE_DOUBLE_PI;
    auto Radial=[](double A){return FVector(FMath::Cos(A),FMath::Sin(A),0);};
    auto Ground=[&](FVector Delta)
    {
        if (Food && RadiusCm>200.) return Delta+Up*35.;
        const FVector2D XY=FIslandGrid::SourceXY(Center+Delta);
        Delta.Z=Island.Grid.Ground(XY.X,XY.Y)*100.-Center.Z+7.;
        return Delta;
    };
    const double T=Aiming ? 0. : Age;
    const double Fade=1.-FMath::SmoothStep(Duration-.55,Duration,T);
    const double Pulse=.5+.5*FMath::Sin(4.*Time);
    const double Radius=RadiusCm*(Aiming ? 1. : .27+.73*FMath::SmoothStep(0.,.42,T));
    const double Width=(Aiming ? 6.+Pulse*3. : 12.+Pulse*4.)*Fade;
    // Sample both rims on the landscape. Four inward points mark the exact aiming radius.
    for (int32 I=0;I<64;++I)
    {
        const FVector A=Radial(Tau*I/64.),B=Radial(Tau*(I+1)/64.);
        Quad(Ground(A*Radius),Ground(A*(Radius-Width)),Ground(B*(Radius-Width)),Ground(B*Radius),Core,Edge);
        if (I%16==0 && Aiming)
            Gem(Ground(A*(Radius-20.))+Up*10.,-A,10.,22.,14.,Core,Edge);
    }
    // Seed-shaped drops accelerate down towards the gift. Healing motes spiral up and open out.
    const bool Granary=Food && RadiusCm>200.;
    const int32 Count=Granary ? (Aiming ? 24 : 90) : (Aiming ? 8 : 36);
    for (int32 I=0;I<Count;++I)
    {
        const double U=FMath::Frac((Aiming ? Time*.65 : T*(Food ? 1.28 : .84))+I*.618033989);
        const double Size=(Granary ? 2.4 : 1.)*(Aiming ? 4. : 8.)*FMath::Sin(UE_DOUBLE_PI*U)*Fade;
        const double Phase=I*1.713;
        const double Angle=Phase+(Aiming ? Time*.58 : U*(Food ? 1.2 : 3.));
        const double Distance=Aiming ? .91 : Food ? .75-.57*U : .2+.63*U;
        const double Rise=Aiming ? (Granary ? 490. : 68.)*U :
            Food ? (Granary ? 1130. : 530.)*(1.-U*U) : 325.*U;
        const FVector At=Ground(Radial(Angle)*(Radius*Distance))+Up*(10.+Rise);
        const FVector Direction=(Up*(Food && !Aiming ? -1. : 1.)+Radial(Angle+Tau*.25)*.37).GetSafeNormal();
        Gem(At,Direction,Size,Size*1.5,Size*(Food ? 3. : 4.5),Core,Edge);
    }
    Mesh->SetWorldLocation(Center);
    if (Uploaded!=P.Num())
    {
        Uploaded=P.Num();
        UV.Init(FVector2D(-1.,0.),Uploaded);
        Mesh->CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
    }
    else Mesh->UpdateMeshSection(0,P,N,UV,Colors,{});
    Light->SetWorldLocation(Center+Up*(Aiming ? 78. : 135.));
    Light->SetAttenuationRadius(float(RadiusCm+275.));
    Light->SetLightColor(Food ? FLinearColor(1.f,.49f,.08f) : FLinearColor(.14f,1.f,.65f));
    Light->SetIntensity(float(Fade*(Aiming ? 1.4+Pulse : 8.+4.*Pulse)));
}
