#include "Kleidung.h"

namespace
{
using V = FVector3f;
float G(float X, float S) { return FMath::Exp(-FMath::Square(X / S)); }
float W(float A, float B, float X) { return A > B ? 1 - FMath::SmoothStep(B, A, X) : FMath::SmoothStep(A, B, X); }
/** Kugelgitter: Phi 0 ist vorn (Y), Theta von unten nach oben. Form liefert Ort und Farbe. */
void Gitter(FNetzdaten& D, int32 NU, int32 NV, TFunctionRef<V(float, float, FColor&)> F)
{
	const int32 S = D.P.Num(); V M(0); for (int32 J = 0; J <= NV; J++) for (int32 I = 0; I <= NU; I++) { FColor C = FColor::White; const float U = float(I) / NU, T = float(J) / NV; const V P = F((U - .5f) * 2 * PI, (T - .5f) * PI, C); D.Ecke(P, FVector2f(U, T), C); M += P; }
	M /= float(D.P.Num() - S); for (int32 J = 0; J < NV; J++) for (int32 I = 0; I < NU; I++) { const int32 A = S + J * (NU + 1) + I, B = A + NU + 1; for (const auto& [X, Y, Z] : {TTuple<int32, int32, int32>(A, B, A + 1), TTuple<int32, int32, int32>(A + 1, B, B + 1)}) { const V N = V::CrossProduct(D.P[Z] - D.P[X], D.P[Y] - D.P[X]); if (V::DotProduct(N, D.P[X] - M) >= 0) D.Drei(X, Y, Z); else D.Drei(X, Z, Y); } }
}
FColor Farbe(float R, float Gr, float B) { return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255), uint8(FMath::Clamp(Gr, 0.f, 1.f) * 255), uint8(FMath::Clamp(B, 0.f, 1.f) * 255)); }
/** Oberfläche des Schädels in Richtung (Phi, Theta). */
V Schaedel(float Phi, float Th, bool bFrau)
{
	const float SP = FMath::Sin(Phi), CP = FMath::Cos(Phi), CT = FMath::Cos(Th), ST = FMath::Sin(Th); V P(SP * CT * (bFrau ? 7.0f : 7.5f), CP * CT * 9.3f, ST * 11.2f); const float Ab = -P.Z;
	P.X *= 1 - (bFrau ? .36f : .27f) * W(1.5f, 10, Ab); if (P.Y < 0) P.Y *= 1 - .42f * W(2, 10, Ab); else P.Y *= 1 + .05f * W(3, 9, Ab); if (P.Y > 0) P.Y = FMath::Lerp(P.Y, 7.9f * FMath::Pow(P.Y / 9.3f, .62f), .55f * W(-10, -4, P.Z) * W(8, 4, P.Z));
	if (CP > 0)
	{
		const float AX = FMath::Abs(P.X), Nase = W(2.8f, -2.8f, P.Z) * W(-4.3f, -3.3f, P.Z), Breit = FMath::Lerp(.95f, 1.55f, W(1, -3, P.Z)), St = bFrau ? .82f : 1;
		P.Y += (2.9f * St * G(P.X, Breit) + .45f * G(AX - 1.5f, .6f) * W(-1.8f, -3, P.Z)) * Nase; P.Y += (bFrau ? .25f : .75f) * G(P.Z - 2.7f, 1.0f) * G(AX - 2.6f, 2.6f); P.Y -= 1.35f * G(AX - 3.1f, 1.65f) * G(P.Z - .9f, 1.25f);
		P.Y += .55f * G(AX - 4.6f, 1.7f) * G(P.Z + 1.9f, 1.8f); const float Mund = G(P.X, 2.35f); P.Y += .85f * Mund * (G(P.Z + 5.35f, .48f) + 1.1f * G(P.Z + 6.5f, .55f)) - .5f * Mund * G(P.Z + 5.9f, .22f); P.Y += (bFrau ? .7f : 1.2f) * G(P.Z + 9.1f, 1.3f) * G(P.X, 2.4f); P.Y -= .5f * G(P.Z + 7.7f, .7f) * G(P.X, 2.6f);
	}
	return P;
}
}

