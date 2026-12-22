#pragma once

#include "IslandGrid.h"

// Visual contact only. The picking ray, pan pivot and physics target stay unchanged.
struct FHandContact
{
    static FVector Solve(const FIslandGrid& Grid, const TArray<FVector>& Vertices,
        const FVector& Anchor, const FVector& Target, const FVector& Eye, double Scale,
        double Drag, double Grip, double Seconds, FQuat& Tilt, FQuat& Pose)
    {
        auto FloorAt=[&Grid](const FVector& P)
        {
            const FVector2D XY=Grid.SourceXY(P);
            return 100.*FMath::Max(Grid.Sea,Grid.Ground(XY.X,XY.Y));
        };
        const double ContactWeight=(1.-Grip)*(1.-FMath::SmoothStep(4.,50.,Target.Z-FloorAt(Target)));
        if (ContactWeight<=0. || Scale<=0.)
        {
            Tilt=FQuat::Identity;
            return Target;
        }

        // Move along the view ray so the index stays on the cursor. Bound
        // travel at grazing angles where the ray can skim a hillside.
        const FVector ToEye=Eye-Target;
        const double Range=ToEye.Size();
        const FVector Ray=ToEye.GetSafeNormal();
        const double Gap=FMath::Lerp(6.,1.5,Drag)*ContactWeight;
        double Near=0., Far=FMath::Min(48.,Range*.018);
        for (int32 I=0; I<8; ++I)
        {
            const double Mid=(Near+Far)*.5;
            const FVector P=Target+Ray*Mid;
            if (P.Z-FloorAt(P)<Gap) Near=Mid;
            else Far=Mid;
        }
        FVector Tip=Target+Ray*Near;
        Tip.Z=FMath::Max(Tip.Z,FloorAt(Tip)+Gap);

        // Project height constraints onto two wrist rotation axes around the
        // index. Re-sample the terrain at the rotated vertices on each pass.
        const double MaxTilt=FMath::DegreesToRadians(53.);
        FVector Rotation=FVector::ZeroVector;
        FQuat Desired=FQuat::Identity;
        for (int32 Pass=0; Pass<4; ++Pass)
        {
            const FQuat Trial=Desired*Pose;
            FVector Step=FVector::ZeroVector;
            for (const FVector& V:Vertices)
            {
                const FVector Arm=Trial.RotateVector((V-Anchor)*Scale);
                const FVector P=Tip+Arm;
                // Vertical displacement per radian of world X and Y rotation.
                const FVector Lever(Arm.Y,-Arm.X,0.);
                const double Depth=FloorAt(P)+1.-P.Z-FVector::DotProduct(Lever,Step);
                if (Depth>0.)
                    Step+=Lever*(Depth/FMath::Max(Lever.SizeSquared(),FMath::Square(85.*Scale)));
            }
            if (Step.SizeSquared()<1.e-8) break;
            Rotation=(Rotation+Step).GetClampedToMaxSize(MaxTilt);
            Desired=FQuat::MakeFromRotationVector(Rotation);
        }
        // Fast response into a slope and a softer release after crossing the crest.
        const double Rate=Desired.W<Tilt.W ? 68. : 26.;
        Tilt=FQuat::Slerp(Tilt,Desired,1.-FMath::Exp(-Rate*Seconds));
        Pose=FQuat::Slerp(FQuat::Identity,Tilt,ContactWeight)*Pose;

        // Restrict residual lift on cliffs to avoid detaching the finger
        // from the hit or letting a distant wrist steer the cursor.
        double Lift=0.;
        for (const FVector& V:Vertices)
        {
            const FVector P=Tip+Pose.RotateVector((V-Anchor)*Scale);
            Lift=FMath::Max(Lift,FloorAt(P)+1.-P.Z);
        }
        Tip.Z+=FMath::Min(Lift,FMath::Min(8.,Range*.002))*ContactWeight*(1.-Drag);
        return Tip;
    }
};
