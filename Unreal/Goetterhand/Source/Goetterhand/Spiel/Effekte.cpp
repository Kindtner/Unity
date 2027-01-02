#include "Effekte.h"
#include "Bewuchs.h"
#include "Insel.h"
#include "Ton.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

namespace
{
float Zu(float A, float B) { return FMath::FRandRange(A, B); }
FVector Kugel(float R) { return FMath::VRand() * R * FMath::Pow(FMath::FRand(), .333f); }
FVector Scheibe(float R) { const float W = Zu(0, 2 * PI), Q = R * FMath::Sqrt(FMath::FRand()); return FVector(FMath::Cos(W) * Q, FMath::Sin(W) * Q, 0); }
const FLinearColor Gold(1, .72f, .28f, 1), Glutrot(1, .36f, .07f, 1), Eisblau(.45f, .78f, 1, 1), Leben(.45f, 1, .32f, 1);
}

AEffekte::AEffekte() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")); }
void AEffekte::Beginne(AInsel& I, ATon* T)
{
	Insel = &I; Ton = T; UStaticMesh* Blatt = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")); const TCHAR* Stoffe[] = {TEXT("M_Feuer"), TEXT("M_Rauch"), TEXT("M_Explosion"), TEXT("M_Funke")}; const int32 Max[] = {1400, 1300, 200, 2600};
	const auto Neu = [&](const TCHAR* Stoff, int32 N) { UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Blatt); if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Stoffe/%s.%s"), Stoff, Stoff))) C->SetMaterial(0, M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetNumCustomDataFloats(5); C->bAffectDynamicIndirectLighting = false;
		C->SetupAttachment(RootComponent); C->RegisterComponent(); TArray<FTransform> Leer; Leer.Init(FTransform(FQuat::Identity, FVector(0, 0, -50000), FVector(.0001)), N); C->AddInstances(Leer, false, true); return C; };
	for (int32 K = 0; K < int32(ETeil::Anzahl); K++) { Scharen[K].Max = Max[K]; Scharen[K].Netz = Neu(Stoffe[K], Max[K]); } Regen = Neu(TEXT("M_Funke"), 1600); Tropfen.SetNum(1600); for (FVector3f& P : Tropfen) P = FVector3f(FMath::FRand(), FMath::FRand(), FMath::FRand());
	const auto Lade = [](const TCHAR* P) { return LoadObject<UStaticMesh>(nullptr, P); }; Netze.Add(uint8(EGeschoss::Pfeil), Lade(TEXT("/Game/Bauten/pfeil/pfeil/StaticMeshes/pfeil.pfeil"))); Netze.Add(uint8(EGeschoss::Bolzen), Lade(TEXT("/Game/Bauten/bolzen/bolzen/StaticMeshes/bolzen.bolzen")));
	UStaticMesh* Fels = Lade(TEXT("/Game/Natur/namaqualand_boulder_05/namaqualand_boulder_05/StaticMeshes/namaqualand_boulder_05.namaqualand_boulder_05")); for (const EGeschoss A : {EGeschoss::Fels, EGeschoss::Feuerkugel, EGeschoss::Feuerball, EGeschoss::Meteor, EGeschoss::Stern}) Netze.Add(uint8(A), Fels);
}
float AEffekte::Boden(const FVector& P) const { return FMath::Max(0.f, Insel->Hoehe(P.Y, P.X)); }
void AEffekte::Wirf(ETeil Art, const FVector& P, const FVector& V, const FLinearColor& C, float Groesse, float Lebt, float Wachsen, float Schwere, float Breite)
{
	FSchar& S = Scharen[int32(Art)]; if (S.Da.Num() >= S.Max) return; S.Da.Add({FVector3f(P), FVector3f(V), C, Groesse, 0, FMath::Max(.05f, Lebt), Art == ETeil::Feuer ? Zu(-.25f, .25f) : Zu(0, 2 * PI), Wachsen, Schwere, Breite});
}
void AEffekte::Glut(const FVector& P, int32 N, const FLinearColor& C, float Streu, float Auf, float Gr, float Lebt) { for (int32 I = 0; I < N; I++) Wirf(ETeil::Funke, P + Kugel(Streu), Kugel(Auf * .5f) + FVector(0, 0, Auf * Zu(.3f, 1)), C, Gr * Zu(.5f, 1.4f), Lebt * Zu(.6f, 1.3f), .25f); }
void AEffekte::Rauch(const FVector& P, int32 N, const FLinearColor& C, float Streu, float Auf, float Gr, float Lebt) { const FVector W(Insel->Wind.X * Insel->Wind.Z * 2.2, Insel->Wind.Y * Insel->Wind.Z * 2.2, 0); for (int32 I = 0; I < N; I++) Wirf(ETeil::Rauch, P + Kugel(Streu), Kugel(Auf * .3f) + FVector(0, 0, Auf * Zu(.5f, 1)) + W, C, Gr * Zu(.6f, 1.4f), Lebt * Zu(.7f, 1.3f), 2.2f); }
void AEffekte::Staub(const FVector& P, int32 N, float Streu, float Gr) { const bool bSchnee = Insel->Spiel().schnee > .5f; const FLinearColor C = bSchnee ? FLinearColor(.8f, .82f, .86f, .35f) : FLinearColor(.36f, .28f, .19f, .34f); for (int32 I = 0; I < N; I++) Wirf(ETeil::Rauch, P + Scheibe(Streu) + FVector(0, 0, Gr * .2f), Scheibe(1.6f) + FVector(0, 0, Zu(.3f, 1.2f)), C, Gr * Zu(.6f, 1.5f), Zu(.8f, 2.0f), 2.0f, .6f); }
void AEffekte::Spritzer(const FVector& P, int32 N, float Kraft) { for (int32 I = 0; I < N; I++) Wirf(ETeil::Rauch, P + Scheibe(Kraft * .1f), Scheibe(Kraft * .35f) + FVector(0, 0, Kraft * Zu(.4f, 1)), FLinearColor(.75f, .82f, .86f, .5f), Kraft * .08f * Zu(.5f, 1.5f), Zu(.6f, 1.2f), 2.5f, 9.8f); }
void AEffekte::Flamme(const FVector& P, float R, float Staerke, float Dt)
{
	const FVector W(Insel->Wind.X * Insel->Wind.Z * 1.1, Insel->Wind.Y * Insel->Wind.Z * 1.1, 0); const auto Oft = [Dt](float Rate) { const float E = Rate * Dt; return int32(E) + (FMath::FRand() < FMath::Frac(E) ? 1 : 0); };
	// Große Feuer bestehen aus mehr Zungen, nicht aus größeren: sonst wirken sie wie Watte
	const float Z = FMath::Min(R, .7f), Mehr = 1 + FMath::Max(0.f, R - .7f) * 2;
	for (int32 I = Oft(11 * Staerke * Mehr); I > 0; I--) Wirf(ETeil::Feuer, P + Scheibe(R * .7f) + FVector(0, 0, Z * .7f), W + FVector(0, 0, Zu(.5f, 1.1f) * (1 + R * .5f)), FLinearColor(.42f, Zu(.26f, .36f), Zu(.14f, .24f), .7f), Z * Zu(1.5f, 2.4f), Zu(.7f, 1.2f), 1.15f, 0, R > .7f ? .62f : .8f);
	for (int32 I = Oft(6 * Staerke); I > 0; I--) Wirf(ETeil::Funke, P + Scheibe(R * .6f) + FVector(0, 0, R), W * 1.5 + Kugel(.6f) + FVector(0, 0, Zu(1.4f, 3.4f)), Glutrot, Zu(.025f, .07f), Zu(.8f, 2.2f), .4f);
	for (int32 I = Oft(2.2f * Staerke); I > 0; I--) Rauch(P + FVector(0, 0, R * 2.6f), 1, FLinearColor(.05f, .047f, .045f, .26f), R * .3f, 1.5f, R * 1.5f, 4.2f);
}
void AEffekte::Blinke(const FVector& P, const FLinearColor& C, float Staerke, float Reich, float D)
{
	UPointLightComponent* L = nullptr; for (FLicht& K : Lichter) if (K.Rest <= 0) { L = K.L; K = {L, D, D, Staerke}; break; }
	if (!L) { if (Lichter.Num() > 14) return; L = NewObject<UPointLightComponent>(this); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->IntensityUnits = ELightUnits::Candelas; L->bUseInverseSquaredFalloff = true; L->SetCastShadows(true); L->RegisterComponent(); Lichter.Add({L, D, D, Staerke}); }
	L->SetWorldLocation(P * 100); L->SetLightColor(C); L->SetAttenuationRadius(Reich * 100); L->SetIntensity(Staerke * 3 * Insel->Leucht); L->SetVisibility(true);
}
void AEffekte::Saeule(const FVector& P, const FLinearColor& C, float Breite, float D)
{
	USpotLightComponent* L = nullptr; for (const FStrahl& S : Strahlen) if (S.Rest <= 0) L = S.L; if (L) Strahlen.RemoveAll([L](const FStrahl& S) { return S.L == L; });
	if (!L) { L = NewObject<USpotLightComponent>(this); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->IntensityUnits = ELightUnits::Candelas; L->VolumetricScatteringIntensity = 6; L->RegisterComponent(); }
	const float H = 130, W = FMath::RadiansToDegrees(FMath::Atan(Breite * .8f / H)); L->SetWorldLocationAndRotation((P + FVector(0, 0, H)) * 100, FRotator(-90, 0, 0)); L->SetLightColor(C); L->SetAttenuationRadius(26000); L->SetInnerConeAngle(W * .5f); L->SetOuterConeAngle(W * 1.25f); L->SetVisibility(true); L->SetIntensity(0); Strahlen.Add({L, P, C, D, D, Breite});
}
void AEffekte::Ruettle(float Staerke, const FVector& P) { if (const APlayerController* C = GetWorld()->GetFirstPlayerController()) if (C->PlayerCameraManager) { const float D = FVector::Dist(C->PlayerCameraManager->GetCameraLocation() * .01, P); Bebt = FMath::Max(Bebt, Staerke / (1 + D * .02f)); } }
void AEffekte::Blitz(const FVector& P)
{
	for (int32 K = 0; K < 5; K++)
	{
		const bool bHaupt = K == 0; const FVector Von = bHaupt ? P + FVector(Zu(-30, 30), Zu(-30, 30), 190) : P + FVector(Zu(-9, 9), Zu(-9, 9), Zu(30, 110)), Bis = bHaupt ? P : Von + FVector(Zu(-34, 34), Zu(-34, 34), -Zu(14, 40)); const int32 N = bHaupt ? 34 : 12; FVector L = Von;
		for (int32 I = 1; I <= N; I++) { const float T = float(I) / N; const FVector Q = FMath::Lerp(Von, Bis, T) + (I < N ? Kugel(bHaupt ? 4.2f : 2.4f) * FMath::Sin(T * PI) : FVector::ZeroVector); const int32 M = FMath::Max(1, int32(FVector::Dist(L, Q) / (bHaupt ? 1.0f : 1.4f))); for (int32 J = 0; J < M; J++) Wirf(ETeil::Funke, FMath::Lerp(L, Q, float(J) / M), FVector::ZeroVector, FLinearColor(.62f, .76f, 1, 3), bHaupt ? 1.9f : .8f, Zu(.16f, .34f), .5f); L = Q; }
	}
	Glut(P, 40, FLinearColor(.7f, .85f, 1, 1), .8f, 9, .16f, .8f); Staub(P, 8, 1.5f); Blinke(P + FVector(0, 0, 9), FLinearColor(.68f, .8f, 1), 900, 160, .30f); Himmelblitz = 1; Insel->Brenne(P.Y, P.X, 2.8f, .9f); Ruettle(.5f, P); if (Ton) Ton->Spiele(TEXT("donner"), P, 1.3f);
}
void AEffekte::Explosion(const FVector& P, float R)
{
	for (int32 I = 0; I < 7; I++) Wirf(ETeil::Explosion, P + Kugel(R * .35f) + FVector(0, 0, R * .35f), FVector(0, 0, R * .22f) + Kugel(R * .15f), FLinearColor(1, .85f, .7f, .95f), R * Zu(.8f, 1.5f), Zu(.9f, 1.6f), 1.5f);
	for (int32 I = 0; I < int32(R * 7); I++) Wirf(ETeil::Funke, P + FVector(0, 0, .5), Kugel(R * 1.7f) + FVector(0, 0, R * Zu(.5f, 1.9f)), Glutrot, Zu(.10f, .28f), Zu(1, 2.6f), .3f, 9.8f);
	Rauch(P + FVector(0, 0, R * .5f), int32(R * 1.6f), FLinearColor(.045f, .04f, .037f, .55f), R * .5f, 5, R * .55f, 6); Staub(P, 14, R * .9f, R * .35f); Blinke(P + FVector(0, 0, R * .5f), FLinearColor(1, .55f, .2f), 24 * R, R * 11, .8f);
	Insel->Brenne(P.Y, P.X, R * .85f, 1); if (Insel->Bewuchs) Insel->Bewuchs->Erneuere(P.Y, P.X, R); Ruettle(R * .11f, P); if (Ton) Ton->Spiele(TEXT("knall"), P, FMath::Min(1.4f, R / 9));
}
void AEffekte::Schiesse(EGeschoss Art, const FVector& A, const FVector& B)
{
	if (Fliegt.Num() > 260) return; UStaticMesh* M = Netze.FindRef(uint8(Art)); TArray<UStaticMeshComponent*>& L = Lager.FindOrAdd(uint8(Art)); UStaticMeshComponent* C;
	if (L.Num()) C = L.Pop(EAllowShrinking::No); else { C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(M); if (M) for (int32 I = 0; I < M->GetStaticMaterials().Num(); I++) { const FString S = TEXT("MI_") + M->GetStaticMaterials()[I].MaterialSlotName.ToString(); if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Stoffe/%s.%s"), *S, *S), nullptr, LOAD_NoWarn | LOAD_Quiet)) C->SetMaterial(I, W); } C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(RootComponent); C->RegisterComponent(); if (Art >= EGeschoss::Feuerkugel && Art != EGeschoss::Bolzen) if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Stoffe/MI_glut.MI_glut"))) C->SetMaterial(0, W); }
	const float D = FVector::Dist(A, B), Gr = Art == EGeschoss::Pfeil || Art == EGeschoss::Bolzen ? 1 : Art == EGeschoss::Fels ? .9f : Art == EGeschoss::Feuerkugel ? .25f : Art == EGeschoss::Feuerball ? 1.5f : Art == EGeschoss::Meteor ? 6 : 1.1f; C->SetWorldScale3D(FVector(Gr)); C->SetWorldLocation(A * 100); C->SetVisibility(true);
	const float Tempo = Art == EGeschoss::Pfeil ? 42 : Art == EGeschoss::Bolzen ? 62 : Art == EGeschoss::Fels ? 30 : 24, Bogen = Art == EGeschoss::Pfeil ? D * .09f : Art == EGeschoss::Bolzen ? D * .03f : Art == EGeschoss::Fels ? D * .32f : Art == EGeschoss::Feuerkugel ? D * .05f : 0;
	Fliegt.Add({C, A, B, 0, Art == EGeschoss::Feuerball ? 1.f : Art == EGeschoss::Meteor ? 2.6f : Art == EGeschoss::Stern ? .7f : FMath::Max(.12f, D / Tempo), Bogen, Art});
}
void AEffekte::Wunder(const std::string& Id, const FVector& P)
{
	const Goetter::WunderArt& W = Goetter::Daten::FindeWunder(Id); const float R = FMath::Max(6.f, W.radius); if (Ton) { Ton->Spiele(W.gesinnung < 0 ? TEXT("horn") : TEXT("zauber"), P, 1); if (W.gesinnung >= 2) Ton->Spiele(TEXT("glocke"), P, .8f); } const FVector H = P + FVector(0, 0, 1);
	const auto Ring = [&](const FLinearColor& C, float Kraft, float Gr) { for (int32 I = 0; I < 90; I++) { const FVector D = Scheibe(1).GetSafeNormal(); Wirf(ETeil::Funke, H + D, D * Kraft * Zu(.85f, 1.1f), C, Gr * Zu(.6f, 1.3f), R / Kraft * Zu(.8f, 1.1f), .6f); } }; const auto Lang = [&](float T) { Dauer.Add({Id, P, T, R}); };
	if (Id == "regen") Lang(14); else if (Id == "heilung") { Saeule(P, Leben, 11, 3); Glut(H, 150, Leben, R * .8f, 2.6f, .16f, 2.4f); Ring(Leben, 11, .22f); }
	else if (Id == "hain") { Saeule(P, Leben, 11, 2.6f); Glut(P, 160, Leben, R, 3.4f, .15f, 2.6f); } else if (Id == "manna") { Lang(4); Saeule(P, Gold, 13, 4); }
	else if (Id == "ernte" || Id == "segen" || Id == "sonne" || Id == "jahr" || Id == "mut" || Id == "erzader") { const FLinearColor C = Id == "mut" ? Glutrot : Gold; Saeule(P, C, 12, 3); Glut(H, 170, C, R * .7f, 3.6f, .16f, 2.4f); Ring(C, 13, .22f); if (Id == "erzader") { Staub(P, 24, 5, 2); Ruettle(.5f, P); if (Ton) Ton->Spiele(TEXT("beben"), P, .7f); } }
	else if (Id == "ahnen" || Id == "waechter") { Saeule(P, Eisblau, 11, 3); Glut(H, 160, Eisblau, 6, 4, .17f, 2.4f); if (Id == "waechter") { Staub(P, 30, 5, 2.4f); Ruettle(.9f, P); if (Ton) Ton->Spiele(TEXT("beben"), P, 1); } }
	else if (Id == "schild") { Glut(P, 110, Eisblau, R * .7f, 3, .15f, 1.8f); Ring(Eisblau, 24, .25f); } else if (Id == "frost") { Glut(H, 260, Eisblau, R * .8f, 1.4f, .10f, 3); Rauch(P, 34, FLinearColor(.8f, .9f, 1, .32f), R * .7f, .8f, 4, 4); Ring(Eisblau, 22, .25f); }
	else if (Id == "feuer") Schiesse(EGeschoss::Feuerball, P + FVector(34, -45, 90), P); else if (Id == "meteor") { Schiesse(EGeschoss::Meteor, P + FVector(150, -200, 330), P); if (Ton) Ton->Spiele(TEXT("beben"), P, .8f); }
	else if (Id == "erdbeben") { Lang(5); if (Ton) Ton->Spiele(TEXT("beben"), P, 1.4f); } else if (Id == "gewitter" || Id == "schneefall" || Id == "landregen") { Saeule(P, FLinearColor(.5f, .64f, 1), 15, 3.4f); Himmelblitz = .6f; }
	else if (Id == "nebel") for (int32 I = 0; I < 70; I++) Wirf(ETeil::Rauch, P + Scheibe(R) + FVector(0, 0, 1.5), Scheibe(.8f), FLinearColor(.72f, .76f, .8f, .30f), Zu(5, 9), Zu(6, 12), 1.5f); else if (Id == "wahnsinn") { Glut(H, 190, FLinearColor(.85f, .2f, 1, 1), R * .8f, 2.4f, .16f, 2.6f); Ring(FLinearColor(.85f, .2f, 1, 1), 15, .25f); }
	else if (Id == "felswall") { Staub(P, 40, R * .7f, 2.4f); Ruettle(.8f, P); if (Ton) Ton->Spiele(TEXT("beben"), P, 1); } else if (Id == "sirene") Saeule(P, FLinearColor(.7f, .85f, 1), 9, 12); else if (Id == "vulkan") { Explosion(P, 9); Ruettle(1.2f, P); if (Ton) Ton->Spiele(TEXT("beben"), P, 1.4f); }
	else if (Id == "flutwelle") { if (Ton) Ton->Spiele(TEXT("welle"), P, 1.5f); } else if (Id == "tornado") { if (Ton) Ton->Spiele(TEXT("welle"), P, 1); } else if (Id == "plage") { if (Ton) Ton->Spiele(TEXT("pfeil"), P, 1); }
}

