#include "Baukasten.h"
#include "Engine/StaticMesh.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
using V = FVector3f;
struct FBauplan
{
	TMap<FName, FNetzdaten> T; FRandomStream Z{7};
	/** Ebenes Viereck, das nach Aus zeigt. Die Textur liegt in Metern. */
	void Viereck(const TCHAR* St, V A, V B, V C, V D, const V& Aus, FColor F)
	{
		FNetzdaten& N = T.FindOrAdd(FName(St)); if (V::DotProduct(V::CrossProduct(C - A, B - A), Aus) < 0) Swap(B, D); const V No = V::CrossProduct(C - A, B - A).GetSafeNormal(), Waag = FMath::Abs(No.Z) > .8f ? V(1, 0, 0) : V::CrossProduct(V(0, 0, 1), No).GetSafeNormal(), Hoch = V::CrossProduct(No, Waag).GetSafeNormal(); int32 I[4], K = 0;
		for (const V& P : {A, B, C, D}) { I[K++] = N.Ecke(P * 100, FVector2f(V::DotProduct(P, Waag), -V::DotProduct(P, Hoch)), F); N.N.Add(No); } N.Drei(I[0], I[1], I[2]); N.Drei(I[0], I[2], I[3]);
	}
	FColor Ton() { const uint8 W = uint8(Z.FRandRange(110, 255)); return FColor(W, W, W); }
	/** Quader mit eigenen Achsen; G sind ganze Kantenlängen. */
	void Block(const TCHAR* St, const V& M, const V& G, const V& X = V(1, 0, 0), const V& Y = V(0, 1, 0), const V& H = V(0, 0, 1))
	{
		const FColor F = Ton(); const V A[3] = {X * (G.X * .5f), Y * (G.Y * .5f), H * (G.Z * .5f)}; for (int32 K = 0; K < 3; K++) for (const float S : {1.f, -1.f}) { const V N = A[K] * S, U = A[(K + 1) % 3], W = A[(K + 2) % 3]; Viereck(St, M + N - U - W, M + N + U - W, M + N + U + W, M + N - U + W, N, F); }
	}
	void Dreh(const TCHAR* St, const V& M, const V& G, float Grad, float Kipp = 0) { const float W = FMath::DegreesToRadians(Grad), K = FMath::DegreesToRadians(Kipp); const V X(FMath::Cos(W), FMath::Sin(W), 0), Y0(-FMath::Sin(W), FMath::Cos(W), 0), H0(0, 0, 1); Block(St, M, G, X, Y0 * FMath::Cos(K) + H0 * FMath::Sin(K), H0 * FMath::Cos(K) - Y0 * FMath::Sin(K)); }
	/** Balken von A nach B. */
	void Balken(const TCHAR* St, const V& A, const V& B, float D) { const V R = (B - A).GetSafeNormal(), X = V::CrossProduct(FMath::Abs(R.Z) > .9f ? V(0, 1, 0) : V(0, 0, 1), R).GetSafeNormal(); Block(St, (A + B) * .5f, V(D, D, (B - A).Size()), X, V::CrossProduct(R, X), R); }
	/** Runder Körper aus Ringen (Höhe, Halbmesser) entlang einer Achse. */
	void Rund(const TCHAR* St, const V& Fuss, const TArray<FVector2f>& Ringe, int32 S, const V& Achse = V(0, 0, 1), float Flach = 1)
	{
		FNetzdaten& N = T.FindOrAdd(FName(St)); const FColor F = Ton(); const V X = V::CrossProduct(FMath::Abs(Achse.Z) > .9f ? V(0, 1, 0) : V(0, 0, 1), Achse).GetSafeNormal(), Y = V::CrossProduct(Achse, X); const int32 B = N.P.Num();
		for (int32 K = 0; K < Ringe.Num(); K++) { const FVector2f D = Ringe[FMath::Min(K + 1, Ringe.Num() - 1)] - Ringe[FMath::Max(K - 1, 0)]; for (int32 I = 0; I <= S; I++) { const float W = 2 * PI * I / S; const V R = X * FMath::Cos(W) + Y * (FMath::Sin(W) * Flach); N.Ecke((Fuss + Achse * Ringe[K].X + R * Ringe[K].Y) * 100, FVector2f(W * FMath::Max(Ringe[0].Y, .2f), -Ringe[K].X), F); N.N.Add((R * D.X - Achse * D.Y).GetSafeNormal()); } }
		for (int32 K = 0; K + 1 < Ringe.Num(); K++) for (int32 I = 0; I < S; I++) { const int32 A = B + K * (S + 1) + I, C = A + S + 1; N.Drei(A, C, A + 1); N.Drei(A + 1, C, C + 1); }
		for (const int32 K : {0, Ringe.Num() - 1}) if (Ringe[K].Y > .02f) { const V M = Fuss + Achse * Ringe[K].X, A = Achse * (K ? 1.f : -1.f); const int32 C = N.Ecke(M * 100, FVector2f::ZeroVector, F); N.N.Add(A); for (int32 I = 0; I <= S; I++) { const float W = 2 * PI * I / S; const V R = X * FMath::Cos(W) + Y * (FMath::Sin(W) * Flach); N.Ecke((M + R * Ringe[K].Y) * 100, FVector2f(FMath::Cos(W), FMath::Sin(W)) * Ringe[K].Y, F); N.N.Add(A); if (I) { if (K) N.Drei(C, C + I + 1, C + I); else N.Drei(C, C + I, C + I + 1); } } }
	}
	void Saeule(const TCHAR* St, const V& P, float R0, float R1, float H, int32 S = 20) { Rund(St, P, {FVector2f(0, R0), FVector2f(H, R1)}, S); }
	void Ring(const TCHAR* St, const V& M, float R, float D, const V& Achse) { const V X = V::CrossProduct(FMath::Abs(Achse.Z) > .9f ? V(0, 1, 0) : V(0, 0, 1), Achse).GetSafeNormal(), Y = V::CrossProduct(Achse, X); V A = M + X * R; for (int32 I = 1; I <= 28; I++) { const float W = 2 * PI * I / 28; const V B = M + X * (FMath::Cos(W) * R) + Y * (FMath::Sin(W) * R); Balken(St, A, B + (B - A) * .1f, D); A = B; } }
	/** Kantiger Brocken, unten flach genug zum Liegen. */
	void Fels(const V& M, float R, const TCHAR* St = TEXT("fels"))
	{
		FNetzdaten& N = T.FindOrAdd(FName(St)); const FColor F = Ton(); constexpr int32 S = 9, Q = 6; V P[Q + 1][S + 1]; const float Sa = Z.FRandRange(0, 99), Fx = Z.FRandRange(.8f, 1.25f), Fy = Z.FRandRange(.8f, 1.25f);
		for (int32 J = 0; J <= Q; J++) for (int32 I = 0; I <= S; I++) { const float Th = PI * (float(J) / Q - .5f), W = 2 * PI * (I % S) / S + J * .35f; const V D(FMath::Cos(W) * FMath::Cos(Th) * Fx, FMath::Sin(W) * FMath::Cos(Th) * Fy, FMath::Sin(Th) * .78f); P[J][I] = M + D * (R * (1 + .32f * FMath::Sin(D.X * 4.1f + Sa) * FMath::Sin(D.Y * 3.7f + Sa * 2) + .16f * FMath::Sin(D.Z * 7 + Sa * 3))); }
		(void)N; for (int32 J = 0; J < Q; J++) for (int32 I = 0; I < S; I++) { const V A = P[J][I], B = P[J][I + 1], C = P[J + 1][I + 1], D = P[J + 1][I]; Viereck(St, A, B, C, D, (A + B + C + D) * .25f - M, F); }
	}
	/** Satteldach, First entlang X, mit Giebeldreiecken aus dem Wandstoff. */
	void Dach(const TCHAR* St, const TCHAR* Wand, const V& M, float LX, float BY, float H, float Ueber, float Dick = .16f)
	{
		const float N = H / (BY * .5f), Y1 = BY * .5f + Ueber; for (const float S : {1.f, -1.f}) { const V A(M.X, M.Y, M.Z + H), B(M.X, M.Y + S * Y1, M.Z + H - N * Y1), R = (B - A).GetSafeNormal(); Block(St, (A + B) * .5f + V(0, 0, Dick * .6f), V(LX + 2 * Ueber, (B - A).Size() + .1f, Dick), V(1, 0, 0), R, V::CrossProduct(V(1, 0, 0), R)); }
		Block(St, M + V(0, 0, H + Dick * .9f), V(LX + 2 * Ueber + .1f, .32f, .18f)); for (const float S : {1.f, -1.f}) { const float X = M.X + S * LX * .5f; Viereck(Wand, V(X, M.Y - BY * .5f, M.Z), V(X, M.Y + BY * .5f, M.Z), V(X, M.Y, M.Z + H), V(X, M.Y, M.Z + H), V(S, 0, 0), Ton()); Balken(TEXT("holz"), V(X + S * Ueber, M.Y, M.Z + H - .05f), V(X + S * Ueber, M.Y - Y1, M.Z + H - N * Y1 - .05f), .16f); Balken(TEXT("holz"), V(X + S * Ueber, M.Y, M.Z + H - .05f), V(X + S * Ueber, M.Y + Y1, M.Z + H - N * Y1 - .05f), .16f); }
	}
	/** Tür in einer Wand, die nach -Y schaut. */
	void Tuer(const V& Fuss, float B, float H) { Block(TEXT("holz"), Fuss + V(0, .02f, H * .5f), V(B, .12f, H)); for (const float S : {1.f, -1.f}) Block(TEXT("holz"), Fuss + V(S * (B * .5f + .09f), -.02f, H * .5f), V(.18f, .24f, H)); Block(TEXT("holz"), Fuss + V(0, -.02f, H + .1f), V(B + .5f, .28f, .2f)); Block(TEXT("quader"), Fuss + V(0, -.4f, -.05f), V(B + .5f, .7f, .2f)); }
	/** Fenster; Aus zeigt aus der Wand, nachts leuchtet es. */
	void Fenster(const V& M, const V& Aus, float B, float H) { const V X = V::CrossProduct(V(0, 0, 1), Aus); Block(TEXT("dunkel"), M, V(B, .10f, H), X, Aus * -1, V(0, 0, 1)); for (const float S : {1.f, -1.f}) { Block(TEXT("holz"), M + X * (S * (B * .5f + .05f)), V(.1f, .2f, H + .2f), X, Aus * -1, V(0, 0, 1)); Block(TEXT("holz"), M + V(0, 0, S * (H * .5f + .05f)), V(B + .2f, .2f, .1f), X, Aus * -1, V(0, 0, 1)); } Block(TEXT("holz"), M, V(.06f, .16f, H), X, Aus * -1, V(0, 0, 1)); }
	void Fass(const V& P, float R, float H) { Rund(TEXT("holz"), P, {FVector2f(0, R * .82f), FVector2f(H * .25f, R * .96f), FVector2f(H * .5f, R), FVector2f(H * .75f, R * .96f), FVector2f(H, R * .82f)}, 14); for (const float T0 : {.2f, .78f}) Rund(TEXT("bronze"), P + V(0, 0, H * T0), {FVector2f(0, R * .97f), FVector2f(H * .07f, R * .97f)}, 14); }
};

