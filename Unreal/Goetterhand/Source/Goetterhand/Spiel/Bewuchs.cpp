#include "Bewuchs.h"
#include "Insel.h"
#include "Async/ParallelFor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

namespace
{
constexpr float FeldBreite = 12, GrasWeite = 78;
struct FPflanzart { const TCHAR* Ordner; const TCHAR* Name; float Gross; };
// Laubbäume 0-4, Nadelbäume 5-8, der uralte Baum 9, tote Stämme 10
const FPflanzart Baumarten[] = {{TEXT("island_tree_01"), TEXT("island_tree_01"), 1.9f}, {TEXT("island_tree_02"), TEXT("island_tree_02"), 2.5f}, {TEXT("tree_small_02"), TEXT("tree_small_02"), 2.0f}, {TEXT("island_tree_01"), TEXT("island_tree_01"), 1.5f}, {TEXT("tree_small_02"), TEXT("tree_small_02"), 2.5f},
	{TEXT("fir_tree_01"), TEXT("fir_tree_01_a_LOD0"), .78f}, {TEXT("fir_tree_01"), TEXT("fir_tree_01_b_LOD0"), .95f}, {TEXT("fir_tree_01"), TEXT("fir_tree_01_c_LOD0"), .95f}, {TEXT("fir_sapling_medium"), TEXT("fir_sapling_medium_a_LOD0"), 1.2f}, {TEXT("island_tree_01"), TEXT("island_tree_01"), 3.8f}, {TEXT("dead_tree_trunk"), TEXT("dead_tree_trunk"), 2.2f}};
const FPflanzart Grasarten[] = {{TEXT("grass_medium_02"), TEXT("grass_medium_02_c"), 1.7f}, {TEXT("grass_medium_02"), TEXT("grass_medium_02_d"), 1.5f}, {TEXT("grass_medium_02"), TEXT("grass_medium_02_e"), 1.3f}, {TEXT("grass_medium_01"), TEXT("grass_medium_01_tall_a_LOD0"), 1.7f}, {TEXT("grass_medium_01"), TEXT("grass_medium_01_mid_a_LOD0"), 2.0f}, {TEXT("grass_medium_01"), TEXT("grass_medium_01_large_b_LOD0"), 1.9f},
	{TEXT("dandelion_01"), TEXT("dandelion_01_a_LOD0"), 1.3f}, {TEXT("celandine_01"), TEXT("celandine_01_c_LOD0"), 1.5f}, {TEXT("celandine_01"), TEXT("celandine_01_a_LOD0"), 1.4f}, {TEXT("grass_medium_01"), TEXT("grass_medium_01_small_a_LOD0"), 2.0f}};
constexpr int32 GrasSorten = UE_ARRAY_COUNT(Grasarten);
}

ABewuchs::ABewuchs() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")); }

