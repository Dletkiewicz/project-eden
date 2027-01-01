#pragma once
#include "CoreMinimal.h"

// Outcomes describe observable changes. No input carries the player's intent.
enum class ECalfBenefit : uint8 { StoredFood, StoredWood, Worship, LooseFood, Villager, Creature, Count };
enum class ECalfMeans : uint8 { Carry, Cornucopia, Healing, Count };
enum class ECalfTeacher : uint8 { Player, Worker, Count };

struct FCalfWitness
{
    struct FFact
    {
        double Value=-1.,Need=0.;
        int32 Subject=INDEX_NONE;
    };
    FFact Facts[int32(ECalfBenefit::Count)]{};
    void See(ECalfBenefit What,double Value,double Need,int32 Subject=INDEX_NONE)
    {
        Facts[int32(What)]={Value,FMath::Clamp(Need,0.,1.),Subject};
    }
};

struct FCalfMentor
{
    // Help and Display are competing explanations, with a prior for uncertainty.
    // Other workers teach methods but cannot express the player's preferences.
    struct FView
    {
        double Help=0.,Display=0.,Approval=0.,Carried=0.,Cast=0.,Workers=0.;
        double Purpose() const { return (Help-Display*.25)/(.65+Help+Display); }
    };
    struct FSkill
    {
        int32 Recognized=0,Attempts=0,Effective=0;
        double Efficacy() const { return (Effective+2.)/(Attempts+3.); }
    };
    FView Views[int32(ECalfBenefit::Count)]{};
    FSkill Methods[int32(ECalfMeans::Count)]{};
    bool Frozen=false;

    uint64 NextEvent() { return ++Sequence; }
    bool Watch(uint64 Id,ECalfTeacher Who,ECalfMeans Method,const FCalfWitness& Before,
        const FCalfWitness& After,bool Attentive);
    void Practice(ECalfMeans Method,bool Success);
    void Rate(ECalfBenefit Benefit,bool Reward,double Strength=1.);
    void RateDelivery(bool Food,bool Reward,double Strength=1.);
    double DeliveryBias(bool Food,double Need) const;
    double CastPriority(ECalfBenefit Benefit,double Need,double Affinity,bool Imitate) const;
    bool KnowsUse(ECalfBenefit Benefit) const { return Views[int32(Benefit)].Cast>0.; }
    FString Describe() const;
    bool Stream(FArchive& Ar);

private:
    // Transaction IDs deduplicate active deliveries, not saved callbacks.
    uint64 Sequence=0,LastEvent[int32(ECalfTeacher::Count)]{};
};

bool CheckCalfMentor();
bool CheckCalfLeashIntent();
bool CheckCalfMentorWorld(struct FEdenCalf& C,struct FVillageSimulation& S,const class AEdenIsland& Island);
