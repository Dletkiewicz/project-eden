#include "EdenCamera.h"
#include "EdenCalf.h"
#include "CalfVisual.h"
#include "CalfLead.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"

namespace CalfMotion
{
constexpr double RunSpeed=720.;

struct FStep
{
    double Distance;
    double Yaw;
};

// Limit velocity to one that can stop at the destination. Do not come to a
// full stop at every intermediate grid waypoint.
static FStep Plan(FEdenCalf& C,double Seconds,FVector Delta,bool Final)
{
    const double Distance=Delta.Size2D();
    const double Heading=Distance>.01 ? Delta.Rotation().Yaw : C.Yaw;
    const double Turn=FMath::Abs(FMath::FindDeltaAngleDegrees(C.Yaw,Heading));
    const double Forward=1.-FMath::SmoothStep(20.,100.,Turn);
    const double Load=C.Objects.Holding() ? FMath::Clamp(C.Objects.Held.Radius/450.,.055,.23) : 0.;
    const double Energy=1.-.24*C.Fatigue-.22*FMath::SmoothStep(.65,1.,C.Hunger);
    const double Cruise=FMath::Min(825.,RunSpeed*(1.-C.Mood*.15)*Energy*(1.-Load));
    C.Speed=FMath::Min(C.Speed+Seconds*Cruise*10.,Cruise*Forward);
    if (Final) C.Speed=FMath::Min(C.Speed,FMath::Sqrt(18.*Cruise*Distance));
    return {FMath::Min(Distance,Seconds*C.Speed),FMath::FixedTurn(C.Yaw,Heading,355.*Seconds)};
}

// Keep small glances within the neck's reach. For a larger angle wait
// for the eyes to pick up the target before turning the whole body.
static double FaceStep(const FEdenCalf& C,double Seconds,double Angle,bool Direct)
{
    const double Lead=FMath::SmoothStep(.45,.97,C.Look*FMath::Sign(Angle));
    const double Rate=Direct ? 235. : (185.+45.*C.Mind.Excitement)*Lead;
    return FMath::Clamp(FMath::Abs(Angle)-(Direct ? 0. : 22.5),0.,Seconds*Rate);
}

// Plan a single load trajectory in calf space. The hands, gaze and object
// all sample the same phase, so the mesh cannot lead the fingers by a frame.
static void LoadPose(FEdenCalf& C)
{
    auto& G=C.Grasp;
    if (!G.Active()) return;
    using E=ECalfGrip;
    const double P=FMath::Clamp(G.Alpha,0.,1.);
    const double R=FMath::Clamp(G.Radius/C.Scale,12.,81.);
    const FQuat Facing=FRotator(0,C.Yaw,0).Quaternion();
    const double Breath=FMath::Sin(C.Time*2.42);
    const double Bounce=C.Walk*FMath::Cos(2.*C.Phase-.68);
    const FVector Carry(FMath::Max(140.,108.+R)+8.*C.Effort,-7.*C.Walk*FMath::Sin(C.Phase-.24),
        220.-.36*R+6.5*Bounce+2.*Breath);
    const FVector Launch=FVector(246.,0.,338.)/C.Scale;
    FVector At=Carry;
    G.Weight=1.;
    G.Crouch=G.Inspect=G.Windup=G.Release=0.;
    if (G.Phase!=E::Recover) G.Throwing=G.Phase==E::Toss;
    if (G.Phase==E::Reach || G.Phase==E::Place)
    {
        const FVector Delta=(G.Target-C.Feet)/C.Scale;
        // As the hooves pivot, keep the load in front of the chest.
        // Facing the target by the end of the phase closes the last gap.
        G.Contact=FVector(Delta.Size2D(),0.,Delta.Z);
        const bool Grab=G.Phase==E::Reach;
        const double Drop=FMath::SmoothStep(.17,.96,P);
        G.Crouch=FMath::SmoothStep(.05,.92,P);
        G.Weight=Grab ? FMath::SmoothStep(.04,.81,P) : 1.;
        At=FMath::Lerp(Carry,G.Contact,Drop);
        At.X+=10.*FMath::Sin(UE_DOUBLE_PI*Drop);
    }
    else if (G.Phase==E::Lift)
    {
        const double Lift=FMath::SmoothStep(.06,1.,P);
        G.Crouch=1.-FMath::SmoothStep(.1,.96,P);
        At=FMath::Lerp(G.Contact,Carry,Lift);
        At.X+=8.*FMath::Sin(UE_DOUBLE_PI*Lift);
    }
    else if (G.Phase==E::Inspect)
    {
        // Bring the find up once, tip it to each side, then settle it back
        // into the same cradle used on the run.
        G.Inspect=FMath::SmoothStep(.0,.28,P)*(1.-FMath::SmoothStep(.73,1.,P));
        const double Turn=FMath::Sin(2.*UE_DOUBLE_PI*(P-.04));
        At+=FVector(8.-3.*Turn*Turn,22.*Turn,60.-.46*R+5.*Turn)*G.Inspect;
    }
    else if (G.Phase==E::Toss)
    {
        // An underhand two-arm cast. Sit back on the heels, transfer
        // weight forward and accelerate through the release point.
        G.Windup=FMath::SmoothStep(0.,.55,P)*(1.-FMath::SmoothStep(.60,.97,P));
        G.Crouch=.53*G.Windup;
        G.Release=FMath::Square(FMath::Clamp((P-.60)/.4,0.,1.));
        At=FMath::Lerp(Carry+FVector(9.,-11.,-36.)*G.Windup,Launch,G.Release);
    }
    else if (G.Phase==E::Recover)
    {
        G.Weight=1.-FMath::SmoothStep(.12,.95,P);
        if (G.Throwing)
        {
            G.Release=1.-FMath::SmoothStep(.12,.81,P);
            At=FMath::Lerp(Carry,Launch,G.Release);
            At.Z+=18.*FMath::Sin(UE_DOUBLE_PI*FMath::Min(P/.36,1.));
        }
        else
        {
            G.Crouch=1.-FMath::SmoothStep(.13,.96,P);
            At=FMath::Lerp(Carry,G.Contact,G.Crouch);
        }
    }
    G.Center=C.Feet+Facing.RotateVector(At*C.Scale);
}

// Hinge the upper body about the pelvis and bend the knees. Both the
// artwork and the separate physical collar use this local transform.
static void Posture(FEdenCalf& C,double Seconds,bool Free)
{
    if (C.Grasp.Active())
    {
        const auto& G=C.Grasp;
        const double High=FMath::Clamp(G.Contact.Z/105.,0.,1.);
        const double Stretch=FMath::SmoothStep(185.,273.,G.Contact.X)*G.Crouch;
        const double Bow=(38.-14.*High)*G.Crouch+3.*G.Weight-4.*G.Windup-5.*G.Release+7.*Stretch;
        const double Bend=(82.-32.*High)*G.Crouch;
        const FVector Hip(-10.,0.,156.);
        const FQuat Tilt=FRotator(-Bow,-6.*G.Windup,0.).Quaternion();
        const FVector Shift(-.19*Bend+10.*G.Release+24.*Stretch,-5.*G.Windup,-Bend);
        C.ChestPose=FTransform(Tilt,Hip-Tilt.RotateVector(Hip)+Shift);
        return;
    }
    // Face the pile before squatting. Once a bite has actually landed,
    // straighten up again while chewing.
    const bool Eating=Free && C.Time<C.Mind.EatingUntil && C.Time-C.MealTime>1.6 &&
        FMath::Abs(FMath::FindDeltaAngleDegrees(C.Yaw,(C.Mind.Interest-C.Feet).Rotation().Yaw))<45.;
    const bool Resting=Free && (C.Resting || C.Time<C.Mind.RestUntil);
    const double Height=C.Mind.Interest.Z-C.Feet.Z;
    const double Goal=Eating ? FMath::Clamp(64.-.18*Height,38.,68.) : Resting ? 7. : 0.;
    const double Rate=Eating ? 8. : Resting ? 3. : Free ? 5. : 16.;
    const double Bow=FMath::Lerp(-C.ChestPose.Rotator().Pitch,Goal,1.-FMath::Exp(-Rate*Seconds));
    if (Bow<.01)
    {
        C.ChestPose=FTransform::Identity;
        return;
    }
    const double Bend=14.*FMath::SmoothStep(0.,8.,Bow)+56.*FMath::SmoothStep(8.,62.,Bow);
    const FVector Hip(-10.,0.,156.);
    const FQuat Tilt=FRotator(-Bow,0.,0.).Quaternion();
    C.ChestPose=FTransform(Tilt,Hip-Tilt.RotateVector(Hip)-FVector(.21*Bend,0.,Bend));
}
}

