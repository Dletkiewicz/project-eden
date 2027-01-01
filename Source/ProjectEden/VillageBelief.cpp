#include "VillageSimulation.h"
#include "EdenCamera.h"
#include "EdenIsland.h"
#include "EdenCalf.h"
#include "Dom/JsonObject.h"

FString FVillageBelief::Display(const TCHAR* Player) const
{
    const FString* Value=Values.Find(Player);
    if (FCString::Strcmp(Player,TEXT("PLAYER_ONE"))==0 && !Owner.IsEmpty())
    {
        // Land 1 starts each player slot at zero with a cap of ten. Keep
        // missing script declarations distinct from explicit zeroes in Values.
        const FString* Cap=Limits.Find(Player);
        const double Amount=Value ? FCString::Atod(**Value) : 0.;
        const double Ceiling=Cap ? FCString::Atod(**Cap) : 10.;
        return FString::Printf(TEXT("%.3f / %g"),Amount,Ceiling).Replace(TEXT("."),TEXT(","));
    }
    return Value ? Value->Replace(TEXT("."),TEXT(",")) : TEXT("—");
}

bool FVillageSimulation::InitBelief(const FJsonObject& Root,const AEdenIsland& Island)
{
    // Older census files do not have this optional extension.
    if (!Root.HasField(TEXT("beliefTowns"))) return true;
    const TArray<TSharedPtr<FJsonValue>>* Records=nullptr;
    const TSharedPtr<FJsonObject>* Ranges=nullptr;
    if (!Root.TryGetArrayField(TEXT("beliefTowns"),Records) ||
        !Root.TryGetObjectField(TEXT("reactionRanges"),Ranges)) return false;
    const TCHAR* Keys[]={TEXT("food"),TEXT("wood"),TEXT("pickup"),TEXT("store"),TEXT("drop"),
        TEXT("spell"),TEXT("creature")};
    static_assert(UE_ARRAY_COUNT(Keys)==int32(EBeliefEvent::Count));
    for (int32 I=0;I<int32(EBeliefEvent::Count);++I)
    {
        // Compatibility with 0.14 censuses, which did not export these rows.
        if (!(*Ranges)->HasField(Keys[I]) && (I==int32(EBeliefEvent::Spell) || I==int32(EBeliefEvent::Creature)))
        {
            ReactionMetres[I]=I==int32(EBeliefEvent::Spell) ? 60. : 55.;
            continue;
        }
        if (!(*Ranges)->TryGetNumberField(Keys[I],ReactionMetres[I]) ||
            !FMath::IsFinite(ReactionMetres[I]) || ReactionMetres[I]<=0) return false;
    }

    for (const auto& Value:*Records)
    {
        const auto& Row=*Value->AsObject();
        const int32 MapId=Row.GetIntegerField(TEXT("id"));
        auto* Town=Towns.FindByPredicate([MapId](const FVillageTown& T){return T.MapId==MapId;});
        if (!Town) continue; // An inactive settlement stays in the source census.
        auto& B=Town->Belief;
        if (!B.Owner.IsEmpty() || !Row.TryGetStringField(TEXT("owner"),B.Owner) ||
            !Row.TryGetStringField(TEXT("tribe"),B.Tribe)) return false;
        for (const auto& Entry:Row.GetArrayField(TEXT("entries")))
        {
            const auto& E=*Entry->AsObject();
            const FString Kind=E.GetStringField(TEXT("kind"));
            if (Kind!=TEXT("belief") && Kind!=TEXT("cap")) return false;
            auto& Target=Kind==TEXT("cap") ? B.Limits : B.Values;
            Target.Add(E.GetStringField(TEXT("player")),E.GetStringField(TEXT("value")));
        }
        double X,Y;
        if (!Row.TryGetNumberField(TEXT("centreX"),X) || !Row.TryGetNumberField(TEXT("centreY"),Y)) continue;
        const FVector Centre=FIslandGrid::World(X,Y,0);
        B.AgoraItem=Island.Items.IndexOfByPredicate([&](const FSceneItem& Item)
        {
            return Item.ModelName.EndsWith(TEXT("_VILLAGECENTRE")) &&
                FVector::Dist2D(Centre,Item.Original.GetLocation())<5.;
        });
        if (B.AgoraItem<0)
        {
            UE_LOG(LogTemp,Error,TEXT("EDEN_BELIEF missing agora for map id %d"),MapId);
            return false;
        }
    }
    return !Towns.ContainsByPredicate([](const FVillageTown& T){return T.Belief.Owner.IsEmpty();});
}

void FVillageSimulation::FocusAgora(int32 Town)
{
    if (AgoraHover==Town) return;
    AgoraHover=Town;
    AgoraSince=Time+Accumulator;
}

bool FVillageSimulation::ShowBelief() const
{
    // Base campaign help, InfoScript2 lines 2858 and 6938. Menu time is excluded.
    return Towns.IsValidIndex(AgoraHover) && Time+Accumulator-AgoraSince>=2.0;
}

void AEdenCamera::TraceAgora(bool Blocked)
{
    if (!Village) return;
    auto& S=*Village;
    int32 Found=INDEX_NONE;
    if (!Blocked && Held<0 && S.Held<0 && !S.Supply.Busy() &&
        S.Supply.HoverKind==EVillageResource::None && !(Calf && (Calf->Hovered || Calf->Close)))
    {
        const FVector Eye=GetActorLocation();
        for (int32 K=0;K<S.Towns.Num();++K)
        {
            const int32 Index=S.Towns[K].Belief.AgoraItem;
            if (!Island->Items.IsValidIndex(Index)) continue;
            const FBox& Bounds=Island->Items[Index].Bounds;
            // The hand stops at the building's physics box, before the actual surface.
            // Keep the depth of a closer villager or portable object, otherwise trace
            // through the entire box, as for attaching the leash.
            double Depth=(S.Hover>=0 || Hover>=0) ? FVector::Distance(Contact,Eye)
                : FVector::Distance(Bounds.GetCenter(),Eye)+Bounds.GetExtent().Size();
            if (!FMath::LineBoxIntersection(Bounds,Eye,Eye+Ray*Depth,Ray*Depth)) continue;
            const int32 Hit=Island->TraceScenery(Eye,Ray,Depth);
            if (Hit!=Index) continue;
            Found=K;
            const int32 TerrainSteps=FMath::Clamp(FMath::CeilToInt(Depth/120.),1,1500);
            for (int32 I=1;I<=TerrainSteps;++I)
            {
                const FVector P=Eye+Ray*(Depth*I/TerrainSteps);
                if (P.Z+3.<S.Nav.Ground(P)) { Found=INDEX_NONE; break; }
            }
            break;
        }
    }
    S.FocusAgora(Found);
}

void FVillageSimulation::Observe(EBeliefEvent Event,FVector Origin,int32 Units,int32 Subject)
{
    if (Event==EBeliefEvent::Count) return;
    const double Range=ReactionMetres[int32(Event)];
    if (Range<=0) return;
    // A planar census at the instant of the event, not an award or a visibility test.
    for (auto& T:Towns) T.Observation={Event,0,Units,Range};
    const double RadiusSq=FMath::Square(Range*100.);
    for (const FVillager& P:People)
        if (P.bAlive && !P.bHeld && P.Id!=Subject && Towns.IsValidIndex(P.Town) &&
            FVector::DistSquared2D(P.Position,Origin)<=RadiusSq)
            ++Towns[P.Town].Observation.InRange;
}