FNetzdaten Kleidung::Kopf(bool bFrau, EHaar Haar, float Bart, int32 Saat)
{
	FNetzdaten D; const float Sf = Saat * 1.7f; const auto Rau = [Sf](float A, float B) { return .5f + .5f * FMath::PerlinNoise2D(FVector2D(A + Sf, B - Sf)); };
	// Gesicht: Gitterlinien vorn dichter
	const auto Vorn = [](float Phi) { return Phi - .55f * FMath::Sin(Phi); };
	Gitter(D, 88, 72, [&](float Phi0, float Th, FColor& C)
	{
		const V P = Schaedel(Vorn(Phi0), Th, bFrau); const float AX = FMath::Abs(P.X); float Braue = P.Y > 4 ? W(.55f, .25f, FMath::Abs(P.Z - 2.75f - .18f * (AX - 3) + .10f * FMath::Square(AX - 3.2f))) * W(1.0f, 1.5f, AX) * W(5.4f, 4.7f, AX) * (bFrau ? .7f : 1) : 0;
		const float Lippe = P.Y > 5 ? G(P.X, 2.2f) * FMath::Max(G(P.Z + 5.4f, .42f), G(P.Z + 6.5f, .5f)) : 0, Spalt = P.Y > 5 ? W(2.6f, 2.1f, AX) * G(P.Z + 5.92f, .16f) : 0, Stoppel = Bart > .05f ? .45f * W(-3.6f, -5.5f, P.Z) * W(-1.5f, 1.5f, P.Y) : 0; const float H = FMath::Max(Braue, Stoppel);
		C = Farbe((1 - H) * (1 - .22f * Lippe) * (1 - .75f * Spalt), H, 0); return P;
	});
	Gitter(D, 24, 10, [&](float Phi, float Th, FColor& C) { const float T = Th / PI + .5f, R = FMath::Lerp(6.9f, bFrau ? 4.9f : 5.7f, W(0, .45f, T)); C = Farbe(1, 0, 0); return V(FMath::Sin(Phi) * R, FMath::Cos(Phi) * R * 1.02f - 1.9f - 1.5f * (1 - T), FMath::Lerp(-22.f, -4.f, T)); });
	for (const float S : {-1.f, 1.f})
	{
		const V Auge(3.1f * S, 6.15f, .85f); Gitter(D, 20, 14, [&](float Phi, float Th, FColor& C) { const V N(FMath::Sin(Phi) * FMath::Cos(Th), FMath::Cos(Phi) * FMath::Cos(Th), FMath::Sin(Th)); C = N.Y > .90f ? Farbe(0, 0, 0) : Farbe(0, 0, .9f); return Auge + N * 1.32f; });
		Gitter(D, 20, 14, [&](float Phi, float Th, FColor& C) { const V N(FMath::Sin(Phi) * FMath::Cos(Th), FMath::Cos(Phi) * FMath::Cos(Th), FMath::Sin(Th)); const bool bLid = N.Z > .36f || N.Z < -.52f; C = Farbe(bLid ? .92f : .3f, 0, 0); return Auge + N * (bLid ? 1.47f : 1.05f); });
		Gitter(D, 16, 12, [&](float Phi, float Th, FColor& C) { V P(FMath::Sin(Phi) * FMath::Cos(Th) * .75f, FMath::Cos(Phi) * FMath::Cos(Th) * 1.75f, FMath::Sin(Th) * 3.0f); P.Y -= P.Z * .18f; P.X += S * .28f * FMath::Max(0.f, -P.Y); C = Farbe(1, 0, 0); return V(S * (bFrau ? 6.75f : 7.2f), -.9f, -.6f) + P; });
	}
	if (Haar != EHaar::Glatze)
	{
		const bool bLang = Haar == EHaar::Lang, bKnoten = Haar == EHaar::Knoten, bLocken = Haar == EHaar::Locken; const float Dick = Haar == EHaar::Helmhaar ? .5f : bLocken ? 2.3f : bFrau ? 1.5f : 1.15f;
		Gitter(D, 72, 44, [&](float Phi, float Th, FColor& C)
		{
			V P = Schaedel(Phi, Th, bFrau); const V N = V(P.X / 56, P.Y / 86, P.Z / 125).GetSafeNormal(); const float AP = FMath::Abs(Phi), Linie = AP < 1.05f ? 7.1f - 1.2f * W(.2f, 1.0f, AP) + .5f * FMath::Sin(Phi * 9 + Sf) : FMath::Lerp(5.6f, bLang || bKnoten ? -8.f : -5.2f, W(1.05f, 1.75f, AP)); const float M = W(Linie - .55f, Linie + .7f, P.Z);
			const float Buschel = bLocken ? FMath::Abs(FMath::PerlinNoise3D(FVector(P.X * .55 + Sf, P.Y * .55, P.Z * .55))) * 2.2f : Rau(AP * 9, P.Z * .16f) * .9f; C = Farbe(0, .55f + .45f * Buschel, 0); return P + N * (FMath::Lerp(-.9f, Dick * (.65f + .6f * Buschel), M));
		});
		if (bLang) Gitter(D, 40, 26, [&](float Phi, float Th, FColor& C) { const float T = Th / PI + .5f, Str = Rau(Phi * 7, T * 2), R = FMath::Lerp(4.5f, 7.6f, W(0, .6f, T)) * (1 + .10f * FMath::Sin(Phi * 11 + Str * 3)) * W(0, .06f, T) * W(1.02f, .86f, T); C = Farbe(0, .5f + .5f * Str, 0); return V(FMath::Sin(Phi) * R, FMath::Cos(Phi) * R * .45f - 7.1f - 2.2f * (1 - T), FMath::Lerp(-27.f, 3.f, T)); });
		if (bKnoten) Gitter(D, 30, 20, [&](float Phi, float Th, FColor& C) { const V N(FMath::Sin(Phi) * FMath::Cos(Th), FMath::Cos(Phi) * FMath::Cos(Th), FMath::Sin(Th)); const float Str = .5f + .5f * FMath::Sin(Phi * 3 + Th * 9); C = Farbe(0, .5f + .5f * Str, 0); return V(0, -11.2f, 2.6f) + N * (3.8f + .35f * Str); });
	}
	if (Bart > .3f) Gitter(D, 64, 44, [&](float Phi, float Th, FColor& C)
	{
		V P = Schaedel(Vorn(Phi), Th, bFrau); const float AX = FMath::Abs(P.X); const V N = V(P.X / 56, P.Y / 86, P.Z / 125).GetSafeNormal(); const float Seite = W(-1.2f, .6f, P.Y), Oben = W(-2.2f + 1.6f * W(4, 7, AX), -4.2f + 1.9f * W(4, 7, AX), P.Z); float M = Seite * Oben; M *= 1 - W(2.5f, 1.9f, AX) * W(-4.95f, -5.3f, P.Z) * W(-7.0f, -6.6f, P.Z); M *= 1 - W(1.9f, 1.5f, AX) * W(-4.0f, -3.6f, P.Z);
		const float Str = Rau(P.X * 1.5f, P.Z * .3f), L = Bart * (1 + 1.6f * W(-6, -10.5f, P.Z)); C = Farbe(0, .55f + .45f * Str, 0); P += N * FMath::Lerp(-.8f, .45f + L * (.55f + .5f * Str), M); P.Z -= M * Bart * 1.7f * W(-7, -10.5f, P.Z); return P;
	});
	D.Glaette(); return D;
}

