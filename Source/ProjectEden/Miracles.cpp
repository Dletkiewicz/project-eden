#include "Miracles.h"
#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "EdenCalf.h"
#include "WorshipCourt.h"
#include "CitadelModel.h"
#include "Dom/JsonObject.h"

bool FVillageSimulation::InitTemple(const FJsonObject& Root,AEdenIsland& Island)
{
    const TSharedPtr<FJsonObject>* Object=nullptr;
    if (!Root.TryGetObjectField(TEXT("miracles"),Object)) return false;
    const auto& Data=**Object;
    const int32 TownId=Data.GetIntegerField(TEXT("townId"));
    TempleTown=Towns.IndexOfByPredicate([TownId](const auto& T){return T.MapId==TownId;});
    if (TempleTown<0 || Towns[TempleTown].Belief.Owner!=TEXT("PLAYER_ONE")) return false;
    const double X=Data.GetNumberField(TEXT("x")),Y=Data.GetNumberField(TEXT("y"));
    Island.TempleCenter=TempleCenter=FIslandGrid::World(X,Y,Island.Grid.Ground(X,Y));
    if (!Island.bTriedCitadel)
    {
        Island.bTriedCitadel=true;
        if (!FParse::Param(FCommandLine::Get(),TEXT("EdenPlainTemple")))
            Island.Citadel=FCitadelModel::Load(Island,Data.GetNumberField(TEXT("yaw")));
        if (!Island.Citadel) UE_LOG(LogTemp,Display,TEXT("EDEN_CITADEL fallback"));
    }
    if (Island.Citadel)
    {
        WorshipCenter=Island.Citadel->Mounts[8];
        Magic.BowlHeight=155.;
    }
    else
    {
        WorshipCenter=WorshipGround::Center(TempleCenter);
        WorshipCenter.Z=100.*Island.Grid.Ground(X-WorshipGround::Offset*.01,Y);
    }
    const int32 Agora=Towns[TempleTown].Belief.AgoraItem;
    if (!Island.Items.IsValidIndex(Agora)) return false;
    const FBox& Bounds=Island.Items[Agora].Bounds;
    Magic.PoleBase=Bounds.GetCenter();
    Magic.PoleBase.Z=Bounds.Max.Z-60.;
    for (int32 I=0;I<2;++I)
    {
        const double Side=I==0 ? -1. : 1.;
        Magic.Symbols[I]=Island.Citadel ? Island.Citadel->Mounts[12+I]+FVector(0,0,246.) :
            WorshipCenter+WorshipGround::Direction(Side*72.)*WorshipGround::Radius+FVector(0,0,730.);
        Magic.Symbols[I+2]=Magic.PoleBase+FVector(-280.,Side*Bounds.GetExtent().Y*.79,55.);
    }
    if (Island.Citadel && Island.Citadel->HasSpells())
        Island.Citadel->PlaceSpells(Island.Items[Agora].Original,Magic);
    if (Island.Citadel && Island.Citadel->HasCasting())
        Magic.PourDuration=Island.Citadel->Cast.PourSeconds;
    Magic.MaxDancers=Data.GetIntegerField(TEXT("maxDancers"));
    Magic.Rate=Data.GetNumberField(TEXT("prayerRate"));
    Magic.Base=Data.GetNumberField(TEXT("manaBase"));
    Magic.Extra=Data.GetNumberField(TEXT("manaPerDancer"));
    Magic.LifeCost=Data.GetNumberField(TEXT("chantLifeRate"));
    Magic.HealCost=Data.GetNumberField(TEXT("healCost"));
    Magic.FoodCost=Data.GetNumberField(TEXT("foodCost"));
    // The base campaign uses one shared prefix and two different finishes.
    if (Data.GetIntegerField(TEXT("spellGesture"))!=1 || Data.GetIntegerField(TEXT("foodGesture"))!=3 ||
        Data.GetIntegerField(TEXT("healGesture"))!=13) return false;
    Magic.GestureTimeout=Data.GetNumberField(TEXT("selectionTimeout"));
    if (Magic.GestureTimeout<=0.) return false;
    Magic.Radius=Data.GetNumberField(TEXT("healRadius"))*100.;
    Magic.Healing=Data.GetNumberField(TEXT("healAmount"))*Data.GetNumberField(TEXT("healVillagerMultiplier"));
    Magic.FirstDrop=Data.GetIntegerField(TEXT("foodAmount"));
    Magic.NextDrop=Data.GetIntegerField(TEXT("foodLater"));
    Magic.StockUnit=Data.GetIntegerField(TEXT("stockUnit"));
    const int32 Price=Data.GetIntegerField(TEXT("foodManaPerUnit"));
    if (Price<=0 || Magic.StockUnit!=1 || Magic.FirstDrop<=0 || Magic.NextDrop<=0) return false;
    // CGW 203 reports about 710 for a base horn. Fit complete doses to that estimate.
    // The meaning of +84 is unconfirmed, so don't manufacture a yield from the price.
    constexpr int32 EstimatedYield=710;
    const int32 Later=FMath::RoundToInt32(double(EstimatedYield-Magic.FirstDrop)/Magic.NextDrop);
    Magic.FoodUnits=Magic.FirstDrop+Later*Magic.NextDrop;
    return Magic.MaxDancers>0 && Magic.Rate>0 && Magic.Radius>0 && Magic.Healing>0 &&
        Magic.HealCost>0 && Magic.FoodUnits>Magic.FirstDrop &&
        Magic.Base>=FMath::Max(Magic.HealCost,Magic.FoodCost) && Magic.Extra>=0;
}

