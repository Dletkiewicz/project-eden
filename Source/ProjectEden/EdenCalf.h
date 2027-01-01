#pragma once
#include "CoreMinimal.h"
#include "CalfLearning.h"
#include "CalfMind.h"
#include "CalfExperience.h"
#include "CalfMemory.h"
#include "CalfObjects.h"
#include "CalfExperiment.h"
#include "CalfGrasp.h"
#include "CalfProfile.h"
#include "CalfPlanner.h"
#include "CalfPerception.h"

struct FCalfFixture
{
    FVector Eye,Target;
    FVector2D Pixel;
    FVector Feet;
    int32 Item;
};

struct FEdenCalf
{
    enum class EInput : uint8 { Idle, Feed, Order, Reel };
    EInput Input=EInput::Idle;
    TSharedPtr<class FCalfVisual> Art;
    TSharedPtr<class FCalfLead> Lead;
    FVector Feet=FVector::ZeroVector, Home=FVector::ZeroVector;
    FVector Target=FVector::ZeroVector, Knot=FVector::ZeroVector;
    double Yaw=132, Phase=0, Walk=0, Look=0, Mood=0, Touch=0, Switch=0;
    double Time=0, NextIdle=9, NextMoo=1.6, VoiceEnd=0, VoiceDuration=1;
    // Cow, base campaign. See Tools/creature_research.py for disk offsets.
    static constexpr double HungerThreshold=.4f,TiredThreshold=.4f;
    static constexpr double InitialSize=.22f,EnergyPerTurn=.0001162f,ExhaustionPerTurn=.00004f;
    static constexpr double LowEnergy=.2f,RestPerTurn=.0025f,Digest=1200.,GrowthMinutes=200.;
    static constexpr int32 AgeSeconds=3600;
    double Hunger=0., Grain=.0, MealTime=-100, Bond=0;
    double BodySize=InitialSize,BodyLag=0.;
    int64 BodyTurns=0;
    bool Resting=false;
    FCalfLessons Lessons;
    FCalfMind Mind;
    FCalfExperience Experience;
    FCalfMemory Memory;
    FCalfObjects Objects;
    FCalfExperiment Experiment;
    FCalfGrasp Grasp;
    FCalfProfile Profile;
    FCalfPlanner Planner;
    FCalfPerception Perception;
    enum class EContactSubject : uint8 { None, Object, Meal, Spell, Activity };
    EContactSubject Feedback=EContactSubject::None;
    FCalfDecision Meal,Spell,Activity;
    bool Rated=false;
    double DebugSpeed=1.;
    bool DebugPaused=false,bSoak=false;
    double NextSave=0.;
    FTransform ChestPose=FTransform::Identity;
    void AdvanceBody(double Seconds,bool Moving,bool Busy);
    void EatGrain(int32 Units);
    static constexpr double Scale=1.22;
    double Effort=0, Lean=0, Speed=0, Recoil=0, Tension=0, Fatigue=0, LookPitch=0, HalfStride=178.;
    double RestLength=0, ReelSpeed=0;
    int32 LeadHover=-1;
    bool OnLine=false;
    TArray<FCalfFixture> Fixtures;
    int32 Eaten=0;
    bool Close=false, Leaving=false, Released=false, Pettable=false, PendingMeal=false;
    double FaceYaw=0, StartYaw=0, Damage=0, Appraisal=0, Blend=0, NextTouch=0, LastTouch=-10;
    double PetStart=0, SweepStart=0, SweepX=0, SweepY=0;
    double FeedbackEnd=0, PetProgress=0;
    bool Praised=false;
    int32 SweepSamples=0, PetSamples=0;
    void ResetTouch();
    FVector2D PetOrigin=FVector2D::ZeroVector, Furthest=FVector2D::ZeroVector;
    FTransform ReturnView=FTransform::Identity, FaceView=FTransform::Identity;
    bool Drawing=false, BlockDrawing=false, StrokePending=false;
    FVector2D MotionOrigin=FVector2D::ZeroVector;
    double DrawRate=0, LastMotion=-10, DrawAfter=0, ShakeY=0;
    double SpellUntil=0.;
    int32 Signs=0;
    TArray<double> StrokeTimes;
    void ClearGesture(bool ResetShake=true);
    int32 SampleGesture(FVector2D Pixel,double Height,double Seconds);
    TArray<FVector> Path;
    int32 Waypoint=0, Mode=0, Anchor=-1, LastItem=-1, TargetItem=-1;
    bool Attached=false, Hovered=false;
    FVector OrderMark=FVector::ZeroVector;
    TArray<FVector2D> MagicStroke;
    double MagicStamp=-10., OrderStamp=-10.;
    double Selecting=0, ShowHint=0, LastOrder=-1, PressTime=0, Length=0, HoverTime=0;
    double ShakeStart=0, ShakeX=0;
    int32 ShakeDirection=0, Reversals=0;
    FVector2D Down=FVector2D::ZeroVector, LastClick=FVector2D::ZeroVector;
    TArray<FVector2D> Stroke;
    void Cancel();
    bool Shake(FVector2D Pixel,double Height);
    bool Holding() const { return Attached && Anchor<0; }
    FVector Nose() const { return Feet+FRotator(0,Yaw,0).RotateVector(FVector(185,0,397)*Scale); }
    static const TArray<FVector2D>& Symbol(int32 Index);
    static int32 Recognize(const TArray<FVector2D>& Points,double Height,bool Spells=false);
    static const TCHAR* Name(int32 Index);
};
