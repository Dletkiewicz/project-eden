#pragma once

#include "CoreMinimal.h"

class UAudioComponent;
class AEdenIsland;
enum class EMiracle : uint8;
struct FVillageSimulation;
struct FEdenMixer;

// Event IDs are independent of the file order and the simulation's random stream.
enum class EEdenCue : uint8
{
    Inland, Ocean, Shore, High, Bird, Wave, Surf, Wind, Rustle,
    Menu, Land, Lift, Child, Man, Woman, Uproot, Fell, Tap, Water, Gift, Wood, Food,
    Chop, Dig, Cast, Gravel, Grass, Splash, Fence, RockL, RockM, RockS, Rocks,
    Pebbles, Trunk, Branches, RoleWood, RoleFarm, RoleFish, RoleFamily,
    MiracleHeal, MiracleFood, MiracleSelect, MiracleFail,
    MiracleCharge, MiracleReady, MiracleFoodVoice, MiracleHealVoice, MiracleGesture, MiracleCancel, Count
};

struct FEdenAudio
{
    using Cue=EEdenCue;
    static constexpr int32 TimberOwner=-101;
    bool Start(UWorld* World,bool bVerbose);
    void Stop();
    void Pause(bool bMenu);
    void Reset();
    void Play(Cue Event,FVector Origin=FVector::ZeroVector,float Strength=1.f,int32 Owner=-1);
    // Voice (0..2), hoof, clasp, rustle, release, three distinct fastenings, strain.
    static constexpr int32 CalfPoint=5,CalfChew=11,CalfRefuse=12,CalfEventCount=13;
    double Calf(FVector Position,int32 Event);
    void CalfMotion(FVector Position,double DrawRate,double ReelSpeed,double Tension,bool Close,double Time);
    bool CalfAudioClean() const;
    bool CalfNearSilent() const;
    int32 CalfLayersSeen(bool Current=false) const;
    const struct FEdenClip* CalfReference(int32 Event,double& When) const;
    int32 CalfPlays(int32 Event) const { return Event>=0 && Event<CalfEventCount ? CalfPlayed[Event] : 0; }
    void Listen(const AEdenIsland& Island,const FVector2D& Focus,FVector Eye,FVector Right,
        float Dt,const FVillageSimulation* Village,const struct FEdenCalf* CalfState=nullptr);
    void SelectSpell(EMiracle Choice,bool ByGesture=false);
    void EndSpellGesture();
    void Impact(int32 Item,Cue Type,FVector Point,float Speed);
    void Interrupt(int32 Person);
    void Stats() const;
    int32 Plays(Cue Type) const { return Played[int(Type)]; }
    bool Ready() const;
    int32 Resets=0,Pauses=0;
private:
    struct FActorPhase
    {
        int32 Foot=0,Stroke=0;
        bool bWood=false;
        uint8 Task=255,State=255;
        double Started=-1;
    };
    void Residents(const AEdenIsland& Island,const FVillageSimulation& Village);
    void Landscape(const AEdenIsland& Island,FVector2D Focus,float Dt);
    void Spatialize(FVector Origin,float Near,float Far,float& Gain,float& Pan) const;
    TSharedPtr<FEdenMixer,ESPMode::ThreadSafe> Mix;
    TWeakObjectPtr<UAudioComponent> Device;
    FRandomStream Random{21473};
    TArray<FActorPhase> Phases;
    TMap<int32,double> ImpactTimes;
    FVector Center=FVector::ZeroVector, EarRight=FVector::RightVector;
    double Clock=0,PriorSim=-1,NextBird=1.6,NextWave=1.1,NextWind=2.2,NextTree=1.5;
    float Distance=0,LandscapeTimer=0;
    void PrayerSound(const FVillageSimulation* Village);
    bool Charging=false,PowerUp=false;
    double NextDrain=0,PourStarted=-1.;
    bool bPaused=false,bTrace=false;
    static constexpr int32 N=int32(Cue::Count);
    int32 Played[N]={},LastClip[N]={};
    double Cooldown[N]={};
    int32 CalfPlayed[CalfEventCount]={};
    double CalfCooldown[CalfEventCount]={};
    double CalfFirst[CalfEventCount]={};
    bool CalfClose=false,Straining=false,LayersActive=false;
    double SceneCPU=0;
    int32 Updates=0;
};