void FVillageSimulation::TickPrayerPower(double Dt)
{
    auto& M=Magic;
    if (!Praying) return;
    const double Capacity=M.Capacity(Praying)-M.Reserved();
    const double Effort=M.Rate*Dt/Step;
    for (auto& P:People)
        if (P.bPraying) P.Health=FMath::Max(0.f,P.Health-float(Effort*M.LifeCost));
    if (M.Mana>=Capacity) return;
    // The part directed at the chosen icon has priority. Keep one refundable balance.
    const double Production=Praying*Effort;
    const double Direct=M.OpenHorn() ? 0. : FMath::Clamp(M.Cost()-M.Mana,0.,Production);
    M.Mana+=Direct;
    const double Efficiency=FMath::Max(.2,.5*(1.-M.Mana/Capacity));
    M.Mana=FMath::Min(Capacity,M.Mana+(Production-Direct)*Efficiency);
}

bool FVillageSimulation::WorshipVisible(FVector Eye,FVector Point) const
{
    const FVector D=Point-Eye;
    const double Distance=D.Size();
    if (Distance>28000. || Distance<1.) return false;
    const FVector Spire=TempleCenter+FVector(0,0,1200);
    const FVector Extent(1060,1060,1200);
    if (FMath::LineBoxIntersection(FBox(Spire-Extent,Spire+Extent),Eye,Point,D)) return false;
    for (double K=300./Distance;K<.99;K+=300./Distance)
    {
        const FVector Probe=Eye+D*K;
        if (Nav.Ground(Probe)>Probe.Z) return false;
    }
    return true;
}

void FVillageSimulation::SelectMiracle(EMiracle Choice)
{
    if (Choice!=EMiracle::None) NoticeEnd=Time;
    Magic.Mana+=Magic.Reserved();
    Magic.Flowing=false;
    Magic.Units=0;
    Magic.PourTime=0;
    Magic.Selected=Choice;
    Magic.ChargePhase=0.;
    Magic.StoredAtPick=Magic.Aiming();
    Magic.Dragging=false;
}

