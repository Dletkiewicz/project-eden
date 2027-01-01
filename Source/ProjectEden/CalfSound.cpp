#include "EdenMixer.h"
#include "HAL/PlatformFileManager.h"

namespace
{
// Generated once at the mixer's native sample rate. Each mode is a damped
// quadrature oscillator, driven by either a glottal pulse or friction noise.
constexpr double CalfRate=22050.;
constexpr double Turn=2.*UE_DOUBLE_PI;
struct FCalfMode
{
    double X=0,Y=0,C=0,S=0,In=0;
    void Tune(double Hz,double Width)
    {
        const double R=FMath::Exp(-UE_DOUBLE_PI*Width/CalfRate);
        C=R*FMath::Cos(Turn*Hz/CalfRate);
        S=R*FMath::Sin(Turn*Hz/CalfRate);
        In=1.-R;
    }
    double Tick(double Drive)
    {
        const double Next=C*X-S*Y+In*Drive;
        Y=S*X+C*Y;
        X=Next;
        return X;
    }
};

struct FCalfSynth
{
    FCalfMode Chest,Throat,Mouth,Air;
    double Phase=0,Jitter=0,Breath=0;
    int32 Cycle=0;

    double Voice(int32 Kind,int32 I,double U,double Color,double Noise)
    {
        const bool Snort=Kind==1,Soft=Kind==2;
        const double Open=FMath::SmoothStep(.075,.32,U)*(1.-FMath::SmoothStep(.59,.93,U));
        if (!(I%32))
        {
            Chest.Tune(128.*Color,97.);
            Throat.Tune((Snort ? 350.+175.*Open : 223.+(Soft ? 42. : 138.)*Open)*Color,108.);
            Mouth.Tune((Snort ? 935. : 585.+208.*Open)*Color,198.);
            Air.Tune((Snort ? 2480. : 1730.+120.*Open)*Color,495.);
        }
        // A nasal onset opens into a broader call. Pitch and breath vary
        // independently, with alternate pulses weakening as the call trails off.
        Jitter+=.006*(Noise-Jitter);
        Breath+=.17*(Noise-Breath);
        const double Rise=FMath::SmoothStep(.02,.26,U),Fall=FMath::SmoothStep(.41,1.,U);
        const double Warble=FMath::Sin(Turn*(5.6*U+U*U*1.7)+Color*13.);
        const double Pitch=Soft ? 91.+13.*Rise-25.*Fall : 102.+49.*Rise-65.*Fall;
        Phase+=(Pitch+2.8*Warble+39.*Jitter)*Color/CalfRate;
        if (Phase>=1.) { Phase-=1.; ++Cycle; }
        const double Pulse=Phase<.37 ? FMath::Sin(UE_DOUBLE_PI*Phase/.37) :
            Phase<.52 ? -(.37/.15)*FMath::Sin(UE_DOUBLE_PI*(Phase-.37)/.15) : 0.;
        const double Glottal=Pulse*(1.+((Cycle&1) ? 1. : -1.)*(.04+.26*Fall));
        const double Flutter=1.+.21*FMath::Sin(Turn*(11.*U-5.*U*U));
        const double Drive=Snort ? (Noise+.65*Breath)*Flutter+Glottal*.24*Open :
            Glottal*(.92+.08*Warble)*(1.-Fall)+Breath*(.46+.76*Fall);
        const double Tone=Chest.Tick(Drive)*.94+Throat.Tick(Drive)*1.18+
            Mouth.Tick(Drive)*(Soft ? .42 : .75)+Air.Tick(Noise*(Snort ? .56 : .18)+Drive*.17);
        const double Attack=FMath::SmoothStep(0.,Snort ? .065 : .105,U);
        return Tone*Attack*(1.-FMath::SmoothStep(Snort ? .13 : .74,1.,U));
    }

