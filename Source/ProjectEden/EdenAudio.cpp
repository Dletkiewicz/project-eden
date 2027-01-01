#include "EdenAudio.h"
#include "EdenMixer.h"
#include "EdenIsland.h"
#include "EdenCalf.h"
#include "VillageSimulation.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

bool FEdenAudio::Start(UWorld* World,bool bVerbose)
{
    if (!World || FParse::Param(FCommandLine::Get(),TEXT("NoSound"))) return false;
    if (!World->GetAudioDeviceRaw())
    {
        UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO unavailable reason=no_device"));
        return false;
    }
    bTrace=bVerbose;
    Mix=MakeShared<FEdenMixer,ESPMode::ThreadSafe>();
    if (!Mix->Bank.Load())
    {
        UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO calf_only reason=missing_banks_or_manifest"));
        Mix->Bank.bIncomplete=true;
    }
    Mix->PrepareCalf();
    auto* Wave=NewObject<USoundWaveProcedural>(World,NAME_None,RF_Transient);
    Wave->NumChannels=2;
    Wave->SetSampleRate(22050);
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Wave->OnSoundWaveProceduralUnderflow.BindLambda([Source=Mix](USoundWaveProcedural* W,int32 Count){
        Source->Render(W,Count);
    });
    // The stereo output carries both the world and UI. Pause just the world
    // inside the source so a menu click can still sound when the game is paused.
    Device=UGameplayStatics::SpawnSound2D(World,Wave,1.f,1.f,0,nullptr,false,false);
    if (!Device.IsValid())
    {
        UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO unavailable reason=cannot_spawn_source"));
        Mix.Reset();
        return false;
    }
    Device->bIsUISound=true;
    return true;
}

bool FEdenAudio::Ready() const
{
    return Mix && Device.IsValid() && !Mix->Bank.Missing && !Mix->Bank.bIncomplete && Mix->Buffers.Load()>0;
}

void FEdenAudio::Stats() const
{
    if (!Mix) return;
    const int32 Blocks=Mix->Buffers.Load();
    const double RenderMs=1000.*FPlatformTime::ToSeconds64(Mix->Cycles.Load());
    UE_LOG(LogTemp,Display,TEXT("EDEN_AUDIO_STATS ready=%d buffers=%d voicesMax=%d dropped=%d limited=%d sceneMs=%.5f mixMsPerBuffer=%.5f mixMsPerFrame=%.5f"),
        Ready(),Blocks,Mix->PeakVoices.Load(),Mix->Dropped.Load(),Mix->Limited.Load(),
        SceneCPU*1000./FMath::Max(1,Updates),RenderMs/FMath::Max(1,Blocks),RenderMs/FMath::Max(1,Updates));
    if (bTrace) UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_MIX layers=%d nearActive=%d voiceClashes=%d"),
        Mix->LayerMask.Load(),Mix->NearActive.Load(),Mix->VoiceClashes.Load());
}

void FEdenAudio::Stop()
{
    Stats();
    if (auto* Player=Device.Get()) { Player->Stop(); Player->DestroyComponent(); }
    Device.Reset();
    Mix.Reset();
}

void FEdenAudio::Pause(bool bMenu)
{
    if (bPaused==bMenu || !Mix) return;
    bPaused=bMenu;
    Pauses+=bPaused;
    Mix->Send({bPaused ? FEdenMixer::EOp::Mute : FEdenMixer::EOp::Resume});
    LandscapeTimer=0;
}

void FEdenAudio::Reset()
{
    if (!Mix) return;
    ++Resets;
    Mix->Send({FEdenMixer::EOp::Reset});
    Phases.Reset();
    ImpactTimes.Reset();
    PriorSim=-1;
    Charging=PowerUp=false;
    NextDrain=0;
    PourStarted=-1.;
    LandscapeTimer=0;
    for (double& T:Cooldown) T=0;
    for (double& T:CalfCooldown) T=0;
    CalfClose=Straining=LayersActive=false;
}

void FEdenAudio::Spatialize(FVector Origin,float Near,float Far,float& Gain,float& Pan) const
{
    const FVector Delta=Origin-Center;
    const double D=FMath::Sqrt(Delta.SizeSquared()*.0001+FMath::Square(Distance*.39f));
    Gain*=1.f-FMath::SmoothStep(Near,Far,float(D));
    Pan=FMath::Clamp(float((Delta|EarRight)/FMath::Max(450.,Delta.Size()+Distance*16.)),-.92f,.92f);
}

