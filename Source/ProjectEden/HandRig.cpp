#include "HandRig.h"
#include "Dom/JsonObject.h"

namespace
{
    FTransform MixJoints(const FTransform& A,const FTransform& B,double Weight)
    {
        if (Weight<=0.) return A;
        if (Weight>=1.) return B;
        return FTransform(FQuat::Slerp(A.GetRotation(),B.GetRotation(),Weight),
            FMath::Lerp(A.GetTranslation(),B.GetTranslation(),Weight));
    }
}

bool FEdenHandRig::Load(const FJsonObject& Data)
{
    using FRows=TArray<TSharedPtr<FJsonValue>>;
    const TSharedPtr<FJsonObject>* Object=nullptr;
    if (!Data.TryGetObjectField(TEXT("rig"),Object)) return false;
    const auto& Rig=**Object;
    const FRows* Rows=nullptr;
    if (!Rig.TryGetArrayField(TEXT("parents"),Rows) || Rows->Num()!=JointCount) return false;
    for (int32 I=0; I<JointCount; ++I)
    {
        if (!(*Rows)[I]->TryGetNumber(Parents[I]) || Parents[I]<(I==0 ? -1 : 0) || Parents[I]>=I) return false;
    }
    if (!Rig.TryGetArrayField(TEXT("vertices"),Rows) || Rows->Num()!=141) return false;
    for (const auto& Row:*Rows)
    {
        const FRows* V=nullptr;
        int32 Joint;
        if (!Row->TryGetArray(V) || V->Num()!=4 || !(*V)[3]->TryGetNumber(Joint) || Joint<0 || Joint>=JointCount)
            return false;
        Skin.Add({FVector((*V)[0]->AsNumber(),(*V)[1]->AsNumber(),(*V)[2]->AsNumber()),Joint});
    }
    if (!Rig.TryGetObjectField(TEXT("clips"),Object)) return false;
    auto Read=[&](FClip& Out,const TCHAR* Name)
    {
        const TSharedPtr<FJsonObject>* Clip=nullptr;
        if (!(*Object)->TryGetObjectField(Name,Clip) || !(*Clip)->TryGetNumberField(TEXT("duration"),Out.Duration)
            || Out.Duration<=0 || !(*Clip)->TryGetArrayField(TEXT("frames"),Rows) || Rows->Num()<2) return false;
        for (const auto& Frame:*Rows)
        {
            const FRows* Joints=nullptr;
            if (!Frame->TryGetArray(Joints) || Joints->Num()!=JointCount) return false;
            for (const auto& Joint:*Joints)
            {
                const FRows* Key=nullptr;
                if (!Joint->TryGetArray(Key) || Key->Num()!=7) return false;
                const auto& K=*Key;
                FQuat Q(K[0]->AsNumber(),K[1]->AsNumber(),K[2]->AsNumber(),K[3]->AsNumber());
                if (!Q.IsNormalized()) return false;
                Out.Keys.Emplace(Q,FVector(K[4]->AsNumber(),K[5]->AsNumber(),K[6]->AsNumber()));
            }
        }
        return true;
    };
    return Read(Idle,TEXT("idle")) && Read(Across,TEXT("idle_lr")) && Read(Along,TEXT("idle_fb"))
        && Read(Point,TEXT("point")) && Read(Hover,TEXT("hover")) && Read(Grip,TEXT("grip"))
        && Read(Drag,TEXT("drag")) && Read(DragAcross,TEXT("drag_lr")) && Read(DragAlong,TEXT("drag_fb"))
        && Read(Rotate,TEXT("rotate")) && Read(Pitch,TEXT("pitch")) && Read(Zoom,TEXT("zoom"));
}

FTransform FEdenHandRig::FClip::Sample(int32 Joint,double Phase) const
{
    const int32 Last=Keys.Num()/JointCount-1;
    const double Frame=FMath::Clamp(Phase,0.,1.)*Last;
    const int32 I=FMath::Min(Last-1,FMath::FloorToInt(Frame));
    return MixJoints(Keys[I*JointCount+Joint],Keys[(I+1)*JointCount+Joint],Frame-I);
}

void FEdenHandRig::Evaluate(double Time,FVector2D Motion,double HoverWeight,double DragWeight,
    double GripWeight,FVector CameraWeights,TArray<FVector>& Vertices) const
{
    FTransform World[JointCount];
    // The central idle keys are identical. Sample the directional takes
    // around neutral with a small phase offset down each finger chain.
    const double Move=FMath::Min(1.,Motion.Size());
    const double Relax=1.-Move;
    const double RotatePhase=FMath::Fmod(Time/Rotate.Duration,1.);
    const double PitchPhase=FMath::Fmod(Time/Pitch.Duration,1.);
    for (int32 J=0; J<JointCount; ++J)
    {
        const double Beat=Time*2.7-J*.23;
        const double X=.5+.39*Motion.X+Relax*.075*FMath::Sin(Beat);
        const double Y=.5+.32*Motion.Y+Relax*.05*FMath::Sin(Beat*.63);
        FTransform Local=Idle.Sample(J,0.);
        Local=MixJoints(Local,Across.Sample(J,X),.12+.32*FMath::Abs(Motion.X));
        Local=MixJoints(Local,Along.Sample(J,Y),.08+.32*FMath::Abs(Motion.Y));
        // Fold the three outside fingers under the palm, keeping the thumb
        // open. Half-closing these joints places them below the index tip.
        const double Curl=(J>=7 && J<=16) ? .89+.06*Move+.045*Relax*FMath::Sin(Beat) :
            .26+.10*Move+.045*Relax*FMath::Sin(Beat);
        Local=MixJoints(Local,Point.Sample(J,1.),J>=11 && J<=13 ? Curl*.76 : Curl);
        if (HoverWeight>.0001)
            Local=MixJoints(Local,Hover.Sample(J,HoverWeight),HoverWeight);
        if (DragWeight>.0001)
        {
            auto Closed=Drag.Sample(J,DragWeight);
            Closed=MixJoints(Closed,DragAcross.Sample(J,X),FMath::Abs(Motion.X)*.75);
            Closed=MixJoints(Closed,DragAlong.Sample(J,Y),FMath::Abs(Motion.Y)*.75);
            Local=MixJoints(Local,Closed,DragWeight);
        }
        if (CameraWeights.X>.001) Local=MixJoints(Local,Rotate.Sample(J,RotatePhase),CameraWeights.X);
        if (CameraWeights.Y>.001) Local=MixJoints(Local,Pitch.Sample(J,PitchPhase),CameraWeights.Y*.55);
        if (CameraWeights.Z>.001) Local=MixJoints(Local,Zoom.Sample(J,.5),CameraWeights.Z*.32);
        if (GripWeight>.0001) Local=MixJoints(Local,Grip.Sample(J,GripWeight),GripWeight);
        World[J]=J==0 ? Local : Local*World[Parents[J]];
        // Flex at the index knuckle in source space. This puts the pad
        // below the thumb without tipping the entire hand onto its side.
        if (J==17)
        {
            const double Flex=15.*(1.-DragWeight)*(1.-GripWeight)*(1.-HoverWeight);
            World[J].SetRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Flex))*World[J].GetRotation());
        }
    }
    Vertices.Reset(Skin.Num());
    for (const auto& V:Skin)
    {
        const FVector P=World[V.Joint].TransformPosition(V.Position);
        Vertices.Emplace(P.Z,-P.X,P.Y);
    }
}