// Both casters use the same area, exclusions, capacity and spill rules.
int32 FVillageSimulation::ApplyHealing(FVector Position,FEdenCalf* CalfTarget)
{
    int32 Healed=0;
    for (auto& P:People)
    {
        if (!P.bAlive || P.bHeld || P.Health>=1.f ||
            FVector::Dist(P.Position,Position)>Magic.Radius+30.*P.Height) continue;
        P.Health=FMath::Min(1.f,P.Health+float(Magic.Healing));
        ++Healed;
    }
    if (CalfTarget && CalfTarget->Damage>0 && FVector::Dist(CalfTarget->Feet,Position)<=Magic.Radius+90.)
    {
        CalfTarget->Damage=0;
        ++Healed;
    }
    return Healed;
}

bool FVillageSimulation::CastMiracle(FVector Position,int32 Storage,FEdenCalf* CalfTarget)
{
    auto& M=Magic;
    if (!M.Aiming()) return false;
    if (M.Selected==EMiracle::Food) return PourFood(Position,Storage,0.);
    if (M.Selected==EMiracle::Heal)
    {
        const int32 Healed=ApplyHealing(Position,CalfTarget);
        if (!Healed)
        {
            Report(TEXT("Wskaż rannego mieszkańca lub chowańca"));
            return false;
        }
        Report(Healed==1 ? TEXT("Przywrócono pełne zdrowie") :
            FString::Printf(TEXT("Liczba uzdrowionych w kręgu  ·  %d"),Healed));
    }
    Observe(EBeliefEvent::Spell,Position,1);
    M.Mana-=M.Cost();
    M.Origin=Position;
    M.CastAt=Time;
    M.Effect=M.Selected;
    M.Selected=EMiracle::None;
    return true;
}

void FVillageSimulation::DeliverMiracleFood(FVector Position,int32 Storage,int32 Amount)
{
    const bool Store=Towns.IsValidIndex(Storage);
    const int32 Accepted=Store ? PutStock(Storage,EVillageResource::Food,Amount) : 0;
    if (Accepted<Amount)
        Supply.AddPile(Store ? Towns[Storage].Docks[0] : Position,EVillageResource::Food,Amount-Accepted);
}

// Keep the dose clock across releases. Moving the cursor changes the next landing,
// never the location or amount of a dose that has already been accepted.
bool FVillageSimulation::PourFood(FVector Position,int32 Storage,double Seconds)
{
    auto& M=Magic;
    if (M.Selected!=EMiracle::Food || !M.Aiming()) return false;
    if (Towns.IsValidIndex(Storage)) Position=Towns[Storage].Store;
    else
    {
        Storage=INDEX_NONE;
        if (IsWorshipSite(Position) && FVector::Dist2D(Position,WorshipCenter)<410.)
            Position=WorshipCenter+FVector(-564,0,0);
        FVector Land;
        if (!Nav.Project(Position,Land,180.f))
        {
            if (!M.Flowing) Report(TEXT("Wskaż spichlerz lub wolne miejsce na lądzie"));
            M.Flowing=false;
            return false;
        }
        Position=Land;
    }
    const bool Opening=!M.OpenHorn();
    if (Opening)
    {
        NoticeEnd=Time;
        M.Mana-=M.FoodCost;
        M.CastAt=Time+Accumulator;
        M.Effect=EMiracle::Food;
        Observe(EBeliefEvent::Spell,Position,1);
    }
    M.Origin=Position;
    M.Delivery=Storage;
    if (!M.Flowing) M.StreamSince=Time+Accumulator;
    M.Flowing=true;
    M.PourTime=FMath::Min(M.PourDuration,M.PourTime+FMath::Max(0.,Seconds));
    const int32 Amount=M.FoodAt(M.PourTime)-M.Units;
    if (Amount<=0) return true;
    DeliverMiracleFood(Position,Storage,Amount);
    M.LastGrain=Time+Accumulator;
    M.Units+=Amount;
    if (M.Units==M.FoodUnits)
    {
        M.Selected=EMiracle::None;
        M.Flowing=false;
        Report(TEXT("Róg obfitości jest pusty"));
    }
    return true;
}
