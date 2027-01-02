#include "Ton.h"
#include "Insel.h"
#include "Async/Async.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int32 HZ = 32000; constexpr float TAU = 6.2831853f;
/** Kleine Klangwerkstatt: Rauschen, Filter, Töne, gezupfte Saiten und Hall. */
struct FWerkstatt
{
	FRandomStream Z; float T1 = 0, T2 = 0, T3 = 0, T4 = 0; explicit FWerkstatt(int32 Saat) : Z(Saat) {}
	float R() { return Z.FRandRange(-1.f, 1.f); }
	float Tief(float V, float K) { return T1 += (V - T1) * K; }
	float Tief2(float V, float K) { return T2 += (V - T2) * K; }
	float Hoch(float V, float K) { T3 += (V - T3) * K; return V - T3; }
	float Tief4(float V, float K) { return T4 += (V - T4) * K; }
};
float Si(float F, float T) { return FMath::Sin(TAU * F * T); }
float Ab(float T, float K) { return FMath::Exp(-T * K); }
TSharedPtr<TArray<int16>, ESPMode::ThreadSafe> Mach(float Dauer, int32 Saat, TFunctionRef<float(float, FWerkstatt&)> F, bool bSchleife = false, float Hall = 0)
{
	FWerkstatt W(Saat); const int32 N = int32(Dauer * HZ), H = Hall > 0 ? int32(1.6f * HZ) : 0; TArray<float> D; D.SetNumZeroed(N + H); for (int32 I = 0; I < N; I++) D[I] = F(float(I) / HZ, W);
	if (Hall > 0) { const int32 V[] = {1009, 1433, 1811, 2377, 3023, 3947}; TArray<float> Trocken = D; for (const int32 L : V) { const float G = FMath::Pow(.001f, L / (1.5f * HZ)); TArray<float> Y; Y.SetNumZeroed(D.Num()); float Dumpf = 0; for (int32 I = 0; I < Y.Num(); I++) { Dumpf += ((I >= L ? Y[I - L] : 0) - Dumpf) * .55f; Y[I] = Trocken[I] + Dumpf * G; if (I >= L) D[I] += Y[I - L] * Hall / 6; } } }
	if (bSchleife) { const int32 U = FMath::Min(HZ, D.Num() / 4), M = D.Num() - U; for (int32 I = 0; I < U; I++) { const float K = float(I) / U; D[I] = D[I] * FMath::Sqrt(K) + D[M + I] * FMath::Sqrt(1 - K); } D.SetNum(M); }
	auto A = MakeShared<TArray<int16>, ESPMode::ThreadSafe>(); A->SetNumUninitialized(D.Num()); for (int32 I = 0; I < D.Num(); I++) (*A)[I] = int16(FMath::Tanh(D[I]) * 32000); return A;
}
/** Gezupfte Saite nach Karplus und Strong. */
void Zupfe(TArray<float>& Aus, float Start, float F, float Laut, float Halten, FRandomStream& Z)
{
	const int32 L = FMath::Max(8, int32(HZ / F)); TArray<float> S; S.SetNumUninitialized(L); float Weich = 0; for (float& V : S) { Weich += (Z.FRandRange(-1.f, 1.f) - Weich) * .5f; V = Weich; }
	const int32 A = int32(Start * HZ), N = FMath::Min(Aus.Num() - A, int32(Halten * HZ)); int32 P = 0; for (int32 I = 0; I < N; I++) { const int32 Q = (P + 1) % L; const float V = S[P]; S[P] = (S[P] + S[Q]) * .4985f; P = Q; Aus[A + I] += V * Laut * FMath::Min(1.f, (N - I) / 800.f); }
}
/** Eine ruhige Fläche aus Stimmen: drei leicht verstimmte Obertonreihen mit Vokalfarbe. */
void Chor(TArray<float>& Aus, float Start, float Dauer, float F, float Laut)
{
	const int32 A = int32(Start * HZ), N = FMath::Min(Aus.Num() - A, int32(Dauer * HZ)); const float V[] = {.996f, 1, 1.005f};
	for (int32 I = 0; I < N; I++) { const float T = float(I) / HZ, H = FMath::SmoothStep(0.f, Dauer * .35f, T) * (1 - FMath::SmoothStep(Dauer * .6f, Dauer, T)); float S = 0; for (const float D : V) { const float P = F * D * T + .004f * FMath::Sin(T * 29 + D * 99); for (int32 K = 1; K < 9; K++) { const float G = F * K, Farbe = FMath::Exp(-FMath::Square((G - 620) / 260)) + .6f * FMath::Exp(-FMath::Square((G - 1150) / 240)) + .25f / K; S += FMath::Sin(TAU * P * K) * Farbe / FMath::Sqrt(float(K)); } } Aus[A + I] += S * Laut * H * .3f; }
}
TSharedPtr<TArray<int16>, ESPMode::ThreadSafe> Komponiere(int32 Art)
{
	// Art 0 Tag (dorisch, hell), 1 Nacht (tief und langsam), 2 Kampf (Trommeln, phrygisch)
	const float Takt = Art == 0 ? .42f : Art == 1 ? .68f : .25f; const int32 Takte = Art == 2 ? 32 : 24, Schlaege = 8; const float Dauer = Takte * Schlaege * Takt; TArray<float> D; D.SetNumZeroed(int32((Dauer + 3) * HZ)); FRandomStream Z(Art * 77 + 5);
	const int32 Dorisch[] = {0, 2, 3, 5, 7, 9, 10}, Phrygisch[] = {0, 1, 3, 5, 7, 8, 10}; const int32* L = Art == 2 ? Phrygisch : Dorisch; const float Grund = Art == 1 ? 110.f : Art == 2 ? 98.f : 146.83f;
	const auto Ton = [&](int32 Stufe) { const int32 O = FMath::FloorToInt(Stufe / 7.f), S = Stufe - O * 7; return Grund * FMath::Pow(2.f, O + L[S] / 12.f); }; const int32 Folge[] = {0, 3, 4, 0, 5, 3, 4, 0}; int32 Lage = 7;
	for (int32 T = 0; T < Takte; T++)
	{
		const int32 B = Folge[T / 2 % 8]; const float S0 = T * Schlaege * Takt; if (T % 2 == 0) { for (const int32 K : {0, 2, 4}) Chor(D, S0, Schlaege * Takt * 2.3f, Ton(B + K), Art == 2 ? .022f : .034f); Chor(D, S0, Schlaege * Takt * 2.3f, Ton(B) * .5f, .05f); }
		for (int32 I = 0; I < Schlaege; I++)
		{
			const float S = S0 + I * Takt + Z.FRandRange(0.f, .012f); if (Art != 2 && I % 2 == 0) Zupfe(D, S, Ton(B + (I / 2 % 3) * 2), .16f, 2.6f, Z);
			const float Dichte = Art == 0 ? .52f : Art == 1 ? .28f : .35f; if (T % 8 >= 2 && Z.FRand() < Dichte) { Lage = FMath::Clamp(Lage + Z.RandRange(-2, 2), 5, 14); if (I == 0) Lage = 7 + B % 7; Zupfe(D, S, Ton(Lage), .30f, 2.2f, Z); if (Z.FRand() < .2f) Zupfe(D, S + Takt * .5f, Ton(Lage + 1), .2f, 1.6f, Z); }
			if (Art == 2) { const bool Stark = I == 0 || I == 3 || I == 6; if (Stark || Z.FRand() < .35f) { const int32 A = int32(S * HZ); const float G = Stark ? .55f : .2f; float P = 0; for (int32 K = 0; K < HZ / 2 && A + K < D.Num(); K++) { const float Q = float(K) / HZ; P += (52 + 70 * Ab(Q, 28)) / HZ; D[A + K] += FMath::Sin(TAU * P) * Ab(Q, 9) * G + Z.FRandRange(-1.f, 1.f) * Ab(Q, 70) * G * .3f; } } }
		}
	}
	const int32 N = D.Num(); return Mach(float(N) / HZ, Art, [&D](float T, FWerkstatt&) { const int32 I = int32(T * HZ + .5f); return I < D.Num() ? D[I] : 0.f; }, true, .9f);
}
/**
 * Musik für den Trailer: 24 Takte zu 2,5 Sekunden in d-Moll, auf die Schnitte komponiert.
 * 0 bis 3 Ruhe, 4 bis 11 Aufbau, 12 und 13 Bedrohung, 14 bis 20 Krieg, 21 Schlag und Ausklang. Links und rechts entstehen getrennt, damit es weit klingt.
 */
