#pragma once
#include "CoreMinimal.h"

class AEdenIsland;
class UProceduralMeshComponent;
struct FVillageSimulation;
struct FTempleMagic;

// Static skin and authored sockets belong to the island, not a simulation run.
struct FCitadelModel
{
    enum EPart { Tower, Entrance, Worship, Altar, Hunger, Sleep, TowerGround, WorshipGround, Heal, Food, Palm, Column, Horn, Chakra, Grain, PitFood, PitWood, PartCount };
    TWeakObjectPtr<UProceduralMeshComponent> Parts[PartCount];
    enum ELayer { Beam, Glint, Mana, Volume, Ring, LayerCount };
    TWeakObjectPtr<UProceduralMeshComponent> Signs[4],Holders[4],Light,HandLight;
    TWeakObjectPtr<class UTexture2D> ChargeRing,SpriteSheet;
    FTransform Bases[4];
    FVector PalmSocket=FVector::ZeroVector;
    struct FSettings
    {
        float ScrollU,ScrollV,SpanU,SpanV;
        float Orbit,Wiggle,HaloAlpha,CoreAlpha;
        float Travel,ManaFPS,ManaAlpha;
        float SparkFPS,Lifetime,SparkAlpha;
        float BeamSpeed,Frequency,WaveSpeed,BeamAlpha,Width,Repeats;
    } Fx{};
    struct FCasting
    {
        float PourSeconds=4,Raise=10,Tilt=1.07257f,Gravity=15,GrainFPS=20,MaxGrain=36,SizeFrom=.6f,SizeTo=1.6f;
        float Peak=1.5f,Fade=3,Alpha=100.46f,Velocity=.6f,Spin=1.3854f,Orbs=5,Orbit=1.5f,Wiggle=.6f;
    } Cast;
    bool HasCasting() const { return HandLight.IsValid(); }
    void DrawHeld(const FTempleMagic& Magic,const FTransform& Grip,FVector Eye,double Now) const;
    FLinearColor DanceColor=FLinearColor::Red;
    bool HasSpells() const { return Light.IsValid(); }
    void PlaceSpells(const FTransform& Agora,FTempleMagic& Magic) const;
    void DrawLights(const FVillageSimulation& Sim,FVector Eye,double Now) const;
    FVector Mounts[17];
    FQuat Orientation=FQuat::Identity;
    FVector Center=FVector::ZeroVector;
    static TSharedPtr<FCitadelModel> Load(AEdenIsland& Island,double ScriptYaw);
    bool Blocks(FVector Delta) const;
    bool Hit(FVector From,FVector To,bool DoorOnly=false) const;
    FVector Point(FVector Local) const { return Center+Orientation.RotateVector(Local); }

private:
    TArray<FVector> Door,Shell;
    FBox DoorBounds{ForceInit},ShellBounds{ForceInit};
};
