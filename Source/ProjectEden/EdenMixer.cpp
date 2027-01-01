#include "EdenMixer.h"
#include "Sound/SoundWaveProcedural.h"

void FEdenMixer::Send(const FCommand& C)
{
    if (Pending.Load()>128 && (C.Op==EOp::Shot || C.Op==EOp::Scene ||
        (C.Op==EOp::CalfLayers && C.Gains[0]+C.Gains[1]+C.Gains[2]>0))) { ++Dropped; return; }
    ++Pending;
    Commands.Enqueue(C);
}

void FEdenMixer::Apply(const FCommand& C)
{
    if (C.Op==EOp::CalfLayers)
    {
        for (int32 I=0;I<3;++I) LayerTargets[I]=C.Gains[I];
        WorldTarget=1.f-.57f*C.Gains[3];
        return;
    }
    if (C.Op==EOp::Scene)
    {
        for (int32 I=0;I<4;++I) Targets[I]=C.Gains[I];
        return;
    }
    if (C.Op==EOp::Resume) { Muted=false; return; }
    const bool Relocate=C.Op==EOp::Relocate;
    if (C.Op==EOp::Mute || C.Op==EOp::Reset || Relocate || C.Op==EOp::Cancel)
    {
        if (C.Op==EOp::Mute) Muted=true;
        if (C.Op!=EOp::Cancel)
        {
            for (float& G:LayerTargets) G=0;
            WorldTarget=1.f;
        }
        if (C.Op==EOp::Reset || Relocate)
            for (float& G:Targets) G=0;
        for (auto& V:Voices)
        {
            // Moving across the island changes the soundscape but not the spell in hand.
            if (Relocate && (V.Owner==SpellName || V.Owner==SpellFlow || V.Owner==SpellBand ||
                             V.Owner==SpellPour || V.Owner==SpellGesture || V.Owner==SpellFeedback)) continue;
            if (V.Clip && !V.bUI && (C.Op!=EOp::Cancel || V.Owner==C.Owner)) V.Fade=160;
        }
        return;
    }
    if (!C.Clip || (Muted && !C.bUI)) return;
    for (auto& V:Voices)
    {
        if (V.Clip) continue;
        V={C.Clip,0,C.Owner,C.Gains[0],C.Gains[1],C.bUI,0};
        return;
    }
    ++Dropped;
}

void FEdenMixer::Render(USoundWaveProcedural* Wave,int32 Samples)
{
    const uint64 Start=FPlatformTime::Cycles64();
    FCommand C;
    while (Commands.Dequeue(C)) { --Pending; Apply(C); }
    constexpr int32 Batch=1024;
    float Output[Batch];
    float World[Batch/2];
    int16 PCM[Batch];
    for (int32 Remaining=Samples;Remaining>0;Remaining-=Batch)
    {
        const int32 Count=FMath::Min(Batch,Remaining);
        const int32 Frames=Count/2;
        FMemory::Memzero(Output,sizeof(Output));
        int32 Active=0;
        for (int32 J=0;J<Frames;++J)
        {
            WorldGain+=(WorldTarget-WorldGain)*.00031f;
            World[J]=WorldGain;
        }
        for (int32 I=0;I<4;++I)
        {
            if (Bank.Groups[I].IsEmpty()) continue;
            const auto& A=Bank.Groups[I][0];
            float& Gain=LoopGain[I];
            const float Destination=Muted ? 0.f : Targets[I];
            if (Destination==0 && Gain<.00001f) { Gain=0; continue; }
            ++Active;
            // Blend the seam inside the recording, preserving separate L/R.
            const int32 Seam=FMath::Min(384,A.Frames()/8);
            for (int32 J=0;J<Frames;++J)
            {
                Gain+=(Destination-Gain)*(Muted ? .017f : .00037f);
                const int32 At=Cursor[I];
                const int32 Overlap=At-(A.Frames()-Seam);
                for (int32 Side=0;Side<2;++Side)
                {
                    const int32 Channel=A.Channels==1 ? 0 : Side;
                    float Sample=A.Samples[At*A.Channels+Channel];
                    if (Overlap>=0)
                        Sample=FMath::Lerp(Sample,float(A.Samples[Overlap*A.Channels+Channel]),float(Overlap)/Seam);
                    Output[2*J+Side]+=Sample*Gain*World[J];
                }
                if (++Cursor[I]>=A.Frames()) Cursor[I]=Seam;
            }
        }
        // Continuous layers retain phase through speed changes. Ramp to silence
        // on the audio thread, also when a drag ends between game frames.
        int32 NearCount=0,Calls=0,Mask=0;
        for (int32 I=0;I<3;++I)
        {
            if (Layers[I].Samples.IsEmpty()) continue;
            float& Gain=LayerGain[I];
            const float Destination=Muted ? 0.f : LayerTargets[I];
            if (Destination<=0 && Gain<.00005f) { Gain=0; continue; }
            ++Active;
            Mask|=1<<I;
            if (I==2) ++NearCount;
            const auto& A=Layers[I].Samples;
            constexpr int32 Seam=480;
            for (int32 J=0;J<Frames;++J)
            {
                Gain+=(Destination-Gain)*(Muted ? .017f : .002f);
                const int32 At=LayerCursor[I],Overlap=At-(A.Num()-Seam);
                float S=A[At];
                if (Overlap>=0) S=FMath::Lerp(S,float(A[Overlap]),float(Overlap)/Seam);
                Output[J*2]+=S*Gain;
                Output[J*2+1]+=S*Gain;
                if (++LayerCursor[I]>=A.Num()) LayerCursor[I]=Seam;
            }
        }
        LayerNow.Store(Mask);
        if (Mask) LayerMask.Store(LayerMask.Load()|Mask);
        for (auto& V:Voices)
        {
            if (!V.Clip) continue;
            ++Active;
            const bool Voice=V.Owner==CalfVoice || V.Owner==CalfNear;
            const bool Foreground=Voice || V.Owner==CalfEffect || V.Owner==LeadVoice || V.bUI;
            if (V.Owner==CalfNear) ++NearCount;
            if (Voice && V.Fade==0) ++Calls;
            const auto& A=*V.Clip;
            for (int32 J=0;J<Frames;++J)
            {
                const int32 K=V.Frame*A.Channels;
                float Gain=FMath::Min(1.f,FMath::Min(V.Frame/20.f,(A.Frames()-V.Frame)/48.f));
                if (!Foreground) Gain*=World[J];
                if (V.Fade>0) Gain*=V.Fade/160.f;
                Output[J*2]+=A.Samples[K]*Gain*V.Left;
                Output[J*2+1]+=A.Samples[K+A.Channels-1]*Gain*V.Right;
                if (++V.Frame==A.Frames() || (V.Fade && --V.Fade==0)) { V.Clip=nullptr; break; }
            }
        }
        NearActive.Store(NearCount);
        if (Calls>1) ++VoiceClashes;
        if (Active>PeakVoices.Load()) PeakVoices.Store(Active);
        for (int32 I=0;I<Count;++I)
        {
            const float X=Output[I];
            const float Y=FMath::Abs(X);
            if (Y>29000.f)
            {
                ++Limited;
                const float Diff=Y-29000.f;
                PCM[I]=int16(FMath::Sign(X)*(29000.f+3600.f*Diff/(Diff+3600.f)));
            }
            else PCM[I]=int16(X);
        }
        Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM),Count*sizeof(int16));
    }
    Cycles+=int64(FPlatformTime::Cycles64()-Start);
    ++Buffers;
}