void FEdenAudio::Interrupt(int32 Person)
{
    if (!Mix) return;
    FEdenMixer::FCommand C{FEdenMixer::EOp::Cancel};
    C.Owner=Person;
    Mix->Send(C);
}

void FEdenAudio::EndSpellGesture()
{
    Interrupt(FEdenMixer::SpellGesture);
}

void FEdenAudio::SelectSpell(EMiracle Choice,bool ByGesture)
{
    Interrupt(FEdenMixer::SpellName);
    Interrupt(FEdenMixer::SpellBand);
    Interrupt(FEdenMixer::SpellFlow);
    Interrupt(FEdenMixer::SpellFeedback);
    // Dismissing or replacing the horn also stops a just-started pour.
    // An ordinary button release still gets the short tail in PrayerSound.
    Interrupt(FEdenMixer::SpellPour);
    PourStarted=-1.;
    Charging=PowerUp=false;
    if (Choice==EMiracle::None)
    {
        EndSpellGesture();
        Play(Cue::MiracleCancel);
        return;
    }
    Interrupt(FEdenMixer::LeadVoice);
    // Older manifests have the click and both names but no gesture cue.
    if (ByGesture && Mix && !Mix->Bank.Groups[int32(Cue::MiracleGesture)].IsEmpty())
        Play(Cue::MiracleGesture,FVector::ZeroVector,.55f);
    else
    {
        EndSpellGesture();
        Play(Cue::MiracleSelect);
    }
    Play(Choice==EMiracle::Food ? Cue::MiracleFoodVoice : Cue::MiracleHealVoice);
}

void FEdenAudio::PrayerSound(const FVillageSimulation* Village)
{
    if (PourStarted>=0. && Clock-PourStarted>.2 && (!Village || !Village->Magic.Pouring()))
    {
        Interrupt(FEdenMixer::SpellPour);
        PourStarted=-1.;
    }
    const bool Filling=Village && Village->Magic.Charging(Village->Praying);
    if (!Filling && Charging) Interrupt(FEdenMixer::SpellFlow);
    if (Filling && (!Charging || Clock>=NextDrain))
    {
        Play(Cue::MiracleCharge);
        const auto& Flow=Mix->Bank.Groups[int32(Cue::MiracleCharge)];
        NextDrain=Clock+(Flow.IsEmpty() ? 2.5 : Flow[0].Frames()/22050.);
    }
    Charging=Filling;
    if (!Village || Village->Magic.Selected==EMiracle::None) { PowerUp=false; return; }
    const auto& M=Village->Magic;
    // The strongest attack in SpellPowerUpBand occurs about 800 ms in.
    const double Incoming=Filling ? .8*Village->Praying*M.Rate/Village->Step : 0.;
    if (!PowerUp && M.Mana+Incoming>=M.Cost())
    {
        Play(Cue::MiracleReady);
        PowerUp=true;
    }
}

