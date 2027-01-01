#pragma once
#include "CoreMinimal.h"

enum class EMiracle : uint8 { None, Heal, Food };

struct FTempleMagic
{
    int32 MaxDancers=0,FirstDrop=0,NextDrop=0,StockUnit=0,FoodUnits=0;
    double Rate=0,Base=0,Extra=0,LifeCost=0,HealCost=0,FoodCost=0,Radius=0,Healing=0;
    double Mana=0,CastAt=-100,BowlHeight=295.;
    double ChargePhase=0.,GestureTimeout=30.;
    // Cosmetic release only. The actual spell and its reservation end at once.
    EMiracle Dismissed=EMiracle::None;
    double DismissAge=1.,DismissScale=0.;
    bool Dismissing() const { return Selected==EMiracle::None && DismissAge<1.; }
    bool StoredAtPick=false;
    // The full icon price is debited once. The horn keeps the unused part.
    double PourDuration=4.,PourTime=0,LastGrain=-100,StreamSince=-100;
    FVector LastSpout=FVector::ZeroVector;
    bool Flowing=false;
    FVector Spout=FVector::ZeroVector;
    EMiracle Selected=EMiracle::None,Effect=EMiracle::None;
    FVector Aim=FVector::ZeroVector,Origin=FVector::ZeroVector;
    int32 Delivery=INDEX_NONE,Units=0;
    bool Dragging=false,ConsumeRelease=false,Collapsed=true,TotemHover=false;
    FVector Symbols[4]={},PoleBase=FVector::ZeroVector;
    int32 Hot=INDEX_NONE,Source=INDEX_NONE;
    FVector TotemHead(int32 Percent) const { return PoleBase+FVector(0,0,145.+Percent*7.5); }
    double StartY=0;
    int32 StartTarget=0;

    double Capacity(int32 Count) const { return Base+Count*Extra; }
    double Cost() const { return Selected==EMiracle::Heal ? HealCost : Selected==EMiracle::Food ? FoodCost : 0.; }
    bool OpenHorn() const { return Selected==EMiracle::Food && Units>0 && Units<FoodUnits; }
    double Remaining() const { return OpenHorn() ? 1.-double(Units)/FoodUnits : 1.; }
    double Reserved() const { return OpenHorn() ? FoodCost*Remaining() : 0.; }
    bool Pouring() const { return Flowing && OpenHorn(); }
    bool Aiming() const { return Selected!=EMiracle::None && (OpenHorn() || Mana>=Cost()); }
    bool Charging(int32 Praying) const { return Praying>0 && Selected!=EMiracle::None && !Aiming(); }
    double ChargeHz() const
    {
        const double Level=Cost()>0. ? FMath::Clamp(Mana/Cost(),0.,1.) : 0.;
        return FMath::Lerp(.75,3.,Level*Level);
    }
    void AdvanceChargePulse(double Seconds,int32 Praying)
    {
        // Integrate the current rate. Multiplying elapsed time by a changing
        // rate would jump through the pulse whenever a prayer tick lands.
        if (Charging(Praying)) ChargePhase=FMath::Frac(ChargePhase+Seconds*ChargeHz());
        else if (StoredAtPick && Aiming() && !OpenHorn())
            ChargePhase=FMath::Min(1.,ChargePhase+Seconds*ChargeHz());
        else ChargePhase=0.;
    }
    int32 FoodAt(double HeldSeconds) const
    {
        const int32 Drops=FMath::DivideAndRoundUp(FoodUnits-FirstDrop,NextDrop);
        const int32 Landed=FMath::FloorToInt32(FMath::Clamp(HeldSeconds/PourDuration,0.,1.)*Drops+1.e-5);
        return FMath::Min(FoodUnits,FirstDrop+Landed*NextDrop);
    }
};

namespace TemplePanel
{
    enum ECommand { None, Focus, Less, More, Heal, Food, Cancel, Fold, Background };
    constexpr float Width=284,Top=18,Margin=20;
    inline int32 Hit(FVector2D Pixel,double W,bool Collapsed)
    {
        const double X=Pixel.X-(W-Width-Margin),Y=Pixel.Y-Top;
        if (Collapsed || X<0 || X>Width || Y<0 || Y>167) return None;
        if (Y<38) return X>=Width-38 ? Fold : Focus;
        if (Y<75 && X>=188) return X<233 ? Less : More;
        if (Y>=93 && Y<138) return X<Width*.5 ? Heal : Food;
        return Background;
    }
}
