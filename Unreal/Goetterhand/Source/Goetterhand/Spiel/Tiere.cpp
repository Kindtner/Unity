#include "Tiere.h"
#include "Async/ParallelFor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace Tierbau
{
static float Weg(const FKapsel& C, const FVector3f& P) { const FVector3f D = C.B - C.A; const float T = FMath::Clamp(FVector3f::DotProduct(P - C.A, D) / FMath::Max(FVector3f::DotProduct(D, D), 1e-4f), 0.f, 1.f); return (P - C.A - D * T).Size() - FMath::Lerp(C.Ra, C.Rb, T); }
static float Feld(const TArray<FKapsel>& T, const FVector3f& P, float K) { float D = 1e6f; for (const FKapsel& C : T) { const float E = Weg(C, P), Kk = FMath::Min(K, 1.4f * FMath::Min(C.Ra, C.Rb) + .2f), H = FMath::Max(Kk - FMath::Abs(D - E), 0.f) / Kk; D = FMath::Min(D, E) - H * H * Kk * .25f; } return D; }

FNetzdaten Huelle(const TArray<FKapsel>& T, float Z, float Weich, FColor Bauch, float Menge, bool bHoch)
{
	FNetzdaten D; FVector3f Mi(1e6f), Ma(-1e6f); for (const FKapsel& C : T) for (const auto& [P, R] : {TPair<FVector3f, float>(C.A, C.Ra), TPair<FVector3f, float>(C.B, C.Rb)}) { Mi = FVector3f::Min(Mi, P - FVector3f(R + Weich + Z)); Ma = FVector3f::Max(Ma, P + FVector3f(R + Weich + Z)); }
	const FIntVector N(FMath::CeilToInt((Ma.X - Mi.X) / Z) + 1, FMath::CeilToInt((Ma.Y - Mi.Y) / Z) + 1, FMath::CeilToInt((Ma.Z - Mi.Z) / Z) + 1); TArray<float> W; W.SetNumUninitialized(N.X * N.Y * N.Z);
	const auto Nr = [&](int32 X, int32 Y, int32 H) { return (H * N.Y + Y) * N.X + X; }; const auto Ort = [&](int32 X, int32 Y, int32 H) { return Mi + FVector3f(float(X), float(Y), float(H)) * Z; };
	ParallelFor(N.Z, [&](int32 H) { for (int32 Y = 0; Y < N.Y; Y++) for (int32 X = 0; X < N.X; X++) W[Nr(X, Y, H)] = Feld(T, Ort(X, Y, H), Weich); });
	TArray<int32> E; E.Init(-1, W.Num()); static const int32 K[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
	for (int32 H = 0; H + 1 < N.Z; H++) for (int32 Y = 0; Y + 1 < N.Y; Y++) for (int32 X = 0; X + 1 < N.X; X++)
	{
		float V[8]; int32 M = 0; for (int32 I = 0; I < 8; I++) { V[I] = W[Nr(X + (I & 1), Y + ((I >> 1) & 1), H + (I >> 2))]; M |= (V[I] < 0) << I; } if (M == 0 || M == 255) continue;
		FVector3f S(0); int32 Zahl = 0; for (const auto& Q : K) { const int32 A = Q[0], B = Q[1]; if ((V[A] < 0) == (V[B] < 0)) continue; const float F = V[A] / (V[A] - V[B]); S += FMath::Lerp(Ort(X + (A & 1), Y + ((A >> 1) & 1), H + (A >> 2)), Ort(X + (B & 1), Y + ((B >> 1) & 1), H + (B >> 2)), F); Zahl++; }
		E[Nr(X, Y, H)] = D.Ecke(S / float(Zahl));
	}
	const auto Viereck = [&](int32 A, int32 B, int32 C, int32 F, bool bUm) { if (A < 0 || B < 0 || C < 0 || F < 0) return; if (bUm) { D.Drei(A, C, B); D.Drei(A, F, C); } else { D.Drei(A, B, C); D.Drei(A, C, F); } };
	for (int32 H = 1; H + 1 < N.Z; H++) for (int32 Y = 1; Y + 1 < N.Y; Y++) for (int32 X = 1; X + 1 < N.X; X++)
	{
		const bool b = W[Nr(X, Y, H)] < 0; if (b != (W[Nr(X + 1, Y, H)] < 0)) Viereck(E[Nr(X, Y - 1, H - 1)], E[Nr(X, Y, H - 1)], E[Nr(X, Y, H)], E[Nr(X, Y - 1, H)], b);
		if (b != (W[Nr(X, Y + 1, H)] < 0)) Viereck(E[Nr(X - 1, Y, H - 1)], E[Nr(X, Y, H - 1)], E[Nr(X, Y, H)], E[Nr(X - 1, Y, H)], !b); if (b != (W[Nr(X, Y, H + 1)] < 0)) Viereck(E[Nr(X - 1, Y - 1, H)], E[Nr(X, Y - 1, H)], E[Nr(X, Y, H)], E[Nr(X - 1, Y, H)], b);
	}
	D.N.SetNum(D.P.Num()); ParallelFor(D.P.Num(), [&](int32 I)
	{
		const FVector3f P = D.P[I]; const float H = Z * .6f; const FVector3f G(Feld(T, P + FVector3f(H, 0, 0), Weich) - Feld(T, P - FVector3f(H, 0, 0), Weich), Feld(T, P + FVector3f(0, H, 0), Weich) - Feld(T, P - FVector3f(0, H, 0), Weich), Feld(T, P + FVector3f(0, 0, H), Weich) - Feld(T, P - FVector3f(0, 0, H), Weich)); D.N[I] = G.GetSafeNormal();
		FLinearColor C(0, 0, 0, 0); float Sum = 0; for (const FKapsel& Q : T) { const float G2 = FMath::Exp(-FMath::Max(0.f, Weg(Q, P)) * 2.2f / Z); C += FLinearColor(Q.F.R, Q.F.G, Q.F.B) * G2; Sum += G2; } C *= 1 / FMath::Max(Sum, 1e-6f); const float U = Menge * FMath::SmoothStep(.15f, .8f, -D.N[I].Z); C = FMath::Lerp(C, FLinearColor(Bauch.R, Bauch.G, Bauch.B), U);
		D.C[I] = FColor(uint8(C.R), uint8(C.G), uint8(C.B)); D.UV[I] = bHoch ? FVector2f(P.X * .01f + P.Y * .008f, P.Z * .01f) : FVector2f(P.Z * .009f + P.Y * .008f, P.X * .01f);
	});
	// Drehsinn an die Normalen anpassen
	for (int32 I = 0; I + 2 < D.I.Num(); I += 3) { const FVector3f A = D.P[D.I[I]], F = FVector3f::CrossProduct(D.P[D.I[I + 2]] - A, D.P[D.I[I + 1]] - A); if (FVector3f::DotProduct(F, D.N[D.I[I]] + D.N[D.I[I + 1]] + D.N[D.I[I + 2]]) < 0) Swap(D.I[I + 1], D.I[I + 2]); }
	return D;
}
}

namespace
{
// Rollen der Teile: 0 Rumpf, 1 Kopf, 2-5 Oberbein (vorn l, vorn r, hinten l, hinten r), 6-9 Unterbein, 10 Schweif, 11-12 Flügel, 13-14 Flügelspitzen
struct FTeil { int32 Rolle, Eltern; FVector Gelenk; UStaticMesh* Netz; };
struct FArt { TArray<FTeil> Teile; float Ruecken = 0, Hoch = 0; };
TMap<uint8, FArt> Arten; TArray<TStrongObjectPtr<UStaticMesh>> Halter;
using V = FVector3f;
UStaticMesh* Fertig(const FNetzdaten& D) { UStaticMesh* M = Form::Netz(GetTransientPackage(), D, Form::Stoff(TEXT("M_Tier"))); Halter.Emplace(M); return M; }

/** Vierbeiner nach Maßen. L Rumpflänge, H Schulterhöhe. */
FArt Vierbeiner(ETier T)
{
	FArt A; const bool W = T == ETier::Wolf, P = T == ETier::Pferd, B = T == ETier::Bestie, R = T == ETier::Hirsch; const float Z = W ? 1.5f : P ? 2.6f : B ? 3.f : 1.7f, K = W ? 7.f : P ? 13.f : B ? 15.f : 8.f;
	const FColor Fell = W ? FColor(104, 98, 90) : P ? FColor(94, 58, 34) : B ? FColor(58, 48, 44) : FColor(132, 88, 52), Dunkel = W ? FColor(52, 48, 46) : P ? FColor(26, 20, 17) : B ? FColor(28, 22, 22) : FColor(70, 46, 30), Hell = W ? FColor(188, 180, 166) : P ? FColor(120, 82, 54) : B ? FColor(112, 70, 48) : FColor(198, 172, 136), Schwarz(14, 12, 11), Horn(206, 190, 158);
	const auto S = [](std::initializer_list<FKapsel> L) { return TArray<FKapsel>(L); }; TArray<FKapsel> Ru, Ko; float Hv, Hh, Lo, Lu; FVector Kg, Vb, Hb, Sw; TArray<FKapsel> Ov, Uv, Oh, Uh, Sc;
	if (W)
	{
		A.Hoch = 62; A.Ruecken = 80; Ru = S({{V(24, 0, -2), V(4, 0, -1), 16.5f, 14.5f, Fell}, {V(4, 0, 0), V(-34, 0, 3), 13.5f, 11.5f, Fell}, {V(-30, 0, 4), V(-42, 0, 2), 12, 10.5f, Fell}, {V(22, 0, 9), V(-34, 0, 13), 8, 5, Dunkel}, {V(26, 0, 4), V(46, 0, 20), 14.5f, 11, Fell}, {V(30, 0, -6), V(40, 0, 4), 10, 9, Hell}}); Kg = FVector(44, 0, 20);
		Ko = S({{V(2, 0, 2), V(15, 0, 7), 11, 9.5f, Fell}, {V(18, 0, 5), V(34, 0, 1.5f), 6.2f, 3.9f, Fell}, {V(17, 0, 1), V(31, 0, -2.5f), 4.6f, 2.8f, Hell}, {V(37, 0, 3.4f), V(37.6f, 0, 3.2f), 1.9f, 1.9f, Schwarz}, {V(10, 6, 13), V(8, 8, 24), 3.6f, .9f, Dunkel}, {V(10, -6, 13), V(8, -8, 24), 3.6f, .9f, Dunkel}, {V(20.5f, 4.9f, 8.6f), V(21, 5, 8.6f), 1.15f, 1.15f, FColor(226, 168, 44)}, {V(20.5f, -4.9f, 8.6f), V(21, -5, 8.6f), 1.15f, 1.15f, FColor(226, 168, 44)}, {V(21.6f, 5.1f, 8.6f), V(21.7f, 5.1f, 8.6f), .55f, .55f, Schwarz}, {V(21.6f, -5.1f, 8.6f), V(21.7f, -5.1f, 8.6f), .55f, .55f, Schwarz}, {V(6, 9, -2), V(2, 11, -7), 5, 3.5f, Hell}, {V(6, -9, -2), V(2, -11, -7), 5, 3.5f, Hell}});
		Vb = FVector(22, 9, -6); Hb = FVector(-37, 8.5, -1); Sw = FVector(-50, 0, 6); Ov = S({{V(0, 0, 2), V(-3, 0, -26), 8.5f, 4.6f, Fell}}); Uv = S({{V(0, 0, 0), V(2, 0, -26), 4.4f, 3.1f, Hell}, {V(3, 0, -28), V(7, 0, -28.5f), 3.5f, 2.8f, Hell}}); Oh = S({{V(0, 0, 0), V(6, 0, -25), 10.5f, 5.6f, Fell}}); Uh = S({{V(0, 0, 0), V(-11, 0, -15), 5, 3.3f, Fell}, {V(-11, 0, -15), V(-8, 0, -32), 3.2f, 3, Hell}, {V(-7, 0, -34), V(-2, 0, -34.5f), 3.5f, 2.8f, Hell}}); Lo = 26; Lu = 29; Sc = S({{V(0, 0, 0), V(-14, 0, -8), 4, 6.5f, Fell}, {V(-14, 0, -8), V(-34, 0, -20), 6.5f, 2.4f, Dunkel}});
		Hv = -26; Hh = -25;
	}
	else if (B)
	{
		A.Hoch = 150; A.Ruecken = 230; Ru = S({{V(60, 0, 6), V(10, 0, 4), 62, 52, Fell}, {V(10, 0, 0), V(-78, 0, -12), 50, 38, Fell}, {V(70, 0, 30), V(100, 0, 42), 44, 34, Dunkel}, {V(-70, 0, -12), V(-96, 0, -18), 38, 30, Fell}}); for (int32 I = 0; I < 8; I++) Ru.Add({V(72 - I * 22.f, 0, 62 - I * 6.f), V(58 - I * 22.f, 0, 88 - I * 7.f + (I < 3 ? 8 : 0)), 7, 1.2f, Horn}); Kg = FVector(104, 0, 44);
		Ko = S({{V(0, 0, 0), V(28, 0, 2), 32, 28, Fell}, {V(36, 0, -6), V(68, 0, -12), 19, 14, Fell}, {V(30, 0, -20), V(62, 0, -28), 13, 8, Hell}, {V(82, 0, -7), V(83, 0, -7), 5, 5, Schwarz}, {V(18, 20, 20), V(26, 52, 40), 9, 6, Horn}, {V(26, 52, 40), V(52, 62, 66), 6, 1.3f, Horn}, {V(18, -20, 20), V(26, -52, 40), 9, 6, Horn}, {V(26, -52, 40), V(52, -62, 66), 6, 1.3f, Horn}, {V(47, 15, 9), V(49, 15.5f, 9), 3.6f, 3.6f, FColor(255, 150, 20)}, {V(47, -15, 9), V(49, -15.5f, 9), 3.6f, 3.6f, FColor(255, 150, 20)}, {V(66, 9, -20), V(70, 11, -34), 3.2f, .7f, Horn}, {V(66, -9, -20), V(70, -11, -34), 3.2f, .7f, Horn}, {V(64, 7, -26), V(67, 8, -14), 2.6f, .6f, Horn}, {V(64, -7, -26), V(67, -8, -14), 2.6f, .6f, Horn}});
		Vb = FVector(58, 42, -14); Hb = FVector(-74, 30, -18); Sw = FVector(-118, 0, -8); Ov = S({{V(0, 0, 6), V(-4, 4, -58), 32, 20, Fell}}); Uv = S({{V(0, 0, 0), V(6, 0, -60), 19, 15, Dunkel}, {V(10, 0, -66), V(24, 0, -68), 17, 11, Dunkel}, {V(32, 8, -72), V(44, 9, -76), 4.5f, 1, Horn}, {V(34, 0, -72), V(47, 0, -76), 4.5f, 1, Horn}, {V(32, -8, -72), V(44, -9, -76), 4.5f, 1, Horn}}); Oh = S({{V(0, 0, 0), V(14, 0, -50), 30, 17, Fell}}); Uh = S({{V(0, 0, 0), V(-20, 0, -32), 15, 11, Fell}, {V(-20, 0, -32), V(-12, 0, -64), 11, 11, Dunkel}, {V(-8, 0, -72), V(10, 0, -73), 14, 9, Dunkel}}); Sc = S({{V(0, 0, 0), V(-50, 0, -14), 15, 9, Fell}, {V(-50, 0, -14), V(-112, 0, 6), 9, 4, Dunkel}, {V(-112, 0, 6), V(-130, 0, 18), 8, 1.2f, Horn}});
		Hv = -58; Hh = -50; Lo = 58; Lu = 70;
	}
	else
	{
		const float M = P ? 1.f : .62f, D = P ? 1.f : .74f; A.Hoch = 118 * M; A.Ruecken = 150 * M; const auto Q = [M](float X, float Y, float H) { return V(X, Y, H) * M; };
		Ru = S({{Q(42, 0, 2), Q(8, 0, 1), 29 * M * D, 28 * M * D, Fell}, {Q(8, 0, -1), Q(-38, 0, 2), 28.5f * M * D, 27 * M * D, Fell}, {Q(-38, 0, 5), Q(-54, 0, 4), 27 * M * D, 22 * M * D, Fell}, {Q(44, 0, 12), Q(72, 0, 44), 22 * M * D, 15 * M * D, Fell}, {Q(72, 0, 44), Q(92, 0, 72), 15 * M * D, 11 * M * D, Fell}}); if (P) for (int32 I = 0; I < 9; I++) Ru.Add({Q(36 + I * 6.5f, 0, 32 + I * 6.6f), Q(28 + I * 6.5f, (I % 2 ? 7.f : -7.f), 24 + I * 6.4f), 5, 2.4f, Dunkel}); else Ru.Add({Q(-66, 0, 2), Q(-72, 0, -2), 9, 7, FColor(226, 214, 196)}); Kg = FVector(90, 0, 74) * M;
		Ko = S({{Q(0, 0, 2), Q(10, 0, -1), 13 * M, 13 * M, Fell}, {Q(12, 0, -4), Q(44, 0, -27), 11.5f * M, 7.4f * M, Fell}, {Q(44, 0, -28), Q(48, 0, -31), 7.6f * M, 7 * M, Dunkel}, {Q(-2, 6, 12), Q(-1, 8, 26), 3.4f * M, 1 * M, Fell}, {Q(-2, -6, 12), Q(-1, -8, 26), 3.4f * M, 1 * M, Fell}, {Q(15, 10, 1), Q(15.5f, 10.2f, 1), 2.3f * M, 2.3f * M, Schwarz}, {Q(15, -10, 1), Q(15.5f, -10.2f, 1), 2.3f * M, 2.3f * M, Schwarz}}); if (P) Ko.Append({{Q(-4, 0, 14), Q(16, 0, 5), 5, 3, Dunkel}});
		if (R) for (const float Y : {1.f, -1.f}) Ko.Append({{Q(-2, 7 * Y, 14), Q(-16, 20 * Y, 52), 2.4f, 1.7f, Horn}, {Q(-16, 20 * Y, 52), Q(-2, 32 * Y, 88), 1.7f, .7f, Horn}, {Q(-8, 12 * Y, 30), Q(14, 18 * Y, 44), 1.6f, .6f, Horn}, {Q(-15, 21 * Y, 56), Q(8, 24 * Y, 68), 1.5f, .6f, Horn}, {Q(-11, 25 * Y, 68), Q(-26, 30 * Y, 90), 1.5f, .6f, Horn}});
		Vb = FVector(40, 15 * D, -10) * M; Hb = FVector(-46, 14 * D, -4) * M; Sw = FVector(-74, 0, 16) * M; const float Dn = P ? 1 : .78f;
		Ov = S({{Q(0, 0, 2), Q(0, 0, -46), 14 * M * Dn, 7.5f * M * Dn, Fell}}); Uv = S({{Q(0, 0, 0), Q(0, 0, -30), 6.8f * M * Dn, 4.4f * M * Dn, P ? Dunkel : Fell}, {Q(0, 0, -30), Q(3, 0, -52), 5 * M * Dn, 4.6f * M * Dn, P ? Dunkel : Fell}, {Q(4, 0, -56), Q(6, 0, -60), 6 * M * Dn, 7 * M * Dn, Schwarz}}); Oh = S({{Q(0, 0, 0), Q(8, 0, -44), 19 * M * Dn, 9 * M * Dn, Fell}}); Uh = S({{Q(0, 0, 0), Q(-15, 0, -24), 8.4f * M * Dn, 5.4f * M * Dn, Fell}, {Q(-15, 0, -24), Q(-9, 0, -60), 5 * M * Dn, 4.6f * M * Dn, P ? Dunkel : Fell}, {Q(-8, 0, -64), Q(-6, 0, -67), 6 * M * Dn, 7 * M * Dn, Schwarz}});
		Sc = P ? S({{V(0, 0, 0), V(-12, 0, -14), 5, 7, Dunkel}, {V(-12, 0, -14), V(-20, 0, -72), 7, 4, Dunkel}}) : S({{V(0, 0, 0), V(-5, 0, -7), 3.6f, 3, FColor(226, 214, 196)}}); Hv = -46 * M; Hh = -44 * M; Lo = 46 * M; Lu = 60 * M;
	}
	A.Teile.Add({0, -1, FVector(0, 0, A.Hoch), Fertig(Tierbau::Huelle(Ru, Z, K, Hell, .85f, false))}); A.Teile.Add({1, 0, Kg, Fertig(Tierbau::Huelle(Ko, W ? .8f : B ? 2.f : P ? 1.4f : .9f, K * .5f, Hell, .6f, false))});
	UStaticMesh *O1 = Fertig(Tierbau::Huelle(Ov, Z, K * .6f, Hell, 0, true)), *U1 = Fertig(Tierbau::Huelle(Uv, Z * .7f, K * .4f, Hell, 0, true)), *O2 = Fertig(Tierbau::Huelle(Oh, Z, K * .6f, Hell, 0, true)), *U2 = Fertig(Tierbau::Huelle(Uh, Z * .7f, K * .4f, Hell, 0, true)); const FVector Kv(Ov[0].B.X, Ov[0].B.Y, Hv), Kh(Oh[0].B.X, Oh[0].B.Y, Hh);
	for (int32 I = 0; I < 4; I++) { const float Y = I % 2 ? 1 : -1; const FVector G = I < 2 ? Vb : Hb; A.Teile.Add({2 + I, 0, FVector(G.X, G.Y * Y, G.Z), I < 2 ? O1 : O2}); } for (int32 I = 0; I < 4; I++) A.Teile.Add({6 + I, 2 + I, I < 2 ? Kv : Kh, I < 2 ? U1 : U2}); A.Teile.Add({10, 0, Sw, Fertig(Tierbau::Huelle(Sc, Z, K * .6f, Hell, 0, false))}); return A;
}
FArt Moewe()
{
	FArt A; const FColor Weiss(232, 232, 228), Grau(120, 126, 134), Schwarz(22, 22, 24), Gelb(226, 160, 40); A.Hoch = 0; A.Teile.Add({0, -1, FVector::ZeroVector, Fertig(Tierbau::Huelle({{V(12, 0, 1), V(-12, 0, 0), 7, 5.5f, Weiss}, {V(18, 0, 4), V(20, 0, 4), 4.6f, 4.3f, Weiss}, {V(24, 0, 3.5f), V(29, 0, 2.4f), 1.5f, .8f, Gelb}, {V(-12, 0, 0), V(-28, 0, 1), 5, 1.6f, Weiss}, {V(-26, 4, 1), V(-33, 7, 1), 1.2f, .6f, Weiss}, {V(-26, -4, 1), V(-33, -7, 1), 1.2f, .6f, Weiss}, {V(21, 3.6f, 5), V(21.2f, 3.7f, 5), .8f, .8f, Schwarz}, {V(21, -3.6f, 5), V(21.2f, -3.7f, 5), .8f, .8f, Schwarz}}, 1.f, 3, Weiss, 0, false))});
	for (const float S : {-1.f, 1.f})
	{
		const auto Fl = [S](float L, float T0, float T1, float X1, FColor C0, FColor C1) { FNetzdaten D; for (int32 I = 0; I <= 8; I++) for (int32 J = 0; J <= 5; J++) { const float U = I / 8.f, W = J / 5.f, T = FMath::Lerp(T0, T1, U); D.Ecke(V(X1 * U + T * (.35f - W), S * L * U, FMath::Sin(W * PI) * T * .10f * (1 - U * .6f)), FVector2f(W * .2f, U * .5f), I > 6 ? C1 : C0); } for (int32 I = 0; I < 8; I++) for (int32 J = 0; J < 5; J++) { const int32 K = I * 6 + J; D.Drei(K, K + 1, K + 6); D.Drei(K + 1, K + 7, K + 6); } D.Glaette(); for (FVector3f& N : D.N) if (N.Z < 0) N = -N; return D; };
		A.Teile.Add({S < 0 ? 11 : 12, 0, FVector(4, S * 4, 3), Fertig(Fl(34, 20, 16, 8, Grau, Grau))}); A.Teile.Add({S < 0 ? 13 : 14, S < 0 ? 1 : 3, FVector(8, S * 34, 0), Fertig(Fl(38, 16, 3, -16, Grau, Schwarz))});
	}
	return A;
}
}

void FTier::Baue(AActor* Besitzer, USceneComponent* An, ETier T)
{
	Art = T; if (!Arten.Contains(uint8(T))) Arten.Add(uint8(T), T == ETier::Moewe ? Moewe() : Vierbeiner(T)); const FArt& A = Arten[uint8(T)]; Ruecken = A.Ruecken; Zeit = FMath::FRand() * 20;
	Wurzel = NewObject<USceneComponent>(Besitzer); Wurzel->SetMobility(EComponentMobility::Movable); Wurzel->SetupAttachment(An); Wurzel->RegisterComponent(); TArray<UStaticMeshComponent*> C;
	for (const FTeil& P : A.Teile) { UStaticMeshComponent* N = Form::Neu(Besitzer, P.Eltern < 0 ? Wurzel : Cast<USceneComponent>(C[P.Eltern]), P.Netz); N->SetRelativeLocation(P.Gelenk); C.Add(N); Glieder.Add({N, P.Rolle, P.Gelenk.Y < 0 ? -1.f : 1.f, P.Gelenk}); } Rumpf = C[0];
}
void FTier::Entferne() { for (FGlied& G : Glieder) G.C->DestroyComponent(); Glieder.Empty(); if (Wurzel) Wurzel->DestroyComponent(); Wurzel = nullptr; Rumpf = nullptr; }
void FTier::Zeige(bool bAn) { if (Wurzel && Wurzel->IsVisible() != bAn) Wurzel->SetVisibility(bAn, true); }
void FTier::Werte(int32 Nr, float W) { for (FGlied& G : Glieder) G.C->SetCustomPrimitiveDataFloat(Nr, W); }
void FTier::Bewege(float Dt, float Tempo, float Kampf, float Schlaf, float BD, float BN)
{
	if (!Wurzel) return; Zeit += Dt; Ist = FMath::FInterpTo(Ist, Tempo, Dt, 6.f); KampfIst = FMath::FInterpTo(KampfIst, Kampf, Dt, 7.f); Kopf = FMath::FInterpTo(Kopf, BD, Dt, 4.f); Nick = FMath::FInterpTo(Nick, BN, Dt, 4.f); const float G = FMath::Min(Ist, 3.2f), Lang = FMath::Clamp(G / 1.1f, 0.f, 1.f), Galopp = FMath::SmoothStep(1.6f, 2.4f, G); Lauf += Dt * (2.2f + G * 3.4f) * (G > .03f ? 1 : 0);
	if (Art == ETier::Moewe) { const float S = FMath::Sin(Zeit * 7.5f), M = FMath::SmoothStep(-.2f, .5f, FMath::Sin(Zeit * .45f)) * (1 - Schlaf); for (FGlied& Q : Glieder) { if (Q.Rolle == 11 || Q.Rolle == 12) Q.C->SetRelativeRotation(FRotator(0, 0, Q.Seite * -(7 + 30 * M * S))); else if (Q.Rolle > 12) Q.C->SetRelativeRotation(FRotator(0, 0, Q.Seite * (11 - 24 * M * FMath::Sin(Zeit * 7.5f - 1.1f)))); } return; }
	const float Weite = FMath::Lerp(24.f, 40.f, Galopp) * Lang, Sprung = KampfIst * FMath::Max(0.f, FMath::Sin(Zeit * 9));
	for (FGlied& Q : Glieder)
	{
		if (Q.Rolle == 0) { const float Atem = FMath::Sin(Zeit * 1.9f) * .012f; Q.C->SetRelativeLocation(Q.Gelenk + FVector(Sprung * Q.Gelenk.Z * .12, 0, Q.Gelenk.Z * (.035 * Lang * FMath::Sin(Lauf * (Galopp > .5f ? 1 : 2)) - .62 * Schlaf))); Q.C->SetRelativeRotation(FRotator(Galopp * 7 * FMath::Sin(Lauf + .6f) + Sprung * 12, 0, Lang * 2 * FMath::Sin(Lauf))); Q.C->SetRelativeScale3D(FVector(1, 1 + Atem, 1 + Atem)); }
		else if (Q.Rolle == 1) Q.C->SetRelativeRotation(FRotator(-Galopp * 6 * FMath::Sin(Lauf + .6f) + Nick + 3 * FMath::Sin(Zeit * .7f) + KampfIst * 16 * FMath::Sin(Zeit * 11) - 34 * Schlaf, Kopf * (1 - Lang * .6f) + (1 - Lang) * 9 * FMath::Sin(Zeit * .33f), 0));
		else if (Q.Rolle == 10) Q.C->SetRelativeRotation(FRotator(Lang * 22 + 5 * FMath::Sin(Zeit * 1.3f), (Art == ETier::Wolf ? 22 : 10) * FMath::Sin(Zeit * (Art == ETier::Wolf ? 5.2f : 1.7f)), 0));
		else
		{
			const int32 B = (Q.Rolle - 2) % 4; const bool bHinten = B >= 2; const float Trab = (B == 0 || B == 3) ? 0.f : PI, Gal = (bHinten ? PI * 1.1f : 0) + (B % 2) * .5f, Ph = Lauf + FMath::Lerp(Trab, Gal, Galopp), Liegen = Schlaf * (bHinten ? 58 : -52);
			if (Q.Rolle < 6) Q.C->SetRelativeRotation(FRotator(Weite * FMath::Sin(Ph) + Liegen + (bHinten ? 0 : Sprung * 46), 0, 0)); else Q.C->SetRelativeRotation(FRotator(-Weite * (bHinten ? 1.f : 1.35f) * FMath::Max(0.f, FMath::Cos(Ph)) + (bHinten ? -96 : 96) * Schlaf, 0, 0));
		}
	}
}