void AEdenCamera::MoveCalf(double Seconds,bool Busy)
{
    auto& C=*Calf;
    auto& Nav=C.Lead->Nav;
    const bool Moving=!C.Close && !Busy && C.Path.IsValidIndex(C.Waypoint);
    const bool Gripping=C.Grasp.Active();
    const bool Studying=!Gripping && !Busy && C.Lessons.Focusing(C.Time);
    const bool Eating=C.Time<C.Mind.EatingUntil;
    const bool Sleeping=C.Resting || C.Time<C.Mind.RestUntil;
    const bool Curious=!Gripping && !Busy && !Studying && !Sleeping && (!C.Hovered || Eating) && C.Mind.Attending(C.Time);
    const FVector AimPoint=Studying ? C.Lessons.Gaze() : C.Mind.Interest;
    double Travel=0.,Pivot=0.;
    double Look=0.,Pitch=0.;
    if (Moving)
    {
        const FVector Delta=C.Path[C.Waypoint]-C.Feet;
        // Peek into the next leg while still approaching the corner. Only
        // the eyes and neck take this shortcut, never the navigation path.
        FVector Ahead=Delta.GetSafeNormal2D();
        if (C.Path.IsValidIndex(C.Waypoint+1))
        {
            const FVector Out=C.Path[C.Waypoint+1]-C.Path[C.Waypoint];
            Ahead=FMath::Lerp(Ahead,Out.GetSafeNormal2D(),1.-FMath::SmoothStep(0.,260.,Delta.Size2D()));
        }
        if (!Ahead.IsNearlyZero())
            Look=FMath::Clamp(FMath::FindDeltaAngleDegrees(C.Yaw,Ahead.Rotation().Yaw)/40.,-1.,1.);
        const auto Step=CalfMotion::Plan(C,Seconds,Delta,C.Waypoint==C.Path.Num()-1);
        const FVector Next=C.Feet+Delta.GetSafeNormal2D()*Step.Distance;
        if ((!Nav.Walkable(Next) && !Nav.LeavingOccupiedCell(C.Feet,Next)) || !CanStepCalf(Next))
        {
            C.Path.Reset();
            C.Speed=0.;
        }
        else
        {
            Travel=Step.Distance;
            Pivot=FMath::Abs(FMath::FindDeltaAngleDegrees(C.Yaw,Step.Yaw));
            C.Yaw=Step.Yaw;
            C.Feet=Next;
            C.Feet.Z=Nav.Ground(C.Feet);
            if (Delta.Size2D()<=Travel+1.) { ++C.Waypoint; C.NextIdle=C.Time+10.; }
        }
    }
    else
    {
        C.Speed=0.;
        const bool PivotLoad=C.Grasp.Phase==ECalfGrip::Carry && C.Mind.Attending(C.Time);
        if (Gripping && !C.Close)
        {
            if (PivotLoad || C.Grasp.Phase==ECalfGrip::Reach || C.Grasp.Phase==ECalfGrip::Place ||
                C.Grasp.Phase==ECalfGrip::Toss)
            {
                const FVector To=(PivotLoad ? C.Mind.Interest : C.Grasp.Target)-C.Feet;
                const double Delta=FMath::FindDeltaAngleDegrees(C.Yaw,To.Rotation().Yaw);
                Pivot=FMath::Min(FMath::Abs(Delta),Seconds*(PivotLoad ? 220. : 360.));
                if (To.Size2D()>15.) C.Yaw=FRotator::NormalizeAxis(C.Yaw+FMath::Sign(Delta)*Pivot);
            }
        }
        else if (Studying || Curious)
        {
            const FVector Delta=AimPoint-C.Feet;
            if (Delta.Size2D()>80.)
            {
                const double Angle=FMath::FindDeltaAngleDegrees(C.Yaw,Delta.Rotation().Yaw);
                Pivot=CalfMotion::FaceStep(C,Seconds,Angle,Studying || Eating);
                C.Yaw=FRotator::NormalizeAxis(C.Yaw+FMath::Sign(Angle)*Pivot);
            }
        }
        else if (!C.Close && (Busy || (!Sleeping && C.Hovered) || C.ShowHint>0. || (C.Attached && C.Mode==0)) && !Village->Supply.bFeeding)
            C.Yaw=FMath::FixedTurn(C.Yaw,(GetActorLocation()-C.Feet).Rotation().Yaw,Seconds*92.);
    }

    const double Pace=FMath::Clamp(C.Speed/CalfMotion::RunSpeed,0.,1.);
    const double Plant=FMath::Max(Travel,Pivot*1.35);
    // Both hooves begin under the hips. Starting a stride at the forward
    // extreme would slide the supporting leg by half a step on take-off.
    if (Plant>.01 && C.Walk<.005) C.Phase=.5*UE_DOUBLE_PI;
    const double Before=C.Phase;
    // Shorten the stride during braking and in-place turns, not by click count.
    C.HalfStride=FMath::FInterpConstantTo(C.HalfStride,FMath::Lerp(178.,211.,Pace),Seconds,180.);
    C.Phase+=Plant*UE_DOUBLE_PI/C.HalfStride;
    // At a full run both hooves briefly leave the ground across phase zero.
    const double Landing=.25*FMath::SmoothStep(.82,1.,C.Effort);
    if (FMath::FloorToInt(Before/UE_DOUBLE_PI-Landing)!=FMath::FloorToInt(C.Phase/UE_DOUBLE_PI-Landing)) CalfSound(3);
    const double Stride=Travel>.01 ? 1. : FMath::SmoothStep(0.,130.,Pivot/FMath::Max(Seconds,.0001));
    C.Walk=FMath::Lerp(C.Walk,Stride,1.-FMath::Exp(-16.*Seconds));
    C.Effort=FMath::Lerp(C.Effort,Pace,1.-FMath::Exp(-10.*Seconds));
    C.Lean=FMath::Lerp(C.Lean,Pace-C.Tension*.65,1.-FMath::Exp(-6.*Seconds));
    C.AdvanceBody(Seconds,Travel>.01,Busy || Gripping);
    CalfMotion::LoadPose(C);
    CalfMotion::Posture(C,Seconds,!Moving && !Busy && !Studying && !C.Attached);

    if (Gripping)
    {
        const auto& G=C.Grasp;
        const double Side=FRotator(0,C.Yaw,0).UnrotateVector(G.Center-C.Feet).Y;
        Look=FMath::Lerp(Look,FMath::Clamp(Side/58.,-1.,1.),G.Inspect);
        Pitch=G.Phase==ECalfGrip::Toss || G.Throwing ? .41*G.Release :
            (-.18-.53*G.Crouch-.62*G.Inspect)*G.Weight;
    }
    else if (Studying || Curious)
    {
        const FVector Delta=AimPoint-C.Feet;
        const double Angle=FMath::FindDeltaAngleDegrees(C.Yaw,Delta.Rotation().Yaw);
        const double Weight=Studying || !Moving ? 1. : 1.-FMath::SmoothStep(45.,95.,FMath::Abs(Angle));
        const double YawTarget=Delta.Size2D()>45. ? FMath::Clamp(Angle/30.,-1.,1.) : 0.;
        Look=FMath::Lerp(Look,YawTarget,Weight);
        const bool Chewing=Eating && C.Time-C.MealTime<=1.6;
        Pitch=Chewing ? .25 : FMath::Clamp((AimPoint-C.Nose()).Rotation().Pitch/32.,-1.,1.)*Weight;
    }
    else if (!Village->Supply.bFeeding && (C.Close || C.Hovered || (C.Attached && !Moving)))
    {
        const double Side=GetActorRightVector()|FRotator(0,C.Yaw+90.,0).Vector();
        Look=FMath::Clamp((Pointer.X/Screen.X-.5)*3.,-1.,1.)*Side;
        if (C.Close) Pitch=FMath::Clamp((.34-Pointer.Y/Screen.Y)*2.8,-1.,1.);
    }
    if (C.Experiment.Waiting && C.Perception.HandSeen)
    {
        const auto Toward=C.Perception.HandPoint-C.Nose();
        Look=FMath::Clamp(FMath::FindDeltaAngleDegrees(C.Yaw,Toward.Rotation().Yaw)/38.,-1.,1.);
        Pitch=FMath::Clamp(Toward.Rotation().Pitch/32.,-.75,.65);
    }
    else if (!Busy && !Gripping && !Eating && !Studying)
        Pitch=FMath::Clamp(Pitch+.23*C.Experience.Joy-.44*C.Experience.Fear-.19*C.Experience.Frustration,-1.,1.);
    C.Look=FMath::Lerp(C.Look,Look,1.-FMath::Exp(-19.*Seconds));
    C.LookPitch=FMath::Lerp(C.LookPitch,Pitch,1.-FMath::Exp(-16.*Seconds));
    if (C.Time>=C.NextMoo && !Gripping && !Busy && !Sleeping && !Eating && FVector::Dist(C.Feet,GetActorLocation())<8900.) CalfSound(0);
    const double Voice=Village->Supply.bFeeding ? FMath::SmoothStep(.04,.46,Village->Supply.Progress()) :
        C.Time<C.VoiceEnd ? FMath::Sin(UE_DOUBLE_PI*(C.VoiceEnd-C.Time)/C.VoiceDuration) : 0.;
    if (!C.bSoak) C.Lessons.CastHand=C.Art->Draw(*Island,C,Voice);
}