    double Leash(int32 Kind,int32 I,double U,double Color,double Noise)
    {
        const bool Release=Kind==6,Soft=Kind==8,Chain=Kind==9,Strain=Kind==10;
        if (!(I%64))
        {
            Chest.Tune((Strain ? 138.+121.*U : Soft ? 178. : 315.)*Color,48.);
            Throat.Tune((Strain ? 427.+360.*U : Chain ? 1556. : 804.)*Color,Chain ? 32. : 99.);
            Mouth.Tune((Strain ? 910.+370.*U : Chain ? 3170. : 1910.)*Color,Chain ? 20. : 205.);
            Air.Tune(3380.*Color,1180.);
        }
        if (Strain)
        {
            const double Ridges=FMath::Pow(.5+.5*FMath::Cos(Turn*(9.*U+11.*U*U)),5.);
            const double Creak=Noise*(.13+Ridges)*FMath::Sin(UE_DOUBLE_PI*U);
            return Chest.Tick(Creak)*1.35+Throat.Tick(Creak)*.80+Mouth.Tick(Creak)*.21;
        }
        // A single mechanical latch, followed by slack running through its
        // ring, a muted fabric tug, a wood tap or short loose chain chatter.
        const double T=I/CalfRate;
        auto Hit=[T](double Delay,double Decay) { return T<Delay ? 0. : FMath::Exp((Delay-T)*Decay); };
        const double Click=Noise*(Hit(0.,245.)+.68*Hit(Release ? .026 : .046,315.));
        const double Material=Chain ? Hit(.081,240.)+.68*Hit(.107,220.)+.37*Hit(.163,186.) :
            Release ? 1.26*FMath::Sin(UE_DOUBLE_PI*U)*(1.-U) :
            Soft ? .42*FMath::Sin(UE_DOUBLE_PI*U) : .93*Hit(.105,120.);
        const double Body=Material*Noise;
        return Chest.Tick(Click+Body)*(Soft ? 2.4 : 1.5)+Throat.Tick(Click+.65*Body)+
            Mouth.Tick(Click+(Soft ? .04 : .52)*Body)*(Soft ? .16 : .53)+Air.Tick(Body)*(Release ? .22 : .031);
    }

    double Layer(int32 Kind,int32 I,double Noise)
    {
        if (!I)
        {
            Chest.Tune(Kind==0 ? 500. : Kind==1 ? 275. : 181.,143.);
            Throat.Tune(Kind==0 ? 1540. : Kind==1 ? 674. : 451.,274.);
            Air.Tune(Kind==0 ? 3320. : 1780.,840.);
        }
        const double T=I/CalfRate;
        const double Ribs=Kind==1 ? .76+.13*FMath::Cos(Turn*(24.*T+1.6*FMath::Sin(7.*T)))+
            .07*FMath::Sin(83.*T)+.10*FMath::Cos(42.*T+FMath::Sin(28.*T)) : 1.;
        return Ribs*(Chest.Tick(Noise)+Throat.Tick(Noise)*(Kind==2 ? .54 : .87)+
            Air.Tick(Noise)*(Kind==0 ? .43 : Kind==1 ? .19 : .105));
    }