UStaticMesh* ABewuchs::Lade(const TCHAR* Ordner, const TCHAR* Name) const
{
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Natur/%s/%s/StaticMeshes/%s.%s"), Ordner, Ordner, Name, Name)); if (!M) UE_LOG(LogTemp, Warning, TEXT("Bewuchs fehlt: %s"), Name); return M;
}
UInstancedStaticMeshComponent* ABewuchs::Neu(UStaticMesh* Mesh, float Sicht, bool bSchatten)
{
	if (!Mesh) return nullptr;
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(bSchatten);
	C->bAffectDistanceFieldLighting = bSchatten; C->SetWorldPositionOffsetDisableDistance(Sicht > 600 ? 14000 : 7000); if (Sicht < 2000) C->SetCullDistances(int32(Sicht * 80), int32(Sicht * 100));
	// Eigene Materialien mit Wind, Moos, Schnee und Jahreszeiten; sie heißen wie der Platz im Modell
	const TArray<FStaticMaterial>& S = Mesh->GetStaticMaterials(); for (int32 I = 0; I < S.Num(); I++) { const FString N = TEXT("MI_") + S[I].MaterialSlotName.ToString().ToLower(); if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Natur/Stoffe/%s.%s"), *N, *N))) C->SetMaterial(I, W); }
	C->SetupAttachment(RootComponent); C->RegisterComponent(); return C;
}
void ABewuchs::Beginne(AInsel& I) { Insel = &I; for (const FPflanzart& G : Grasarten) Graeser.Add(Lade(G.Ordner, G.Name)); PflanzeBaeume(); Streue(); }

FTransform ABewuchs::BaumLage(int32 I, float Stand) const
{
	const Goetter::Baum& B = Insel->Karte().baeume[size_t(I)]; const int32 Art = B.art == Goetter::BaumArt::Laub ? B.form % 5 : B.art == Goetter::BaumArt::Nadel ? 5 + B.form % 4 : B.art == Goetter::BaumArt::Alt ? 9 : 10;
	const float S = FMath::Max(.001f, Baumarten[Art].Gross * B.groesse * Stand); const FRandomStream Z(B.id * 7919 + 3); const float Schief = Art < 5 ? 5.f : Art == 10 ? 0.f : 1.8f;
	return FTransform(FRotator(Z.FRandRange(-Schief, Schief), B.dreh, Z.FRandRange(-Schief, Schief)), AInsel::Ort(B.p.x, B.p.z, Insel->Hoehe(B.p.x, B.p.z) - (Art == 10 ? -.15f : .12f * S)), FVector(S, S, S * Z.FRandRange(.9f, 1.15f)));
}
void ABewuchs::PflanzeBaeume()
{
	const auto& Alle = Insel->Karte().baeume; Baeume.SetNum(int32(Alle.size())); TMap<int32, TArray<int32>> JeArt;
	for (int32 I = 0; I < Baeume.Num(); I++) { const Goetter::Baum& B = Alle[size_t(I)]; JeArt.FindOrAdd(B.art == Goetter::BaumArt::Laub ? B.form % 5 : B.art == Goetter::BaumArt::Nadel ? 5 + B.form % 4 : B.art == Goetter::BaumArt::Alt ? 9 : 10).Add(I); }
	for (const auto& P : JeArt)
	{
		UInstancedStaticMeshComponent* C = Neu(Lade(Baumarten[P.Key].Ordner, Baumarten[P.Key].Name), 5000, true); if (!C) continue; TArray<FTransform> T; T.SetNum(P.Value.Num());
		ParallelFor(T.Num(), [&](int32 K) { const Goetter::Baum& B = Alle[size_t(P.Value[K])]; T[K] = BaumLage(P.Value[K], B.lebt ? 1 : 0); });
		C->AddInstances(T, false, true); for (int32 K = 0; K < T.Num(); K++) Baeume[P.Value[K]] = {C, K, Alle[size_t(P.Value[K])].lebt ? 1.f : 0.f};
	}
}
/** Gefällte Bäume verschwinden, nachwachsende werden langsam groß. Je Bild wird nur ein Teil geprüft. */
void ABewuchs::PflegeBaeume()
{
	const auto& Alle = Insel->Karte().baeume; if (Baeume.IsEmpty()) return;
	for (int32 K = 0; K < 800; K++)
	{
		const int32 I = BaumZeiger; BaumZeiger = (BaumZeiger + 1) % Baeume.Num(); FBaum& Z = Baeume[I]; if (!Z.Netz) continue; const Goetter::Baum& B = Alle[size_t(I)];
		const float Soll = B.lebt ? (B.nachwuchs > 0 ? FMath::Clamp(1 - B.nachwuchs, .12f, 1.f) : 1.f) : 0.f; if (FMath::Abs(Soll - Z.Stand) < .02f && (Soll > 0) == (Z.Stand > 0)) continue;
		Z.Stand = Soll; Z.Netz->UpdateInstanceTransform(Z.Nr, BaumLage(I, Soll), true, true, true);
	}
}

/** Büsche, Farne, Steine und Strandgut, einmal über die ganze Insel verteilt. Der Zufall ist fest, jede Partie sieht gleich aus. */
void ABewuchs::Streue()
{
	struct FGabe { const TCHAR* Ordner; const TCHAR* Name; float Sicht, Klein, Gross, Tief; bool bSchief; };
	static const FGabe G[] = {
		{TEXT("fern_02"), TEXT("fern_02_b"), 190, .9f, 1.7f, 0, false}, {TEXT("fern_02"), TEXT("fern_02_c"), 190, .9f, 1.7f, 0, false}, {TEXT("fern_02"), TEXT("fern_02_a"), 150, 1, 1.9f, 0, false},                                                        // 0-2 Farne
		{TEXT("shrub_02"), TEXT("shrub_02_a"), 420, .6f, 1.5f, .05f, false}, {TEXT("shrub_02"), TEXT("shrub_02_b"), 420, .6f, 1.5f, .05f, false}, {TEXT("shrub_02"), TEXT("shrub_02_c"), 420, .6f, 1.6f, .05f, false}, {TEXT("shrub_02"), TEXT("shrub_02_d"), 420, .6f, 1.5f, .05f, false}, // 3-6 Büsche
		{TEXT("pine_sapling_small"), TEXT("pine_sapling_small_a"), 300, .8f, 2.0f, .03f, false}, {TEXT("fir_sapling_medium"), TEXT("fir_sapling_medium_c_LOD0"), 900, .25f, .6f, .05f, false},                                                     // 7-8 junge Bäume
		{TEXT("tree_stump_01"), TEXT("tree_stump_01"), 300, .7f, 1.2f, .06f, true}, {TEXT("dead_tree_trunk"), TEXT("dead_tree_trunk"), 300, 1.0f, 2.2f, .03f, true}, {TEXT("dry_branches_medium_01"), TEXT("dry_branches_medium_01_a"), 110, .9f, 1.6f, .01f, true}, // 9-11 Totholz
		{TEXT("rock_moss_set_01"), TEXT("rock_moss_set_01_rock01"), 900, .35f, 1.2f, .25f, true}, {TEXT("rock_moss_set_01"), TEXT("rock_moss_set_01_rock03"), 900, .35f, 1.2f, .25f, true}, {TEXT("rock_moss_set_01"), TEXT("rock_moss_set_01_rock04"), 900, .35f, 1.3f, .3f, true}, {TEXT("rock_moss_set_02"), TEXT("rock_moss_set_02_rock10"), 500, .35f, 1.1f, .15f, true}, {TEXT("rock_moss_set_02"), TEXT("rock_moss_set_02_rock11"), 500, .35f, 1.1f, .2f, true}, // 12-16 Moosfelsen
		{TEXT("namaqualand_boulder_02"), TEXT("namaqualand_boulder_02"), 1400, .8f, 3.0f, .3f, true}, {TEXT("namaqualand_boulder_05"), TEXT("namaqualand_boulder_05"), 900, .8f, 3.2f, .2f, true},                                                  // 17-18 Brocken im Gebirge
		{TEXT("coast_rocks_05"), TEXT("coast_rocks_05"), 1400, .5f, 1.5f, .35f, true}, {TEXT("coast_land_rocks_02"), TEXT("coast_land_rocks_02"), 1400, .6f, 1.2f, .35f, true}, {TEXT("sand_rocks_small_01"), TEXT("sand_rocks_small_01"), 260, .6f, 1.1f, .08f, true}}; // 19-21 Küste
	constexpr int32 Arten = UE_ARRAY_COUNT(G); struct FFund { int32 Art; FTransform T; float X, Z; }; const Goetter::Welt& W = Insel->Karte(); constexpr float Schritt = 2.6f; const int32 N = int32(1160 / Schritt);
	TArray<TArray<FFund>> Zeilen; Zeilen.SetNum(N);
	ParallelFor(N, [&](int32 J)
	{
		FRandomStream R(J * 7727 + 91);
		for (int32 I = 0; I < N; I++)
		{
			const float X = -580 + (I + R.FRand()) * Schritt, Z = -580 + (J + R.FRand()) * Schritt, Q = R.FRand(), Q2 = R.FRand(), Dreh = R.FRandRange(0, 360), Gr = R.FRand(), Lage = R.FRandRange(-9, 9); const float H = W.H(X, Z); if (H < -3.5f) continue;
			const Goetter::V2 P{X, Z}; if (Goetter::Abstand(P, W.start) < 11) continue; const Goetter::Boden B = Insel->Art(X, Z); int32 A = -1; const float Busch = W.Fbm(X * .035f + 70, Z * .035f - 20, 3);
			if (H < -.25f) { if (Q < .006f) A = Q2 < .8f ? 19 : 20; }
			else if (H < 1.9f && B.ufer > .4f) { if (Q < .010f) A = 19; else if (Q < .013f) A = 20; else if (Q < .030f) A = 21; else if (Q < .036f) A = 10; else if (Q < .045f) A = 11; }
			else if (B.fels > .45f) { if (Q < .050f) A = Q2 < .45f ? 17 : Q2 < .8f ? 18 : 14; else if (Q < .065f) A = 7; }
			else if (B.acker > .5f) { if (Q < .012f) A = 16; }
			else if (B.wald > .35f) { if (Q < .42f * B.wald) A = Q2 < .45f ? 0 : Q2 < .85f ? 1 : 2; else if (Q < .47f) A = 3 + int32(Q2 * 3.99f); else if (Q < .49f) A = Q2 < .6f ? 7 : 8; else if (Q < .50f) A = 9; else if (Q < .512f) A = 10; else if (Q < .55f) A = 11; else if (Q < .575f) A = 12 + int32(Q2 * 4.99f); }
			else { if (Q < .035f + .30f * FMath::SmoothStep(.50f, .66f, Busch)) A = 3 + int32(Q2 * 3.99f); else if (Q > .992f) A = 12 + int32(Q2 * 4.99f); else if (Q > .985f) A = 7; }
			if (A < 0) continue; const float S = FMath::Lerp(G[A].Klein, G[A].Gross, Gr * Gr); const FVector Hang(-(W.H(X, Z + 1) - W.H(X, Z - 1)) * .5f, -(W.H(X + 1, Z) - W.H(X - 1, Z)) * .5f, 1);
			FQuat D = FRotator(G[A].bSchief ? Lage : Lage * .3f, Dreh, 0).Quaternion(); if (G[A].bSchief) D = FQuat::FindBetweenNormals(FVector::UpVector, Hang.GetSafeNormal()) * D;
			Zeilen[J].Add({A, FTransform(D, AInsel::Ort(X, Z, Insel->Hoehe(X, Z) - G[A].Tief * S), FVector(S)), X, Z});
		}
	});
	TArray<TArray<FTransform>> T; T.SetNum(Arten); TArray<TArray<FVector2f>> O; O.SetNum(Arten); for (const auto& Z : Zeilen) for (const FFund& F : Z) { T[F.Art].Add(F.T); O[F.Art].Add(FVector2f(F.X, F.Z)); }
	// Große Felsgruppen vor der Küste, an denen sich die Brandung bricht
	TArray<FTransform> Gross; FRandomStream R(4711); for (int32 V = 0; V < 4000 && Gross.Num() < 9; V++) { const float X = R.FRandRange(-560, 560), Z = R.FRandRange(-540, 540), H = W.H(X, Z); if (H > -3.2f || H < -6) continue; const FVector P = AInsel::Ort(X, Z, -2.2f); bool bNah = false; for (const FTransform& F : Gross) bNah |= FVector::Dist2D(F.GetLocation(), P) < 16000; if (!bNah) Gross.Add(FTransform(FRotator(0, R.FRandRange(0, 360), 0), P, FVector(R.FRandRange(.55f, 1.1f)) * FVector(1, 1, 1.5f))); }
	if (UInstancedStaticMeshComponent* C = Neu(Lade(TEXT("coast_rocks_01"), TEXT("coast_rocks_01")), 5000, true)) C->AddInstances(Gross, false, true);
	int32 Summe = 0; for (int32 A = 0; A < Arten; A++) if (UInstancedStaticMeshComponent* C = Neu(Lade(G[A].Ordner, G[A].Name), G[A].Sicht, true)) { C->AddInstances(T[A], false, true); for (int32 K = 0; K < T[A].Num(); K++) Kraut.Add({C, K, O[A][K].X, O[A][K].Y, A >= 12 && A <= 18}); Summe += T[A].Num(); }
	UE_LOG(LogTemp, Display, TEXT("Bewuchs: %d Baeume, %d Pflanzen und Steine"), Baeume.Num(), Summe);
}
void ABewuchs::Raeume(float X, float Z, float R)
{
	for (const FKraut& K : Kraut) if (FMath::Square(K.X - X) + FMath::Square(K.Z - Z) < R * R) { FTransform T; if (K.Netz->GetInstanceTransform(K.Nr, T, true) && T.GetScale3D().X > .01) { T.SetScale3D(FVector(.0001)); K.Netz->UpdateInstanceTransform(K.Nr, T, true, true, true); } }
	Erneuere(X, Z, R);
}
int32 ABewuchs::SteinBei(float X, float Z, float R) const
{
	int32 B = -1; float D = R * R; for (int32 K = 0; K < Kraut.Num(); K++) { const FKraut& S = Kraut[K]; if (!S.bStein) continue; const float E = FMath::Square(S.X - X) + FMath::Square(S.Z - Z); if (E < D) { D = E; B = K; } } return B;
}
static UStaticMeshComponent* Einzeln(AActor* Besitzer, USceneComponent* An, UInstancedStaticMeshComponent* Von, const FTransform& T)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Besitzer); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Von->GetStaticMesh()); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); for (int32 K = 0; K < Von->GetNumMaterials(); K++) C->SetMaterial(K, Von->GetMaterial(K)); C->SetupAttachment(An); C->RegisterComponent(); C->SetWorldTransform(T); return C;
}
UStaticMeshComponent* ABewuchs::NimmStein(int32 Nr, AActor* Besitzer, USceneComponent* An)
{
	FKraut& K = Kraut[Nr]; FTransform T; if (!K.Netz->GetInstanceTransform(K.Nr, T, true) || T.GetScale3D().X < .01) { K.bStein = false; return nullptr; } UStaticMeshComponent* C = Einzeln(Besitzer, An, K.Netz, T); K.bStein = false; T.SetScale3D(FVector(.0001)); K.Netz->UpdateInstanceTransform(K.Nr, T, true, true, true); return C;
}
UStaticMeshComponent* ABewuchs::NimmBaum(int32 Nr, AActor* Besitzer, USceneComponent* An)
{
	if (!Baeume.IsValidIndex(Nr) || !Baeume[Nr].Netz) return nullptr; FBaum& B = Baeume[Nr]; UStaticMeshComponent* C = Einzeln(Besitzer, An, B.Netz, BaumLage(Nr, FMath::Max(.1f, B.Stand))); B.Stand = 0; B.Netz->UpdateInstanceTransform(B.Nr, BaumLage(Nr, 0), true, true, true); return C;
}
void ABewuchs::Erneuere(float X, float Z, float R)
{
	for (FFeld& F : Felder) if (F.bNutzt && FMath::Abs((F.Ort.X + .5f) * FeldBreite - X) < R + FeldBreite * .5f && FMath::Abs((F.Ort.Y + .5f) * FeldBreite - Z) < R + FeldBreite * .5f) Saee(F);
}

