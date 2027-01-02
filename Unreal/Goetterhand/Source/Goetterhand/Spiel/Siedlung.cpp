#include "Siedlung.h"
#include "Bewuchs.h"
#include "Effekte.h"
#include "Form.h"
#include "Insel.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
/** Drehpunkte der beweglichen Teile in Metern (aus teile.json, hier schon in Unreal-Achsen). */
const FVector Muehle(0, -3.0, 6.9), Rad(3.1, .3, 1.65), KranzK(0, 0, 4.85), ArmK(0, .2, .5), KranzB(0, 0, 4.45), Korn(0, 0, .05);
/** Schornsteine: Gebäude und Ort des Rauchs über dem Boden. */
struct FSchlot { const char* Id; FVector P; float Menge; };
const FSchlot Schlote[] = {{"haus", FVector(1.6, .8, 4.6), .7f}, {"villa", FVector(2, .8, 7.0), .6f}, {"taverne", FVector(2.6, .6, 8.4), 1.f}, {"baeckerei", FVector(3.2, .8, 4.8), 1.4f}, {"schmiede", FVector(2.2, 1.2, 6.2), 2.2f}, {"insula", FVector(2, 1, 10.6), .8f}, {"raeucherhaus", FVector(3.2, 1.2, 6.5), 2.6f}, {"schmelze", FVector(-1.3, .7, 7.0), 3.4f}};
/** Feuerschalen und Fackeln: Art, Mitte der Flamme am Boden der Schale, Halbmesser, Spiegelung (1: links/rechts, 2: vier Ecken, 3: wie 2, auch gedreht). */
struct FSchale { const TCHAR* Art; FVector P; float R; int32 Spiegel; };
const FSchale Feuerschalen[] = {{TEXT("pyramide"), FVector(3.3, 2, 9.9), .26f, 3}, {TEXT("koloss"), FVector(4.6, 4.6, 3.45), .42f, 2}, {TEXT("tempel"), FVector(4.6, -7.9, 1.5), .36f, 1}, {TEXT("schrein_a"), FVector(1.2, -1.2, 1.2), .22f, 1}, {TEXT("turm_a"), FVector(1.3, -2.3, .3), .24f, 1}, {TEXT("orakel"), FVector(2.55, 2.55, 1.3), .2f, 2}, {TEXT("obelisk"), FVector(1.77, 1.77, 1.4), .18f, 2}};
}