    double Contact(int32 Kind,int32 I,double U,double Color,double Noise)
    {
        const bool Hoof=Kind==3,Clasp=Kind==4;
        if (I==0)
        {
            Chest.Tune((Hoof ? 98. : Clasp ? 693. : 327.)*Color,Hoof ? 26. : 85.);
            Throat.Tune((Hoof ? 323. : Clasp ? 1841. : 804.)*Color,Clasp ? 17. : 174.);
            Mouth.Tune((Hoof ? 778. : Clasp ? 3072. : 1590.)*Color,Clasp ? 25. : 280.);
            Air.Tune(3750.*Color,1710.);
        }
        const double T=I/CalfRate;
        if (Hoof || Clasp)
        {
            const double Gap=(Hoof ? .021 : .064)*Color;
            const double Hit=FMath::Exp(-330.*T)+(T<Gap ? 0. : .78*FMath::Exp(-265.*(T-Gap)));
            const double Drive=Hit*Noise;
            const double Scrape=Noise*FMath::Exp(-20.*T);
            // Weight lands before the split hoof settles. The low component
            // remains present even when the noise happens to cancel itself.
            const double Body=Hoof ? .11*FMath::Sin(Turn*Color*(73.*T+.79*(1.-FMath::Exp(-54.*T))))*
                FMath::Exp(-29.*T) : 0.;
            return Body+Chest.Tick(Drive)*(Hoof ? 3.2 : .41)+Throat.Tick(Drive)+Mouth.Tick(Drive)*.64+
                Air.Tick(Scrape)*(Hoof ? .027 : .024);
        }
        const double Grain=.72+.28*FMath::Sin(Turn*(23.*U-9.*U*U));
        const double Drag=Noise*Grain*FMath::Sin(UE_DOUBLE_PI*U);
        return Chest.Tick(Drag)+Throat.Tick(Drag)*.68+Mouth.Tick(Drag)*.34+Air.Tick(Drag)*.12;
    }
};

const TCHAR* const CalfNames[]={TEXT("moo"),TEXT("snort"),TEXT("murmur"),TEXT("hoof"),TEXT("buckle"),TEXT("rope"),
    TEXT("release"),TEXT("learn"),TEXT("kind"),TEXT("chain"),TEXT("strain"),TEXT("chew"),TEXT("refuse")};
const TCHAR* const CalfLayerNames[]={TEXT("draw"),TEXT("friction"),TEXT("breath")};
}