FNetzdaten Kleidung::Rock(float Laenge, float Weite, int32 Falten, float Tiefe, float Oben)
{
	FNetzdaten D; constexpr int32 S = 60, R = 18;
	for (int32 J = 0; J <= R; J++) for (int32 I = 0; I <= S; I++)
	{
		const float T = float(J) / R, Z = FMath::Lerp(Oben, -Laenge, T), Phi = 2 * PI * I / S, Hang = W(3, -8, Z), F = FMath::Sin(Phi * Falten + .8f * FMath::Sin(Phi * 3)) * .65f + FMath::Sin(Phi * (Falten + 4) + 1.3f) * .35f, Kraft = Tiefe * W(4, -Laenge * .6f, Z);
		const float RX = FMath::Lerp(15.6f, 18.8f, Hang) + Weite * W(-6, -Laenge, Z), RY = FMath::Lerp(11.8f, 15.2f, Hang) + Weite * .85f * W(-6, -Laenge, Z), M = 1 + Kraft * F; D.Ecke(V(FMath::Sin(Phi) * RX * M, FMath::Cos(Phi) * RY * M - 1.2f * Hang, Z + .7f * FMath::Sin(Phi * 5) * T), FVector2f(float(I) / S, T), FColor(uint8(255 * FMath::Clamp(.62f + .38f * F * FMath::Min(1.f, Kraft * 9), 0.f, 1.f)), 0, 0));
	}
	for (int32 J = 0; J < R; J++) for (int32 I = 0; I < S; I++) { const int32 A = J * (S + 1) + I, B = A + S + 1; D.Drei(A, A + 1, B); D.Drei(A + 1, B + 1, B); }
	D.Glaette(); if (D.N[(S + 1) * 5].Y < 0) { for (V& N : D.N) N = -N; for (int32 K = 0; K + 2 < D.I.Num(); K += 3) Swap(D.I[K + 1], D.I[K + 2]); } return D;
}
static void Bahn(FNetzdaten& D, TFunctionRef<V(float, float)> F, int32 NU, int32 NV, V Aussen)
{
	const int32 S = D.P.Num(); for (int32 J = 0; J <= NV; J++) for (int32 I = 0; I <= NU; I++) { const float U = float(I) / NU, T = float(J) / NV; D.Ecke(F(U, T), FVector2f(U, T), FColor(uint8(150 + 100 * (.5f + .5f * FMath::Cos(U * 31))), 0, 0)); }
	for (int32 J = 0; J < NV; J++) for (int32 I = 0; I < NU; I++) { const int32 A = S + J * (NU + 1) + I, B = A + NU + 1; const V N = V::CrossProduct(D.P[B] - D.P[A], D.P[A + 1] - D.P[A]); if (V::DotProduct(N, Aussen) > 0) { D.Drei(A, A + 1, B); D.Drei(A + 1, B + 1, B); } else { D.Drei(A, B, A + 1); D.Drei(A + 1, B, B + 1); } }
}
FNetzdaten Kleidung::Umhang(float L)
{
	FNetzdaten D; Bahn(D, [L](float U, float T) { const float X = (U - .5f) * 2, B = FMath::Lerp(17.f, 31.f, T), F = FMath::Sin(U * 31) * (.4f + 2.4f * T); return V(X * B, -9.5f - 5.5f * (1 - X * X) - 5 * T + F + 8.5f * X * X * (1 - T), -L * T - 1.5f * X * X * (1 - T)); }, 32, 20, V(0, -1, 0)); D.Glaette(); return D;
}
FNetzdaten Kleidung::Lendentuch(float L)
{
	FNetzdaten D; for (const float S : {1.f, -1.f}) Bahn(D, [L, S](float U, float T) { const float X = (U - .5f) * 2; return V(X * (8.5f + 1.5f * T), S * (15.8f + 1.6f * T - 1.8f * X * X) + .5f * FMath::Sin(U * 18) * T, 5 - (L + 5) * T); }, 14, 14, V(0, S, 0)); D.Glaette(); return D;
}
FNetzdaten Kleidung::Stiel(float U, float O, float R) { FNetzdaten D; TArray<V> L; TArray<FVector2f> Ra; for (int32 K = 0; K <= 8; K++) { const float T = K / 8.f; L.Add(V(0, .7f * FMath::Sin(T * 5), FMath::Lerp(U, O, T))); Ra.Add(FVector2f(R * (1.15f - .25f * T), R * (1.25f - .3f * T))); } Form::Schlauch(D, L, Ra, 10); D.Glaette(); return D; }
FNetzdaten Kleidung::Axtblatt()
{
	// Querschnitt als Keil, von der Nabe zur runden Schneide
	FNetzdaten D; constexpr int32 N = 10, M = 8; for (const float S : {1.f, -1.f}) { const int32 B = D.P.Num(); for (int32 J = 0; J <= M; J++) for (int32 I = 0; I <= N; I++) { const float T = float(J) / M, U = float(I) / N * 2 - 1, H = FMath::Lerp(3.2f, 8.5f, T * T), Y = -(FMath::Lerp(-2.6f, 15.5f, T) - 1.9f * U * U * T); D.Ecke(V(S * FMath::Lerp(2.0f, .06f, FMath::Pow(T, .8f)) * (1 - .15f * U * U), Y, U * H - 1.2f * T), FVector2f(T, U)); } for (int32 J = 0; J < M; J++) for (int32 I = 0; I < N; I++) { const int32 A = B + J * (N + 1) + I, C = A + N + 1; if (S > 0) { D.Drei(A, A + 1, C); D.Drei(A + 1, C + 1, C); } else { D.Drei(A, C, A + 1); D.Drei(A + 1, C, C + 1); } } } D.Glaette(); if (D.N[N / 2 + 3 * (N + 1)].X < 0) { for (V& Q : D.N) Q = -Q; for (int32 K = 0; K + 2 < D.I.Num(); K += 3) Swap(D.I[K + 1], D.I[K + 2]); } return D;
}
FNetzdaten Kleidung::Strohhut()
{
	FNetzdaten D; Form::Schlauch(D, {V(0, -1, 3.4f), V(0, -1, 4.2f), V(0, -1, 9.5f), V(0, -1, 14), V(0, -1, 17.5f), V(0, -1, 18)}, {FVector2f(24, 24), FVector2f(25, 25), FVector2f(15, 15), FVector2f(7.5f, 7.5f), FVector2f(1.4f, 1.4f), FVector2f(.1f, .1f)}, 36); for (int32 K = 0; K < D.P.Num(); K++) { D.UV[K] = FVector2f(D.UV[K].X * 3, FMath::Min(.88f, D.UV[K].Y * 3)); const uint8 C = K % 2 ? 235 : 190; D.C[K] = FColor(C, C, C); } D.Glaette(); return D;
}
/** Kopftuch des Nilvolks: liegt am Schädel an, lässt das Gesicht frei und fällt auf die Schultern. */
FNetzdaten Kleidung::Nemes()
{
	FNetzdaten D; constexpr int32 R = 14, S = 40; const float H[] = {13.2f, 12.9f, 11.8f, 10, 8, 6.2f, 4, 1, -2, -5, -9, -14, -19, -24, -28}, X[] = {.1f, 4, 6.6f, 8.3f, 9.2f, 9.7f, 10.6f, 11.8f, 12.8f, 13.6f, 14.6f, 15.6f, 16.6f, 17.2f, 17.6f}, Y[] = {.1f, 5, 8.2f, 10, 10.9f, 11.2f, 11, 10.8f, 10.5f, 10.4f, 10.6f, 11, 11.6f, 12, 12.2f};
	for (int32 J = 0; J <= R; J++) for (int32 I = 0; I <= S; I++) { const float Offen = H[J] > 5.9f ? 0.f : FMath::Lerp(.75f, 1.12f, FMath::Clamp((6 - H[J]) / 8, 0.f, 1.f)), W = FMath::Lerp(Offen, 2 * PI - Offen, float(I) / S); D.Ecke(V(FMath::Sin(W) * X[J], FMath::Cos(W) * Y[J] - 1.2f - FMath::Max(0.f, -H[J]) * .07f, H[J]), FVector2f(float(I) / S, FMath::Min(.88f, float(J) / R)), I % 4 < 2 ? FColor(245, 245, 245) : FColor(20, 20, 20)); }
	for (int32 J = 0; J < R; J++) for (int32 I = 0; I < S; I++) { const int32 A = J * (S + 1) + I, B = A + S + 1; D.Drei(A, A + 1, B); D.Drei(A + 1, B + 1, B); } D.Glaette(); if (D.N[S / 2 + 4 * (S + 1)].Y > 0) for (V& N : D.N) N = -N; return D;
}
/** Kapuze für Heiler und Mönche. */
FNetzdaten Kleidung::Haube()
{
	FNetzdaten D; constexpr int32 R = 10, S = 32; const float H[] = {14.5f, 13.6f, 11.5f, 8, 4, 0, -5, -10, -14, -18, -21}, X[] = {.1f, 5, 8, 9.8f, 10.6f, 10.8f, 10.6f, 10.4f, 12, 15, 18}, Y[] = {.1f, 6, 9.6f, 11.8f, 12.6f, 12.8f, 12.4f, 11.8f, 11.6f, 12.2f, 13};
	for (int32 J = 0; J <= R; J++) for (int32 I = 0; I <= S; I++) { const float Offen = H[J] > 9 ? 0.f : H[J] > -12 ? .80f : .5f, W = FMath::Lerp(Offen, 2 * PI - Offen, float(I) / S), F = 1 + .03f * FMath::Sin(I * .9f) * J / R; D.Ecke(V(FMath::Sin(W) * X[J] * F, FMath::Cos(W) * Y[J] * F - 1.8f, H[J]), FVector2f(float(I) / S, FMath::Min(.88f, float(J) / R)), FColor(210, 210, 210)); }
	for (int32 J = 0; J < R; J++) for (int32 I = 0; I < S; I++) { const int32 A = J * (S + 1) + I, B = A + S + 1; D.Drei(A, A + 1, B); D.Drei(A + 1, B + 1, B); } D.Glaette(); if (D.N[S / 2 + 4 * (S + 1)].Y > 0) for (V& N : D.N) N = -N; return D;
}