TSharedPtr<TArray<int16>, ESPMode::ThreadSafe> Filmmusik(bool bRechts)
{
	constexpr float Schlag = .625f, Takt = 2.5f; constexpr int32 N = 62 * HZ; TArray<float> D; D.SetNumZeroed(N); FRandomStream Z(bRechts ? 91 : 90); static const int32 Moll[] = {0, 2, 3, 5, 7, 8, 10}, Folge[24] = {0, 0, 5, 6, 0, 2, 5, 6, 3, 5, 0, 6, 0, 0, 0, 5, 2, 6, 0, 5, 6, 0, 5, 0};
	const auto Ton = [](int32 Stufe, int32 Okt) { const int32 O = FMath::FloorToInt(Stufe / 7.f); return 73.42f * FMath::Pow(2.f, Okt + O + Moll[Stufe - O * 7] / 12.f); }; const auto Seite = [bRechts](float P) { return FMath::Sqrt(1 + (bRechts ? P : -P)); };
	const auto Trommel = [&](float S, float F, float G) { const int32 A = int32(S * HZ); float P = 0, W = 0; for (int32 K = 0; K < int32(1.4f * HZ) && A + K < N; K++) { const float Q = float(K) / HZ; P += F * (1 + 1.6f * Ab(Q, 26)) / HZ; W += (Z.FRandRange(-1.f, 1.f) - W) * .25f; D[A + K] += (FMath::Sin(TAU * P) * Ab(Q, 4.5f) + W * Ab(Q, 32) * 1.1f) * G; } };
	const auto Blech = [&](float S, float Dauer, float F, float G) { F *= bRechts ? 1.0025f : .9975f; const int32 A = int32(S * HZ), M = int32(Dauer * HZ); for (int32 K = 0; K < M && A + K < N; K++) { const float T = float(K) / HZ, H = FMath::SmoothStep(0.f, .10f, T) * (1 - FMath::SmoothStep(Dauer - .3f, Dauer, T)), Hell = .30f + .6f * FMath::SmoothStep(0.f, FMath::Min(.9f, Dauer * .6f), T); float V = 0; for (int32 O = 1; O < 12; O++) V += Si(F * O, T) / O * FMath::Exp(-O * (1.05f - Hell) * .7f); D[A + K] += V * H * G; } };
	const auto Strich = [&](float S, float F, float G) { const int32 A = int32(S * HZ); for (int32 K = 0; K < int32(.22f * HZ) && A + K < N; K++) { const float T = float(K) / HZ; float V = 0; for (int32 O = 1; O < 9; O++) V += Si(F * O * (bRechts ? 1.003f : .997f), T) / O; D[A + K] += V * FMath::Min(1.f, T * 120) * Ab(T, 13) * G; } };
	const auto Anlauf = [&](float S, float Dauer, float G) { const int32 A = int32(S * HZ); float W = 0; for (int32 K = 0; K < int32(Dauer * HZ) && A + K < N; K++) { const float Q = float(K) / (Dauer * HZ), R = Z.FRandRange(-1.f, 1.f); W += (R - W) * (.10f + .5f * Q); D[A + K] += W * Q * Q * Q * G; } };
	for (int32 B = 0; B < 24; B++)
	{
		const float S = B * Takt; const int32 G = Folge[B]; const bool bKrieg = B >= 14 && B < 21, bDrohung = B == 12 || B == 13, bEnde = B >= 21, bAufbau = B >= 4 && B < 12; const float C = bKrieg ? .040f : bDrohung ? .020f : bEnde ? .055f : bAufbau ? .034f : .030f; for (const int32 K : {0, 2, 4}) Chor(D, S, Takt * (B == 23 ? 1.3f : 1.5f), Ton(G + K, 1), C); Chor(D, S, Takt * 1.5f, Ton(G, 0), C * 1.5f);
		static const int32 Lauf[] = {0, 4, 7, 9, 11, 9, 7, 4}; if (B < 4 || bEnde) for (int32 I = 0; I < 4; I++) Zupfe(D, S + I * Schlag, Ton(G + Lauf[I * 2 % 8], 1), .17f * Seite(I % 2 ? .4f : -.4f), 2.6f, Z);
		if (bAufbau) { for (int32 I = 0; I < 8; I++) Zupfe(D, S + I * Schlag * .5f, Ton(G + Lauf[I], 1), .17f * Seite(I % 2 ? .5f : -.5f), 2.0f, Z); const float Wann[] = {0, 1.5f, 2, 3}; const int32 Was[] = {4, 5, 7, B % 2 ? 2 : 4}; for (int32 I = 0; I < 4; I++) Zupfe(D, S + Wann[I] * Schlag, Ton(G + Was[I], 2), .24f, 2.4f, Z); }
		if (bAufbau) { Trommel(S, 52, B < 8 ? .32f : .46f); if (B >= 8) { Trommel(S + 2.5f * Schlag, 62, .30f); Trommel(S + 3.5f * Schlag, 70, .18f); Blech(S, Takt, Ton(G, 0), .045f); } }
		if (bDrohung) { Trommel(S, 42, .75f); Trommel(S + 3 * Schlag, 48, .40f); Blech(S, 1.1f, 73.42f, .17f); Blech(S + 2 * Schlag, 1.1f, 77.78f, .17f); }
		if (bKrieg)
		{
			static const float Kraft[] = {1, .32f, .32f, .8f, .32f, .32f, .9f, .5f}; for (int32 I = 0; I < 8; I++) Trommel(S + I * Schlag * .5f, I % 3 == 0 ? 50 : 76, Kraft[I] * .50f); Trommel(S, 36, .55f); static const int32 Zug[] = {0, 0, 4, 0, 0, 2, 0, 4}; for (int32 I = 0; I < 16; I++) Strich(S + I * Schlag * .25f, Ton(G + Zug[I % 8], 1), (I % 4 == 0 ? .11f : .07f) * Seite(.35f));
			Blech(S, Takt * .98f, Ton(G, 0), .15f); Blech(S, Takt * .98f, Ton(G + 4, 0), .10f); Blech(S, Schlag * 1.5f, Ton(G + 7, 0), .11f); Blech(S + Schlag * 1.5f, Schlag * .5f, Ton(G + 8, 0), .10f); Blech(S + Schlag * 2, Schlag * 1.95f, Ton(G + 9, 0), .13f);
		}
	}
	Anlauf(17.5f, 2.5f, .22f); Anlauf(33, 2, .5f); Anlauf(50, 2.5f, .8f); Trommel(35, 34, .9f); Trommel(52.5f, 32, 1.3f); Trommel(52.52f, 41, .8f); Blech(52.5f, 2.4f, 73.42f, .16f);
	// Glocke zum Titel
	for (const float F : {293.7f, 587.3f, 880.f, 1420.f}) { const int32 A = int32(54.4f * HZ); for (int32 K = 0; A + K < N; K++) { const float T = float(K) / HZ; D[A + K] += Si(F, T) * Ab(T, .5f + F * .0013f) * FMath::Min(1.f, T * 90) * 55 / F; } }
	return Mach(float(N) / HZ, 5, [&D](float T, FWerkstatt&) { const int32 I = int32(T * HZ + .5f); return I < D.Num() ? D[I] * .8f : 0.f; }, false, .9f);
}
}

