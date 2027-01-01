#include "CitadelModel.h"
#include "EdenIsland.h"
#include "Miracles.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"

namespace EdenCitadel
{
struct FSection
{
    uint32 Role=0,Page=0;
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> I;
};

bool ReadVector(FMemoryReader& Reader,FVector& Result,double Limit)
{
    float X=0,Y=0,Z=0;
    Reader<<X<<Y<<Z;
    if (Reader.IsError() || !FMath::IsFinite(X) || !FMath::IsFinite(Y) || !FMath::IsFinite(Z) ||
        FMath::Max3(FMath::Abs(X),FMath::Abs(Y),FMath::Abs(Z))>Limit) return false;
    Result=FVector(X,Y,Z);
    return true;
}

bool Intersects(const TArray<FVector>& Triangles,const FBox& Bounds,FVector From,FVector To)
{
    if (!FMath::LineBoxIntersection(Bounds,From,To,To-From)) return false;
    FVector Point,Normal;
    for (int32 I=0;I<Triangles.Num();I+=3)
        if (FMath::SegmentTriangleIntersection(From,To,Triangles[I],Triangles[I+1],Triangles[I+2],Point,Normal)) return true;
    return false;
}
}

bool FCitadelModel::Hit(FVector From,FVector To,bool DoorOnly) const
{
    if (EdenCitadel::Intersects(Door,DoorBounds,From,To)) return true;
    // The exported portal has a hollow centre. Include the opening between the jambs.
    const FVector Mid=DoorBounds.GetCenter();
    const FVector Out=(Mid-Center).GetSafeNormal2D();
    const double Den=(To-From)|Out;
    if (FMath::Abs(Den)>UE_SMALL_NUMBER)
    {
        const double U=((Mid-From)|Out)/Den;
        const FVector At=From+(To-From)*U;
        if (U>=0. && U<=1. && DoorBounds.IsInsideOrOn(At) &&
            FVector::DistSquared2D(At,Mid)<FMath::Square(206.)) return true;
    }
    return !DoorOnly && EdenCitadel::Intersects(Shell,ShellBounds,From,To);
}

bool FCitadelModel::Blocks(FVector Delta) const
{
    if (Delta.SizeSquared2D()>FMath::Square(5100.)) return false;
    if (Delta.SizeSquared2D()<FMath::Square(1510.) ||
        FVector::DistSquared2D(Delta,Mounts[16]-Center)<FMath::Square(1200.)) return true;
    const FVector Local=Orientation.UnrotateVector(Delta);
    const FVector D=Orientation.UnrotateVector(Delta-(Mounts[8]-Center));
    if (D.SizeSquared2D()<FMath::Square(293.) ||
        FVector::DistSquared2D(D,FVector(772.,0.,0.))<FMath::Square(147.)) return true;
    // The open west gate, the two wings and the projecting flag platform.
    const double X=-Local.X,Y=FMath::Abs(Local.Y);
    if (X<2950. || X>4660.) return false;
    if (X>4180. && (Local.Y<-820. || Local.Y>910.) && Y<1610.) return true;
    if (X>3890. && X<4470. && Y>266. && Y<1300.) return true;
    return X<=3890. && Y>1040. && Y<1470.;
}

