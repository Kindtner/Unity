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
/** Die übrigen Gefährten des Gottes. Gleiche Gelenke wie beim Wolf, aber eigene Körper. */
FArt Gefaehrte(ETier T)
{
	FArt A; const bool L = T == ETier::Loewe, B = T == ETier::Baer, S = T == ETier::Stier, E = T == ETier::Eber, P = T == ETier::Panther, D = T == ETier::Drache, bHuf = S || E; const FColor Schwarz(14, 12, 11), Horn(206, 190, 158);
	const FColor Fell = L ? FColor(172, 124, 70) : B ? FColor(78, 52, 34) : S ? FColor(62, 38, 26) : E ? FColor(74, 58, 46) : P ? FColor(25, 24, 27) : FColor(44, 74, 58), Dunkel = L ? FColor(84, 46, 24) : B ? FColor(50, 33, 23) : S ? FColor(28, 19, 16) : E ? FColor(38, 30, 27) : P ? FColor(15, 15, 17) : FColor(24, 40, 36), Hell = L ? FColor(212, 178, 128) : B ? FColor(132, 96, 62) : S ? FColor(110, 82, 60) : E ? FColor(112, 92, 74) : P ? FColor(40, 38, 42) : FColor(168, 138, 74);
	TArray<FKapsel> Ru, Ko, Ov, Uv, Oh, Uh, Sc; FVector Kg, Vb, Hb, Sw; float Lo = 0, Lu = 0, Z = 1.8f, K = 8, Zk = 1, Ro = 9, Rh = 11, Ru0 = 5, Pf = 4; const auto An = [](TArray<FKapsel>& Z0, std::initializer_list<FKapsel> N) { Z0.Append(N); };
	const auto Auge = [&](float X, float Y, float H, float R, FColor C) { for (const float Q : {1.f, -1.f}) An(Ko, {{V(X, Y * Q, H), V(X + .5f, Y * 1.02f * Q, H), R, R, C}, {V(X + R * .9f, (Y + R * .35f) * Q, H), V(X + R * .95f, (Y + R * .35f) * Q, H), R * .5f, R * .5f, Schwarz}}); };
	if (L || P)
	{
		const float F = P ? .84f : 1.f; A.Ruecken = 96; Lo = 32; Lu = 36; Ro = 9.5f * F; Rh = 12.5f * F; Ru0 = 5.2f * F; Pf = 5.2f * F; Vb = FVector(27, 9.5f * F, -7); Hb = FVector(-44, 9.5f * F, -2); Kg = FVector(54, 0, P ? 15 : 20); Sw = FVector(-58, 0, 5);
		Ru = {{V(28, 0, -1), V(4, 0, -1), 18.5f * F, 16 * F, Fell}, {V(4, 0, -1), V(-38, 0, 2), 15.5f * F, 13 * F, Fell}, {V(-36, 0, 3), V(-50, 0, 1), 14 * F, 12 * F, Fell}, {V(30, 0, 4), V(54, 0, P ? 14.f : 18.f), 16 * F, 12.5f * F, Fell}, {V(30, 0, 11), V(20, 0, 13), 8 * F, 7 * F, Fell}};
		if (L) { An(Ru, {{V(34, 0, 3), V(50, 0, 14), 23, 22, Dunkel}, {V(38, 0, -12), V(50, 0, -4), 15, 15, Dunkel}, {V(26, 0, 12), V(40, 0, 22), 13, 15, Dunkel}}); for (int32 I = 0; I < 11; I++) { const float W = I * 2 * PI / 11; An(Ru, {{V(46, FMath::Sin(W) * 17, 12 + FMath::Cos(W) * 17), V(36, FMath::Sin(W) * 25, 9 + FMath::Cos(W) * 24), 7, 3.2f, I % 2 ? Dunkel : FColor(116, 66, 32)}}); } }
		An(Ko, {{V(2, 0, 3), V(15, 0, 6), 13 * F, 11.5f * F, Fell}, {V(18, 0, 1.5f), V(29, 0, -1), 8.2f * F, 6.6f * F, Fell}, {V(22, 0, -4.5f), V(28, 0, -6), 5.6f * F, 4.4f * F, Hell}, {V(20, 0, 6), V(33, 0, 2.8f), 4.2f * F, 3.4f * F, Fell}, {V(34.4f, 0, 2.4f), V(35, 0, 2), 2.5f * F, 2.3f * F, Schwarz}, {V(7, 9.5f * F, 13 * F), V(5, 11.5f * F, 18.5f * F), 4.4f, 2.6f, P ? Dunkel : Fell}, {V(7, -9.5f * F, 13 * F), V(5, -11.5f * F, 18.5f * F), 4.4f, 2.6f, P ? Dunkel : Fell}, {V(29, 3.4f, -2.4f), V(30, 3.6f, -3), 3.8f * F, 3.4f * F, Hell}, {V(29, -3.4f, -2.4f), V(30, -3.6f, -3), 3.8f * F, 3.4f * F, Hell}}); Auge(22.5f, 6.0f * F, 8.0f * F, 1.5f, P ? FColor(150, 214, 60) : FColor(222, 160, 40));
		if (L) { for (int32 I = 0; I < 12; I++) { const float W = (I + .5f) * 2 * PI / 12, H = FMath::Cos(W); An(Ko, {{V(4, FMath::Sin(W) * 13, 4 + H * 12), V(-3, FMath::Sin(W) * 22, 2 + H * 20), 7.5f, 3.4f, I % 2 ? Dunkel : FColor(126, 74, 36)}}); } }
		Sc = {{V(0, 0, 0), V(-14, 0, -16), 4.2f * F, 3 * F, Fell}, {V(-14, 0, -16), V(-30, 0, -36), 3 * F, 2.5f * F, Fell}, {V(-30, 0, -36), V(-48, 0, -40), 2.5f * F, P ? 2.3f : 2.2f, P ? Dunkel : Fell}}; if (L) An(Sc, {{V(-48, 0, -40), V(-57, 0, -38), 4.4f, 1.6f, Dunkel}}); else An(Sc, {{V(-48, 0, -40), V(-64, 0, -33), 2.3f, 1.6f, Dunkel}});
	}
	else if (B)
	{
		A.Ruecken = 118; Z = 2.2f; K = 12; Zk = 1.3f; Lo = 33; Lu = 35; Ro = 16; Rh = 19; Ru0 = 9.5f; Pf = 8.5f; Vb = FVector(32, 15, -14); Hb = FVector(-48, 15, -12); Kg = FVector(66, 0, 10); Sw = FVector(-72, 0, 4);
		Ru = {{V(34, 0, 0), V(0, 0, 0), 29, 29, Fell}, {V(0, 0, -1), V(-44, 0, 2), 29, 27, Fell}, {V(-42, 0, 2), V(-56, 0, -2), 26, 20, Fell}, {V(30, 0, 18), V(14, 0, 18), 16, 13, Fell}, {V(40, 0, 2), V(66, 0, 9), 25, 19, Fell}, {V(44, 0, -12), V(58, 0, -6), 14, 13, Dunkel}};
		Ko = {{V(2, 0, 2), V(16, 0, 4), 19, 16.5f, Fell}, {V(20, 0, -1), V(38, 0, -5), 9.5f, 6.8f, Hell}, {V(22, 0, -7), V(35, 0, -10), 6.5f, 4.6f, Hell}, {V(43, 0, -2.5f), V(44, 0, -3), 3.3f, 3, Schwarz}, {V(4, 13, 17), V(3, 15, 21), 5.4f, 4.4f, Dunkel}, {V(4, -13, 17), V(3, -15, 21), 5.4f, 4.4f, Dunkel}, {V(4, 15, -5), V(-4, 18, -9), 9, 7, Fell}, {V(4, -15, -5), V(-4, -18, -9), 9, 7, Fell}}; Auge(28.5f, 7.6f, 6.5f, 1.6f, FColor(70, 40, 18)); Sc = {{V(0, 0, 0), V(-9, 0, -4), 7, 4.5f, Fell}};
	}
	else if (S)
	{
		A.Ruecken = 142; Z = 2.4f; K = 12; Zk = 1.4f; Lo = 42; Lu = 49; Ro = 15; Rh = 18; Ru0 = 7.2f; Pf = 7; Vb = FVector(36, 14, -16); Hb = FVector(-54, 13, -10); Kg = FVector(76, 0, 14); Sw = FVector(-78, 0, 18);
		Ru = {{V(36, 0, 4), V(6, 0, 0), 32, 29, Fell}, {V(6, 0, -2), V(-46, 0, 4), 28, 25, Fell}, {V(-46, 0, 5), V(-62, 0, 4), 24, 18, Fell}, {V(36, 0, 24), V(18, 0, 24), 18, 13, Dunkel}, {V(44, 0, 10), V(74, 0, 14), 26, 18, Dunkel}, {V(46, 0, -14), V(68, 0, -6), 13, 11, Dunkel}};
		Ko = {{V(2, 0, 1), V(14, 0, 0), 16.5f, 15, Dunkel}, {V(16, 0, -6), V(40, 0, -22), 12, 8.8f, Fell}, {V(42, 0, -24), V(45, 0, -26), 9, 8.4f, Hell}, {V(50, 4, -22), V(51, 4.2f, -22), 2, 1.8f, Schwarz}, {V(50, -4, -22), V(51, -4.2f, -22), 2, 1.8f, Schwarz}, {V(0, 15, 8), V(-4, 27, 5), 4.4f, 2.6f, Dunkel}, {V(0, -15, 8), V(-4, -27, 5), 4.4f, 2.6f, Dunkel}, {V(10, 0, 13), V(20, 0, 7), 7, 5, Dunkel}};
		for (const float Y : {1.f, -1.f}) An(Ko, {{V(7, 11 * Y, 13), V(9, 30 * Y, 17), 5.2f, 4.4f, Horn}, {V(9, 30 * Y, 17), V(20, 40 * Y, 27), 4.4f, 3.2f, Horn}, {V(20, 40 * Y, 27), V(34, 38 * Y, 40), 3.2f, .9f, FColor(70, 58, 46)}}); Auge(21.5f, 10.8f, 1.5f, 2, FColor(60, 24, 12)); Sc = {{V(0, 0, 0), V(-9, 0, -20), 4, 2.8f, Fell}, {V(-9, 0, -20), V(-10, 0, -56), 2.8f, 2.2f, Fell}, {V(-10, 0, -56), V(-11, 0, -70), 5.2f, 2, Dunkel}};
	}
	else if (E)
	{
		A.Ruecken = 92; Z = 1.8f; K = 9; Lo = 24; Lu = 27; Ro = 10.5f; Rh = 13; Ru0 = 4.6f; Pf = 4.4f; Vb = FVector(26, 9, -13); Hb = FVector(-36, 8.5f, -9); Kg = FVector(46, 0, 4); Sw = FVector(-55, 0, 8);
		Ru = {{V(26, 0, 2), V(2, 0, 1), 24, 21.5f, Fell}, {V(2, 0, 0), V(-34, 0, 1), 20.5f, 17, Fell}, {V(-34, 0, 1), V(-42, 0, 0), 16, 13, Fell}, {V(30, 0, 4), V(46, 0, 4), 21, 17, Fell}}; for (int32 I = 0; I < 13; I++) An(Ru, {{V(40 - I * 5.4f, 0, 22 - I * .5f), V(35 - I * 5.4f, (I % 2 ? 1.4f : -1.4f), 31 - I * .95f), 3.2f, .8f, Dunkel}});
		Ko = {{V(2, 0, 1), V(12, 0, -1), 15, 13, Fell}, {V(14, 0, -3), V(29, 0, -9), 12, 7.6f, Fell}, {V(31, 0, -10), V(33, 0, -10.5f), 7, 6.6f, FColor(92, 62, 54)}, {V(38, 2.5f, -10.2f), V(38.8f, 2.5f, -10.2f), 1.5f, 1.3f, Schwarz}, {V(38, -2.5f, -10.2f), V(38.8f, -2.5f, -10.2f), 1.5f, 1.3f, Schwarz}, {V(3, 9, 11), V(-3, 13, 22), 4, 1.1f, Dunkel}, {V(3, -9, 11), V(-3, -13, 22), 4, 1.1f, Dunkel}, {V(8, 0, 11), V(-2, 0, 17), 5, 3, Dunkel}};
		for (const float Y : {1.f, -1.f}) An(Ko, {{V(26, 6 * Y, -14), V(29, 11 * Y, -11), 2, 1.6f, Horn}, {V(29, 11 * Y, -11), V(26, 12.5f * Y, -2), 1.6f, .4f, Horn}}); Auge(17.5f, 9.6f, 3, 1.4f, FColor(90, 36, 16)); Sc = {{V(0, 0, 0), V(-7, 1, -6), 2.4f, 1.8f, Fell}, {V(-7, 1, -6), V(-11, 0, -18), 1.8f, 1.3f, Fell}, {V(-11, 0, -18), V(-12, 0, -24), 2.6f, .8f, Dunkel}};
	}
	else
	{
		A.Ruecken = 128; Z = 2.2f; K = 10; Zk = 1.2f; Lo = 36; Lu = 40; Ro = 13; Rh = 17; Ru0 = 7; Pf = 7; Vb = FVector(34, 15, -12); Hb = FVector(-46, 14, -8); Kg = FVector(104, 0, 62); Sw = FVector(-66, 0, 2);
		Ru = {{V(34, 0, 0), V(4, 0, 0), 26, 23, Fell}, {V(4, 0, -1), V(-42, 0, 1), 22, 18, Fell}, {V(-42, 0, 1), V(-62, 0, 1), 17, 12, Fell}, {V(44, 0, 8), V(72, 0, 30), 18, 13, Fell}, {V(72, 0, 30), V(90, 0, 52), 13, 10.5f, Fell}, {V(90, 0, 52), V(104, 0, 62), 10.5f, 9.5f, Fell}}; for (int32 I = 0; I < 15; I++) { const float X = 94 - I * 11.f, H = X > 72 ? 52 + (X - 72) * .6f : X > 40 ? 26 + (X - 40) * .95f : 23 + X * .05f; An(Ru, {{V(X, 0, H - 3), V(X - 8, 0, H + 10 + (I > 3 && I < 9 ? 4 : 0)), 3.4f, .7f, Horn}}); }
		Ko = {{V(0, 0, 1), V(12, 0, 2), 11.5f, 11, Fell}, {V(16, 0, 0), V(40, 0, -5), 8.2f, 5.6f, Fell}, {V(14, 0, -7), V(37, 0, -11), 5.6f, 3.8f, Hell}, {V(40, 2.6f, -2), V(42, 2.8f, -1.6f), 2, 1.5f, Dunkel}, {V(40, -2.6f, -2), V(42, -2.8f, -1.6f), 2, 1.5f, Dunkel}};
		for (const float Y : {1.f, -1.f}) An(Ko, {{V(4, 6 * Y, 9), V(-16, 11 * Y, 20), 3.6f, 2.6f, Horn}, {V(-16, 11 * Y, 20), V(-34, 10 * Y, 24), 2.6f, .6f, Horn}, {V(0, 10 * Y, 0), V(-14, 18 * Y, 2), 3, .7f, Horn}, {V(2, 9 * Y, -6), V(-9, 15 * Y, -9), 2.5f, .6f, Horn}, {V(18, 6 * Y, 7), V(26, 5 * Y, 4), 3, 2, Dunkel}, {V(37, 4 * Y, -7), V(38, 4.4f * Y, -12), 1.1f, .3f, Horn}, {V(30, 5 * Y, -6.5f), V(31, 5.3f * Y, -11), 1, .3f, Horn}}); Auge(20.5f, 6.8f, 4.5f, 1.8f, FColor(255, 176, 30));
		Sc = {{V(0, 0, 0), V(-34, 0, -12), 12, 8.5f, Fell}, {V(-34, 0, -12), V(-72, 0, -18), 8.5f, 5.5f, Fell}, {V(-72, 0, -18), V(-112, 0, -6), 5.5f, 2.6f, Fell}, {V(-110, 0, -6), V(-130, 0, 4), 6, .8f, Horn}}; for (int32 I = 0; I < 8; I++) { const float X = -4 - I * 13.f; An(Sc, {{V(X, 0, 8 - I * 2.4f + (I > 5 ? 5 : 0)), V(X - 7, 0, 18 - I * 2.9f + (I > 5 ? 6 : 0)), 2.6f, .6f, Horn}}); }
	}
	// Beine: oben kräftig, unten schlank, dann Tatze, Huf oder Kralle
	const float G = Lo / 30; Ov = {{V(0, 0, 3), V(-3 * G, 0, -Lo), Ro, Ro * .55f, Fell}}; Oh = {{V(0, 0, 0), V(7 * G, 0, -Lo + 1), Rh, Rh * .55f, Fell}}; Uv = {{V(0, 0, 0), V(2 * G, 0, -Lu + Pf + 1), Ru0, Ru0 * .74f, bHuf ? Dunkel : Fell}}; Uh = {{V(0, 0, 0), V(-11 * G, 0, -Lu * .5f), Ru0 * 1.12f, Ru0 * .74f, Fell}, {V(-11 * G, 0, -Lu * .5f), V(-7 * G, 0, -Lu + Pf + 1), Ru0 * .74f, Ru0 * .70f, bHuf ? Dunkel : Fell}};
	if (bHuf) { An(Uv, {{V(3 * G, 0, -Lu + Pf), V(4.5f * G, 0, -Lu + Pf * .55f), Pf * .85f, Pf, Schwarz}}); An(Uh, {{V(-6 * G, 0, -Lu + Pf), V(-4.5f * G, 0, -Lu + Pf * .55f), Pf * .85f, Pf, Schwarz}}); } else { An(Uv, {{V(3 * G, 0, -Lu + Pf * .8f), V(3 * G + Pf * 1.1f, 0, -Lu + Pf * .7f), Pf, Pf * .85f, D || B ? Dunkel : Fell}}); An(Uh, {{V(-6 * G, 0, -Lu + Pf * .8f), V(-6 * G + Pf * 1.3f, 0, -Lu + Pf * .7f), Pf, Pf * .85f, D || B ? Dunkel : Fell}}); if (D || B) for (const float Y : {-.5f, 0.f, .5f}) { An(Uv, {{V(3 * G + Pf * 1.7f, Y * Pf, -Lu + Pf * .6f), V(3 * G + Pf * 2.6f, Y * Pf * 1.2f, -Lu + .8f), 1.6f, .4f, Horn}}); An(Uh, {{V(-6 * G + Pf * 1.9f, Y * Pf, -Lu + Pf * .6f), V(-6 * G + Pf * 2.8f, Y * Pf * 1.2f, -Lu + .8f), 1.6f, .4f, Horn}}); } }
	A.Hoch = Lo + Lu - float(Vb.Z); Hb.Z = Vb.Z + 1; A.Teile.Add({0, -1, FVector(0, 0, A.Hoch), Fertig(Tierbau::Huelle(Ru, Z, K, Hell, D ? 1.f : .8f, false))}); A.Teile.Add({1, 0, Kg, Fertig(Tierbau::Huelle(Ko, Zk, K * .45f, Hell, .5f, false))});
	UStaticMesh *O1 = Fertig(Tierbau::Huelle(Ov, Z, K * .6f, Hell, 0, true)), *U1 = Fertig(Tierbau::Huelle(Uv, Z * .7f, K * .4f, Hell, 0, true)), *O2 = Fertig(Tierbau::Huelle(Oh, Z, K * .6f, Hell, 0, true)), *U2 = Fertig(Tierbau::Huelle(Uh, Z * .7f, K * .4f, Hell, 0, true));
	for (int32 I = 0; I < 4; I++) { const float Y = I % 2 ? 1 : -1; const FVector Q = I < 2 ? Vb : Hb; A.Teile.Add({2 + I, 0, FVector(Q.X, Q.Y * Y, Q.Z), I < 2 ? O1 : O2}); } for (int32 I = 0; I < 4; I++) A.Teile.Add({6 + I, 2 + I, FVector(I < 2 ? -3 * G : 7 * G, 0, -Lo), I < 2 ? U1 : U2}); A.Teile.Add({10, 0, Sw, Fertig(Tierbau::Huelle(Sc, Z, K * .6f, Hell, 0, false))});
	if (D) for (const float Y : {-1.f, 1.f})
	{
		// Flügel: Arm aus Kapseln, dazwischen gespannte Haut; der Außenteil hat ein eigenes Gelenk
		const auto Haut = [Y](const TArray<V>& Vorn, const TArray<V>& Hinten, FNetzdaten& N, FColor C) { const int32 Q = N.P.Num(), R = Vorn.Num(); for (int32 I = 0; I < R; I++) for (int32 J = 0; J <= 6; J++) { const float W = J / 6.f; V O = FMath::Lerp(Vorn[I], Hinten[I], W); O.Z -= 5 * FMath::Sin(W * PI) * (I % 2 ? 1.f : .35f); O.Y *= Y; N.Ecke(O, FVector2f(W * .4f, I * .15f), C); } for (int32 I = 0; I + 1 < R; I++) for (int32 J = 0; J < 6; J++) { const int32 X = Q + I * 7 + J; N.Drei(X, X + 1, X + 7); N.Drei(X + 1, X + 8, X + 7); } };
		const auto Fluegel = [&](const TArray<FKapsel>& Knochen, const TArray<V>& Vorn, const TArray<V>& Hinten) { FNetzdaten N; Haut(Vorn, Hinten, N, FColor(120, 58, 38)); if (N.P.Num()) { const int32 Zahl = N.P.Num(), Ecken = N.I.Num(); for (int32 I = 0; I < Zahl; I++) { const V O = N.P[I]; N.Ecke(O - V(0, 0, .5f * Y), FVector2f(N.UV[I]), N.C[I]); } for (int32 I = 0; I < Ecken; I += 3) N.Drei(N.I[I] + Zahl, N.I[I + 2] + Zahl, N.I[I + 1] + Zahl); } N.Glaette(); TArray<FKapsel> Kn = Knochen; for (FKapsel& C : Kn) { C.A.Y *= Y; C.B.Y *= Y; } const FNetzdaten H = Tierbau::Huelle(Kn, 1.3f, 2, Hell, 0, false); const int32 Q = N.P.Num(); N.P.Append(H.P); N.N.Append(H.N); N.UV.Append(H.UV); N.C.Append(H.C); for (const int32 I : H.I) N.I.Add(I + Q); return Fertig(N); };
		const int32 Nr = A.Teile.Num(); A.Teile.Add({Y < 0 ? 11 : 12, 0, FVector(26, Y * 15, 20), Fluegel({{V(0, 0, 0), V(-10, 34, 18), 5.5f, 4, Fell}, {V(-10, 34, 18), V(8, 74, 22), 4, 3, Fell}, {V(-10, 34, 18), V(-58, 44, 6), 2.2f, 1, Dunkel}, {V(8, 74, 22), V(-54, 84, 8), 2.2f, 1, Dunkel}}, {V(0, 0, 0), V(-6, 17, 9), V(-10, 34, 18), V(0, 54, 20), V(8, 74, 22)}, {V(-42, 4, -2), V(-46, 24, 2), V(-58, 44, 6), V(-50, 64, 6), V(-54, 84, 8)})});
		A.Teile.Add({Y < 0 ? 13 : 14, Nr, FVector(8 + 0, Y * 74, 22), Fluegel({{V(0, 0, 0), V(-6, 44, 4), 3, 2, Fell}, {V(-6, 44, 4), V(-34, 92, -2), 2, .7f, Fell}, {V(0, 0, 0), V(-58, 36, -10), 2, .8f, Dunkel}, {V(0, 0, 0), V(6, 8, 10), 2, .5f, Horn}}, {V(0, 0, 0), V(-2, 20, 2), V(-6, 44, 4), V(-18, 68, 1), V(-34, 92, -2)}, {V(-62, 10, -14), V(-60, 24, -11), V(-56, 40, -10), V(-46, 66, -7), V(-35, 92.5f, -2)})});
	}
	return A;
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
	Art = T; if (!Arten.Contains(uint8(T))) Arten.Add(uint8(T), T == ETier::Moewe ? Moewe() : T > ETier::Moewe ? Gefaehrte(T) : Vierbeiner(T)); const FArt& A = Arten[uint8(T)]; Ruecken = A.Ruecken; Zeit = FMath::FRand() * 20;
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
		else if (Q.Rolle > 10)
		{
			// Drachenflügel: im Stehen angelegt, im Lauf halb offen, im Kampf weit gespannt und schlagend
			const float Auf = FMath::Max(Lang * .55f, KampfIst) * (1 - Schlaf), Schlag = FMath::Sin(Zeit * 8) * (.25f * Lang + KampfIst), Ruhig = FMath::Sin(Zeit * 1.1f) * 2; if (Q.Rolle < 13) Q.C->SetRelativeRotation(FRotator(0, Q.Seite * FMath::Lerp(38.f, 4.f, Auf), -Q.Seite * (FMath::Lerp(34.f, 20.f, Auf) + Ruhig + 30 * Schlag))); else Q.C->SetRelativeRotation(FRotator(0, Q.Seite * FMath::Lerp(72.f, 8.f, Auf), Q.Seite * (FMath::Lerp(30.f, 6.f, Auf) - 26 * FMath::Sin(Zeit * 8 - 1.1f) * (.25f * Lang + KampfIst))));
		}
		else
		{
			const int32 B = (Q.Rolle - 2) % 4; const bool bHinten = B >= 2; const float Trab = (B == 0 || B == 3) ? 0.f : PI, Gal = (bHinten ? PI * 1.1f : 0) + (B % 2) * .5f, Ph = Lauf + FMath::Lerp(Trab, Gal, Galopp), Liegen = Schlaf * (bHinten ? 58 : -52);
			if (Q.Rolle < 6) Q.C->SetRelativeRotation(FRotator(Weite * FMath::Sin(Ph) + Liegen + (bHinten ? 0 : Sprung * 46), 0, 0)); else Q.C->SetRelativeRotation(FRotator(-Weite * (bHinten ? 1.f : 1.35f) * FMath::Max(0.f, FMath::Cos(Ph)) + (bHinten ? -96 : 96) * Schlaf, 0, 0));
		}
	}
}
