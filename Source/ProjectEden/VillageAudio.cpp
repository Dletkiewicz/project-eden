#include "EdenAudio.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"

// Follow the displayed foot and tool phase, not the fixed-step tick count.
// Losing sight of an action or accelerating the calendar never builds a backlog.
void FEdenAudio::Residents(const AEdenIsland& Island,const FVillageSimulation& V)
{
    using State=EVillageState;
    using Task=EVillageTask;
    const double Now=V.Time+V.Accumulator;
    const bool Skip=PriorSim<0 || Now<PriorSim || Now-PriorSim>.26;
    PriorSim=Now;
    Phases.SetNum(V.People.Num());
    if (Distance>395 || Skip)
    {
        for (auto& Phase:Phases) Phase.State=255;
        return;
    }
    const auto& Grid=Island.Grid;
    const FVillager* Walker=nullptr;
    Cue Surface=Cue::Grass;
    double Closest=FMath::Square(1600.);
    for (const auto& P:V.People)
    {
        auto& A=Phases[P.Id];
        if (!P.bAlive || P.bHeld || FVector::DistSquared2D(P.Position,Center)>FMath::Square(12400.))
        {
            if (A.State==uint8(State::Working)) Interrupt(P.Id);
            A.State=255;
            continue;
        }
        const bool Continuing=A.State==uint8(P.State) && A.Task==uint8(P.Task) && A.Started==P.Started;
        if (A.State!=255 && !Continuing)
        {
            if (A.State==uint8(State::Putdown) && !P.Amount)
                Play(A.bWood ? Cue::Wood : Cue::Food,P.Position);
            if (A.State==uint8(State::Pickup) && P.Amount && P.Cargo==EVillageResource::Wood)
                Play(Cue::Fell,P.Position);
            if (A.State==uint8(State::Working) && P.State!=State::Pickup) Interrupt(P.Id);
        }
        if (P.State==State::Moving && Distance<53)
        {
            const double Travel=P.Travel-(1.-V.Alpha())*FVector::Dist2D(P.Previous,P.Position);
            const double Stride=P.Height*(P.Life==EVillageLife::Child ? 85. : 120.);
            const int32 Foot=FMath::FloorToInt(2.*(Travel/Stride+P.Phase));
            const double D=FVector::DistSquared(P.Position,Center);
            if (Continuing && Foot>A.Foot && P.Speed>5 && D<Closest)
            {
                const auto XY=Grid.SourceXY(P.Position);
                const int32 X=FMath::Clamp(FMath::RoundToInt((XY.X-Grid.Left)/Grid.Step),0,Grid.Width-1);
                const int32 Y=FMath::Clamp(FMath::RoundToInt((XY.Y-Grid.Top)/Grid.Step),0,Grid.Height-1);
                const FColor L=Grid.Layers[Grid.Index(X,Y)];
                if (FMath::Max(L.R,L.A)>=FMath::Max(L.G,L.B))
                {
                    Walker=&P;
                    Closest=D;
                    Surface=L.R>=L.A ? Cue::Grass : Cue::Gravel;
                }
            }
            A.Foot=Foot;
        }
        if (P.State==State::Working)
        {
            const double T=Now*(.93+.14*P.Phase)+P.Phase*2.*PI;
            if (P.Task==Task::Chop || P.Task==Task::Harvest)
            {
                const bool Chop=P.Task==Task::Chop;
                const int32 Stroke=FMath::FloorToInt((Chop ? 5.25*T : 4.5*T-PI*.5)/(2.*PI));
                if (Continuing && Stroke>A.Stroke) Play(Chop ? Cue::Chop : Cue::Dig,P.Position,1,P.Id);
                A.Stroke=Stroke;
            }
            if (!Continuing && A.State!=255 && P.Task==Task::Fish) Play(Cue::Cast,P.Position,1,P.Id);
        }
        A.Task=uint8(P.Task);
        A.State=uint8(P.State);
        A.Started=P.Started;
        A.bWood=P.Cargo==EVillageResource::Wood;
    }
    if (Walker) Play(Surface,Walker->Position,1,Walker->Id);
}