TSharedPtr<FCitadelModel> FCitadelModel::Load(AEdenIsland& Island,double ScriptYaw)
{
    using namespace EdenCitadel;
    const FString Filename=FPaths::ProjectContentDir()/TEXT("Local/Citadel.bin");
    const int64 Size=IFileManager::Get().FileSize(*Filename);
    if (Size<220 || Size>16*1024*1024) return nullptr;
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*Filename) || Bytes.Num()!=Size) return nullptr;
    const bool Casting=!FMemory::Memcmp(Bytes.GetData(),"EDCT0004",8);
    const bool Spells=Casting || !FMemory::Memcmp(Bytes.GetData(),"EDCT0003",8);
    if (!Spells && FMemory::Memcmp(Bytes.GetData(),"EDCT0002",8)) return nullptr;
    FMemoryReader Reader(Bytes);
    Reader.Seek(8);
    uint32 Pages=0,Sections=0;
    Reader<<Pages<<Sections;
    if (!Pages || Pages>20 || !Sections || Sections>32) return nullptr;
    auto Model=MakeShared<FCitadelModel>();
    Model->Center=Island.TempleCenter;
    // The importer aligns the prayer axis, undo that basis before applying the map rotation.
    Model->Orientation=FQuat(FVector::UpVector,-ScriptYaw*.001-FMath::DegreesToRadians(115.));
    for (auto& At:Model->Mounts)
    {
        if (!ReadVector(Reader,At,80.)) return nullptr;
        At=Model->Point(At*100.);
    }
    if (Spells)
    {
        if (!ReadVector(Reader,Model->PalmSocket,5.)) return nullptr;
        Model->PalmSocket*=100.;
        for (auto& Base:Model->Bases)
        {
            FVector P,Forward;
            if (!ReadVector(Reader,P,80.) || !ReadVector(Reader,Forward,1.01) ||
                !Forward.IsUnit(.001)) return nullptr;
            Base=FTransform(Forward.Rotation(),P*100.);
        }
    }
    const auto Ground=[&](FVector Point)
    {
        const auto XY=Island.Grid.SourceXY(Point);
        return Island.Grid.Ground(XY.X,XY.Y)*100.;
    };
    Model->Mounts[8].Z=Ground(Model->Mounts[8]);
    TArray<TArrayView64<const uint8>> Skins;
    TArray<uint32> Sides;
    for (uint32 Page=0;Page<Pages;++Page)
    {
        uint32 Side=0;
        Reader<<Side;
        if (Reader.IsError() || (Side!=64 && Side!=128 && Side!=256)) return nullptr;
        const int64 PageSize=4*Side*Side;
        if (Reader.Tell()+PageSize>Size) return nullptr;
        Skins.Emplace(Bytes.GetData()+Reader.Tell(),PageSize);
        Sides.Add(Side);
        Reader.Seek(Reader.Tell()+PageSize);
    }
    if (Spells)
    {
        uint8 R=0,G=0,B=0;
        Reader<<R<<G<<B;
        Model->DanceColor=FLinearColor::FromSRGBColor(FColor(R,G,B));
        auto& Fx=Model->Fx;
        for (float* Value:{&Fx.ScrollU,&Fx.ScrollV,&Fx.SpanU,&Fx.SpanV,
            &Fx.Orbit,&Fx.Wiggle,&Fx.HaloAlpha,&Fx.CoreAlpha,&Fx.Travel,&Fx.ManaFPS,&Fx.ManaAlpha,
            &Fx.SparkFPS,&Fx.Lifetime,&Fx.SparkAlpha,&Fx.BeamSpeed,&Fx.Frequency,&Fx.WaveSpeed,
            &Fx.BeamAlpha,&Fx.Width,&Fx.Repeats})
        {
            Reader<<*Value;
            if (Reader.IsError() || !FMath::IsFinite(*Value) || FMath::Abs(*Value)>255.f) return nullptr;
        }
        if (Fx.Travel<=.01f || Fx.Lifetime<=.01f || Fx.ManaFPS<=.01f || Fx.SparkFPS<=.01f) return nullptr;
        if (Casting)
        {
            auto& C=Model->Cast;
            for (float* Value:{&C.PourSeconds,&C.Raise,&C.Tilt,&C.Gravity,&C.GrainFPS,&C.MaxGrain,
                &C.SizeFrom,&C.SizeTo,&C.Peak,&C.Fade,&C.Alpha,&C.Velocity,&C.Spin,&C.Orbs,&C.Orbit,&C.Wiggle})
            {
                Reader<<*Value;
                if (Reader.IsError() || !FMath::IsFinite(*Value) || *Value<=.001f || *Value>255.f) return nullptr;
            }
            if (C.Peak>=C.Fade || C.MaxGrain>64.f || C.Orbs>16.f) return nullptr;
        }
        for (int32 I=0;I<LayerCount;++I)
        {
            const int32 Side=I==Ring ? 64 : 256;
            const int32 BytesPerLayer=Side*Side*4;
            if (Reader.IsError() || Reader.Tell()+BytesPerLayer>Size) return nullptr;
            Sides.Add(Side);
            Skins.Emplace(Bytes.GetData()+Reader.Tell(),BytesPerLayer);
            Reader.Seek(Reader.Tell()+BytesPerLayer);
        }
    }
    const uint32 Expected=Casting ? PartCount : Spells ? Horn : Heal;
    TArray<FSection> Meshes;
    uint32 Seen=0;
    int32 Triangles=0;
    for (uint32 G=0;G<Sections;++G)
    {
        auto& M=Meshes.AddDefaulted_GetRef();
        uint32 Count=0,Indices=0;
        Reader<<M.Role<<M.Page<<Count<<Indices;
        if (Reader.IsError() || M.Role>=Expected || M.Page>=Pages || !Count || Count>65536 ||
            !Indices || Indices>196608 || Indices%3 || Reader.Tell()+32*Count+4*Indices>Size) return nullptr;
        Seen|=1u<<M.Role;
        const bool Stamp=M.Role==TowerGround || M.Role==WorshipGround;
        const bool Banner=M.Role==Hunger || M.Role==Sleep;
        const FVector Origin=M.Role==Altar ? Model->Mounts[8] : Model->Center;
        for (uint32 V=0;V<Count;++V)
        {
            FVector P,N;
            float U=0,W=0;
            if (!ReadVector(Reader,P,M.Role==Column ? 801. : 100.)) return nullptr;
            Reader<<U<<W;
            if (!FMath::IsFinite(U) || !FMath::IsFinite(W) || FMath::Abs(U)>16 || FMath::Abs(W)>16 ||
                !ReadVector(Reader,N,2.)) return nullptr;
            P*=100.;
            if (M.Role<Heal)
            {
                P=Model->Orientation.RotateVector(P);
                N=Model->Orientation.RotateVector(N);
            }
            N=N.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
            if (Stamp) P.Z=Ground(Origin+P)-Origin.Z+(M.Role==TowerGround ? 3. : 5.);
            else if (M.Role<Heal && !Banner && P.Z>=-3. && P.Z<10.) P.Z+=Ground(Origin+P)-Origin.Z-2.;
            M.P.Add(P);
            M.N.Add(N);
            M.UV.Add(FVector2D(U,W));
        }
        for (uint32 J=0;J<Indices;++J)
        {
            int32 Index=0;
            Reader<<Index;
            if (!M.P.IsValidIndex(Index)) return nullptr;
            M.I.Add(Index);
            if (M.Role==Tower || M.Role==Entrance)
            {
                const FVector Vertex=Origin+M.P[Index];
                (M.Role==Tower ? Model->Shell : Model->Door).Add(Vertex);
                (M.Role==Tower ? Model->ShellBounds : Model->DoorBounds)+=Vertex;
            }
        }
        if (!Stamp && M.Role!=Entrance) Triangles+=Indices/3;
    }
    if (Seen!=(1u<<Expected)-1 || Reader.IsError() || Reader.Tell()!=Size) return nullptr;
    // No components are registered before the complete bundle passes validation.
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Citadel.M_Citadel"));
    auto* Additive=Spells ? LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_SpellLight.M_SpellLight")) : nullptr;
    if (!Base || (Spells && !Additive)) return nullptr;
    TArray<UMaterialInstanceDynamic*> Materials;
    for (int32 Page=0;Page<Skins.Num();++Page)
    {
        auto* Skin=UTexture2D::CreateTransient(Sides[Page],Sides[Page],PF_R8G8B8A8,NAME_None,Skins[Page]);
        if (!Skin) return nullptr;
        Skin->SRGB=true;
        Skin->Filter=TF_Bilinear;
        Skin->UpdateResource();
        if (Page==int32(Pages)+Ring) Model->ChargeRing=Skin;
        if (Page==int32(Pages)+Glint) Model->SpriteSheet=Skin;
        const bool Fx=Page>=int32(Pages) || Meshes.ContainsByPredicate([&](const FSection& Mesh)
            { return Mesh.Page==uint32(Page) && (Mesh.Role==Column || Mesh.Role==Chakra); });
        auto* Mat=UMaterialInstanceDynamic::Create(Fx ? Additive : Base,&Island);
        Mat->SetTextureParameterValue(TEXT("Skin"),Skin);
        Materials.Add(Mat);
    }
    auto MakePart=[&](FVector Location,bool Shadows)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(Shadows);
        Part->SetWorldLocation(Location);
        return Part;
    };
    if (Spells)
    {
        Model->Light=MakePart(Model->Center,false);
        for (int32 I=0;I<LayerCount;++I) Model->Light->SetMaterial(I,Materials[Pages+I]);
        Model->Light->RegisterComponent();
        if (Casting)
        {
            Model->HandLight=MakePart(Model->Center,false);
            Model->HandLight->SetMaterial(0,Materials[Pages+Glint]);
            Model->HandLight->SetMaterial(1,Materials[Pages+Glint]);
            Model->HandLight->RegisterComponent();
        }
    }
    for (const auto& M:Meshes)
    {
        if (M.Role==Entrance) continue;
        if (M.Role==Heal || M.Role==Food || M.Role==Palm)
        {
            for (int32 I=0;I<4;++I)
            {
                if (M.Role!=Palm && M.Role!=uint32(Heal+I%2)) continue;
                auto& Instance=M.Role==Palm ? Model->Holders[I] : Model->Signs[I];
                if (!Instance.IsValid()) Instance=MakePart(Model->Center,M.Role==Palm);
                const int32 Slot=Instance->GetNumSections();
                Instance->SetMaterial(Slot,Materials[M.Page]);
                Instance->CreateMeshSection(Slot,M.P,M.I,M.N,M.UV,{},{},false);
            }
            if (Casting && M.Role==Heal)
            {
                auto& Heart=Model->Parts[Heal];
                if (!Heart.IsValid()) Heart=MakePart(Model->Center,false);
                const int32 Slot=Heart->GetNumSections();
                Heart->SetMaterial(Slot,Materials[M.Page]);
                Heart->CreateMeshSection(Slot,M.P,M.I,M.N,M.UV,{},{},false);
                Heart->SetVisibility(false);
            }
            continue;
        }
        auto& Part=Model->Parts[M.Role];
        if (!Part.IsValid())
        {
            FVector Location=M.Role==Altar ? Model->Mounts[8] : Model->Center;
            if (M.Role==Hunger || M.Role==Sleep)
                Location=Model->Mounts[M.Role-Hunger]+FVector(0,0,463.);
            Part=MakePart(Location,M.Role<TowerGround);
        }
        const int32 Slot=Part->GetNumSections();
        Part->SetMaterial(Slot,Materials[M.Page]);
        TArray<FColor> Colors;
        if (M.Role>=Horn) Part->SetVisibility(false);
        if (M.Role==Chakra) Colors.Init(FColor(156,244,255,90),M.P.Num());
        if (M.Role==Column) Colors.Init(FColor(254,7,5,45),M.P.Num());
        Part->CreateMeshSection(Slot,M.P,M.I,M.N,M.UV,Colors,{},false);
    }
    for (auto& Part:Model->Parts) if (Part.IsValid()) Part->RegisterComponent();
    if (Spells)
    {
        const double Peak=Model->Parts[Tower]->Bounds.GetBox().Max.Z;
        Model->Parts[Column]->SetWorldLocation(FVector(Model->Center.X,Model->Center.Y,Peak-175.));
        if (Casting) UE_LOG(LogTemp,Display,TEXT("EDEN_CAST_ART horn=534 heart=310 grain=533 chakra=532 pour=%.2f"),Model->Cast.PourSeconds);
        UE_LOG(LogTemp,Display,TEXT("EDEN_SPELL_ART loaded heal=310 food=307 palm=203 column=530 layers=%d"),int32(LayerCount));
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_CITADEL loaded sections=%u skins=%u triangles=%d entrance=%d yaw=%.4f"),
        Sections,Pages,Triangles,Model->Door.Num()/3,FRotator::NormalizeAxis(-FMath::RadiansToDegrees(ScriptYaw*.001)));
    return Model;
}

void FCitadelModel::PlaceSpells(const FTransform& Agora,FTempleMagic& Magic) const
{
    const FTransform Shrine(Orientation,Center);
    for (int32 I=0;I<4;++I)
    {
        const FTransform Seat=Bases[I]*(I<2 ? Shrine : Agora);
        Holders[I]->SetWorldTransform(Seat);
        // Icon meshes are centred, whereas their authored origin is at the base.
        Magic.Symbols[I]=Seat.TransformPosition(PalmSocket+FVector(0,0,I%2 ? 140. : 128.));
        Signs[I]->SetWorldLocation(Magic.Symbols[I]);
        if (!Holders[I]->IsRegistered()) Holders[I]->RegisterComponent();
        if (!Signs[I]->IsRegistered()) Signs[I]->RegisterComponent();
    }
}
