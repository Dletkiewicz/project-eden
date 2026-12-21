#include "EdenCamera.h"
#include "EdenIsland.h"

// Read the local tutorial recordings only when a test explicitly supplies a directory.
// The live camera consumes deltas, never the recorded answers after initialization.
void AEdenCamera::CompareDemo()
{
    FString Directory;
    if (!FParse::Value(FCommandLine::Get(),TEXT("-EdenReference="),Directory)) return;
    struct FSample
    {
        uint32 Event;
        float Unused[12], X, Y, Eye[3], Look[3];
        uint32 State, Angle, Marker, Milliseconds, Tail[6];
    };
    static_assert(sizeof(FSample)==124);
    Screen=FVector2D(800,450);
    for (const FString Name:{FString("rotate"),FString("pitch"),FString("drag")})
    {
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*(Directory/(Name+TEXT(".hnd")))) ||
            Bytes.IsEmpty() || Bytes.Num()%sizeof(FSample))
        {
            UE_LOG(LogTemp,Error,TEXT("Missing or invalid HND: %s"),*Name);
            continue;
        }
        double Error=0, EyeError=0, EndError=0;
        int32 Count=0;
        uint32 Previous=0;
        bool Active=false;
        for (int32 I=0;I<Bytes.Num();I+=sizeof(FSample))
        {
            FSample S;
            FMemory::Memcpy(&S,Bytes.GetData()+I,sizeof(S));
            if (S.Event==2) { Active=false; continue; }
            if (!Active && S.Event!=1) continue;
            // Button records can contain the previous click position.
            if (!Active && I+sizeof(FSample)<Bytes.Num())
            {
                FSample First;
                FMemory::Memcpy(&First,Bytes.GetData()+I+sizeof(FSample),sizeof(First));
                S.X=First.X;
                S.Y=First.Y;
            }
            const FVector Eye=FIslandGrid::World(S.Eye[0],S.Eye[2],S.Eye[1]);
            const FVector Look=FIslandGrid::World(S.Look[0],S.Look[2],S.Look[1]);
            const FVector2D Next=Screen*FVector2D(S.X,S.Y);
            if (!Active)
            {
                CenterPointer();
                Focus=DesiredFocus=FIslandGrid::SourceXY(Look);
                Arm=DesiredArm=(Look-Eye).Size()*.01;
                Azimuth=DesiredAzimuth=-(Look-Eye).Rotation().Yaw;
                Tilt=DesiredTilt=-(Look-Eye).Rotation().Pitch;
                TargetHeight=S.Look[1]-FMath::Max(Island->Grid.Sea,Island->Grid.Ground(Focus.X,Focus.Y));
                Lift=0;
                UpdatePose(0);
                Pointer=Next;
                TracePointer();
                BeginDrag();
                Edge=Name=="rotate" ? 1 : Name=="pitch" ? 2 : 0;
                bDrag=Edge==0;
                Active=true;
                Previous=S.Milliseconds;
            }
            const double Dt=(S.Milliseconds-Previous)*.001;
            Previous=S.Milliseconds;
            const FVector2D Step=Next-Pointer;
            Pointer=Next;
            if (Edge) EdgeMotion(Step);
            UpdatePose(Dt);
            PinGround(Dt);
            const double Angle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
                GetActorForwardVector().Dot((Look-Eye).GetSafeNormal()),-1.,1.)));
            Error+=Angle*Angle;
            EndError=(GetActorLocation()-Eye).Size()*.01;
            EyeError+=EndError*EndError;
            ++Count;

        }
        if (!Count) { UE_LOG(LogTemp,Error,TEXT("No demo input")); continue; }
        UE_LOG(LogTemp,Display,TEXT("EDEN_DEMO %s n=%d angleRmsDeg=%.3f eyeRmsM=%.3f endM=%.3f"),
            *Name,Count,FMath::Sqrt(Error/Count),FMath::Sqrt(EyeError/Count),EndError);
    }
}