void FEdenAudio::Play(Cue Event,FVector Origin,float Strength,int32 Owner)
{
    const int32 I=int32(Event);
    const bool TimberHit=Event==Cue::Chop && Owner==TimberOwner;
    if (!Mix || (bPaused && Event!=Cue::Menu) || (!TimberHit && Event!=Cue::Menu && Clock<Cooldown[I])) return;
    const auto& Group=Mix->Bank.Groups[I];
    if (Group.IsEmpty()) return;
    // Ranges are working interpretations of the sample metadata in source metres.
    float Near=40,Far=140,Gain=.43f,Interval=.09f;
    bool Local=false;
    switch (Event)
    {
    case Cue::Menu: Local=true; Gain=.84f; break;
    case Cue::MiracleSelect: case Cue::MiracleFail:
        Local=true; Gain=.55f; Interval=.21f; Owner=FEdenMixer::SpellFeedback; break;
    case Cue::MiracleCancel:
        Local=true; Gain=.36f; Interval=0; Owner=FEdenMixer::SpellFeedback; break;
    case Cue::MiracleGesture:
        // The confirmation lasts over three seconds. Retire the spiral's tail
        // before starting the quieter confirmation under the spell name.
        EndSpellGesture();
        Local=true; Gain=.20f; Interval=0; Owner=FEdenMixer::SpellGesture; break;
    case Cue::MiracleFoodVoice: case Cue::MiracleHealVoice:
        Local=true; Gain=.55f; Interval=0; Owner=FEdenMixer::SpellName; break;
    case Cue::MiracleCharge: Local=true; Gain=.085f; Interval=0; Owner=FEdenMixer::SpellFlow; break;
    case Cue::MiracleReady: Local=true; Gain=.28f; Interval=0; Owner=FEdenMixer::SpellBand; break;
    case Cue::MiracleFood:
        Owner=FEdenMixer::SpellPour;
        Interrupt(Owner);
        PourStarted=Clock;
        Local=true; Gain=.63f; Interval=.18f; break;
    case Cue::MiracleHeal: Local=true; Gain=.63f; Interval=.18f; break;
    case Cue::Land: case Cue::Water: Local=true; Gain=.53f; Interval=.22f; break;
    case Cue::RoleWood: case Cue::RoleFarm: case Cue::RoleFish: case Cue::RoleFamily:
        Local=true; Gain=.66f; Interval=.2f; Interrupt(-100); Owner=-100; break;
    case Cue::Man: case Cue::Woman: case Cue::Child: case Cue::Lift: Local=true; Gain=.43f; break;
    case Cue::Uproot: case Cue::Gift: case Cue::Tap: Local=true; Gain=.62f; break;
    case Cue::Wood: Near=40; Far=90; Gain=.38f; Interval=.27f; break;
    case Cue::Food: Near=20; Far=90; Gain=.42f; Interval=.27f; break;
    case Cue::Fell: Near=40; Far=120; Gain=.33f; break;
    case Cue::Chop: case Cue::Dig: case Cue::Cast:
        Near=15; Far=60; Gain=Event==Cue::Chop ? .28f : .38f; Interval=.13f; break;
    case Cue::Grass: case Cue::Gravel: Near=4; Far=16; Gain=.21f; Interval=.115f; break;
    case Cue::Bird: case Cue::Surf: case Cue::Wave: case Cue::Wind:
        Gain=Event==Cue::Wind ? .12f : .15f; Near=70; Far=220; break;
    case Cue::Rustle: Near=15; Far=60; Gain=.29f; Interval=4; break;
    case Cue::Splash: Near=50; Far=160; break;
    case Cue::RockL: Near=70; Far=150; break;
    case Cue::RockM: Near=50; Far=150; break;
    default: Near=30; Far=150; break;
    }
    // The player's two cuts must not be suppressed by nearby villagers.
    if (TimberHit) { Near=45; Far=185; Gain=.61f; }
    float Pan=0;
    if (!Local) Spatialize(Origin,Near,Far,Gain,Pan);
    Gain*=Strength;
    if (Gain<.004f) return;
    int32 Index=Random.RandRange(0,Group.Num()-1);
    if (Group.Num()>1 && Played[I] && LastClip[I]==Index) Index=(Index+1)%Group.Num();
    LastClip[I]=Index;
    ++Played[I];
    Cooldown[I]=Clock+Interval;
    if (Event==Cue::Grass || Event==Cue::Gravel)
        Cooldown[int(Cue::Grass)]=Cooldown[int(Cue::Gravel)]=Clock+Interval;
    FEdenMixer::FCommand C{FEdenMixer::EOp::Shot};
    C.Owner=Owner;
    C.Clip=&Group[Index];
    C.bUI=Event==Cue::Menu;
    C.Gains[0]=Gain*FMath::Sqrt(1.f-Pan);
    C.Gains[1]=Gain*FMath::Sqrt(1.f+Pan);
    Mix->Send(C);
    if (bTrace) UE_LOG(LogTemp,Display,TEXT("EDEN_CUE t=%.3f name=%s row=%d gain=%.3f pan=%.2f"),
        Clock,FEdenAudioBank::Label(Event),Group[Index].Row,Gain,Pan);
}

void FEdenAudio::Impact(int32 Item,Cue Type,FVector Point,float Speed)
{
    if (Speed<110 || bPaused || Clock<ImpactTimes.FindRef(Item)) return;
    ImpactTimes.Add(Item,Clock+.36);
    Play(Type,Point,FMath::Clamp(Speed/700.f,.16f,1.f));
}