ASiedlung::ASiedlung() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")); }
/** Wo echte Flammen brennen, wird der starre Flammenkegel des Modells zu Kohle. */
static void Loesche(UStaticMeshComponent* C, const FString& Name)
{
	if (!C->GetStaticMesh() || Name == TEXT("orakel") || Name == TEXT("obelisk")) return; bool bDa = false; for (const FSchale& S : Feuerschalen) bDa |= Name == S.Art; if (!bDa) return;
	const int32 K = C->GetStaticMesh()->GetStaticMaterials().IndexOfByPredicate([](const FStaticMaterial& M) { return M.MaterialSlotName == TEXT("glut"); }); if (K >= 0) C->SetMaterial(K, Form::Stoff(TEXT("MI_dunkel")));
}
UStaticMeshComponent* ASiedlung::Setze(const TCHAR* Name, const FTransform& T, bool bBaustelle) { UStaticMesh* M = Form::Bauteil(Name); if (!M) { UE_LOG(LogTemp, Warning, TEXT("Gebäude fehlt: %s"), Name); M = Form::Bauteil(TEXT("lager")); } UStaticMeshComponent* C = Form::Neu(this, RootComponent, M); Form::Kleide(*C, bBaustelle); C->SetWorldTransform(T); return C; }
void ASiedlung::Beginne(AInsel& I)
{
	Insel = &I; const Goetter::V2 S = I.Karte().start; const float H = I.Hoehe(S.x, S.z); UStaticMeshComponent* F = Setze(TEXT("lagerfeuer"), FTransform(AInsel::Ort(S.x, S.z, H + .02f))); F->SetCustomPrimitiveDataFloat(2, H - 3);
	Glut = NewObject<UPointLightComponent>(this); Glut->SetMobility(EComponentMobility::Movable); Glut->SetupAttachment(RootComponent); Glut->IntensityUnits = ELightUnits::Candelas; Glut->SetLightColor(FLinearColor(1, .47f, .15f)); Glut->SetAttenuationRadius(3800); Glut->SetSourceRadius(25); Glut->SetCastShadows(true); Glut->VolumetricScatteringIntensity = 2; Glut->RegisterComponent(); Glut->SetWorldLocation(AInsel::Ort(S.x, S.z, H + 1.3f));
	for (int32 K = 0; K < 30; K++) { UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->IntensityUnits = ELightUnits::Candelas; L->SetLightColor(FLinearColor(1, .58f, .24f)); L->SetAttenuationRadius(1500); L->SetSourceRadius(12); L->SetCastShadows(K < 6); L->SetVisibility(false); L->RegisterComponent(); Lampen.Add(L); }
	for (const Goetter::Bau* B : I.Spiel().bauten) NeuesHaus(*B);
}
void ASiedlung::Daten(UStaticMeshComponent* C, const Goetter::Bau& B, float Grund, float Hoehe) { C->SetCustomPrimitiveDataFloat(0, 0); C->SetCustomPrimitiveDataFloat(1, float(B.team)); C->SetCustomPrimitiveDataFloat(2, Grund); C->SetCustomPrimitiveDataFloat(3, B.fortschritt); C->SetCustomPrimitiveDataFloat(4, Hoehe); C->SetCustomPrimitiveDataFloat(5, 0); }
void ASiedlung::NeuesHaus(const Goetter::Bau& B)
{
	FHaus& H = Haeuser.Add(B.id); H.B = &B; const float G = Insel->Hoehe(B.p.x, B.p.z); FString Name = UTF8_TO_TCHAR(B.art->id.c_str()); const bool bFeind = B.team == 1; if (bFeind && (Name == TEXT("haus") || Name == TEXT("villa") || Name == TEXT("turm") || Name == TEXT("schrein"))) Name += TEXT("_a"); H.Art = FName(*Name);
	const FTransform T(Form::Blick(B.dreh), AInsel::Ort(B.p.x, B.p.z, G)); H.bBaustelle = !B.Fertig(); H.Netz = Setze(*Name, T, H.bBaustelle); const float Hoch = H.Netz->GetStaticMesh() ? float(H.Netz->GetStaticMesh()->GetBoundingBox().Max.Z) * .01f : 8; Daten(H.Netz, B, G, Hoch); H.Netz->ComponentTags.Add(TEXT("Haus"));
	if (H.bBaustelle) { const float M = FMath::Max(.5f, B.art->radius / 4.6f); H.Geruest = Setze(TEXT("geruest"), FTransform(Form::Blick(B.dreh), AInsel::Ort(B.p.x, B.p.z, G), FVector(M, M, FMath::Clamp(Hoch / 5, .6f, 2.4f)))); }
	const auto Teil = [&](const TCHAR* N, const FVector& P) { UStaticMeshComponent* C = Form::Neu(this, H.Netz, Form::Bauteil(N)); Form::Kleide(*C); C->SetRelativeLocation(P * 100); Daten(C, B, G, Hoch); C->SetVisibility(!H.bBaustelle); return C; };
	if (Name == TEXT("muehle")) H.Teil = Teil(TEXT("muehle__fluegel"), Muehle); else if (Name == TEXT("wassermuehle")) H.Teil = Teil(TEXT("wassermuehle__rad"), Rad); else if (Name == TEXT("farm")) H.Teil = Teil(TEXT("farm__korn"), Korn);
	else if (Name == TEXT("balliste")) H.Teil = Teil(TEXT("balliste__drehkranz"), KranzB); else if (Name == TEXT("katapult")) { H.Teil = Teil(TEXT("katapult__drehkranz"), KranzK); H.Arm = Form::Neu(this, H.Teil, Form::Bauteil(TEXT("katapult__arm"))); Form::Kleide(*H.Arm); H.Arm->SetRelativeLocation(ArmK * 100); Daten(H.Arm, B, G, Hoch); H.Arm->SetVisibility(!H.bBaustelle); }
	for (const FSchlot& S : Schlote) if (B.art->id == S.Id) { H.bSchlot = true; H.Schlot = T.TransformPosition(S.P * 100) * .01; H.Kamin = S.Menge; }
	for (const FSchale& S : Feuerschalen) if (Name == S.Art) for (int32 K = 0; K < (S.Spiegel == 3 ? 8 : S.Spiegel == 2 ? 4 : 2); K++) { const double X = S.P.X * (K & 1 ? -1 : 1), Y = S.P.Y * (K & 2 ? -1 : 1); H.Schalen.Add(T.TransformPosition(FVector(K & 4 ? Y : X, K & 4 ? X : Y, S.P.Z) * 100) * .01); H.Kamin = S.R; }
	if (!H.bBaustelle) Loesche(H.Netz, Name);
	if (Insel->Bewuchs) Insel->Bewuchs->Raeume(B.p.x, B.p.z, B.art->radius + .6f);
}
/** Ein brennendes Haus: Flammen schlagen aus Dach und Wänden, darüber steht schwarzer Rauch. */
void ASiedlung::Brennt(FHaus& H, float Dt, const FVector& P, double Weit)
{
	const Goetter::Bau& B = *H.B; AEffekte* E = Insel->Effekte; const float R = B.art->radius;
	if (B.feuer <= 0 || !E || Weit > 420) { if (H.Brandlicht) { H.Brandlicht->DestroyComponent(); H.Brandlicht = nullptr; Brandlichter--; } return; }
	const FBox K = H.Netz->GetStaticMesh()->GetBoundingBox(); const FVector M = K.GetCenter() * .01, A = K.GetExtent() * .01; const float Hoch = float(K.Max.Z) * .01f; const FQuat Q = H.Netz->GetComponentQuat(); const int32 N = FMath::Clamp(3 + int32(R * .8f), 4, 9);
	for (int32 I = 0; I < N; I++)
	{
		FRandomStream Z(B.id * 31 + I); const bool bWand = I % 3 == 0; const float U = Z.FRandRange(-.6f, .6f), V = bWand ? (Z.FRand() < .5f ? -.8f : .8f) : Z.FRandRange(-.5f, .5f), H0 = bWand ? .18f : .84f - .5f * FMath::Max(FMath::Abs(U), FMath::Abs(V));
		E->Flamme(P + Q.RotateVector(FVector(M.X + A.X * U, M.Y + A.Y * V, Hoch * H0)), bWand ? .5f : .65f + R * .05f, .6f + .35f * FMath::PerlinNoise1D(Zeit * .7f + I * 5), Dt);
	}
	if (FMath::FRand() < Dt * 5) E->Rauch(P + FVector(0, 0, Hoch * .85f), 1, FLinearColor(.030f, .027f, .025f, .5f), R * .35f, 3.2f, 1.1f + R * .3f, 7);
	if (!H.Brandlicht && Brandlichter < 8 && Weit < 260)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->IntensityUnits = ELightUnits::Candelas; L->SetLightColor(FLinearColor(1, .42f, .12f)); L->SetAttenuationRadius(4200); L->SetSourceRadius(80); L->SetCastShadows(false); L->VolumetricScatteringIntensity = 1.5f; L->RegisterComponent(); L->SetWorldLocation((P + FVector(0, 0, Hoch + 1.5f)) * 100); H.Brandlicht = L; Brandlichter++;
	}
	if (H.Brandlicht) H.Brandlicht->SetIntensity((60 + 22 * FMath::PerlinNoise1D(Zeit * 6 + B.id) + 12 * FMath::PerlinNoise1D(Zeit * 15)) * FMath::Lerp(14.f, 1.f, Insel->Spiel().Nacht()));
}
void ASiedlung::Zeige(FHaus& H, float Dt, const FVector& Kamera)
{
	const Goetter::Bau& B = *H.B; const FVector P = H.Netz->GetComponentLocation() * .01; const double Weit = FVector::Dist(P, Kamera); AEffekte* E = Insel->Effekte;
	if (H.bBaustelle)
	{
		H.Netz->SetCustomPrimitiveDataFloat(3, B.fortschritt * .98f); if (E && Weit < 120 && FMath::FRand() < Dt * .8f) E->Staub(P + FVector(FMath::FRandRange(-2.f, 2.f), FMath::FRandRange(-2.f, 2.f), .3), 1, B.art->radius * .7f, .8f);
		if (B.Fertig()) { H.bBaustelle = false; Form::Kleide(*H.Netz); Loesche(H.Netz, H.Art.ToString()); H.Netz->SetCustomPrimitiveDataFloat(3, 1); if (H.Geruest) { H.Geruest->DestroyComponent(); H.Geruest = nullptr; } for (UStaticMeshComponent* C : {H.Teil, H.Arm}) if (C) { C->SetVisibility(true); C->SetCustomPrimitiveDataFloat(3, 1); } if (E) { E->Staub(P, 26, B.art->radius, 1.8f); E->Glut(P + FVector(0, 0, 2), 40, FLinearColor(1, .75f, .35f, 1), B.art->radius * .7f, 3, .12f, 1.8f); } }
	}
	// Brandspuren wachsen, solange es brennt, und bleiben bei Schäden sichtbar
	const float Brand = B.feuer > 0 ? .55f + .35f * (1 - B.leben / B.art->leben) : B.leben < B.art->leben * .6f ? .4f * (1 - B.leben / B.art->leben) : 0; if (FMath::Abs(Brand - H.Brand) > .02f) { H.Brand = Brand; for (UStaticMeshComponent* C : {H.Netz, H.Teil, H.Arm}) if (C) C->SetCustomPrimitiveDataFloat(0, Brand); }
	Brennt(H, Dt, P, Weit);
	if (H.bBaustelle || Weit > 900) return;
	// Fenster und Türen: Abends geht in einem Haus nach dem anderen das Licht an
	const float An = Insel->Spiel().Nacht() > .3f + float(B.id * 7 % 10) * .06f ? 1 : 0; if (H.Licht != An) { H.Licht = FMath::FInterpConstantTo(H.Licht, An, Dt, .7f); H.Netz->SetCustomPrimitiveDataFloat(5, H.Licht); }
	if (E && Weit < 300) for (const FVector& S : H.Schalen) E->Flamme(S, H.Kamin, Weit < 130 ? .8f : .45f, Dt); const float Wind = float(Insel->Wind.Z);
	if (H.Art == TEXT("muehle")) { H.Dreh = FMath::Fmod(H.Dreh + Dt * (12 + 75 * Wind), 360.f); H.Teil->SetRelativeRotation(FRotator(H.Dreh, 0, 0)); }
	else if (H.Art == TEXT("wassermuehle")) { H.Dreh = FMath::Fmod(H.Dreh + Dt * 26, 360.f); H.Teil->SetRelativeRotation(FRotator(0, 0, H.Dreh)); }
	else if (H.Art == TEXT("farm")) { const Goetter::Simulation& S = Insel->Spiel(); const float J = S.jahr * 4, Soll = J < 1 ? .25f + .55f * J : J < 2 ? .8f + .2f * (J - 1) : J < 3 ? 1 - .55f * FMath::Max(0.f, J - 2.5f) * 2 : .06f; H.Korn = FMath::FInterpTo(H.Korn, Soll, Dt, H.Korn == 0 ? 99.f : .4f); H.Teil->SetRelativeScale3D(FVector(1, 1, FMath::Max(.03f, H.Korn))); }
	else if (H.Art == TEXT("katapult") || H.Art == TEXT("balliste")) { H.Dreh = FMath::FixedTurn(H.Dreh, H.Ziel, Dt * 70); H.Teil->SetWorldRotation(Form::Blick(H.Dreh)); if (H.Arm) { H.Wurf = FMath::Max(0.f, H.Wurf - Dt * .8f); H.Arm->SetRelativeRotation(FRotator(0, 0, 78 * FMath::Square(H.Wurf))); } }
	if (H.bSchlot && E && Weit < 260) { const float Menge = H.Kamin * (.35f + .8f * Insel->Spiel().Nacht()) * 2.2f; if (FMath::FRand() < Dt * Menge) E->Rauch(H.Schlot, 1, FLinearColor(.34f, .33f, .32f, .22f), .12f, .9f, .9f, 6); }
}
void ASiedlung::Schoss(Goetter::V2 Von, Goetter::V2 Nach) { for (auto& P : Haeuser) if (P.Value.B->p.x == Von.x && P.Value.B->p.z == Von.z) { P.Value.Ziel = FMath::RadiansToDegrees(FMath::Atan2(Nach.x - Von.x, Nach.z - Von.z)); P.Value.Dreh = P.Value.Ziel; P.Value.Wurf = 1; } }
void ASiedlung::Zerstoert(const FVector& P, float R)
{
	UStaticMeshComponent* C = Setze(TEXT("truemmer"), FTransform(FRotator(0, FMath::FRandRange(0.f, 360.f), 0), P * 100, FVector(FMath::Max(.4f, R / 6.5f)))); C->SetCustomPrimitiveDataFloat(2, P.Z); C->SetCustomPrimitiveDataFloat(0, .3f); Reste.Add({C, 110, R});
	if (AEffekte* E = Insel->Effekte) { E->Staub(P + FVector(0, 0, 1), int32(18 + R * 7), R, 1.6f + R * .25f); E->Rauch(P + FVector(0, 0, 2), int32(R * 2.4f), FLinearColor(.30f, .26f, .21f, .55f), R * .7f, 2.6f, R * .5f, 5); E->Ruettle(.10f + R * .05f, P); }
}
/** Ressourcenorte: Fels mit Erz, uralte Bäume, Wild und Quellen. Die Fahne zeigt, wem sie gehören. */
void ASiedlung::ZeigeOrte(float Dt, const FVector& Kamera)
{
	const auto& Alle = Insel->Spiel().orte;
	while (Orte.Num() < int32(Alle.size()))
	{
		const Goetter::Ort& O = Alle[size_t(Orte.Num())]; FOrt& Z = Orte.AddDefaulted_GetRef(); Z.Hoch = Insel->Hoehe(O.p.x, O.p.z); FRandomStream R(O.id * 91 + 7); if (Insel->Bewuchs) Insel->Bewuchs->Raeume(O.p.x, O.p.z, 5.5f);
		const auto An = [&](UStaticMesh* M, float W, float D, float Gr, float Tief, UMaterialInterface* S = nullptr) { const float X = O.p.x + FMath::Sin(W) * D, Y = O.p.z + FMath::Cos(W) * D; UStaticMeshComponent* C = Form::Neu(this, RootComponent, M, S); if (!S) Form::KleideNatur(*C); C->SetWorldTransform(FTransform(FRotator(R.FRandRange(-9, 9), R.FRandRange(0, 360), R.FRandRange(-9, 9)), AInsel::Ort(X, Y, Insel->Hoehe(X, Y) - Tief), FVector(Gr))); C->SetCustomPrimitiveDataFloat(2, Z.Hoch - 4); return C; };
		if (O.art == Goetter::OrtArt::Erzader) { UStaticMesh* F = Form::Natur(TEXT("namaqualand_boulder_02"), TEXT("namaqualand_boulder_02")); UStaticMesh* K = Form::Natur(TEXT("namaqualand_boulder_05"), TEXT("namaqualand_boulder_05")); UMaterialInterface* Erz = Form::Stoff(TEXT("MI_bronze")); for (int32 I = 0; I < 6; I++) An(F, I * 1.05f, R.FRandRange(1.2f, 3.6f), R.FRandRange(1.4f, 2.8f), .4f); for (int32 I = 0; I < 16; I++) An(K, I * .9f, R.FRandRange(.6f, 4.6f), R.FRandRange(.18f, .5f), .05f, Erz); }
		else if (O.art == Goetter::OrtArt::UralterHain) { UStaticMesh* B = Form::Natur(TEXT("island_tree_02"), TEXT("island_tree_02")); for (int32 I = 0; I < 4; I++) { UStaticMeshComponent* C = An(B, I * 1.6f + .5f, 5.5f + I, R.FRandRange(3.0f, 4.0f), .5f); C->SetWorldRotation(FRotator(0, R.FRandRange(0, 360), 0)); } }
		else if (O.art == Goetter::OrtArt::HeiligeQuelle)
		{
			UStaticMesh* F = Form::Natur(TEXT("rock_moss_set_01"), TEXT("rock_moss_set_01_rock03")); for (int32 I = 0; I < 13; I++) An(F, I * .4833f, 2.5f, R.FRandRange(.35f, .7f), .25f); FNetzdaten D; const int32 M = D.Ecke(FVector3f::ZeroVector); for (int32 I = 0; I <= 40; I++) { const float W = I * PI / 20, Q = 235 + 18 * FMath::Sin(W * 3); D.Ecke(FVector3f(FMath::Cos(W) * Q, FMath::Sin(W) * Q, 0), FVector2f(I / 40.f, 1)); if (I) D.Drei(M, M + I + 1, M + I); } D.Glaette();
			UStaticMeshComponent* C = Form::Neu(this, RootComponent, Form::Netz(this, D, Form::Stoff(TEXT("MI_wasser"))), nullptr, false); C->SetWorldLocation(AInsel::Ort(O.p.x, O.p.z, Z.Hoch + .22f)); C->SetCustomPrimitiveDataFloat(2, Z.Hoch - 4); UStaticMeshComponent* S = Setze(TEXT("statue"), FTransform(FRotator(0, R.FRandRange(0, 360), 0), AInsel::Ort(O.p.x - 3.4f, O.p.z + 1.2f, Z.Hoch - .2f), FVector(.62f))); S->SetCustomPrimitiveDataFloat(2, Z.Hoch);
		}
		else { UStaticMesh* B = Form::Natur(TEXT("shrub_03"), TEXT("shrub_03_a")); for (int32 I = 0; I < 9; I++) An(B, I * .8f, R.FRandRange(3, 8), R.FRandRange(1.2f, 2.2f), .05f); }
		Z.Mast = Form::Neu(this, RootComponent, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")), Form::Stoff(TEXT("MI_holz"))); Z.Mast->SetWorldTransform(FTransform(FRotator::ZeroRotator, AInsel::Ort(O.p.x + 4.4f, O.p.z, Z.Hoch + 2.6f), FVector(.09, .09, 5.6))); Z.Mast->SetCustomPrimitiveDataFloat(2, Z.Hoch);
		FNetzdaten T; for (int32 J = 0; J <= 8; J++) for (int32 I = 0; I <= 12; I++) T.Ecke(FVector3f(-I * 13.f, 4 * FMath::Sin(I * .55f), -J * 11.f * (1 - .03f * I)), FVector2f(I / 12.f, J / 8.f)); for (int32 J = 0; J < 8; J++) for (int32 I = 0; I < 12; I++) { const int32 A = J * 13 + I; T.Drei(A, A + 1, A + 13); T.Drei(A + 1, A + 14, A + 13); T.Drei(A, A + 13, A + 1); T.Drei(A + 1, A + 13, A + 14); }
		T.Glaette(); for (FVector3f& N : T.N) N = FVector3f(0, 1, 0); Z.Tuch = Form::Neu(this, RootComponent, Form::Netz(this, T, Form::Stoff(TEXT("MI_fahne")))); Z.Tuch->SetWorldLocation(AInsel::Ort(O.p.x + 4.4f, O.p.z, Z.Hoch + 5.2f)); Z.Tuch->SetCustomPrimitiveDataFloat(2, Z.Hoch - 9);
	}
	for (int32 K = 0; K < Orte.Num(); K++)
	{
		const Goetter::Ort& O = Alle[size_t(K)]; FOrt& Z = Orte[K]; if (Z.Team != O.team) { Z.Team = O.team; Z.Tuch->SetVisibility(O.team >= 0); Z.Tuch->SetCustomPrimitiveDataFloat(1, float(FMath::Max(0, O.team))); }
		Z.Tuch->SetWorldRotation(FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(-Insel->Wind.Y, -Insel->Wind.X)) + 6 * FMath::Sin(Zeit * 1.3f + K), 0)); const FVector F = Z.Tuch->GetComponentLocation(); Z.Tuch->SetWorldLocation(FVector(F.X, F.Y, (Z.Hoch + 1.6f + 3.6f * FMath::Clamp(FMath::Abs(O.anspruch), 0.f, 1.f)) * 100));
		const int32 St = O.team == 0 ? O.stufe : 1; if (St != Z.Stufe) { Z.Stufe = St; if (Z.Posten) { Z.Posten->DestroyComponent(); Z.Posten = nullptr; } if (St > 1) { Z.Posten = Setze(St > 2 ? TEXT("ausguck") : TEXT("zelt"), FTransform(FRotator(0, 200, 0), AInsel::Ort(O.p.x + 6.5f, O.p.z - 4, Insel->Hoehe(O.p.x + 6.5f, O.p.z - 4)))); Z.Posten->SetCustomPrimitiveDataFloat(2, Z.Hoch); } }
		if (O.art == Goetter::OrtArt::HeiligeQuelle && Insel->Effekte && FVector::Dist(Kamera, FVector(O.p.z, O.p.x, Z.Hoch)) < 140 && FMath::FRand() < Dt * 7) Insel->Effekte->Glut(FVector(O.p.z, O.p.x, Z.Hoch + .4), 1, FLinearColor(.45f, .8f, 1, .8f), 2, .8f, .07f, 3);
	}
}
/** In der Dämmerung gehen in den Häusern rund um den Blick die Lichter an. */
void ASiedlung::Leuchte(const FVector& Kamera)
{
	const Goetter::Simulation& S = Insel->Spiel(); const float N = S.Nacht(); TArray<TPair<double, const FHaus*>> Nah; if (N > .15f) for (const auto& P : Haeuser) if (P.Value.B->Fertig() && P.Value.B->art->wohnen + P.Value.B->art->plaetze > 0 && P.Value.B->art->id != "farm") { const double D = FVector::Dist(P.Value.Netz->GetComponentLocation() * .01, Kamera); if (D < 320) Nah.Add({D, &P.Value}); }
	Nah.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; }); for (int32 K = 0; K < Lampen.Num(); K++) { const bool bAn = K < Nah.Num(); Lampen[K]->SetVisibility(bAn); if (!bAn) continue; const FHaus& H = *Nah[K].Value; const FVector Vor = H.Netz->GetComponentQuat().RotateVector(FVector(0, -1, 0)); Lampen[K]->SetWorldLocation(H.Netz->GetComponentLocation() + Vor * (H.B->art->radius * 78) + FVector(0, 0, 210)); Lampen[K]->SetIntensity(N * (26 + 6 * FMath::Sin(H.B->id * 3.f)) * 1.1f); }
}
void ASiedlung::Tick(float Dt)
{
	Super::Tick(Dt); const APlayerController* C = GetWorld()->GetFirstPlayerController(); if (!Insel || !C || !C->PlayerCameraManager) return; const AInsel::FMess Me(Insel->Mess[4]); Zeit += Dt; const FVector K = C->PlayerCameraManager->GetCameraLocation() * .01; const Goetter::Simulation& S = Insel->Spiel();
	// Zum Prüfen: -Brand hält jedes zweite Haus der Azteken am Brennen
	static const bool bBrand = FParse::Param(FCommandLine::Get(), TEXT("Brand")); if (bBrand) for (Goetter::Bau* B : Insel->Spiel().bauten) if (B->team == 1 && B->id % 2 == 0 && B->steht) { B->feuer = 5; B->leben = FMath::Max(B->leben, B->art->leben * .5f); }
	TSet<int32> Da; for (const Goetter::Bau* B : S.bauten) { if (!B->steht) continue; Da.Add(B->id); if (!Haeuser.Contains(B->id)) NeuesHaus(*B); }
	for (auto I = Haeuser.CreateIterator(); I; ++I) { FHaus& H = I.Value(); if (!Da.Contains(I.Key())) { if (H.Brand > .5f) Brandorte.Add({H.Netz->GetComponentLocation() * .01, 2.f}); if (H.Brandlicht) { H.Brandlicht->DestroyComponent(); Brandlichter--; } for (UStaticMeshComponent* T : {H.Arm, H.Teil, H.Geruest, H.Netz}) if (T) T->DestroyComponent(); I.RemoveCurrent(); continue; } Zeige(H, Dt, K); }
	ZeigeOrte(Dt, K); LampenZeit += Dt; if (LampenZeit > .5f) { LampenZeit = 0; Leuchte(K); }
	for (int32 I = Brandorte.Num() - 1; I >= 0; I--) { bool bWeg = (Brandorte[I].Value -= Dt) <= 0; for (FTruemmer& T : Reste) if (T.Rest > 100 && T.Heiss <= 0 && FVector::DistXY(T.C->GetComponentLocation() * .01, Brandorte[I].Key) < 1) { T.Heiss = 1; bWeg = true; } if (bWeg) Brandorte.RemoveAtSwap(I); }
	for (FTruemmer& T : Reste) if (T.Heiss > 0)
	{
		T.Heiss = FMath::Max(0.f, T.Heiss - Dt * (1 + 3 * S.regen) / 40); T.C->SetCustomPrimitiveDataFloat(0, .32f + .55f * T.Heiss); const FVector P = T.C->GetComponentLocation() * .01; if (!Insel->Effekte || FVector::Dist(P, K) > 300) continue;
		if (T.Heiss > .35f) for (int32 J = 0; J < 3; J++) { const float W = P.X + J * 2.1f; Insel->Effekte->Flamme(P + FVector(FMath::Cos(W), FMath::Sin(W), 0) * T.Radius * .4f + FVector(0, 0, .3f), .45f, T.Heiss * .8f, Dt); }
		if (FMath::FRand() < Dt * 2.5f * T.Heiss) Insel->Effekte->Rauch(P + FVector(0, 0, 1), 1, FLinearColor(.05f, .047f, .045f, .35f), T.Radius * .4f, 1.8f, 1 + T.Radius * .15f, 6);
	}
	for (int32 I = Reste.Num() - 1; I >= 0; I--) { Reste[I].Rest -= Dt; if (Reste[I].Rest < 12) Reste[I].C->AddWorldOffset(FVector(0, 0, -Dt * 12)); if (Reste[I].Rest <= 0) { Reste[I].C->DestroyComponent(); Reste.RemoveAtSwap(I); } }
	// Das Lagerfeuer in der Mitte des Dorfes
	const Goetter::V2 F = S.welt.start; const float H = Insel->Hoehe(F.x, F.z), R = 1 - .7f * S.regen; Glut->SetIntensity((38 + 9 * FMath::PerlinNoise1D(Zeit * 7) + 6 * FMath::PerlinNoise1D(Zeit * 17)) * R * FMath::Lerp(14.f, 1.f, S.Nacht())); if (Insel->Effekte && FVector::Dist(K, FVector(F.z, F.x, H)) < 500) Insel->Effekte->Flamme(FVector(F.z, F.x, H + .25), .62f, 1.1f * R, Dt);
}