void FEdenMixer::PrepareCalf()
{
    constexpr int32 Events=FEdenAudio::CalfEventCount;
    const bool FromArchive=!Bank.ArchiveRoot.IsEmpty();
    if (!FromArchive)
    {
        constexpr double Seconds[]={1.45,.40,.79,.19,.24,.31,.32,.28,.30,.32,.46};
        constexpr int32 SynthEvents=UE_ARRAY_COUNT(Seconds);
        static_assert(SynthEvents==FEdenAudio::CalfChew);
        FRandomStream Noise(51043);
        TArray<float> Raw;
        for (int32 Kind=0;Kind<SynthEvents+3;++Kind)
        for (int32 V=0;V<(Kind<SynthEvents ? CalfVariants : 1);++V)
        {
            FCalfSynth Synth;
            const double Color=1.+(V-1)*.067;
            const int32 Count=FMath::RoundToInt((Kind<SynthEvents ? Seconds[Kind]/Color : 1.71)*CalfRate);
            Raw.SetNumUninitialized(Count,EAllowShrinking::No);
            float Peak=.00001f;
            for (int32 I=0;I<Count;++I)
            {
                const double U=double(I)/Count;
                const double N=Noise.FRandRange(-1.f,1.f);
                Raw[I]=float(Kind<3 ? Synth.Voice(Kind,I,U,Color,N) :
                    Kind<6 ? Synth.Contact(Kind,I,U,Color,N) :
                    Kind<SynthEvents ? Synth.Leash(Kind,I,U,Color,N) : Synth.Layer(Kind-SynthEvents,I,N));
                Peak=FMath::Max(Peak,FMath::Abs(Raw[I]));
            }
            auto& Clip=Kind<SynthEvents ? CalfClips[Kind][V] : Layers[Kind-SynthEvents];
            Clip.Channels=1;
            Clip.Samples.SetNumUninitialized(Count);
            for (int32 I=0;I<Count;++I) Clip.Samples[I]=int16(Raw[I]*(24500.f/Peak));
        }

        // Keep the original synthetic reactions if a dedicated recording is absent.
        // Copy before overrides so a slap sample never plays on food refusal.
        for (int32 V=0;V<CalfVariants;++V)
        {
            CalfClips[FEdenAudio::CalfChew][V]=CalfClips[2][V];
            CalfClips[FEdenAudio::CalfRefuse][V]=CalfClips[1][V];
        }
    }
    const FString Root=FromArchive ? Bank.ArchiveRoot/TEXT("CalfSounds") :
        FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("CalfSounds"));
    IPlatformFile& Files=FPlatformFileManager::Get().GetPlatformPhysical();
    if (!Files.DirectoryExists(*Root))
    {
        if (FromArchive) Bank.bIncomplete=true;
        return;
    }
    auto Read=[&](const FString& Name,FEdenClip& Clip)
    {
        const FString Path=Root/Name;
        if (!Files.FileExists(*Path)) return false;
        if (!FEdenAudioBank::LoadCalfWave(Path,Clip))
        {
            UE_LOG(LogTemp,Warning,TEXT("EDEN_CALF_WAV rejected=%s"),*Name);
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_WAV loaded=%s frames=%d"),*Name,Clip.Frames());
        return true;
    };
    static_assert(UE_ARRAY_COUNT(CalfNames)==Events && UE_ARRAY_COUNT(CalfLayerNames)==UE_ARRAY_COUNT(Layers));
    for (int32 Kind=0;Kind<Events;++Kind)
    {
        auto& Clips=CalfClips[Kind];
        if (Read(FString(CalfNames[Kind])+TEXT(".wav"),Clips[0]))
            for (int32 V=1;V<CalfVariants;++V) Clips[V]=Clips[0];
        for (int32 V=0;V<CalfVariants;++V)
            Read(FString::Printf(TEXT("%s_%d.wav"),CalfNames[Kind],V+1),Clips[V]);
    }
    for (int32 I=0;I<3;++I)
    {
        FEdenClip& Voice=LeadNames[I];
        if (Read(FString::Printf(TEXT("voice_%s.wav"),CalfNames[7+I]),Voice))
            Voice.Samples.InsertZeroed(0,FMath::RoundToInt(.10*CalfRate)*Voice.Channels);
    }
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(CalfLayerNames));++I)
        Read(FString(CalfLayerNames[I])+TEXT(".wav"),Layers[I]);
    if (FromArchive)
    {
        int32 Missing=0;
        for (const auto& Group:CalfClips)
            for (const auto& Clip:Group) Missing+=Clip.Samples.IsEmpty();
        for (const auto& Clip:Layers) Missing+=Clip.Samples.IsEmpty();
        for (const auto& Clip:LeadNames) Missing+=Clip.Samples.IsEmpty();
        Bank.bIncomplete|=Missing!=0;
        UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_ARCHIVE missing=%d synthetic=0"),Missing);
    }
}