void FEdenAudio::Landscape(const AEdenIsland& Island,FVector2D Focus,float Dt)
{
    LandscapeTimer-=Dt;
    if (LandscapeTimer>0) return;
    LandscapeTimer=.06f;
    const auto& Grid=Island.Grid;
    // Probe a fixed neighbourhood in metres. The coast is the transition
    // between water coverage and inland, independent of the loaded mesh LOD.
    float Wet=0,Weight=0;
    for (int32 X=-4;X<=4;++X) for (int32 Y=-4;Y<=4;++Y)
    {
        const float W=1.f/(2+X*X+Y*Y);
        Weight+=W;
        Wet+=Grid.Ground(Focus.X+X*11.,Focus.Y+Y*11.)<=Grid.Sea ? W : 0;
    }
    Wet/=Weight;
    const float Coast=4*Wet*(1-Wet);
    const float High=FMath::SmoothStep(85.f,650.f,Distance);
    const float Low=1-High;
    FEdenMixer::FCommand C;
    C.Gains[0]=(1-Wet)*(1-Coast*.8f)*Low*.85f;
    C.Gains[1]=Wet*(1-Coast*.76f)*Low*.56f;
    C.Gains[2]=Coast*Low*.43f;
    C.Gains[3]=High*.45f;
    Mix->Send(C);
    auto Offset=[&](){return Center+EarRight*Random.FRandRange(-2600.f,2600.f);};
    if (Clock>=NextWave)
    {
        NextWave=Clock+Random.FRandRange(3.2f,6.8f);
        if (Coast>.38f) Play(Cue::Surf,Offset(),Coast*Low);
        else if (Wet>.75f) Play(Cue::Wave,Offset(),Low);
    }
    if (Clock>=NextBird)
    {
        NextBird=Clock+Random.FRandRange(5.3f,11.4f);
        if (Wet<.36f) Play(Cue::Bird,Offset(),Low*.74f);
    }
    if (Clock>=NextWind)
    {
        NextWind=Clock+Random.FRandRange(6.f,12.f);
        if (High>.13f) Play(Cue::Wind,Offset(),High);
    }
    if (Clock>=NextTree)
    {
        NextTree=Clock+Random.FRandRange(6.f,11.f);
        if (Distance>125) return;
        const FSceneItem* Tree=nullptr;
        double Best=FMath::Square(5500.);
        for (const auto& Item:Island.Items)
        {
            if (!Item.bTree || Item.bHarvested || Item.bUprooted) continue;
            const double D=FVector::DistSquared2D(Item.Original.GetLocation(),Center);
            if (D<Best) { Best=D; Tree=&Item; }
        }
        if (Tree) Play(Cue::Rustle,Tree->Original.GetLocation());
    }
}

void FEdenAudio::Listen(const AEdenIsland& Island,const FVector2D& Focus,FVector Eye,FVector Right,
    float Dt,const FVillageSimulation* Village,const FEdenCalf* CalfState)
{
    if (!Mix || bPaused) return;
    const double Begin=FPlatformTime::Seconds();
    Clock+=FMath::Clamp(Dt,0.f,.2f);
    const auto& Grid=Island.Grid;
    const FVector2D EarFocus=CalfState && CalfState->Close ?
        FMath::Lerp(Focus,Grid.SourceXY(CalfState->Feet),FMath::SmoothStep(0.,1.,CalfState->Blend)) : Focus;
    const FVector Next=Grid.World(EarFocus.X,EarFocus.Y,FMath::Max(Grid.Sea,Grid.Ground(EarFocus.X,EarFocus.Y)));
    if (Updates && FVector::DistSquared(Center,Next)>FMath::Square(12000.))
    {
        Mix->Send({FEdenMixer::EOp::Relocate});
        LandscapeTimer=0;
    }
    Center=Next;
    EarRight=Right;
    Distance=FVector::Distance(Next,Eye)*.01;
    PrayerSound(Village);
    Landscape(Island,EarFocus,Dt);
    if (Village) Residents(Island,*Village);
    ++Updates;
    SceneCPU+=FPlatformTime::Seconds()-Begin;
}
