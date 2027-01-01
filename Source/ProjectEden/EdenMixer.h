#pragma once
#include "EdenAudioBank.h"
#include "Containers/Queue.h"

// Assets become immutable before playback. The game thread publishes commands,
// only the procedural audio source touches voice cursors and loop phases.
struct FEdenMixer
{
    enum class EOp { Scene, Shot, Mute, Resume, Reset, Relocate, Cancel, CalfLayers };
    static constexpr int32 SpellName=-106,SpellFlow=-107,SpellBand=-108,SpellPour=-109,SpellGesture=-110;
    static constexpr int32 SpellFeedback=-111;
    static constexpr int32 CalfVoice=-102,CalfEffect=-103,CalfNear=-104,LeadVoice=-105;
    struct FCommand
    {
        EOp Op=EOp::Scene;
        float Gains[4]={};
        const FEdenClip* Clip=nullptr;
        int32 Owner=-1;
        bool bUI=false;
    };
    struct FVoice
    {
        const FEdenClip* Clip=nullptr;
        int32 Frame=0,Owner=-1;
        float Left=0,Right=0;
        bool bUI=false;
        int32 Fade=0;
    };
    FEdenAudioBank Bank;
    static constexpr int32 CalfVariants=3;
    FEdenClip CalfClips[FEdenAudio::CalfEventCount][CalfVariants];
    FEdenClip LeadNames[3];
    FEdenClip Layers[3]; // hand stroke, rope friction, breath
    TAtomic<int32> LayerMask{0},LayerNow{0},NearActive{0},VoiceClashes{0};
    void PrepareCalf();
    TQueue<FCommand,EQueueMode::Spsc> Commands;
    TAtomic<int32> Pending{0},PeakVoices{0},Buffers{0},Dropped{0},Limited{0};
    TAtomic<int64> Cycles{0};
    void Send(const FCommand& C);
    void Render(class USoundWaveProcedural* Wave,int32 Samples);
private:
    FVoice Voices[20];
    float LoopGain[4]={},Targets[4]={};
    int32 Cursor[4]={};
    float LayerGain[3]={},LayerTargets[3]={},WorldGain=1.f,WorldTarget=1.f;
    int32 LayerCursor[3]={};
    bool Muted=false;
    void Apply(const FCommand& C);
};