double FEdenAudio::Calf(FVector Position,int32 Event)
{
    if (!Mix || bPaused || Event<0 || Event>=CalfEventCount || Clock<CalfCooldown[Event]) return 0.;
    constexpr float Gains[]={.46f,.40f,.38f,.28f,.34f,.41f,.25f,.37f,.33f,.36f,.25f,.34f,.37f};
    constexpr double Intervals[]={2.1,.38,.65,.095,.095,.095,.12,.17,.17,.17,.61,.45,.45};
    static_assert(UE_ARRAY_COUNT(Gains)==CalfEventCount && UE_ARRAY_COUNT(Intervals)==CalfEventCount);
    const int32 V=CalfPlayed[Event]%FEdenMixer::CalfVariants;
    if (Mix->CalfClips[Event][V].Samples.IsEmpty()) return 0.;
    float Gain=Gains[Event],Pan=0;
    const bool Vocal=Event<3 || Event==CalfChew || Event==CalfRefuse;
    // The chosen fastening sounds in the player's hand, even in a distant view.
    if (Event!=CalfPoint && (Event<7 || Event>9)) Spatialize(Position,Vocal ? 38.f : 26.f,Vocal ? 155.f : 95.f,Gain,Pan);
    if (Gain<.004f) return 0.;
    if (Vocal)
    {
        Interrupt(FEdenMixer::CalfVoice);
        Interrupt(FEdenMixer::CalfNear);
        if (Event!=0) CalfCooldown[0]=FMath::Max(CalfCooldown[0],Clock+Intervals[Event]);
    }
    CalfCooldown[Event]=Clock+Intervals[Event];
    if (!CalfPlayed[Event]) CalfFirst[Event]=Clock;
    ++CalfPlayed[Event];
    FEdenMixer::FCommand C{FEdenMixer::EOp::Shot};
    C.Owner=Vocal ? (CalfClose ? FEdenMixer::CalfNear : FEdenMixer::CalfVoice) : FEdenMixer::CalfEffect;
    C.Clip=&Mix->CalfClips[Event][V];
    C.Gains[0]=Gain*FMath::Sqrt(1.f-Pan);
    C.Gains[1]=Gain*FMath::Sqrt(1.f+Pan);
    Mix->Send(C);
    if (Event>=7 && Event<=9)
    {
        EndSpellGesture();
        Interrupt(FEdenMixer::SpellName);
        Interrupt(FEdenMixer::LeadVoice);
        const auto& Name=Mix->LeadNames[Event-7];
        if (!Name.Samples.IsEmpty())
        {
            FEdenMixer::FCommand Speech{FEdenMixer::EOp::Shot};
            Speech.Owner=FEdenMixer::LeadVoice;
            Speech.Clip=&Name;
            Speech.Gains[0]=Speech.Gains[1]=.59f;
            Mix->Send(Speech);
            if (bTrace) UE_LOG(LogTemp,Display,TEXT("EDEN_LEAD_NAME t=%.3f name=%s"),Clock,CalfNames[Event]);
        }
    }
    if (bTrace) UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_CUE t=%.3f name=%s variant=%d gain=%.3f pan=%.2f"),
        Clock,CalfNames[Event],V,Gain,Pan);
    return C.Clip->Frames()/CalfRate;
}

void FEdenAudio::CalfMotion(FVector Position,double DrawRate,double ReelSpeed,double Tension,bool Close,double Time)
{
    if (!Mix || bPaused) return;
    if (CalfClose && !Close) Interrupt(FEdenMixer::CalfNear);
    CalfClose=Close;
    if (Tension<.23) Straining=false;
    if (!Straining && Tension>.55)
    {
        Calf(Position,10);
        Straining=true;
    }
    const bool Active=Close || DrawRate>.01 || ReelSpeed>1.;
    if (!Active && !LayersActive) return;
    FEdenMixer::FCommand C{FEdenMixer::EOp::CalfLayers};
    if (Close)
    {
        // Airflow follows the derivative of the visible rib movement.
        const double Air=FMath::Cos(2.42*Time);
        C.Gains[2]=float(.012+FMath::Abs(Air)*(Air<0. ? .104 : .061));
        C.Gains[3]=1.f;
    }
    else if (Active)
    {
        C.Gains[0]=float(.095*FMath::SmoothStep(.01,1.30,DrawRate));
        C.Gains[1]=float(.145*FMath::SmoothStep(1.,520.,ReelSpeed));
    }
    Mix->Send(C);
    LayersActive=Active;
}

bool FEdenAudio::CalfAudioClean() const
{
    return Mix && !Mix->Dropped.Load() && !Mix->Limited.Load() && !Mix->VoiceClashes.Load();
}

bool FEdenAudio::CalfNearSilent() const
{
    return Mix && !Mix->NearActive.Load();
}

int32 FEdenAudio::CalfLayersSeen(bool Current) const
{
    if (!Mix) return 0;
    return Current ? Mix->LayerNow.Load() : Mix->LayerMask.Load();
}

const FEdenClip* FEdenAudio::CalfReference(int32 Event,double& When) const
{
    if (!Mix || !CalfPlays(Event)) return nullptr;
    When=CalfFirst[Event];
    return &Mix->CalfClips[Event][0];
}