/** Alles, was über längere Zeit wirkt. Orte kommen direkt aus den Regeln, denn Tornado und Flutwelle wandern. */
void AEffekte::Laufend(float Dt)
{
	const auto Oft = [Dt](float Rate) { const float E = Rate * Dt; return int32(E) + (FMath::FRand() < FMath::Frac(E) ? 1 : 0); };
	for (FDauer& D : Dauer)
	{
		D.Rest -= Dt;
		if (D.Id == "regen") { for (int32 I = Oft(9); I > 0; I--) Wirf(ETeil::Rauch, D.P + Scheibe(D.R * .8f) + FVector(0, 0, 34), Scheibe(.6f), FLinearColor(.20f, .22f, .25f, .5f), Zu(9, 15), 4, 1.25f); for (int32 I = Oft(420); I > 0; I--) Wirf(ETeil::Funke, D.P + Scheibe(D.R) + FVector(0, 0, Zu(18, 32)), FVector(0, 0, -27), FLinearColor(.5f, .6f, .72f, .11f), 1.1f, 1.05f, 1, 0, .035f); }
		else if (D.Id == "manna") for (int32 I = Oft(90); I > 0; I--) Wirf(ETeil::Funke, D.P + Scheibe(D.R) + FVector(0, 0, 22), FVector(Zu(-.5f, .5f), Zu(-.5f, .5f), -9), Gold, .28f, 2.4f, .8f);
		else if (D.Id == "erdbeben") { Ruettle(.5f, D.P); for (int32 I = Oft(26); I > 0; I--) { FVector Q = D.P + Scheibe(D.R); Q.Z = Boden(Q); Staub(Q, 1, 1, 2.2f); } }
	}
	Dauer.RemoveAll([](const FDauer& D) { return D.Rest <= 0; }); bool bWelle = false;
	for (const auto& X : Insel->Spiel().Wirkungen())
	{
		FVector P(X.p.z, X.p.x, 0); P.Z = Boden(P); const float R = Goetter::Daten::FindeWunder(X.id).radius;
		if (X.id == "tornado")
		{
			for (int32 I = Oft(190); I > 0; I--) { const float H = 46 * FMath::Square(FMath::FRand()), Q = 1.2f + H * .17f + FMath::Square(H / 46) * 6, W = Zu(0, 2 * PI), V = 17 + H * .1f; const FVector A(FMath::Cos(W), FMath::Sin(W), 0), T(-A.Y, A.X, 0); const float S = FMath::Sin(Zeit * 1.3f + H * .08f) * H * .09f; Wirf(ETeil::Rauch, P + A * Q + FVector(S, S * .6f, H), T * V + FVector(0, 0, 4) - A * V * .25f, FLinearColor(.12f, .105f, .09f, .42f), 1.6f + H * .10f, .42f, 1.3f); }
			for (int32 I = Oft(30); I > 0; I--) { const float W = Zu(0, 2 * PI); const FVector A(FMath::Cos(W), FMath::Sin(W), 0); Wirf(ETeil::Rauch, P + A * Zu(3, 9) + FVector(0, 0, .6), FVector(-A.Y, A.X, 0) * 9 - A * 3, FLinearColor(.30f, .24f, .17f, .4f), 3, .9f, 1.8f); } Ruettle(.12f, P);
		}
		else if (X.id == "plage") for (int32 I = Oft(330); I > 0; I--) { const float W = Zu(0, 2 * PI), Q = Zu(1, R * .8f); const FVector A(FMath::Cos(W), FMath::Sin(W), 0); Wirf(ETeil::Rauch, P + A * Q + FVector(0, 0, Zu(.5f, 6)), FVector(-A.Y, A.X, 0) * Zu(4, 9) + Kugel(3), FLinearColor(.02f, .018f, .01f, .9f), Zu(.07f, .16f), .7f, 1); }
		else if (X.id == "vulkan")
		{
			for (int32 I = Oft(85); I > 0; I--) Wirf(ETeil::Funke, P + Scheibe(2.4f), Scheibe(6) + FVector(0, 0, Zu(9, 23)), Glutrot, Zu(.18f, .55f), Zu(1.6f, 3), .6f, 9.8f); for (int32 I = Oft(7); I > 0; I--) Wirf(ETeil::Feuer, P + Scheibe(R * .5f) + FVector(0, 0, 1), FVector(0, 0, 2), FLinearColor(1, .8f, .6f, .8f), Zu(3, 6), 1.3f);
			for (int32 I = Oft(7); I > 0; I--) Rauch(P + FVector(0, 0, 5), 1, FLinearColor(.035f, .032f, .03f, .6f), 2, 9, 5, 9); if (FMath::FRand() < Dt * 2.4f) { const FVector Z = P + Scheibe(R); Schiesse(EGeschoss::Stern, P + FVector(0, 0, 3), FVector(Z.X, Z.Y, Boden(Z))); } if (FMath::FRand() < Dt * 9) Blinke(P + FVector(0, 0, 4), Glutrot, 75, R * 5, .35f); Insel->Brenne(P.Y, P.X, FMath::Min(R * .8f, X.t * 2), 1); Ruettle(.14f, P);
		}
		else if (X.id == "flutwelle")
		{
			bWelle = true; const FVector V(X.richtung.z, X.richtung.x, 0), Q(-V.Y, V.X, 0); const float Auf = FMath::Min(1.f, X.t * 1.4f) * FMath::Min(1.f, X.rest * .9f);
			if (!Welle) { Welle = NewObject<UStaticMeshComponent>(this); Welle->SetMobility(EComponentMobility::Movable); Welle->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Stoffe/MI_wasser.MI_wasser"))) Welle->SetMaterial(0, W); Welle->SetCollisionEnabled(ECollisionEnabled::NoCollision); Welle->SetupAttachment(RootComponent); Welle->RegisterComponent(); }
			Welle->SetVisibility(true); Welle->SetWorldLocationAndRotation((P + FVector(0, 0, -.5)) * 100, V.Rotation()); Welle->SetWorldScale3D(FVector(7, R * 1.15f, 13 * Auf + .01f));
			for (int32 I = Oft(260); I > 0; I--) { const float S = Zu(-.5f, .5f); const FVector O = P + Q * S * R + V * Zu(0, 2.6f); Wirf(ETeil::Rauch, O + FVector(0, 0, FMath::Sqrt(FMath::Max(0.f, 1 - 4 * S * S)) * 5.6f * Auf * Zu(.5f, 1.05f)), V * Zu(7, 11) + FVector(0, 0, Zu(0, 2)), FLinearColor(.78f, .84f, .88f, .5f), Zu(.8f, 2.2f), Zu(.5f, 1.1f), 1.8f, 5); } Ruettle(.3f, P);
		}
		else if (X.id == "lichtstrahl") { for (int32 I = Oft(120); I > 0; I--) Wirf(ETeil::Funke, P + Scheibe(1) + FVector(0, 0, FMath::FRand() * 110), FVector(0, 0, -60), FLinearColor(1, .9f, .66f, .6f), 5, .35f, 1); Glut(P, Oft(70), Gold, 2.5f, 8, .2f, 1); Rauch(P, Oft(9), FLinearColor(.1f, .09f, .08f, .4f), 2, 4, 2, 3); if (FMath::FRand() < Dt * 16) Blinke(P + FVector(0, 0, 5), FLinearColor(1, .9f, .7f), 260, 60, .16f); Insel->Brenne(P.Y, P.X, 3.4f, 1); Ruettle(.1f, P); }
		else if (X.id == "sirene") { if (FMath::Fmod(X.t, 1.1f) < Dt) for (int32 I = 0; I < 100; I++) { const FVector D = Scheibe(1).GetSafeNormal(); Wirf(ETeil::Funke, P + D + FVector(0, 0, 1.2), D * 10, FLinearColor(.65f, .85f, 1, .8f), .34f, R / 10, .8f); } if (FMath::Fmod(X.t, 2.6f) < Dt && Ton) Ton->Spiele(TEXT("zauber"), P, .8f); }
	}
	if (Welle && !bWelle) Welle->SetVisibility(false);
}
/** Kuppeln der Schutzschilde */
void AEffekte::Schirme()
{
	const auto& S = Insel->Spiel().schilde; while (Kuppeln.Num() < int32(S.size())) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Stoffe/M_Schirm.M_Schirm"))) C->SetMaterial(0, M); C->SetCastShadow(false); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(RootComponent); C->RegisterComponent(); Kuppeln.Add(C); }
	for (int32 I = 0; I < Kuppeln.Num(); I++) { const bool bAn = I < int32(S.size()); Kuppeln[I]->SetVisibility(bAn); if (!bAn) continue; const Goetter::Schild& K = S[size_t(I)]; Kuppeln[I]->SetWorldLocation(AInsel::Ort(K.p.x, K.p.z, FMath::Max(0.f, Insel->Hoehe(K.p.x, K.p.z)))); Kuppeln[I]->SetWorldScale3D(FVector(K.r * 2 * FMath::Min(1.f, (25 - K.rest) * 2) * FMath::Min(1.f, K.rest * 2) + .01f)); }
}
/** Regen und Schnee in einem Würfel, der mit der Kamera wandert. */
void AEffekte::Niederschlag(float Dt, const FVector& K, const FVector& Blick)
{
	const Goetter::Simulation& S = Insel->Spiel(); const float Viel = FMath::Max(S.regen, S.schneefall); const bool bSchnee = S.schneefall > S.regen; Regen->SetVisibility(Viel > .03f); if (Viel <= .03f) return;
	const float B = bSchnee ? 26 : 34; const FVector3f W(float(Insel->Wind.X * Insel->Wind.Z) * (bSchnee ? 3 : 7) / B, float(Insel->Wind.Y * Insel->Wind.Z) * (bSchnee ? 3 : 7) / B, (bSchnee ? -2.0f : -22.f) / B); const FVector O = K + Blick * B * .45; TArray<FTransform> T; T.SetNumUninitialized(Tropfen.Num());
	const FVector R = FVector::CrossProduct(FVector::UpVector, Blick).GetSafeNormal(); const FVector Fall = bSchnee ? FVector::CrossProduct(Blick, R) : FVector(FVector3f(W)).GetSafeNormal(); const FQuat Q = FRotationMatrix::MakeFromXY(R, Fall).ToQuat(); const int32 N = int32(Tropfen.Num() * Viel); static bool bWar = false; const bool bFarbe = bWar != bSchnee || Zeit < 1; bWar = bSchnee;
	for (int32 I = 0; I < Tropfen.Num(); I++)
	{
		FVector3f& P = Tropfen[I]; P += W * Dt; if (bSchnee) { P.X += FMath::Sin(Zeit * 1.1f + I) * Dt * .02f; P.Y += FMath::Cos(Zeit * .9f + I * 2) * Dt * .02f; }
		const auto F = [](double A, double M) { const double V = (A - M) - FMath::FloorToDouble(A - M); return V - .5; }; const FVector L(F(P.X, O.X / B), F(P.Y, O.Y / B), F(P.Z, O.Z / B)); const float Gr = I < N ? 1.f : .0001f; T[I] = FTransform(Q, (O + L * B) * 100, bSchnee ? FVector(.05 + .03 * (I % 3), .05 + .03 * (I % 3), 1) * Gr : FVector(.014, .75, 1) * Gr);
		if (bFarbe || FMath::RandHelper(60) == 0) { const float H = bSchnee ? .07f : .022f; const float D[] = {.5f, .8f, .86f, .95f, H}; Regen->SetCustomData(I, TArrayView<const float>(D, 5), false); }
	}
	Regen->BatchUpdateInstancesTransforms(0, T, true, true, true);
}
void AEffekte::Zeichne(FSchar& S, const FVector& K, const FVector& Blick, float Dt)
{
	for (int32 I = S.Da.Num() - 1; I >= 0; I--) { FTeilchen& P = S.Da[I]; P.Alter += Dt; if (P.Alter >= P.Leben) { S.Da.RemoveAtSwap(I, EAllowShrinking::No); continue; } P.V.Z -= P.Schwere * Dt; P.P += P.V * Dt; }
	if (&S != &Scharen[int32(ETeil::Funke)]) { const FVector3f O(K), V(Blick); S.Da.Sort([O, V](const FTeilchen& A, const FTeilchen& B) { return FVector3f::DotProduct(A.P - O, V) > FVector3f::DotProduct(B.P - O, V); }); }
	const int32 N = S.Da.Num(), M = FMath::Max(N, S.Zuletzt); S.Zuletzt = N; if (M == 0) return; TArray<FTransform> T; T.SetNumUninitialized(M); const FVector R = FVector::CrossProduct(FVector::UpVector, Blick).GetSafeNormal(), U = FVector::CrossProduct(Blick, R); const bool bFeuer = &S == &Scharen[0];
	for (int32 I = 0; I < M; I++)
	{
		if (I >= N) { T[I] = FTransform(FQuat::Identity, FVector(0, 0, -50000), FVector(.0001)); continue; } const FTeilchen& P = S.Da[I]; const float A = P.Alter / P.Leben, C = FMath::Cos(P.Dreh), E = FMath::Sin(P.Dreh), G = P.Groesse * FMath::Lerp(1.f, P.Wachsen, A);
		const FVector X = P.Breite < .2f ? R : R * C + U * E, Y = P.Breite < .2f ? FVector::UpVector : U * C - R * E; T[I] = FTransform(FRotationMatrix::MakeFromXY(X, bFeuer ? -Y : Y).ToQuat(), FVector(P.P) * 100, FVector(G * P.Breite, G, 1));
		const float Deck = P.C.A * FMath::Min(1.f, A * 9) * FMath::Min(1.f, (1 - A) * 2.2f); const float D[] = {bFeuer ? FMath::Frac(A + P.Leben) : A, P.C.R, P.C.G, P.C.B, Deck}; S.Netz->SetCustomData(I, TArrayView<const float>(D, 5), false);
	}
	S.Netz->BatchUpdateInstancesTransforms(0, T, true, true, true);
}
void AEffekte::Tick(float Dt)
{
	Super::Tick(Dt); if (!Insel) return; const AInsel::FMess Me(Insel->Mess[2]); Zeit += Dt; const APlayerController* C = GetWorld()->GetFirstPlayerController(); if (!C || !C->PlayerCameraManager) return; const FVector K = C->PlayerCameraManager->GetCameraLocation() * .01, Blick = C->PlayerCameraManager->GetCameraRotation().Vector();
	for (int32 I = Fliegt.Num() - 1; I >= 0; I--)
	{
		FGeschoss& G = Fliegt[I]; const FVector Alt = G.Netz->GetComponentLocation() * .01; G.T += Dt / G.Dauer; const FVector P = FMath::Lerp(G.A, G.B, FMath::Min(1.f, G.T)) + FVector(0, 0, FMath::Sin(FMath::Min(1.f, G.T) * PI) * G.Bogen), V = P - Alt; G.Netz->SetWorldLocation(P * 100); if (V.SizeSquared() > 1e-6) G.Netz->SetWorldRotation(G.Art == EGeschoss::Pfeil || G.Art == EGeschoss::Bolzen ? V.ToOrientationQuat() * FQuat(FVector::UpVector, HALF_PI) : FRotator(G.T * 400, G.T * 240, 0).Quaternion()); // die Spitze zeigt im Modell nach -Y
		const bool bFeuer = G.Art == EGeschoss::Feuerkugel || G.Art >= EGeschoss::Feuerball; if (bFeuer) { const float Gr = G.Art == EGeschoss::Meteor ? 7 : G.Art == EGeschoss::Feuerball ? 2.6f : G.Art == EGeschoss::Stern ? 1.6f : .6f; for (int32 J = 0; J < (Gr > 2 ? 3 : 1); J++) Wirf(ETeil::Feuer, FMath::Lerp(Alt, P, FMath::FRand()) + Kugel(Gr * .2f), Kugel(1), FLinearColor(1, .8f, .6f, .9f), Gr * Zu(.7f, 1.3f), .55f); Glut(P, Gr > 2 ? 4 : 1, Glutrot, Gr * .3f, 1, .07f * Gr, 1); if (Gr > 2) Rauch(Alt, 1, FLinearColor(.06f, .05f, .045f, .5f), Gr * .2f, .5f, Gr * .8f, 4); if (FMath::FRand() < .3f) Blinke(P, Glutrot, Gr * 22, Gr * 22, .18f); }
		if (G.T < 1) continue; if (G.Art == EGeschoss::Fels) { Staub(G.B, 12, 1.5f); Ruettle(.25f, G.B); if (Ton) Ton->Spiele(TEXT("dumpf"), G.B, .8f); } else if (G.Art == EGeschoss::Feuerkugel) Glut(G.B, 18, Glutrot, .3f, 3, .1f, .7f); else if (G.Art == EGeschoss::Stern) Glut(G.B, 24, Glutrot, .5f, 6, .14f, 1);
		G.Netz->SetVisibility(false); Lager.FindOrAdd(uint8(G.Art)).Add(G.Netz); Fliegt.RemoveAtSwap(I, EAllowShrinking::No);
	}
	for (FLicht& L : Lichter) if (L.Rest > 0) { L.Rest -= Dt; if (L.Rest <= 0) L.L->SetVisibility(false); else L.L->SetIntensity(L.Staerke * 3 * Insel->Leucht * L.Rest / L.Dauer); }
	for (FStrahl& S : Strahlen) if (S.Rest > 0) { S.Rest -= Dt; const float F = FMath::Min(1.f, (S.Dauer - S.Rest) * 2.5f) * FMath::Min(1.f, S.Rest / S.Dauer * 2); if (S.Rest <= 0) { S.L->SetVisibility(false); continue; } S.L->SetIntensity(F * 9000 * Insel->Leucht * 9); for (int32 I = 0; I < 2; I++) Wirf(ETeil::Funke, S.P + Scheibe(S.Breite * .25f) + FVector(0, 0, Zu(0, 70)), FVector(0, 0, 3), FLinearColor(S.C.R, S.C.G, S.C.B, .05f * F), S.Breite * 2.2f, .8f, 1.1f); }
	Laufend(Dt); Schirme(); Niederschlag(Dt, K, Blick); for (FSchar& S : Scharen) Zeichne(S, K, Blick, Dt);
	Bebt = FMath::Max(0.f, Bebt - Dt * (.4f + Bebt)); Beben = FVector(FMath::PerlinNoise1D(Zeit * 17), FMath::PerlinNoise1D(Zeit * 19 + 40), FMath::PerlinNoise1D(Zeit * 23 + 90)) * Bebt; Himmelblitz = FMath::Max(0.f, Himmelblitz - Dt * 3.2f);
}
