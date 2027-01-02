#include "Insel.h"
#include "Ablage.h"
#include "Bewuchs.h"
#include "Effekte.h"
#include "Siedlung.h"
#include "Ton.h"
#include "Volk.h"
#include "Werkzeug.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Async/ParallelFor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

AInsel::AInsel()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel"));
	const auto Neu = [this](auto*& Zeiger, const TCHAR* Name) { using T = std::remove_reference_t<decltype(*Zeiger)>; Zeiger = CreateDefaultSubobject<T>(Name); Zeiger->SetupAttachment(RootComponent); };
	UDirectionalLightComponent *S, *M; USkyLightComponent* H; USkyAtmosphereComponent* L; UVolumetricCloudComponent* W; UExponentialHeightFogComponent* N; UPostProcessComponent* B; UStaticMeshComponent* Me;
	Neu(S, TEXT("Sonne")); Neu(M, TEXT("Mond")); Neu(H, TEXT("Himmelslicht")); Neu(L, TEXT("Luft")); Neu(W, TEXT("Wolken")); Neu(N, TEXT("Nebel")); Neu(B, TEXT("Bild")); Neu(Me, TEXT("Meer"));
	Sonne = S; Mond = M; Himmelslicht = H; Luft = L; Wolken = W; Nebel = N; Bild = B; Meer = Me;
	for (UDirectionalLightComponent* D : {S, M}) { D->SetMobility(EComponentMobility::Movable); D->SetAtmosphereSunLight(true); D->bCastCloudShadows = true; }
	S->SetAtmosphereSunLightIndex(0); S->LightSourceAngle = .53f; S->bEnableLightShaftBloom = true; S->VolumetricScatteringIntensity = 1.4f; S->bPerPixelAtmosphereTransmittance = true;
	// Wolkenschatten machten Regennächte fast schwarz
	M->bCastCloudShadows = false; M->SetAtmosphereSunLightIndex(1); M->SetLightColor(FLinearColor(.58f, .70f, 1.f)); M->LightSourceAngle = .53f;
	H->SetMobility(EComponentMobility::Movable); H->bRealTimeCapture = true; H->bLowerHemisphereIsBlack = false;
	N->SetMobility(EComponentMobility::Movable); N->SetVolumetricFog(true); N->SetFogDensity(.006f); N->SetFogHeightFalloff(.08f); N->SetVolumetricFogScatteringDistribution(.55f); N->SetVolumetricFogDistance(16000);
	B->bUnbound = true; FPostProcessSettings& P = B->Settings;
	P.bOverride_AutoExposureMinBrightness = P.bOverride_AutoExposureMaxBrightness = P.bOverride_AutoExposureBias = P.bOverride_AutoExposureSpeedUp = P.bOverride_AutoExposureSpeedDown = true;
	P.AutoExposureMinBrightness = -2.5f; P.AutoExposureMaxBrightness = 14; P.AutoExposureBias = .35f; P.AutoExposureSpeedUp = 1.5f; P.AutoExposureSpeedDown = .8f;
	P.bOverride_BloomIntensity = P.bOverride_VignetteIntensity = P.bOverride_FilmGrainIntensity = P.bOverride_MotionBlurAmount = P.bOverride_ColorSaturation = P.bOverride_ColorContrast = true;
	P.BloomIntensity = .55f; P.VignetteIntensity = .28f; P.FilmGrainIntensity = .05f; P.MotionBlurAmount = .15f; P.ColorSaturation = FVector4(1, 1, 1, 1.04); P.ColorContrast = FVector4(1, 1, 1, 1.03);
	Me->SetMobility(EComponentMobility::Movable); Me->SetCollisionEnabled(ECollisionEnabled::NoCollision); Me->SetCastShadow(false); Me->SetBoundsScale(1.2f);
}