ATon::ATon() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")); }
void ATon::Beginne(AInsel& I)
{
	Insel = &I; Abfall = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& A = Abfall->Attenuation; A.bAttenuate = true; A.bSpatialize = true; A.AttenuationShape = EAttenuationShape::Sphere; A.AttenuationShapeExtents = FVector(900); A.FalloffDistance = 26000; A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; A.bAttenuateWithLPF = true; A.LPFRadiusMin = 4000; A.LPFRadiusMax = 26000; A.LPFFrequencyAtMax = 1800;
	const auto B = [this](const TCHAR* Name, TUniqueFunction<FProbe()> F) { Rechnet.Add(FName(Name), Async(EAsyncExecution::ThreadPool, MoveTemp(F))); };
	B(TEXT("hack"), [] { return Mach(.3f, 1, [](float T, FWerkstatt& W) { return W.Tief(W.R(), .5f) * Ab(T, 55) * .9f + Si(190 - T * 200, T) * Ab(T, 26) * .6f + Si(430, T) * Ab(T, 60) * .2f; }, false, .25f); });
	B(TEXT("hammer"), [] { return Mach(.3f, 2, [](float T, FWerkstatt& W) { return Si(880, T) * Ab(T, 45) * .2f + W.R() * Ab(T, 110) * .5f + Si(170, T) * Ab(T, 28) * .5f; }, false, .2f); });
	B(TEXT("klirr"), [] { return Mach(.7f, 3, [](float T, FWerkstatt& W) { return (Si(2093, T) + Si(3171, T) * .6f + Si(4387, T) * .4f + Si(5903, T) * .25f) * Ab(T, 9) * .14f + W.R() * Ab(T, 90) * .35f; }, false, .3f); });
	B(TEXT("pfeil"), [] { return Mach(.32f, 4, [](float T, FWerkstatt& W) { return W.Hoch(W.Tief(W.R(), .42f), .1f) * FMath::Sin(T / .32f * PI) * .8f + Si(140, T) * Ab(T, 40) * .5f; }); });
	B(TEXT("dumpf"), [] { return Mach(.7f, 5, [](float T, FWerkstatt& W) { return Si(64 - T * 30, T) * Ab(T, 7) * .9f + W.Tief(W.R(), .09f) * Ab(T, 8) * 1.3f; }, false, .2f); });
	B(TEXT("knall"), [] { return Mach(3.0f, 6, [](float T, FWerkstatt& W) { return W.Tief(W.R(), .06f + .3f * Ab(T, 12)) * Ab(T, 1.7f) * 2.6f + Si(44, T) * Ab(T, 3) * .9f + W.R() * Ab(T, 60) * .6f; }, false, .5f); });
	B(TEXT("donner"), [] { return Mach(6.5f, 7, [](float T, FWerkstatt& W) { const float Roll = .55f + .45f * FMath::Sin(T * 5.3f + 2 * FMath::Sin(T * 2.1f)); return W.Tief(W.R(), .028f + .35f * Ab(T, 9)) * Ab(T, .62f) * (2.8f * Roll + 1) + W.R() * Ab(T, 26) * .7f; }, false, .8f); });
	B(TEXT("beben"), [] { return Mach(6, 8, [](float T, FWerkstatt& W) { return W.Tief(W.R(), .012f) * 6 * FMath::Min(1.f, T * 2) * FMath::Min(1.f, 6 - T) + Si(31, T) * .2f * FMath::Min(1.f, 6 - T); }); });
	B(TEXT("fall"), [] { return Mach(2.3f, 9, [](float T, FWerkstatt& W) { float K = 0; if (T < 1.1f) K = W.Hoch(W.R(), .3f) * (FMath::Frac(T * 9 + FMath::Sin(T * 31)) < .12f ? .5f : .04f); return K + W.Tief(W.R(), .22f) * Ab(FMath::Abs(T - 1.3f), 6) * .9f + Si(58, T) * (T > 1.25f ? Ab(T - 1.25f, 8) : 0) * .9f; }, false, .4f); });
	B(TEXT("glocke"), [] { return Mach(3.4f, 10, [](float T, FWerkstatt&) { return (Si(293.7f, T) * Ab(T, .9f) + Si(587.3f, T) * .6f * Ab(T, 1.4f) + Si(880, T) * .5f * Ab(T, 1.8f) + Si(1420, T) * .25f * Ab(T, 3) + Si(2110, T) * .12f * Ab(T, 5)) * .3f * FMath::Min(1.f, T * 90); }, false, .8f); });
	B(TEXT("horn"), [] { return Mach(3.0f, 11, [](float T, FWerkstatt& W) { float S = 0; for (int32 K = 1; K < 9; K++) S += FMath::Sin(TAU * 87.3f * K * T + .3f * FMath::Sin(T * 31)) / K; return W.Tief2(S, .25f) * FMath::Min(1.f, T * 4) * FMath::Min(1.f, (3.f - T) * 1.2f) * .5f; }, false, .8f); });
	B(TEXT("alarm"), [] { return Mach(2.2f, 12, [](float T, FWerkstatt& W) { float S = 0; const float F = T < .8f ? 174.6f : 233.1f; for (int32 K = 1; K < 8; K++) S += Si(F * K, T) / K; return W.Tief2(S, .3f) * FMath::Min(1.f, T * 9) * (T > .7f && T < .8f ? .15f : 1) * FMath::Min(1.f, (2.2f - T) * 2) * .4f; }, false, .6f); });
	B(TEXT("fertig"), [] { TArray<float> D; D.SetNumZeroed(HZ * 2); FRandomStream Z(13); Zupfe(D, 0, 293.7f, .5f, 1.6f, Z); Zupfe(D, .11f, 440, .5f, 1.6f, Z); Zupfe(D, .22f, 587.3f, .55f, 1.7f, Z); return Mach(2, 13, [&D](float T, FWerkstatt&) { return D[FMath::Min(D.Num() - 1, int32(T * HZ + .5f))]; }, false, .6f); });
	B(TEXT("klick"), [] { return Mach(.1f, 14, [](float T, FWerkstatt& W) { return Si(520, T) * Ab(T, 70) * .4f + W.R() * Ab(T, 200) * .2f; }); }); B(TEXT("nein"), [] { return Mach(.35f, 15, [](float T, FWerkstatt&) { return (Si(146, T) + Si(155, T) * .7f) * Ab(T, 10) * .4f; }); });
	B(TEXT("greif"), [] { return Mach(.45f, 16, [](float T, FWerkstatt& W) { return W.Tief(W.R(), .12f + T * .2f) * FMath::Sin(T / .45f * PI) * .7f + Si(190 + T * 260, T) * FMath::Sin(T / .45f * PI) * .1f; }); });
	B(TEXT("wolf"), [] { return Mach(3.2f, 17, [](float T, FWerkstatt& W) { const float F = 270 + 190 * FMath::SmoothStep(0.f, .7f, T) - 120 * FMath::SmoothStep(1.9f, 3.1f, T); static thread_local float P = 0; if (T < 1e-5f) P = 0; P += F * (1 + .008f * FMath::Sin(T * 34)) / HZ; return (FMath::Sin(TAU * P) + .35f * FMath::Sin(TAU * P * 2) + .15f * FMath::Sin(TAU * P * 3) + W.R() * .03f) * FMath::SmoothStep(0.f, .25f, T) * FMath::Min(1.f, (3.2f - T) * 1.3f) * .4f; }, false, .9f); });
	// Stimmen der Gefährten: Obertöne um einen Formanten, dazu rauer Atem
	const auto Ruf = [&B](const TCHAR* Name, int32 Saat, float Da, float F0, float F1, float Formant, float Rau) { B(Name, [=] { return Mach(Da, Saat, [=](float T, FWerkstatt& W) { const float U = T / Da, F = FMath::Lerp(F0, F1, U), Ph = TAU * (F0 * T + (F1 - F0) * T * T / (2 * Da)) + .5f * FMath::Sin(T * 31); float S = 0; for (int32 K = 1; K < 15; K++) S += FMath::Sin(Ph * K + .6f * K * FMath::Sin(T * 13)) * FMath::Exp(-FMath::Square((F * K - Formant) / (Formant * .75f))); const float Zittern = 1 - Rau * (.35f + .35f * FMath::Sin(TAU * 27 * T + 2 * FMath::Sin(T * 7))); return (S * .34f * Zittern + W.Tief(W.R(), .16f) * Rau * .7f * Zittern) * FMath::SmoothStep(0.f, .14f, U) * (1 - FMath::SmoothStep(.5f, 1.f, U)); }, false, .55f); }); };
	Ruf(TEXT("loewe"), 41, 2.6f, 88, 62, 420, .95f); Ruf(TEXT("baer"), 42, 2.0f, 74, 58, 300, 1); Ruf(TEXT("hirsch"), 43, 2.4f, 150, 205, 620, .35f); Ruf(TEXT("stier"), 44, 2.0f, 112, 84, 360, .45f); Ruf(TEXT("eber"), 45, .8f, 96, 70, 520, 1); Ruf(TEXT("panther"), 46, 1.5f, 120, 82, 700, .9f); Ruf(TEXT("drache"), 47, 3.2f, 64, 44, 340, 1);
	B(TEXT("schrei"), [] { return Mach(.55f, 18, [](float T, FWerkstatt& W) { const float F = 245 - T * 170; float S = 0; for (int32 K = 1; K < 10; K++) S += Si(F * K, T) * FMath::Exp(-FMath::Square((F * K - 850) / 420)); return S * Ab(T, 5) * .5f + W.Tief(W.R(), .3f) * Ab(T, 9) * .25f; }, false, .2f); });
	B(TEXT("platsch"), [] { return Mach(1.1f, 19, [](float T, FWerkstatt& W) { return W.Hoch(W.Tief(W.R(), .45f), .03f) * (Ab(T, 7) + .3f * Ab(FMath::Abs(T - .25f), 9)) * 1.1f + Si(120 - T * 60, T) * Ab(T, 14) * .4f; }); });
	B(TEXT("welle"), [] { return Mach(8, 20, [](float T, FWerkstatt& W) { return W.Tief(W.R(), .07f) * 3 * FMath::SmoothStep(0.f, 1.5f, T) * FMath::Min(1.f, (8 - T) * .5f); }); });
	B(TEXT("zauber"), [] { return Mach(2.6f, 21, [](float T, FWerkstatt& W) { float S = 0; for (int32 K = 0; K < 7; K++) { const float F = 587.3f * FMath::Pow(2.f, float((K * 7) % 24) / 12), A = T - K * .09f; if (A > 0) S += Si(F, A) * Ab(A, 3.2f); } return S * .16f + W.Hoch(W.R(), .6f) * .03f * Ab(T, 1.5f); }, false, .9f); });
	// Schleifen: Wind, Regen, Brandung, Nacht, Tag, Feuer, Volk
	B(TEXT("s_wind"), [] { return Mach(18, 30, [](float T, FWerkstatt& W) { const float B = .5f + .5f * FMath::Sin(T * .7f + 1.3f * FMath::Sin(T * .31f)); return W.Tief2(W.Tief(W.R(), .035f + .05f * B), .12f) * (2.0f + 3.2f * B); }, true); });
	B(TEXT("s_laub"), [] { return Mach(14, 31, [](float T, FWerkstatt& W) { const float B = FMath::Pow(.5f + .5f * FMath::Sin(T * .9f + 2 * FMath::Sin(T * .37f)), 2.f); return W.Hoch(W.Tief(W.R(), .6f), .25f) * (.12f + .5f * B); }, true); });
	B(TEXT("s_regen"), [] { return Mach(10, 32, [](float, FWerkstatt& W) { const float Tropf = W.Z.FRand() < .0016f ? W.R() * 1.4f : 0; return W.Hoch(W.Tief(W.R(), .7f), .12f) * .32f + W.Tief2(Tropf, .35f); }, true); });
	B(TEXT("s_meer"), [] { return Mach(24, 33, [](float T, FWerkstatt& W) { float S = 0; for (int32 K = 0; K < 3; K++) { const float P = FMath::Frac(T / (7.1f + K * 1.9f) + K * .37f); S += FMath::Pow(FMath::Sin(FMath::Min(P * 1.6f, 1.f) * PI), 2.f) * (K == 0 ? 1 : .6f); } const float R = W.R(); return W.Tief(R, .05f + .14f * S) * (.5f + 1.5f * S); }, true); });
	B(TEXT("s_nacht"), [] { return Mach(16, 34, [](float T, FWerkstatt& W) { const auto G = [T](float F, float Tr, float Pu, float Ph) { return Si(F, T) * FMath::Square(FMath::Max(0.f, FMath::Sin(TAU * Tr * T))) * FMath::SmoothStep(.1f, .5f, FMath::Sin(TAU * Pu * T + Ph)); }; return G(4210, 27, .9f, 0) * .07f + G(3820, 31, .7f, 2) * .05f + G(4600, 24, .43f, 4) * .04f + W.Tief(W.R(), .02f) * .5f; }, true); });
	B(TEXT("s_feuer"), [] { return Mach(9, 35, [](float, FWerkstatt& W) { const float K = W.Z.FRand() < .0009f ? W.Z.FRandRange(.6f, 2.6f) * FMath::Sign(W.R()) : 0; return W.Tief(W.R(), .05f) * .8f + W.Tief2(K, .55f) * .9f; }, true); });
	B(TEXT("s_tag"), []
	{
		TArray<float> D; D.SetNumZeroed(HZ * 26); FRandomStream Z(36); for (int32 V = 0; V < 34; V++) { const float S = Z.FRandRange(0.f, 24.f), F = Z.FRandRange(2300.f, 4300.f), G = Z.FRandRange(.02f, .10f); const int32 N = Z.RandRange(2, 7), Art = Z.RandRange(0, 2); for (int32 K = 0; K < N; K++) { const float L = Z.FRandRange(.05f, .15f); const int32 A = int32((S + K * (L + .05f)) * HZ); float P = 0; for (int32 I = 0; I < int32(L * HZ) && A + I < D.Num(); I++) { const float Q = float(I) / (L * HZ); P += F * (Art == 0 ? 1 + .25f * FMath::Sin(Q * PI) : Art == 1 ? 1.25f - .4f * Q : 1 + .06f * FMath::Sin(Q * 40)) / HZ; D[A + I] += FMath::Sin(TAU * P) * FMath::Sin(Q * PI) * G; } } }
		return Mach(26, 36, [&D](float T, FWerkstatt& W) { return D[FMath::Min(D.Num() - 1, int32(T * HZ + .5f))] + W.Tief(W.R(), .03f) * .15f; }, true, .6f);
	});
	B(TEXT("s_volk"), []
	{
		return Mach(20, 37, [](float T, FWerkstatt& W) { float S = 0; for (int32 K = 0; K < 7; K++) { const float G = (K % 2 ? 190.f : 112.f) * (1 + .03f * K), Silbe = FMath::Max(0.f, FMath::Sin(T * (9 + K * 1.3f) + 2.2f * FMath::Sin(T * (.9f + K * .17f)) + K)) * FMath::SmoothStep(.0f, .6f, FMath::Sin(T * (.45f + K * .06f) + K * 1.7f)), F1 = 420 + 260 * FMath::Sin(T * (3.1f + K * .4f) + K), P = G * (1 + .06f * FMath::Sin(T * 1.7f + K)) * T; for (int32 H = 1; H < 8; H++) S += FMath::Sin(TAU * P * H) * FMath::Exp(-FMath::Square((G * H - F1) / 220)) * Silbe * .05f; } return W.Tief2(S, .5f) * 1.6f; }, true, .5f);
	});
	for (int32 K = 0; K < 3; K++) B(K == 0 ? TEXT("m_tag") : K == 1 ? TEXT("m_nacht") : TEXT("m_kampf"), [K] { return Komponiere(K); });
	if (FParse::Param(FCommandLine::Get(), TEXT("Film"))) { B(TEXT("f_links"), [] { return Filmmusik(false); }); B(TEXT("f_rechts"), [] { return Filmmusik(true); }); }
}
USoundWaveProcedural* ATon::Welle(const FProbe& D, bool bSchleife)
{
	USoundWaveProcedural* W = NewObject<USoundWaveProcedural>(this); W->SetSampleRate(HZ); W->NumChannels = 1; W->bLooping = false; W->SoundGroup = SOUNDGROUP_Effects; W->Duration = bSchleife ? INDEFINITELY_LOOPING_DURATION : float(D->Num()) / HZ + .05f;
	if (bSchleife) { TSharedRef<int32, ESPMode::ThreadSafe> Stelle = MakeShared<int32, ESPMode::ThreadSafe>(FMath::RandHelper(D->Num())); W->OnSoundWaveProceduralUnderflow.BindLambda([D, Stelle](USoundWaveProcedural* S, int32 Noetig) { int32 Rest = FMath::Max(Noetig, 8192); while (Rest > 0) { const int32 N = FMath::Min(Rest, D->Num() - *Stelle); S->QueueAudio(reinterpret_cast<const uint8*>(D->GetData() + *Stelle), N * 2); *Stelle = (*Stelle + N) % D->Num(); Rest -= N; } }); }
	else W->QueueAudio(reinterpret_cast<const uint8*>(D->GetData()), D->Num() * 2);
	return W;
}
void ATon::Spiele(const TCHAR* Name, const FVector& P, float Laut)
{
	const FProbe* D = Proben.Find(FName(Name)); if (!D || Gesamt <= 0) return; const double Jetzt = bFilm ? GetWorld()->GetTimeSeconds() : FPlatformTime::Seconds(); double& V = Zuletzt.FindOrAdd(FName(Name)); if (Jetzt - V < .06) return;
	const APlayerController* C = GetWorld()->GetFirstPlayerController(); if (!C || !C->PlayerCameraManager || FVector::Dist(C->PlayerCameraManager->GetCameraLocation(), P * 100) > 27000) return; V = Jetzt;
	if (bFilm) { const FVector Zu = P - C->PlayerCameraManager->GetCameraLocation() * .01; const float Nah = FMath::Square(1 - float(Zu.Size()) / 275), Seite = .6f * float(FVector::DotProduct(Zu.GetSafeNormal(), FRotationMatrix(C->PlayerCameraManager->GetCameraRotation()).GetUnitAxis(EAxis::Y))); const float G = FMath::Clamp(Laut, 0.f, 1.5f) * Nah * .75f; FStimme& S = Stimmen.AddDefaulted_GetRef(); S.D = *D; S.Tempo = FMath::FRandRange(.9, 1.12); S.L = G * FMath::Sqrt(1 - Seite); S.R = G * FMath::Sqrt(1 + Seite); return; }
	UGameplayStatics::PlaySoundAtLocation(this, Welle(*D, false), P * 100, FMath::Clamp(Laut, 0.f, 1.5f) * Gesamt * Klaenge, FMath::FRandRange(.9f, 1.12f), 0, Abfall);
}
/** Mischt Umgebung, Klänge und Filmmusik für ein Bild des Trailers. */
void ATon::Mische(TArray<float>& Aus, int32 N, bool bMusik)
{
	const int32 A = Aus.Num(); Aus.AddZeroed(N * 2); constexpr double Schritt = HZ / 48000.0; const auto Lies = [](const TArray<int16>& D, double P) { const int32 I = int32(P); const float F = float(P - I); return (D[I] * (1 - F) + D[FMath::Min(I + 1, D.Num() - 1)] * F) / 32768.f; };
	for (auto& P : Schleifen) { if (!P.Key.ToString().StartsWith(TEXT("s_"))) continue; FSchleife& S = P.Value; for (int32 K = 0; K < N; K++) { const float V = Lies(*S.D, S.Stelle) * S.Ist * .7f; Aus[A + K * 2] += V; Aus[A + K * 2 + 1] += V; S.Stelle += Schritt; if (S.Stelle >= S.D->Num()) S.Stelle -= S.D->Num(); } }
	for (int32 I = Stimmen.Num() - 1; I >= 0; I--) { FStimme& S = Stimmen[I]; for (int32 K = 0; K < N && S.Stelle < S.D->Num(); K++) { const float V = Lies(*S.D, S.Stelle); Aus[A + K * 2] += V * S.L; Aus[A + K * 2 + 1] += V * S.R; S.Stelle += Schritt * S.Tempo; } if (S.Stelle >= S.D->Num()) Stimmen.RemoveAtSwap(I); }
	if (!bMusik) return; const FProbe *L = Proben.Find(TEXT("f_links")), *R = Proben.Find(TEXT("f_rechts")); if (!L || !R) return; for (int32 K = 0; K < N && FilmStelle < (*L)->Num() && FilmStelle < (*R)->Num(); K++) { Aus[A + K * 2] += Lies(**L, FilmStelle) * .85f; Aus[A + K * 2 + 1] += Lies(**R, FilmStelle) * .85f; FilmStelle += Schritt; }
}
void ATon::Sage(const TCHAR* Name, float Laut) { if (bFilm) return; const FProbe* D = Proben.Find(FName(Name)); if (D && Gesamt > 0) { double& V = Zuletzt.FindOrAdd(FName(Name)); const double J = FPlatformTime::Seconds(); if (J - V < .06) return; V = J; UGameplayStatics::PlaySound2D(this, Welle(*D, false), Laut * Gesamt * Klaenge); } }
void ATon::Setze(const TCHAR* Name, float Laut) { if (FSchleife* S = Schleifen.Find(FName(Name))) S->Soll = Laut; }
void ATon::Tick(float Dt)
{
	Super::Tick(Dt); if (!Insel) return;
	for (auto I = Rechnet.CreateIterator(); I; ++I) if (I.Value().IsReady())
	{
		const FProbe D = I.Value().Get(); const FString N = I.Key().ToString(); Proben.Add(I.Key(), D);
		if (N.StartsWith(TEXT("s_")) || N.StartsWith(TEXT("m_"))) { FSchleife S; S.D = D; S.K = NewObject<UAudioComponent>(this); S.K->SetupAttachment(RootComponent); S.K->bAutoActivate = false; S.K->bAllowSpatialization = false; S.K->bIsUISound = true; S.K->RegisterComponent(); S.K->SetSound(Welle(D, true)); S.K->SetVolumeMultiplier(.001f); S.K->Play(); Halte.Add(S.K); Schleifen.Add(I.Key(), S); }
		I.RemoveCurrent();
	}
	Umgebung(Dt); for (auto& P : Schleifen) { FSchleife& S = P.Value; const bool bMusik = P.Key.ToString().StartsWith(TEXT("m_")); S.Ist = FMath::FInterpTo(S.Ist, S.Soll * Gesamt * (bMusik ? 1 : Klaenge), Dt, bMusik ? .8f : 1.6f); S.K->SetVolumeMultiplier(FMath::Max(.0001f, S.Ist)); }
}
/** Was man hört, hängt davon ab, wo der Blick steht: unten Blätter, Vögel und Stimmen, oben nur noch Wind und Musik. */
void ATon::Umgebung(float Dt)
{
	const APlayerController* C = GetWorld()->GetFirstPlayerController(); if (!C || !C->PlayerCameraManager) return; const FVector P = C->PlayerCameraManager->GetCameraLocation() * .01, V = C->PlayerCameraManager->GetCameraRotation().Vector(); const Goetter::Simulation& S = Insel->Spiel(); const Goetter::Welt& W = Insel->Karte();
	const float H = float(P.Z) - FMath::Max(0.f, Insel->Hoehe(P.Y, P.X)), Nah = 1 - FMath::SmoothStep(8.f, 160.f, H), Vor = FMath::Clamp(H * 1.1f, 4.f, 140.f); const Goetter::V2 Z{float(P.Y + V.Y * Vor), float(P.X + V.X * Vor)}; const float Nacht = S.Nacht(), Wi = float(Insel->Wind.Z);
	float Ufer = 0; for (int32 I = 0; I < 12; I++) { const Goetter::V2 R = Goetter::Richtung(I * .5236f); for (const float D : {12.f, 40.f, 80.f}) if (W.H(Z + R * D) < -.1f) Ufer = FMath::Max(Ufer, 1 - D / 110); }
	float Feuer = FMath::Max(0.f, 1 - Goetter::Abstand(Z, W.start) / 38), Leute = 0; for (const Goetter::Mensch* M : S.leute) if (M->Lebt() && M->tun != Goetter::Tun::Schlafen && Goetter::Abstand(M->p, Z) < 45) Leute += .08f; for (const Goetter::Bau* B : S.bauten) if (B->steht && B->feuer > 0) Feuer = FMath::Max(Feuer, 1 - Goetter::Abstand(Z, B->p) / 70);
	const float Wald = Insel->Art(Z.x, Z.z).wald; Setze(TEXT("s_wind"), .10f + .38f * Wi * (.35f + .65f * (1 - Nah))); Setze(TEXT("s_laub"), Nah * (.10f + .5f * Wald) * Wi); Setze(TEXT("s_regen"), S.regen * (.35f + .45f * Nah)); Setze(TEXT("s_meer"), Ufer * (.25f + .45f * Nah) * (.6f + .6f * Wi));
	Setze(TEXT("s_nacht"), Nah * Nacht * (1 - S.schnee) * (1 - S.regen) * .7f); Setze(TEXT("s_tag"), Nah * (1 - Nacht) * (1 - S.regen) * (1 - .8f * S.schnee) * (.35f + .5f * Wald)); Setze(TEXT("s_feuer"), Feuer * Nah * .8f); Setze(TEXT("s_volk"), FMath::Min(1.f, Leute) * Nah * (1 - .6f * Nacht) * .4f);
	Spannung = FMath::FInterpTo(Spannung, [&] { float K = 0; for (const Goetter::Mensch* M : S.leute) if (M->team == 1 && M->Lebt() && M->ueberfall && Goetter::Abstand(M->p, Z) < 130) K += .2f; return FMath::Min(1.f, K); }(), Dt, .6f); const float M = Musik * .55f; Setze(TEXT("m_tag"), M * (1 - Nacht) * (1 - Spannung)); Setze(TEXT("m_nacht"), M * Nacht * (1 - Spannung)); Setze(TEXT("m_kampf"), M * Spannung);
}
