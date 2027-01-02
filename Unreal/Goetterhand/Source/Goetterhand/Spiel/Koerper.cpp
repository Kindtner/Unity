#include "Koerper.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "BonePose.h"
#include "Engine/SkeletalMesh.h"

void FKoerperbau::Beginne(const USkeletalMesh& M)
{
	static const TCHAR* const Namen[GZahl] = {TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_03"), TEXT("spine_05"), TEXT("neck_01"), TEXT("head"), TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("hand_l"), TEXT("hand_r"), TEXT("thigh_l"), TEXT("thigh_r"), TEXT("calf_l"), TEXT("calf_r"), TEXT("foot_l"), TEXT("foot_r"), TEXT("index_01_l"), TEXT("index_01_r"), TEXT("middle_01_l"), TEXT("middle_01_r"), TEXT("pinky_01_l"), TEXT("pinky_01_r")};
	const FReferenceSkeleton& S = M.GetRefSkeleton(); Ruhe = S.GetRefBonePose(); for (int32 K = 1; K < Ruhe.Num(); K++) { const int32 E = S.GetParentIndex(K); if (E >= 0) Ruhe[K] = Ruhe[K] * Ruhe[E]; }
	for (int32 K = 0; K < GZahl; K++) { Glied[K] = S.FindBoneIndex(Namen[K]); if (Glied[K] < 0) UE_LOG(LogTemp, Warning, TEXT("Gelenk fehlt: %s"), Namen[K]); } Groesse = float(R(GKopf).GetLocation().Z) + 20;
	static const TCHAR* const F[5] = {TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky")};
	for (int32 Seite = 0; Seite < 2; Seite++)
	{
		const bool bR = Seite == 1; const FVector Vor = (R(bR ? GMitteR : GMitteL).GetLocation() - R(bR ? GHandR : GHandL).GetLocation()).GetSafeNormal(), Flach = Handflaeche(bR), Quer = (R(bR ? GZeigerR : GZeigerL).GetLocation() - R(bR ? GKleinerR : GKleinerL).GetLocation()).GetSafeNormal();
		for (int32 I = 0; I < 15; I++) { const int32 B = S.FindBoneIndex(*FString::Printf(TEXT("%s_0%d_%s"), F[I / 3], I % 3 + 1, bR ? TEXT("r") : TEXT("l"))); Finger[Seite][I] = B; const FVector Achse = I < 3 ? FVector::CrossProduct(Vor, (Flach - Quer * .9).GetSafeNormal()).GetSafeNormal() : FVector::CrossProduct(Vor, Flach).GetSafeNormal(); FingerAchse[Seite][I] = B >= 0 ? Ruhe[B].GetRotation().UnrotateVector(Achse) : FVector::ForwardVector; }
	}
}
FVector FKoerperbau::Handflaeche(bool bR) const
{
	const FVector Vor = (R(bR ? GMitteR : GMitteL).GetLocation() - R(bR ? GHandR : GHandL).GetLocation()).GetSafeNormal(), Quer = (R(bR ? GZeigerR : GZeigerL).GetLocation() - R(bR ? GKleinerR : GKleinerL).GetLocation()).GetSafeNormal(); return (FVector::CrossProduct(Vor, Quer) * (bR ? 1 : -1)).GetSafeNormal();
}
FTransform FKoerperbau::Griff(bool bR) const
{
	const FVector Z = R(bR ? GZeigerR : GZeigerL).GetLocation(), K = R(bR ? GKleinerR : GKleinerL).GetLocation(), Vor = (R(bR ? GMitteR : GMitteL).GetLocation() - R(bR ? GHandR : GHandL).GetLocation()).GetSafeNormal();
	return FTransform(FRotationMatrix::MakeFromZY((Z - K).GetSafeNormal(), -Vor).ToQuat(), (Z + K) * .5 + Handflaeche(bR) * 3.4 + Vor * 1.2);
}

void FMenschProxy::PreUpdate(UAnimInstance* I, float Dt) { FAnimInstanceProxy::PreUpdate(I, Dt); H = CastChecked<UMenschAnim>(I)->H; }

namespace
{
void Probe(const UAnimSequence* S, float T, FPoseContext& C) { FAnimationPoseData D(C); S->GetAnimationPose(D, FAnimExtractContext(double(FMath::Clamp(T, 0.f, S->GetPlayLength())), false)); const FCompactPoseBoneIndex W(0); C.Pose[W] = C.Pose.GetRefPose(W); }
/** Gelenke am stehenden Körper auf Richtungen ausrichten; Gewicht 0 lässt die Animation, 1 setzt die Richtung ganz. */
struct FSteller
{
	FCSPose<FCompactPose> P; const FKoerperbau& B; const FBoneContainer& C; float G;
	FSteller(const FCompactPose& Q, const FKoerperbau& Bau, float Gewicht) : B(Bau), C(Q.GetBoneContainer()), G(Gewicht) { P.InitPose(Q); }
	FCompactPoseBoneIndex I(EGlied X) const { return B.Glied[X] < 0 ? FCompactPoseBoneIndex(INDEX_NONE) : C.MakeCompactPoseIndex(FMeshPoseBoneIndex(B.Glied[X])); }
	void Setze(FCompactPoseBoneIndex K, const FTransform& T) { const FBoneTransform X(K, T); P.SafeSetCSBoneTransforms(MakeArrayView(&X, 1)); }
	void Dreh(EGlied X, const FVector& Achse, float Grad) { const FCompactPoseBoneIndex K = I(X); if (!K.IsValid()) return; FTransform T = P.GetComponentSpaceTransform(K); T.SetRotation(FQuat(Achse, FMath::DegreesToRadians(Grad * G)) * T.GetRotation()); Setze(K, T); }
	void Zeige(EGlied X, EGlied Kind, FVector Ziel, float Wie = 1) { const FCompactPoseBoneIndex K = I(X), N = I(Kind); if (!K.IsValid() || !N.IsValid()) return; FTransform T = P.GetComponentSpaceTransform(K); const FVector Ist = (P.GetComponentSpaceTransform(N).GetLocation() - T.GetLocation()).GetSafeNormal(); const FQuat Q = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Ist, Ziel.GetSafeNormal()), G * Wie); T.SetRotation(Q * T.GetRotation()); Setze(K, T); }
	void Schiebe(EGlied X, const FVector& V) { const FCompactPoseBoneIndex K = I(X); if (!K.IsValid()) return; FTransform T = P.GetComponentSpaceTransform(K); T.AddToTranslation(V * G); Setze(K, T); }
	/** Beide Arme: Ober- und Unterarm; X wird für rechts gespiegelt. */
	void Arm(bool bR, FVector Ober, FVector Unter, float Wie = 1) { if (bR) { Ober.X = -Ober.X; Unter.X = -Unter.X; } Zeige(bR ? GOberarmR : GOberarmL, bR ? GUnterarmR : GUnterarmL, Ober, Wie); Zeige(bR ? GUnterarmR : GUnterarmL, bR ? GHandR : GHandL, Unter, Wie); }
	void Bein(bool bR, FVector Ober, FVector Unter) { if (bR) { Ober.X = -Ober.X; Unter.X = -Unter.X; } Zeige(bR ? GSchenkelR : GSchenkelL, bR ? GWadeR : GWadeL, Ober); Zeige(bR ? GWadeR : GWadeL, bR ? GFussR : GFussL, Unter); }
	void Beuge(float Grad, float Drehen = 0) { for (const EGlied X : {GRuecken1, GRuecken3, GRuecken5}) { Dreh(X, FVector::ForwardVector, -Grad / 3); if (Drehen != 0) Dreh(X, FVector::UpVector, Drehen / 3); } }
	void Nicke(float Grad) { Dreh(GKopf, FVector::ForwardVector, -Grad); }
};
float S(float A, float B, float X) { return A > B ? 1 - FMath::SmoothStep(B, A, X) : FMath::SmoothStep(A, B, X); }
FVector L(const FVector& A, const FVector& B, float T) { return FMath::Lerp(A, B, T); }
}