void Steinbruch(FBauplan& B)
{
	// Abgebaute Wand in Stufen, davor Blöcke, Karren und ein Hebekran
	for (int32 L = 0; L < 3; L++) for (int32 I = 0; I < 6 - L; I++) { const float X = -5 + I * 2.0f + L * 1.0f + B.Z.FRandRange(-.2f, .2f), Y = 3.2f + L * 1.15f + .5f * FMath::Sin(I * 1.7f + L), H = 1.5f + L * 1.55f + B.Z.FRandRange(-.25f, .35f); B.Dreh(TEXT("fels"), V(X, Y, H * .5f - .9f), V(2.3f, 2.5f, H + 1.8f), B.Z.FRandRange(-9, 9), B.Z.FRandRange(-4, 4)); }
	for (int32 I = 0; I < 10; I++) B.Fels(V(-5.6f + I * 1.25f, 1.7f + B.Z.FRandRange(-.5f, .5f), .1f), B.Z.FRandRange(.3f, .75f)); for (const float S : {1.f, -1.f}) for (int32 I = 0; I < 3; I++) B.Fels(V(S * (5.4f + B.Z.FRandRange(-.4f, .5f)), 1.5f + I * 1.6f, .5f + I * .5f), 1.1f + I * .25f);
	for (int32 L = 0; L < 3; L++) for (int32 I = 0; I < 3 - L; I++) B.Dreh(TEXT("quader"), V(-3.9f + I * 1.28f + L * .64f, -1.6f, .36f + L * .72f), V(1.18f, .85f, .68f), B.Z.FRandRange(-3, 3)); for (int32 I = 0; I < 4; I++) B.Dreh(TEXT("quader"), V(-4.3f + I * 1.1f, -3.4f + .3f * FMath::Sin(I * 2.f), .28f), V(.95f, .7f, .55f), B.Z.FRandRange(-25, 25));
	const V Spitze(2.3f, -.9f, 5.6f); for (const V& F : {V(.6f, .4f, 0), V(3.9f, .6f, 0), V(2.5f, 2.0f, 0)}) B.Balken(TEXT("rinde"), F - V(0, 0, .6f), Spitze + V(0, .25f, .2f), .24f); B.Balken(TEXT("holz"), V(1.15f, .15f, 1.5f), V(3.5f, .25f, 1.5f), .14f); B.Rund(TEXT("holz"), V(1.5f, .2f, 1.5f), {FVector2f(0, .24f), FVector2f(1.6f, .24f)}, 12, V(1, 0, 0)); B.Rund(TEXT("holz"), Spitze - V(.12f, 0, .2f), {FVector2f(0, .32f), FVector2f(.24f, .32f)}, 16, V(1, 0, 0));
	B.Balken(TEXT("leder"), Spitze - V(0, .3f, .2f), V(2.3f, -1.2f, 2.55f), .05f); B.Balken(TEXT("leder"), Spitze + V(0, .1f, 0), V(2.3f, .2f, 1.65f), .05f); for (const float S : {1.f, -1.f}) B.Balken(TEXT("leder"), V(2.3f, -1.2f, 2.55f), V(2.3f + S * .5f, -1.2f, 1.9f), .045f); B.Dreh(TEXT("quader"), V(2.3f, -1.2f, 1.55f), V(1.15f, .8f, .68f), 12);
	B.Dreh(TEXT("holz"), V(4.5f, -3.0f, .78f), V(2.2f, 1.25f, .14f), 20); for (const float S : {1.f, -1.f}) { const V Ax(-FMath::Sin(.349f), FMath::Cos(.349f), 0); B.Rund(TEXT("holz"), V(4.5f, -3.0f, .55f) + Ax * (S * .68f) - Ax * .06f, {FVector2f(0, .55f), FVector2f(.12f, .55f)}, 18, Ax); B.Balken(TEXT("holz"), V(3.5f, -3.35f, .8f) + Ax * (S * .4f), V(1.9f, -3.95f, .3f) + Ax * (S * .4f), .1f); } for (int32 I = 0; I < 5; I++) B.Fels(V(4.5f + B.Z.FRandRange(-.7f, .7f), -3.0f + B.Z.FRandRange(-.3f, .3f), 1.05f), .3f);
	for (const float X : {-6.0f, -3.4f}) for (const float Y : {-.4f, 1.2f}) B.Balken(TEXT("rinde"), V(X, Y, -.5f), V(X, Y, Y > 0 ? 2.9f : 2.4f), .16f); B.Block(TEXT("stroh"), V(-4.7f, .4f, 2.8f), V(3.3f, 2.5f, .18f), V(1, 0, 0), V(0, .958f, .287f), V(0, -.287f, .958f)); B.Block(TEXT("holz"), V(-4.7f, .9f, .8f), V(2.2f, .7f, .1f)); B.Fass(V(-5.7f, .2f, 0), .33f, .9f);
}
void Raeucherhaus(FBauplan& B)
{
	B.Block(TEXT("bruchstein"), V(.3f, .6f, .1f), V(5.2f, 4.2f, 2.2f)); B.Block(TEXT("holz"), V(.3f, .6f, 2.0f), V(5.0f, 4.0f, 1.7f)); for (const float X : {-2.2f, .3f, 2.8f}) for (const float S : {1.f, -1.f}) B.Block(TEXT("holz"), V(X, .6f + S * 2.02f, 1.95f), V(.2f, .16f, 1.7f)); B.Dach(TEXT("terrakotta"), TEXT("holz"), V(.3f, .6f, 2.8f), 5.0f, 4.0f, 2.3f, .55f);
	// Lüfter auf dem First, durch den der Rauch zieht
	for (const float X : {-.5f, 1.1f}) for (const float S : {1.f, -1.f}) B.Block(TEXT("holz"), V(X, .6f + S * .35f, 5.35f), V(.14f, .14f, 1.1f)); B.Dach(TEXT("terrakotta"), TEXT("holz"), V(.3f, .6f, 5.85f), 1.8f, .9f, .5f, .25f, .1f); B.Block(TEXT("dunkel"), V(.3f, .6f, 5.25f), V(1.5f, .5f, .5f));
	B.Block(TEXT("bruchstein"), V(3.2f, 1.2f, 1.6f), V(1.2f, 1.6f, 4.8f)); B.Block(TEXT("bruchstein"), V(3.2f, 1.2f, 5.0f), V(.85f, .95f, 2.4f)); B.Block(TEXT("quader"), V(3.2f, 1.2f, 6.25f), V(1.1f, 1.2f, .2f)); B.Tuer(V(-.6f, -1.52f, 0), 1.15f, 2.05f); B.Fenster(V(1.6f, -1.44f, 1.95f), V(0, -1, 0), .8f, .7f);
	// Gestelle mit Fleisch und Fisch
	for (int32 G = 0; G < 2; G++) { const float Y = -2.7f - G * 1.0f, X0 = .5f + G * .2f, X1 = 3.7f + G * .2f; for (const float X : {X0, X1}) { B.Balken(TEXT("rinde"), V(X, Y - .45f, -.3f), V(X, Y + .05f, 2.1f), .1f); B.Balken(TEXT("rinde"), V(X, Y + .45f, -.3f), V(X, Y - .05f, 2.1f), .1f); } for (const float H : {1.95f, 1.35f}) { B.Balken(TEXT("rinde"), V(X0 - .2f, Y, H), V(X1 + .2f, Y, H), .07f); if (H > 1.5f || G) for (int32 I = 0; I < 8; I++) { const float X = X0 + .3f + I * .38f, L = B.Z.FRandRange(.32f, .46f); if (I % 3 == 2) B.Rund(TEXT("bronze"), V(X, Y, H - L - .08f), {FVector2f(0, .10f), FVector2f(L * .2f, .03f), FVector2f(L * .6f, .085f), FVector2f(L, .03f)}, 8, V(0, 0, 1), .45f); else B.Rund(TEXT("terrakotta"), V(X, Y, H - L - .08f), {FVector2f(0, .03f), FVector2f(L * .25f, .12f), FVector2f(L * .7f, .09f), FVector2f(L, .03f)}, 9, V(0, 0, 1), .6f); } } }
	for (int32 L = 0; L < 4; L++) for (int32 I = 0; I < 6 - L; I++) B.Rund(TEXT("rinde"), V(-3.7f, -.6f + I * .34f + L * .17f, .17f + L * .29f), {FVector2f(0, .165f), FVector2f(1.15f, .165f)}, 9, V(1, 0, 0)); B.Fass(V(-2.9f, -1.9f, 0), .38f, 1.0f); B.Fass(V(-2.1f, -2.4f, 0), .34f, .9f); B.Saeule(TEXT("rinde"), V(-3.3f, -3.3f, -.2f), .34f, .32f, .7f, 12);
}
void Schmelze(FBauplan& B)
{
	const V O(-1.3f, .7f, 0); B.Rund(TEXT("bruchstein"), O - V(0, 0, 1), {FVector2f(0, 2.25f), FVector2f(1.5f, 2.2f), FVector2f(2.6f, 1.95f), FVector2f(4.2f, 1.45f), FVector2f(5.6f, 1.12f), FVector2f(6.6f, 1.05f)}, 28); for (const FVector2f& R : {FVector2f(.35f, 2.27f), FVector2f(2.55f, 1.72f), FVector2f(5.35f, 1.2f)}) B.Rund(TEXT("quader"), O + V(0, 0, R.X), {FVector2f(0, R.Y), FVector2f(.28f, R.Y)}, 28); B.Rund(TEXT("glut"), O + V(0, 0, 5.3f), {FVector2f(0, .85f), FVector2f(.38f, .8f)}, 20);
	// Abstichöffnung mit Glut, davor die Rinne in die Formen
	B.Block(TEXT("quader"), O + V(0, -2.05f, .95f), V(2.0f, .8f, 2.1f)); B.Block(TEXT("glut"), O + V(0, -2.43f, .75f), V(1.05f, .12f, 1.15f)); for (const float S : {1.f, -1.f}) B.Block(TEXT("bruchstein"), O + V(S * .72f, -2.5f, .8f), V(.36f, .4f, 1.6f)); B.Block(TEXT("bruchstein"), O + V(0, -2.5f, 1.65f), V(1.9f, .42f, .36f)); B.Block(TEXT("glut"), O + V(0, -3.2f, .17f), V(.24f, 1.5f, .08f)); for (const float S : {1.f, -1.f}) B.Block(TEXT("bruchstein"), O + V(S * .26f, -3.2f, .14f), V(.24f, 1.6f, .3f)); for (int32 I = 0; I < 3; I++) { B.Block(TEXT("bruchstein"), O + V(-.75f + I * .75f, -4.2f, .12f), V(.62f, .9f, .26f)); B.Block(I == 1 ? TEXT("glut") : TEXT("bronze"), O + V(-.75f + I * .75f, -4.2f, .24f), V(.36f, .66f, .06f)); }
	// Offene Werkhalle
	for (const float X : {1.6f, 4.5f}) for (const float Y : {-1.3f, 2.5f}) B.Balken(TEXT("rinde"), V(X, Y, -.6f), V(X, Y, 2.75f), .24f); for (const float Y : {-1.3f, 2.5f}) B.Balken(TEXT("holz"), V(1.3f, Y, 2.7f), V(4.8f, Y, 2.7f), .2f); B.Dach(TEXT("terrakotta"), TEXT("holz"), V(3.05f, .6f, 2.75f), 3.2f, 4.0f, 1.5f, .4f); B.Block(TEXT("bruchstein"), V(3.05f, 2.45f, .6f), V(3.0f, .35f, 2.0f));
	// Blasebalg, Erzhaufen, Kohle und fertige Barren
	B.Rund(TEXT("leder"), V(.95f, .9f, .95f), {FVector2f(0, .12f), FVector2f(.3f, .5f), FVector2f(.5f, .42f), FVector2f(.7f, .55f), FVector2f(.9f, .45f), FVector2f(1.1f, .55f)}, 14, V(1, 0, 0), .75f); B.Block(TEXT("holz"), V(1.5f, .9f, .3f), V(1.3f, .7f, .5f)); B.Balken(TEXT("holz"), V(2.1f, .9f, 1.0f), V(2.9f, .9f, 1.7f), .09f);
	for (int32 I = 0; I < 16; I++) { const float W = I * 2.4f, R = .28f * FMath::Sqrt(float(I)); B.Fels(V(3.6f + FMath::Cos(W) * R, -2.6f + FMath::Sin(W) * R, .5f - R * .42f), B.Z.FRandRange(.2f, .36f), I % 4 == 1 ? TEXT("bronze") : TEXT("fels")); } for (int32 L = 0; L < 3; L++) for (int32 I = 0; I < 4 - L; I++) B.Block(TEXT("bronze"), V(2.5f + I * .3f + L * .15f, 1.3f, .15f + L * .2f), V(.24f, .8f, .17f));
	for (int32 L = 0; L < 3; L++) for (int32 I = 0; I < 5 - L; I++) B.Rund(TEXT("rinde"), V(-4.6f, .3f + I * .36f + L * .18f, .17f + L * .3f), {FVector2f(0, .17f), FVector2f(1.1f, .17f)}, 9, V(1, 0, 0));
}
void Akademie(FBauplan& B)
{
	for (int32 I = 0; I < 3; I++) B.Block(TEXT("marmor"), V(-.6f, .9f, -.6f + I * .2f), V(10.2f - I * .7f, 8.0f - I * .7f, 1.6f)); const float G = .6f; B.Block(TEXT("putz"), V(-.6f, 2.0f, G + 2.1f), V(7.6f, 4.4f, 4.2f)); B.Block(TEXT("quader"), V(-.6f, 2.0f, G + .35f), V(7.75f, 4.55f, .7f));
	for (int32 I = 0; I < 6; I++) { const V P(-4.15f + I * 1.42f, -1.75f, G); B.Block(TEXT("marmor"), P + V(0, 0, .1f), V(.82f, .82f, .2f)); B.Rund(TEXT("marmor"), P + V(0, 0, .2f), {FVector2f(0, .36f), FVector2f(.1f, .32f), FVector2f(1.6f, .30f), FVector2f(3.35f, .25f), FVector2f(3.5f, .36f)}, 18); B.Block(TEXT("marmor"), P + V(0, 0, 3.8f), V(.78f, .78f, .2f)); }
	B.Block(TEXT("marmor"), V(-.6f, 1.1f, G + 4.2f), V(8.3f, 6.5f, .55f)); B.Block(TEXT("ocker"), V(-.6f, -2.17f, G + 4.2f), V(8.0f, .08f, .3f)); 
	// Der Giebel schaut nach vorn: First entlang Y
	const float H0 = G + 4.48f, H = 1.75f, Bx = 4.15f, N = H / Bx, X1 = Bx + .35f; for (const float S : {1.f, -1.f}) { const V A(-.6f, 1.1f, H0 + H), E(-.6f + S * X1, 1.1f, H0 + H - N * X1), R = (E - A).GetSafeNormal(); B.Block(TEXT("terrakotta"), (A + E) * .5f + V(0, 0, .1f), V(7.2f, (E - A).Size() + .1f, .16f), V(0, 1, 0), R, V::CrossProduct(V(0, 1, 0), R)); for (const float Y : {-2.15f, 4.35f}) { B.Viereck(TEXT("putz"), V(-.6f - Bx, Y, H0), V(-.6f + Bx, Y, H0), V(-.6f, Y, H0 + H), V(-.6f, Y, H0 + H), V(0, Y > 0 ? 1.f : -1.f, 0), B.Ton()); B.Balken(TEXT("marmor"), A + V(0, Y - 1.1f - (Y > 0 ? -.2f : .2f), .02f), E + V(0, Y - 1.1f - (Y > 0 ? -.2f : .2f), .02f), .24f); } }
	B.Ring(TEXT("gold"), V(-.6f, -2.28f, H0 + .68f), .42f, .07f, V(0, 1, 0)); for (int32 I = 0; I < 8; I++) { const float W = I * PI / 4; B.Balken(TEXT("gold"), V(-.6f, -2.28f, H0 + .68f), V(-.6f + FMath::Cos(W) * .6f, -2.28f, H0 + .68f + FMath::Sin(W) * .6f), .045f); } B.Rund(TEXT("gold"), V(-.6f, -2.3f, H0 + .68f), {FVector2f(-.05f, .2f), FVector2f(.05f, .2f)}, 14, V(0, 1, 0));
	B.Tuer(V(-.6f, -.26f, G), 1.5f, 2.7f); for (const float X : {-3.1f, 1.9f}) B.Fenster(V(X, -.24f, G + 1.9f), V(0, -1, 0), 1.0f, 1.3f); for (const float Y : {.9f, 3.0f}) B.Fenster(V(-4.44f, Y, G + 2.2f), V(-1, 0, 0), .9f, 1.2f);
	// Sternwarte mit Bronzekuppel
	const V T(3.9f, 3.1f, 0); B.Rund(TEXT("putz"), T - V(0, 0, .6f), {FVector2f(0, 1.95f), FVector2f(7.2f, 1.8f)}, 30); B.Rund(TEXT("quader"), T - V(0, 0, .6f), {FVector2f(0, 2.08f), FVector2f(1.6f, 2.05f)}, 30); B.Rund(TEXT("marmor"), T + V(0, 0, 6.5f), {FVector2f(0, 2.1f), FVector2f(.35f, 2.15f)}, 30); TArray<FVector2f> K; for (int32 I = 0; I <= 10; I++) { const float W = PI * .5f * I / 10; K.Add(FVector2f(FMath::Sin(W) * 1.85f, FMath::Cos(W) * 1.9f)); } B.Rund(TEXT("bronze"), T + V(0, 0, 6.85f), K, 30); B.Rund(TEXT("gold"), T + V(0, 0, 8.6f), {FVector2f(0, .05f), FVector2f(.35f, .17f), FVector2f(.55f, .1f), FVector2f(1.2f, .015f)}, 12);
	B.Block(TEXT("dunkel"), T + V(0, -1.45f, 7.45f), V(.5f, .9f, .9f)); B.Balken(TEXT("gold"), T + V(0, -1.3f, 7.4f), T + V(0, -2.7f, 8.15f), .17f); for (const float W : {-1.9f, -.9f}) B.Fenster(T + V(FMath::Cos(W) * 1.86f, FMath::Sin(W) * 1.86f, 4.7f), V(FMath::Cos(W), FMath::Sin(W), 0), .55f, 1.0f); B.Fenster(T + V(1.83f, -.3f, 2.6f), V(.987f, -.16f, 0), .55f, 1.0f);
	// Himmelskugel vor den Stufen
	const V S(4.1f, -2.7f, 0); B.Rund(TEXT("marmor"), S - V(0, 0, .5f), {FVector2f(0, .75f), FVector2f(.7f, .7f)}, 20); B.Rund(TEXT("marmor"), S + V(0, 0, .2f), {FVector2f(0, .34f), FVector2f(.9f, .26f), FVector2f(1.05f, .42f)}, 16); const V M = S + V(0, 0, 2.2f); B.Ring(TEXT("gold"), M, .88f, .07f, V(0, 1, 0)); B.Ring(TEXT("gold"), M, .84f, .055f, V(.94f, 0, .34f)); B.Ring(TEXT("gold"), M, .80f, .055f, V(.3f, .3f, .906f)); B.Ring(TEXT("bronze"), M, .76f, .09f, V(-.35f, .2f, .915f)); B.Balken(TEXT("gold"), M - V(.35f, 0, .95f), M + V(.35f, 0, .95f), .04f); B.Rund(TEXT("gold"), M, {FVector2f(-.2f, .02f), FVector2f(-.14f, .14f), FVector2f(0, .2f), FVector2f(.14f, .14f), FVector2f(.2f, .02f)}, 14);
	B.Block(TEXT("marmor"), V(-3.7f, -4.0f, .42f), V(2.2f, .6f, .16f)); for (const float X : {-4.5f, -2.9f}) B.Block(TEXT("marmor"), V(X, -4.0f, .1f), V(.3f, .5f, .6f));
}
void Fischer(FBauplan& B)
{
	for (const float X : {-2.2f, .2f, 2.6f}) for (const float Y : {-.9f, 2.9f}) B.Balken(TEXT("rinde"), V(X, Y, -1.6f), V(X, Y, 1.0f), .28f); B.Block(TEXT("holz"), V(.2f, .6f, .75f), V(5.6f, 5.0f, .18f)); B.Block(TEXT("holz"), V(.2f, 1.3f, 2.05f), V(4.6f, 3.2f, 2.5f)); for (const float X : {-2.1f, 2.5f}) for (const float Y : {-.3f, 2.9f}) B.Block(TEXT("rinde"), V(X, Y, 2.05f), V(.24f, .24f, 2.55f)); B.Dach(TEXT("stroh"), TEXT("holz"), V(.2f, 1.3f, 3.25f), 4.6f, 3.4f, 1.9f, .6f, .26f); B.Dach(TEXT("stroh"), TEXT("holz"), V(.2f, 1.3f, 3.32f), 4.5f, 3.4f, 1.8f, .5f, .2f);
	B.Tuer(V(-.5f, -.32f, .84f), 1.05f, 1.95f); B.Fenster(V(1.5f, -.32f, 2.1f), V(0, -1, 0), .7f, .6f); for (int32 I = 0; I < 3; I++) B.Block(TEXT("holz"), V(-.5f, -2.1f - I * .32f, .52f - I * .24f), V(1.5f, .36f, .09f));
	// Netz zum Trocknen
	for (const float X : {1.4f, 4.1f}) B.Balken(TEXT("rinde"), V(X, -3.1f, -.5f), V(X, -3.1f, 2.2f), .12f); B.Balken(TEXT("rinde"), V(1.2f, -3.1f, 2.1f), V(4.3f, -3.1f, 2.1f), .08f); for (int32 I = 0; I <= 12; I++) for (int32 K = 0; K < 6; K++) { const auto P = [](int32 U, int32 W) { return V(1.5f + U * .208f, -3.1f + .12f * FMath::Sin(U * .7f) + .03f * W, 2.05f - W * .28f - .22f * FMath::Sin(U * PI / 12) * W / 6); }; if (I < 12) B.Balken(TEXT("leder"), P(I, K), P(I + 1, K + 1), .022f); if (I > 0) B.Balken(TEXT("leder"), P(I, K), P(I - 1, K + 1), .022f); }
	// Boot
	{ FNetzdaten& N = B.T.FindOrAdd(FName(TEXT("holz"))); const V M(-3.5f, -1.7f, .12f); constexpr int32 L = 14, Q = 10; for (const float Dick : {0.f, .07f}) { const int32 A0 = N.P.Num(); for (int32 J = 0; J <= L; J++) for (int32 I = 0; I <= Q; I++) { const float T = float(J) / L * 2 - 1, Br = .72f * (1 - FMath::Pow(FMath::Abs(T), 2.6f)) + .02f - Dick, W = PI * (float(I) / Q); const V P(FMath::Cos(W) * Br, T * (1.95f - Dick), .62f + .28f * T * T - (FMath::Sin(W) * (.6f - Dick) * (1 - .55f * T * T))); N.Ecke((M + P) * 100, FVector2f(W * .6f, T * 2), FColor(190, 190, 190)); const V Nr = V(FMath::Cos(W), T * .5f, -FMath::Sin(W)).GetSafeNormal(); N.N.Add(Dick > 0 ? Nr * -1 : Nr); } for (int32 J = 0; J < L; J++) for (int32 I = 0; I < Q; I++) { const int32 A = A0 + J * (Q + 1) + I, C = A + Q + 1; if (Dick > 0) { N.Drei(A, A + 1, C); N.Drei(A + 1, C + 1, C); } else { N.Drei(A, C, A + 1); N.Drei(A + 1, C, C + 1); } } } for (const float Y : {-.8f, .5f}) B.Block(TEXT("holz"), M + V(0, Y, .5f), V(1.2f, .3f, .06f)); B.Balken(TEXT("holz"), M + V(-.5f, -1.5f, .75f), M + V(.75f, 1.6f, .8f), .07f); }
	B.Fass(V(3.3f, -.9f, 0), .36f, .95f); B.Fass(V(3.5f, -1.8f, 0), .32f, .8f); for (int32 I = 0; I < 5; I++) B.Rund(TEXT("bronze"), V(-1.6f + I * .28f, -.55f, 2.35f), {FVector2f(0, .09f), FVector2f(.08f, .03f), FVector2f(.26f, .075f), FVector2f(.42f, .02f)}, 8, V(0, 0, 1), .4f); B.Balken(TEXT("rinde"), V(-1.9f, -.55f, 2.8f), V(-.3f, -.55f, 2.8f), .05f);
}
/** Was die Hand aus einer Erzader hebt. */
void Erzbrocken(FBauplan& B) { B.Fels(V(0, 0, 0), .75f); for (const V& P : {V(.45f, .3f, .3f), V(-.5f, .25f, .2f), V(.1f, -.55f, .25f), V(-.1f, .1f, .5f), V(.5f, -.3f, -.15f)}) B.Fels(P, .26f, TEXT("bronze")); }
}

TMap<FName, FNetzdaten> Baukasten::Plan(const FString& Id)
{
	FBauplan B; if (Id == TEXT("steinbruch")) Steinbruch(B); else if (Id == TEXT("raeucherhaus")) Raeucherhaus(B); else if (Id == TEXT("schmelze")) Schmelze(B); else if (Id == TEXT("akademie")) Akademie(B); else if (Id == TEXT("fischer")) Fischer(B); else if (Id == TEXT("erzbrocken")) Erzbrocken(B); return B.T;
}
UStaticMesh* Baukasten::Hole(const FString& Id)
{
	static TMap<FString, TStrongObjectPtr<UStaticMesh>> Fertig; if (const TStrongObjectPtr<UStaticMesh>* F = Fertig.Find(Id)) return F->Get();
	const TMap<FName, FNetzdaten> P = Plan(Id); UStaticMesh* M = P.IsEmpty() ? nullptr : Form::Netz(GetTransientPackage(), P); Fertig.Add(Id, TStrongObjectPtr<UStaticMesh>(M)); return M;
}