void AInsel::BeginPlay()
{
	Super::BeginPlay();
	Welt = std::make_unique<Goetter::Welt>(); Gelaende = std::make_unique<Goetter::Gelaende>(*Welt); Simulation = std::make_unique<Goetter::Simulation>(*Welt);
	// Mit -Hoehen schreibt das Spiel die Höhen für Werkzeuge/hoehen.py (alle 50 cm, ein Punkt Rand) und beendet sich
	if (FParse::Param(FCommandLine::Get(), TEXT("Hoehen")))
	{
		constexpr int32 N = 2403; TArray<float> H; H.SetNumUninitialized(N * N); ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) H[J * N + I] = Gelaende->H(-600 + (I - 1) * .5f, -600 + (J - 1) * .5f); });
		FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(H.GetData()), H.Num() * 4), *(FPaths::ProjectSavedDir() / TEXT("hoehen.raw"))); FPlatformMisc::RequestExit(false);
	}
	// Zum Prüfen: -Vor=sekunden spult vor, -Tag= hält die Sonne an, -Jahr= und -Wetter= setzen Jahreszeit und Wetter
	float Zahl; if (FParse::Value(FCommandLine::Get(), TEXT("Vor="), Zahl)) for (float T = 0; T < Zahl; T += .05f) Simulation->Schritt(.05f);
	{ int32 St = -1, Ge = -1; FParse::Value(FCommandLine::Get(), TEXT("Stamm="), St); FParse::Value(FCommandLine::Get(), TEXT("Gefaehrte="), Ge); if (St >= 0 || Ge >= 0) { Simulation->WaehleStamm(FMath::Max(0, St), Ge >= 0 ? Ge : Goetter::Daten::Stamm(FMath::Max(0, St)).tier); Simulation->Startgaben(); } if (FParse::Param(FCommandLine::Get(), TEXT("Wissen"))) Simulation->wissen = (1u << Goetter::Daten::Forschung().size()) - 1; }
	// Mit -Parade stehen alle 15 Klassen des Volks nebeneinander am Lagerfeuer
	if (FParse::Param(FCommandLine::Get(), TEXT("Parade"))) for (int32 K = 1; K < 16; K++) { using namespace Goetter; const V2 A = Simulation->welt.start, P{A.x - 16 + 4.f * ((K - 1) % 8), A.z + 14 + 5.f * ((K - 1) / 8)}; Mensch& N = Simulation->Neuling(0, P, Rolle::Soldat, K & SchuleReiten ? Kaempfer::Reiter : K & SchuleNah ? Kaempfer::Hoplit : K & SchuleFern ? Kaempfer::Bogen : Kaempfer::Heiler); N.schulen = K; N.leben = N.maxLeben = Goetter::Simulation::Wert(N).leben; N.posten = P; }
	if (FParse::Value(FCommandLine::Get(), TEXT("Tag="), Zahl)) { Simulation->tag = Zahl; Simulation->sonneHaelt = true; }
	if (FParse::Value(FCommandLine::Get(), TEXT("Jahr="), Zahl)) Simulation->jahr = Zahl;
	if (FParse::Value(FCommandLine::Get(), TEXT("Wetter="), Zahl)) { Simulation->SetzeWetter(Goetter::Wetter(int32(Zahl)), 9999); for (int32 I = 0; I < 800; I++) { const float T = Simulation->tag; Simulation->Schritt(.05f); Simulation->tag = T; } }
	Pfade.Init(0, KN * KN); Brand.Init(0, KN * KN); KartenBild.Init(FColor(0, 0, 0, 255), KN * KN);
	if (FSpielstand::Wartet())
	{
		bGeladen = FSpielstand::Hole(*this); if (!bGeladen) { bFehler = true; Simulation.reset(); Gelaende.reset(); Welt = std::make_unique<Goetter::Welt>(); Gelaende = std::make_unique<Goetter::Gelaende>(*Welt); Simulation = std::make_unique<Goetter::Simulation>(*Welt); Pfade.Init(0, KN * KN); Brand.Init(0, KN * KN); }
	}
	KarteTex = UTexture2D::CreateTransient(KN, KN, PF_B8G8R8A8); KarteTex->SRGB = false; KarteTex->Filter = TF_Bilinear; KarteTex->AddressX = KarteTex->AddressY = TA_Clamp; KarteTex->UpdateResource();
	if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Stoffe/M_Boden.M_Boden"))) { Boden = UMaterialInstanceDynamic::Create(W, this); Boden->SetTextureParameterValue(TEXT("Karte"), KarteTex); }
	const float Breite = 2.f * Goetter::Welt::Halb / UWerkzeug::Kacheln;
	for (int32 K = 0; K < UWerkzeug::Kacheln * UWerkzeug::Kacheln; K++)
	{
		const FString Name = FString::Printf(TEXT("SM_Gelaende_%02d"), K); UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Welt/%s.%s"), *Name, *Name)); if (!Mesh) continue;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); if (Boden) C->SetMaterial(0, Boden);
		C->SetupAttachment(RootComponent); C->RegisterComponent(); C->SetWorldLocation(Ort(-Goetter::Welt::Halb + (K % UWerkzeug::Kacheln) * Breite, -Goetter::Welt::Halb + (K / UWerkzeug::Kacheln) * Breite, 0));
	}
	Wasser();
	if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"))) { WolkenMat = UMaterialInstanceDynamic::Create(W, this); Wolken->SetMaterial(WolkenMat); }
	Werte = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Stoffe/MPC_Welt.MPC_Welt"));
	Bewuchs = GetWorld()->SpawnActor<ABewuchs>(); Bewuchs->Beginne(*this); Ton = GetWorld()->SpawnActor<ATon>(); Ton->Beginne(*this); Effekte = GetWorld()->SpawnActor<AEffekte>(); Effekte->Beginne(*this, Ton); Siedlung = GetWorld()->SpawnActor<ASiedlung>(); Siedlung->Beginne(*this); Volk = GetWorld()->SpawnActor<AVolk>(); Volk->Beginne(*this);
	Himmel(); Werteblatt(); Bodenkarte(9);
}
void AInsel::Spuren(FArchive& A)
{
	for (TArray<float>* F : {&Pfade, &Brand}) { TArray<uint8> B; if (A.IsSaving()) { B.SetNum(F->Num()); for (int32 K = 0; K < B.Num(); K++) B[K] = uint8(FMath::Clamp((*F)[K], 0.f, 1.f) * 255); } A << B; if (A.IsLoading() && B.Num() == F->Num()) for (int32 K = 0; K < B.Num(); K++) (*F)[K] = B[K] / 255.f; }
}
void AInsel::Blende(bool bSchnell) { Bild->Settings.AutoExposureSpeedUp = bSchnell ? 20 : 1.5f; Bild->Settings.AutoExposureSpeedDown = bSchnell ? 20 : .8f; }
void AInsel::Bildwerte(float Hell, bool bUnschaerfe) { Helligkeit = Hell; Bild->Settings.MotionBlurAmount = bUnschaerfe ? .15f : 0; }
void AInsel::Tick(float Dt)
{
	Super::Tick(Dt); { const FMess M(Mess[0]); if (bLaeuft) Rest = FMath::Min(Rest + Dt * Tempo, .4f); while (Rest >= .05f) { Simulation->Schritt(.05f); Rest -= .05f; } }
	const FMess M(Mess[1]); Himmel(); Werteblatt(); Bodenkarte(Dt);
	if (const APlayerController* C = GetWorld()->GetFirstPlayerController()) if (C->PlayerCameraManager) { const FVector P = C->PlayerCameraManager->GetCameraLocation(); Meer->SetWorldLocation(FVector(P.X, P.Y, 0)); }
}
/** Sonne, Mond, Nebel und Himmel nach Tageszeit und Wetter. Helligkeiten in Lux, damit Nacht und Tag echt wirken. */
void AInsel::Himmel()
{
	const Goetter::Simulation& S = *Simulation; const float Stunde = (S.tag - .25f) * 360; // 0 = Sonnenaufgang im Osten
	const FRotator Lauf(-FMath::RadiansToDegrees(FMath::Asin(FMath::Sin(FMath::DegreesToRadians(Stunde)) * .86f)), 0, 0);
	const FVector Zur(.50f * FMath::Max(.2f, FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Stunde)))) * -1, FMath::Cos(FMath::DegreesToRadians(Stunde)), -FMath::Tan(FMath::DegreesToRadians(Lauf.Pitch)) * 1.0f);
	const FVector ZurSonne = Zur.GetSafeNormal(); Sonne->SetWorldRotation((-ZurSonne).Rotation()); Mond->SetWorldRotation(FVector(.35, ZurSonne.Y * .6, -FMath::Max(.8, -ZurSonne.Z)).Rotation());
	const float Hoch = float(ZurSonne.Z), Truebe = FMath::Max3(S.wolken - .2f, S.regen, S.schneefall);
	Sonne->SetIntensity(FMath::SmoothStep(-.08f, .04f, Hoch) * 95000.f * (1 - .93f * FMath::Clamp(Truebe, 0.f, 1.f))); const float Dunkel = 1 - FMath::SmoothStep(-.10f, .06f, Hoch); Mond->SetIntensity(Dunkel * 4.2f * (1 - .3f * FMath::Clamp(Truebe, 0.f, 1.f)));
	// Die Nacht bleibt blau und stimmungsvoll, aber man muss alles erkennen: mehr Himmelslicht, kühle Farben und eine Blende, die bei jedem Wetter gleich hell bleibt
	Himmelslicht->SetIntensity(1 + 1.2f * Dunkel); Bild->Settings.AutoExposureBias = .35f + Helligkeit - 1.25f * Dunkel; Bild->Settings.bOverride_SceneColorTint = true; Bild->Settings.SceneColorTint = FMath::Lerp(FLinearColor::White, FLinearColor(.80f, .93f, 1.14f), Dunkel);
	Leucht = FMath::Max(.25f, Sonne->Intensity * .032f + 260 * FMath::SmoothStep(-.05f, .12f, Hoch)); if (Effekte && Effekte->Himmelblitz > 0) Mond->SetIntensity(Mond->Intensity + Effekte->Himmelblitz * (30 + Leucht * 4));
	Nebel->SetFogDensity(.005f + .05f * S.nebel + .018f * S.regen + .022f * S.schneefall); Nebel->SetVolumetricFogExtinctionScale(1 + 3 * S.nebel);
}
/** Werte, auf die alle Materialien zugleich hören: Schnee, Nässe, Wind, Jahreszeit. */
void AInsel::Werteblatt()
{
	if (!Werte) return; UMaterialParameterCollectionInstance* I = GetWorld()->GetParameterCollectionInstance(Werte); if (!I) return; const Goetter::Simulation& S = *Simulation; const float T = GetWorld()->GetTimeSeconds();
	const float Staerke = .32f + .25f * S.wolken + .22f * S.regen + .15f * S.schneefall + (S.wetter == Goetter::Wetter::Gewitter ? .3f : 0) + .07f * FMath::Sin(T * .13f) + .05f * FMath::Sin(T * .41f), Winkel = .65f + .35f * FMath::Sin(T * .011f);
	Wind.X = FMath::Cos(Winkel); Wind.Y = FMath::Sin(Winkel); Wind.Z = FMath::FInterpTo(Wind.Z, double(Staerke), GetWorld()->GetDeltaSeconds(), .4);
	// Jahreszeiten gehen weich ineinander über, der Wechsel dauert ein Viertel der Jahreszeit
	const float J = S.jahr * 4; const int32 A = int32(J) % 4; const float F = .5f * FMath::SmoothStep(.75f, 1.f, J - int32(J)), R = .5f * (1 - FMath::SmoothStep(0.f, .25f, J - int32(J))); float G[4] = {}; G[A] = 1 - F - R; G[(A + 1) % 4] += F; G[(A + 3) % 4] += R;
	I->SetVectorParameterValue(TEXT("Wind"), FLinearColor(Wind.X, Wind.Y, Wind.Z, 0)); I->SetVectorParameterValue(TEXT("Jahreszeit"), FLinearColor(G[0], G[1], G[2], G[3]));
	// Hand.x/y Mitte, Hand.b Deutlichkeit, Hand.a Radius; Achsen wie in Unreal (X = Norden)
	I->SetVectorParameterValue(TEXT("Hand"), FLinearColor(Handring.X, Handring.Y, Handring.W, Handring.Z)); I->SetScalarParameterValue(TEXT("Grenze"), Grenze); I->SetScalarParameterValue(TEXT("Leucht"), Leucht);
	I->SetScalarParameterValue(TEXT("Schnee"), S.schnee); I->SetScalarParameterValue(TEXT("Naesse"), S.naesse); I->SetScalarParameterValue(TEXT("Regen"), S.regen); I->SetScalarParameterValue(TEXT("Nacht"), S.Nacht()); I->SetScalarParameterValue(TEXT("Gesinnung"), S.gesinnung);
}
bool AInsel::Strahl(const FVector& A, const FVector& D, FVector& T) const
{
	const auto Ueber = [&](double S) { const FVector P = A + D * S; return P.Z - FMath::Max(0.f, FMath::Abs(P.X) < 600 && FMath::Abs(P.Y) < 600 ? Hoehe(P.Y, P.X) : 0.f); };
	double Alt = 0; for (double S = .5; S < 2600;) { const double U = Ueber(S); if (U < 0) { double L = Alt, R = S; for (int32 K = 0; K < 18; K++) { const double M = (L + R) * .5; (Ueber(M) < 0 ? R : L) = M; } T = A + D * R; return FMath::Abs(T.X) < 599 && FMath::Abs(T.Y) < 599; } Alt = S; S += FMath::Clamp(U * .55, .35, 40.0); } return false;
}
void AInsel::Brenne(float X, float Z, float R, float Kraft)
{
	const int32 M = FMath::CeilToInt(R * Feld), CX = int32((X + 600) * Feld), CZ = int32((Z + 600) * Feld);
	for (int32 J = -M; J <= M; J++) for (int32 I = -M; I <= M; I++) { const int32 U = CX + I, V = CZ + J; if (U < 0 || V < 0 || U >= KN || V >= KN) continue; float& B = Brand[V * KN + U]; B = FMath::Max(B, Kraft * (1 - FMath::SmoothStep(R * .55f, R, FMath::Sqrt(float(I * I + J * J)) / Feld))); }
	MalZeit = FMath::Max(MalZeit, 2.6f); // bald neu malen, aber nicht in jedem Bild
}
/** Zeichnet ausgetretene Pfade, Brandflecken und die Grenze des Einflusses in eine Karte, die das Bodenmaterial liest. */
void AInsel::Bodenkarte(float Dt)
{
	const Goetter::Simulation& S = *Simulation; KartenZeit += Dt; MalZeit += Dt;
	if (KartenZeit > .5f)
	{
		KartenZeit = 0; for (const Goetter::Mensch* M : S.leute) { if (!M->Lebt() || M->hoehe > .5f || !M->hatWeg) continue; const int32 I = int32((M->p.x + 600) * Feld), J = int32((M->p.z + 600) * Feld); if (I < 1 || J < 1 || I >= KN - 1 || J >= KN - 1) continue;
			const auto Tritt = [&](int32 A, int32 B, float F) { float& P = Pfade[(J + B) * KN + I + A]; P = FMath::Min(.9f, P + F); }; Tritt(0, 0, .05f); Tritt(1, 0, .018f); Tritt(-1, 0, .018f); Tritt(0, 1, .018f); Tritt(0, -1, .018f); }
	}
	if (MalZeit < 3 || !KarteTex) return; MalZeit = 0;
	TArray<FVector3f> Kreise; Kreise.Add(FVector3f(S.welt.start.x, S.welt.start.z, S.Einfluss())); for (const Goetter::Ort& O : S.orte) if (O.team == 0) Kreise.Add(FVector3f(O.p.x, O.p.z, 26)); for (const Goetter::Stadt& O : S.staedte) if (O.bekehrt) Kreise.Add(FVector3f(O.p.x, O.p.z, O.Radius() + 24));
	// Die Karte liegt wie die Unreal-Achsen: U = Norden, V = Osten
	ParallelFor(KN, [&](int32 V) { for (int32 U = 0; U < KN; U++)
	{
		const int32 K = U * KN + V; float& P = Pfade[K]; P *= .9985f; float& B = Brand[K]; B *= .992f; const float X = (V + .5f) / Feld - 600, Z = (U + .5f) / Feld - 600; float D = 99; for (const FVector3f& Q : Kreise) D = FMath::Min(D, FMath::Sqrt(FMath::Square(X - Q.X) + FMath::Square(Z - Q.Y)) - Q.Z);
		KartenBild[V * KN + U] = FColor(uint8(P * 255), uint8(FMath::Clamp(.5f + D / 80, 0.f, 1.f) * 255), uint8(FMath::Min(B, 1.f) * 255), 255);
	} });
	static const FUpdateTextureRegion2D Ganz(0, 0, 0, 0, KN, KN); KarteTex->UpdateTextureRegions(0, 1, &Ganz, KN * 4, 4, reinterpret_cast<uint8*>(KartenBild.GetData()));
}