bool FMenschProxy::Evaluate(FPoseContext& Aus)
{
	if (!H.A || H.Tat == ETat::Hand) Aus.ResetToRefPose(); else Probe(H.A, H.ZeitA, Aus);
	if (H.A && H.B && H.Misch < 1) { FPoseContext Alt(Aus), Neu(Aus); Neu.Pose.CopyBonesFrom(Aus.Pose); Neu.Curve.CopyFrom(Aus.Curve); Probe(H.B, H.ZeitB, Alt); const FAnimationPoseData N(Neu), V(Alt); FAnimationPoseData Z(Aus); FAnimationRuntime::BlendTwoPosesTogether(N, V, H.Misch, Z); }
	if (!H.Bau) return true; const float T = H.Zeit, F = H.Phase;
	if (H.Tat != ETat::Keine && H.Tat != ETat::Hand && H.Gewicht > .01f)
	{
		FSteller X(Aus.Pose, *H.Bau, H.Gewicht); const float Wade = float(FVector::Dist(H.Bau->R(GWadeL).GetLocation(), H.Bau->R(GFussL).GetLocation())), Schenkel = float(FVector::Dist(H.Bau->R(GWadeL).GetLocation(), H.Bau->R(GSchenkelL).GetLocation()));
		switch (H.Tat)
		{
		case ETat::Hacken: case ETat::Hauen: { // mit beiden Händen ausholen, dann schnell nach unten; Hauen (Erz) geht tiefer
			const float A = F < .62f ? S(0, .55f, F) : 1 - S(.62f, .76f, F), Tief = H.Tat == ETat::Hauen ? .55f : 0; X.Beuge(FMath::Lerp(20 + Tief * 32, -10.f, A), FMath::Lerp(8.f, -24.f, A)); X.Bein(false, FVector(.20, .30, -1), FVector(.02, -.16, -1)); X.Bein(true, FVector(.24, -.20, -1), FVector(.02, -.12, -1));
			X.Arm(true, L(FVector(.10, .80, -.55 - Tief), FVector(.45, .30, .75), A), L(FVector(-.20, .95, -.20 - Tief), FVector(.05, -.35, .95), A)); X.Arm(false, L(FVector(-.20, .85, -.50 - Tief), FVector(-.25, .75, .55), A), L(FVector(-.45, .85, -.25 - Tief), FVector(-.75, .05, .75), A)); X.Nicke(14); break; }
		case ETat::Haemmern: { const float A = F < .6f ? S(0, .5f, F) : 1 - S(.6f, .72f, F); X.Beuge(16); X.Arm(true, L(FVector(.12, .75, -.62), FVector(.30, .45, -.25), A), L(FVector(-.10, .98, -.05), FVector(.05, .12, .99), A)); X.Arm(false, FVector(.05, .70, -.72), FVector(-.55, .85, .02)); X.Nicke(18); break; }
		case ETat::Ernten: { const float A = FMath::Sin(F * 2 * PI); X.Beuge(56 + 4 * A, A * 18); X.Bein(false, FVector(.16, .34, -1), FVector(.02, -.22, -1)); X.Bein(true, FVector(.20, -.05, -1), FVector(.02, -.22, -1)); X.Arm(true, FVector(.25 - A * .3, .55, -.85), FVector(-.35 - A * .6, .55, -.75)); X.Arm(false, FVector(.10, .75, -.70), FVector(-.25, .60, -.78)); X.Nicke(-8); break; }
		case ETat::Beten: { const float A = S(.05f, .40f, F) * (1 - S(.58f, .92f, F)); X.Schiebe(GBecken, FVector(0, -6, -Wade + 3 - 15 * A)); X.Bein(false, FVector(.20, .25 + .75 * A, -1), FVector(.05, -1, -.10)); X.Bein(true, FVector(.20, .25 + .75 * A, -1), FVector(.05, -1, -.10)); X.Beuge(66 * A - 7); const float O = 1 - A, W = .05f * FMath::Sin(T * 1.7f);
			X.Arm(false, L(FVector(.15, .9, -.15), FVector(.42 + W, .42, .78), O), L(FVector(0, 1, -.25), FVector(.12, .12, 1), O)); X.Arm(true, L(FVector(.15, .9, -.15), FVector(.42 - W, .42, .78), O), L(FVector(0, 1, -.25), FVector(.12, .12, 1), O)); X.Nicke(-18 * O + 20 * A); break; }
		case ETat::Tragen: X.Beuge(11); X.Arm(true, FVector(.45, .42, -.45), FVector(-.05, -.02, 1)); X.Arm(false, FVector(.20, .62, -.62), FVector(-.60, .35, .74), .7f); X.Nicke(6); break;
		case ETat::Stechen: { const float A = S(0, .22f, F) * (1 - S(.35f, .85f, F)); X.Beuge(8 + 16 * A, FMath::Lerp(-26.f, 24.f, A)); X.Bein(false, FVector(.16, .28 + .3 * A, -1), FVector(.02, -.20, -1)); X.Bein(true, FVector(.20, -.25 - .2 * A, -1), FVector(.02, -.25, -1)); X.Arm(true, L(FVector(.35, -.70, -.45), FVector(.05, .95, -.10), A), L(FVector(-.02, .95, .18), FVector(-.05, 1, .05), A)); X.Arm(false, FVector(.20, .62, -.55), FVector(-.50, .62, .55)); break; }
		case ETat::Schlagen: { const float A = F < .18f ? S(0, .18f, F) : 1 - S(.18f, .34f, F), Nach = S(.34f, .9f, F); X.Beuge(FMath::Lerp(20.f, -8.f, A) * (1 - Nach), FMath::Lerp(26.f, -32.f, A) * (1 - Nach)); X.Arm(true, L(L(FVector(-.10, .88, -.42), FVector(.55, .05, .78), A), FVector(.25, .35, -.85), Nach), L(L(FVector(-.45, .88, -.20), FVector(.10, -.45, .88), A), FVector(-.05, .95, .15), Nach)); X.Arm(false, FVector(.25, .55, -.62), FVector(-.55, .65, .52)); X.Bein(false, FVector(.16, .30, -1), FVector(.02, -.20, -1)); X.Bein(true, FVector(.22, -.28, -1), FVector(.02, -.22, -1)); break; }
		case ETat::Bogen: { const float A = F < .12f ? 0 : S(.2f, .9f, F); X.Beuge(0, 62); X.Arm(false, FVector(.30, .95, .06), FVector(.10, 1, .06)); X.Arm(true, L(FVector(-.20, .95, .02), FVector(.72, -.20, .18), A), L(FVector(-.35, .93, .05), FVector(-.55, .83, .02), A)); X.Dreh(GKopf, FVector::UpVector, -58); break; }
		case ETat::Baumeln: for (int32 K = 0; K < 2; K++) { const float U = T * 7 + K * 2.2f, V = T * 5.3f + K * 1.3f; X.Arm(K == 1, FVector(.75, .5 * FMath::Sin(U), .45 + .45 * FMath::Cos(V)), FVector(.35 * FMath::Sin(V), .6 * FMath::Cos(U), .8)); X.Bein(K == 1, FVector(.15, .55 * FMath::Sin(V + 1), -1), FVector(.05, -.35 - .45 * FMath::Sin(U), -1)); } X.Beuge(14 * FMath::Sin(T * 3)); X.Nicke(-22); break;
		case ETat::Sitzen: X.Schiebe(GBecken, FVector(0, -12, -Schenkel + 3)); X.Bein(false, FVector(.16, .98, .02), FVector(.04, .10, -1)); X.Bein(true, FVector(.16, .98, .02), FVector(.04, .22, -1)); X.Beuge(16 + 2 * FMath::Sin(T * .8f)); X.Arm(false, FVector(.16, .62, -.78), FVector(-.25, .92, -.18)); X.Arm(true, FVector(.16, .62, -.78), FVector(-.25, .92, -.18)); X.Nicke(6 + 5 * FMath::Sin(T * .31f)); X.Dreh(GKopf, FVector::UpVector, 22 * FMath::Sin(T * .23f)); break;
		case ETat::Reiten: { X.Bein(false, FVector(.62, .62, -.55), FVector(.02, -.25, -1)); X.Bein(true, FVector(.62, .62, -.55), FVector(.02, -.25, -1)); X.Beuge(8 + 4 * FMath::Sin(T * 9)); X.Arm(false, FVector(.10, .55, -.80), FVector(-.25, .92, .05)); const float A = S(0, .22f, F) * (1 - S(.35f, .85f, F)); X.Arm(true, L(FVector(.45, .05, -.65), FVector(.30, .85, -.30), A), L(FVector(.10, .75, .55), FVector(.05, 1, -.25), A)); break; }
		case ETat::Jubeln: { const float A = .5f + .5f * FMath::Sin(T * 7); X.Arm(false, FVector(.45, .1, .6 + .5 * A), FVector(.15, .1, 1)); X.Arm(true, FVector(.45, .1, 1.1 - .5 * A), FVector(.15, .1, 1)); X.Nicke(-16); break; }
		case ETat::Halten: X.Arm(true, FVector(.22, .05, -.95), FVector(.05, .82, .48), .92f); X.Arm(false, FVector(.25, .12, -.95), FVector(-.30, .85, .25), .8f); break;
		case ETat::Liegen: X.Arm(false, FVector(.35, .1, -.9), FVector(-.3, .5, -.8)); X.Arm(true, FVector(.5, .2, .6), FVector(-.6, .1, .7)); X.Bein(false, FVector(.10, .35, -1), FVector(0, -.45, -1)); break;
		default: break;
		}
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(X.P, Aus.Pose);
	}
	if (FMath::Abs(H.KopfDreh) + FMath::Abs(H.KopfNick) > .5f) { FSteller X(Aus.Pose, *H.Bau, 1); X.Dreh(GRuecken5, FVector::UpVector, H.KopfDreh * .2f); X.Dreh(GHals, FVector::UpVector, H.KopfDreh * .3f); X.Dreh(GKopf, FVector::UpVector, H.KopfDreh * .5f); X.Nicke(-H.KopfNick); FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(X.P, Aus.Pose); }
	// Finger schließen: 0 offen, 1 Faust
	const FBoneContainer& C = Aus.Pose.GetBoneContainer(); for (int32 Seite = 0; Seite < 2; Seite++) { const float W = Seite ? H.GriffR : H.GriffL; if (H.Tat != ETat::Hand && W < .3f) continue; for (int32 I = 0; I < 15; I++) { const int32 B = H.Bau->Finger[Seite][I]; if (B < 0) continue; const FCompactPoseBoneIndex K = C.MakeCompactPoseIndex(FMeshPoseBoneIndex(B)); if (!K.IsValid()) continue; const float Leben = H.Tat == ETat::Hand ? 2.6f * FMath::Sin(T * 1.6f + (I / 3) * .9f + (I % 3) * .4f) : 0, Grad = I < 3 ? H.Daumen * (I == 0 ? 20 : 34) : W * (I % 3 == 0 ? 62 : I % 3 == 1 ? 82 : 52); FTransform& Q = Aus.Pose[K]; Q.SetRotation((Q.GetRotation() * FQuat(H.Bau->FingerAchse[Seite][I], FMath::DegreesToRadians(Grad + Leben))).GetNormalized()); } }
	return true;
}
