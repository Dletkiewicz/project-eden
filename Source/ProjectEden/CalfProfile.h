#pragma once
#include "CoreMinimal.h"

// Sample the same section in the baseline and the new game. No disk I/O or
// sorting in the timed region. The caller supplies simulation time, not FPS.
struct FCalfProfile
{
    TArray<double> Tick,Decisions;
    double Begin=0.,DecisionStart=0.;
    bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("EdenProfile"));
    void Start() { if (Enabled) Begin=FPlatformTime::Seconds(); }
    void StartAI() { if (Enabled) DecisionStart=FPlatformTime::Seconds(); }
    void StopAI() { if (Enabled) Decisions.Add((FPlatformTime::Seconds()-DecisionStart)*1.e6); }
    void Finish(double Now,int32 Bytes,int32 People,int32 Props)
    {
        if (!Enabled) return;
        Tick.Add((FPlatformTime::Seconds()-Begin)*1.e6);
        if (Now<20.) return;
        Enabled=false;
        for (auto* A:{&Decisions,&Tick})
        {
            if (A->IsEmpty()) continue;
            A->Sort();
            auto Q=[&](double P){return (*A)[FMath::RoundToInt((A->Num()-1)*P)];};
            UE_LOG(LogTemp,Display,TEXT("EDEN_PROFILE scope=%s n=%d p50_us=%.3f p95_us=%.3f p99_us=%.3f inline_bytes=%d people=%d props=%d"),
                A==&Tick ? TEXT("TickCalf") : TEXT("AI"),A->Num(),Q(.5),Q(.95),Q(.99),Bytes,People,Props);
        }
    }
};