/** Sät ein Feld: Grasbüschel in Horsten, dazwischen Blumen. Auf Wegen, unter Häusern und im Wald wächst wenig. */
void ABewuchs::Saee(FFeld& F)
{
	F.bNutzt = true; const float X0 = F.Ort.X * FeldBreite, Z0 = F.Ort.Y * FeldBreite; for (UInstancedStaticMeshComponent* C : F.Netze) if (C) C->ClearInstances();
	const Goetter::Welt& W = Insel->Karte(); const float Hm = W.H(X0 + FeldBreite / 2, Z0 + FeldBreite / 2); if (Hm < -.5f || Hm > 62) return;
	Goetter::Boden E[3][3]; for (int32 J = 0; J < 3; J++) for (int32 I = 0; I < 3; I++) E[J][I] = Insel->Art(X0 + I * FeldBreite / 2, Z0 + J * FeldBreite / 2);
	const auto Lies = [&](float U, float V, float Goetter::Boden::* M) { const int32 I = FMath::Min(1, int32(U * 2)), J = FMath::Min(1, int32(V * 2)); return FMath::BiLerp(E[J][I].*M, E[J][I + 1].*M, E[J + 1][I].*M, E[J + 1][I + 1].*M, U * 2 - I, V * 2 - J); };
	TArray<Goetter::Bau*, TInlineAllocator<8>> Nah; for (Goetter::Bau* B : Insel->Spiel().bauten) if (B->steht && FMath::Abs(B->p.x - X0 - FeldBreite / 2) < B->art->radius + FeldBreite && FMath::Abs(B->p.z - Z0 - FeldBreite / 2) < B->art->radius + FeldBreite) Nah.Add(B);
	constexpr int32 N = 2100; TArray<FTransform> T; T.SetNum(N); TArray<int8> Art; Art.Init(-1, N);
	ParallelFor(N, [&](int32 K)
	{
		FRandomStream R(HashCombineFast(GetTypeHash(F.Ort), uint32(K) * 2654435761u)); const float U = R.FRand(), V = R.FRand(), X = X0 + U * FeldBreite, Z = Z0 + V * FeldBreite;
		const float Fels = Lies(U, V, &Goetter::Boden::fels), Ufer = Lies(U, V, &Goetter::Boden::ufer), Wald = Lies(U, V, &Goetter::Boden::wald), Acker = Lies(U, V, &Goetter::Boden::acker);
		const float Horst = W.Fbm(X * .09f + 13, Z * .09f - 8, 3), Blume = W.Fbm(X * .05f - 60, Z * .05f + 33, 2); float Dicht = FMath::SmoothStep(.26f, .50f, Horst) * (1 - Ufer) * (1 - Fels * 1.1f) * (1 - .72f * Wald) * (1 - .93f * Acker) * (1 - Insel->Weg(X, Z)); if (R.FRand() > Dicht) return;
		for (const Goetter::Bau* B : Nah) if (Goetter::Abstand(B->p, Goetter::V2{X, Z}) < B->art->radius * .92f) return;
		const float Q = R.FRand(); const int32 A = Q < .035f * FMath::SmoothStep(.40f, .60f, Blume) * 4 ? 6 + int32(R.FRand() * 2.99f) : Horst > .50f ? (R.FRand() < .6f ? 2 : 1) : Horst > .42f ? (R.FRand() < .5f ? 0 : 3) : R.FRand() < .5f ? 5 : 4;
		const float S = Grasarten[A].Gross * R.FRandRange(.65f, 1.25f) * (1 - .35f * Acker), H = Insel->Hoehe(X, Z); const FVector Hang(-(Insel->Hoehe(X, Z + .3f) - H) / .3f, -(Insel->Hoehe(X + .3f, Z) - H) / .3f, 1);
		Art[K] = int8(A); T[K] = FTransform(FQuat::FindBetweenNormals(FVector::UpVector, FMath::Lerp(FVector::UpVector, Hang.GetSafeNormal(), .7)) * FQuat(FVector::UpVector, R.FRandRange(0, 2 * PI)), AInsel::Ort(X, Z, H - .015f), FVector(S, S, S * R.FRandRange(.85f, 1.3f)));
	});
	for (int32 A = 0; A < GrasSorten; A++)
	{
		TArray<FTransform> L; for (int32 K = 0; K < N; K++) if (Art[K] == A) L.Add(T[K]); if (L.IsEmpty()) continue; if (F.Netze.Num() < GrasSorten) F.Netze.SetNumZeroed(GrasSorten);
		if (!F.Netze[A]) { F.Netze[A] = Neu(Graeser[A], GrasWeite + 25, false); if (!F.Netze[A]) continue; F.Netze[A]->bCastContactShadow = true; } F.Netze[A]->AddInstances(L, false, true);
	}
}
/** Hält das Gras rund um den Blick dicht. Felder hinter dem Betrachter werden wiederverwendet. */
void ABewuchs::PflegeGras(float Dt)
{
	const APlayerController* C = GetWorld()->GetFirstPlayerController(); if (!C || !C->PlayerCameraManager) return; const FVector P = C->PlayerCameraManager->GetCameraLocation(), V = C->PlayerCameraManager->GetCameraRotation().Vector();
	const float X = P.Y * .01 + V.Y * 25, Z = P.X * .01 + V.X * 25, Hoch = P.Z * .01 - FMath::Max(0.f, Insel->Hoehe(X, Z)); if (Hoch > 110) return; const int32 N = FMath::CeilToInt(GrasWeite / FeldBreite), CX = FMath::FloorToInt(X / FeldBreite), CZ = FMath::FloorToInt(Z / FeldBreite);
	const auto Weit = [&](FIntPoint O) { return FMath::Sqrt(FMath::Square((O.X + .5f) * FeldBreite - X) + FMath::Square((O.Y + .5f) * FeldBreite - Z)); };
	TArray<FIntPoint> Fehlt; for (int32 J = -N; J <= N; J++) for (int32 I = -N; I <= N; I++) { const FIntPoint O(CX + I, CZ + J); if (Weit(O) < GrasWeite && !Feldnummer.Contains(O)) Fehlt.Add(O); } if (Fehlt.IsEmpty()) return;
	Fehlt.Sort([&](FIntPoint A, FIntPoint B) { return Weit(A) < Weit(B); }); TArray<int32> Frei; for (int32 K = 0; K < Felder.Num(); K++) if (!Felder[K].bNutzt || Weit(Felder[K].Ort) > GrasWeite + FeldBreite * 1.5f) Frei.Add(K);
	const double Start = FPlatformTime::Seconds(); for (const FIntPoint O : Fehlt)
	{
		int32 K; if (Frei.Num()) { K = Frei.Pop(EAllowShrinking::No); if (Felder[K].bNutzt) Feldnummer.Remove(Felder[K].Ort); } else K = Felder.AddDefaulted();
		Felder[K].Ort = O; Feldnummer.Add(O, K); Saee(Felder[K]); if (FPlatformTime::Seconds() - Start > .0025) break;
	}
}
void ABewuchs::Tick(float Dt) { Super::Tick(Dt); if (Insel) { const AInsel::FMess Me(Insel->Mess[5]); PflegeBaeume(); PflegeGras(Dt); } }