bool AEdenCamera::CheckCalfSpeed()
{
    // Compare the neutral 0.8.0 run and the live single-click gait at equal
    // fixed steps, over the same straight 20 m, excluding route search/render.
    bool OK=true;
    for (int32 Hz:{30,60,120})
    for (int32 Turn:{0,180})
    {
        double LaunchSpeed=0.;
        auto Trial=[&](bool Legacy)
        {
            FEdenCalf Probe;
            Probe.Yaw=Turn;
            const double Dt=1./Hz;
            const FVector Goal(2000.,0.,0.);
            for (int32 Frame=1;Frame<=Hz*12;++Frame)
            {
                const FVector Delta=Goal-Probe.Feet;
                const double Dist=Delta.Size2D();
                double Distance;
                if (Legacy)
                {
                    const double Angle=FMath::Abs(FMath::FindDeltaAngleDegrees(Probe.Yaw,0.));
                    Distance=FMath::Min(Dist,Dt*(1.-FMath::SmoothStep(20.,100.,Angle))*520.);
                    Probe.Yaw=FMath::FixedTurn(Probe.Yaw,0.,Dt*235.);
                }
                else
                {
                    const auto Step=CalfMotion::Plan(Probe,Dt,Delta,true);
                    Probe.Yaw=Step.Yaw;
                    Distance=Step.Distance;
                    if (Frame==Hz/10) LaunchSpeed=Probe.Speed;
                    if (Frame==1 && Turn==0) OK&=Distance>0.;
                    OK&=Distance>=0. && Distance<=Dist;
                }
                Probe.Feet.X+=Distance;
                if (Dist<=Distance+1.) return Frame*Dt;
            }
            return 0.;
        };
        const double OldTime=Trial(true),NewTime=Trial(false);
        OK&=NewTime>0. && NewTime<=OldTime*.75;
        if (Turn==0) OK&=LaunchSpeed>=719.;
        UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_SPEED hz=%d turn=%d speed_100ms=%.1f old_s=%.4f new_s=%.4f"),Hz,Turn,LaunchSpeed,OldTime,NewTime);
    }
    for (int32 Hz:{30,60,120})
    {
        FEdenCalf Probe;
        const double Dt=1./Hz;
        OK&=CalfMotion::FaceStep(Probe,Dt,90.,false)==0.;
        Probe.Look=1.;
        OK&=CalfMotion::FaceStep(Probe,Dt,22.5,false)==0.;
        OK&=CalfMotion::FaceStep(Probe,Dt,23.,false)==.5;
        OK&=CalfMotion::FaceStep(Probe,Dt,-90.,false)==0.;
        OK&=CalfMotion::FaceStep(Probe,Dt,-10.,true)>0.;
        Probe.Yaw=0.;
        Probe.Mind.Interest=FVector(290.,0.,0.);
        Probe.Mind.EatingUntil=2.;
        for (int32 I=0;I<Hz;++I) CalfMotion::Posture(Probe,Dt,true);
        const FVector Snout=FVector(32.,0.,440.)+FRotator(-15.,0.,0.).RotateVector(FVector(114.,0.,-34.));
        const FVector Muzzle=Probe.ChestPose.TransformPosition(Snout)*Probe.Scale;
        OK&=FVector::Dist2D(Muzzle,Probe.Mind.Interest)<25. && Muzzle.Z>30. && Muzzle.Z<110.;
        for (int32 I=0;I<Hz;++I) CalfMotion::Posture(Probe,Dt,false);
        OK&=Probe.ChestPose.Equals(FTransform::Identity);
        UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_POSTURE hz=%d muzzle_x=%.1f muzzle_z=%.1f"),Hz,Muzzle.X,Muzzle.Z);
    }
    return OK;
}
