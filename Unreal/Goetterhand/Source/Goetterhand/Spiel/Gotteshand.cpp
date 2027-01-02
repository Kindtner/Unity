#include "Gotteshand.h"
#include "Ablage.h"
#include "Anzeige.h"
#include "Menue.h"
#include "Bewuchs.h"
#include "Effekte.h"
#include "Form.h"
#include "GoetterSpiel.h"
#include "Insel.h"
#include "Siedlung.h"
#include "Ton.h"
#include "Volk.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "TextureResource.h"

using namespace Goetter;
static V2 K2(const FVector& P) { return {float(P.Y), float(P.X)}; }
static FString Wort(const std::string& S) { return UTF8_TO_TCHAR(S.c_str()); }
static const TCHAR* Tierlaut(int32 Art) { static const TCHAR* const L[] = {TEXT("wolf"), TEXT("loewe"), TEXT("baer"), TEXT("hirsch"), TEXT("stier"), TEXT("eber"), TEXT("panther"), TEXT("drache")}; return L[FMath::Clamp(Art, 0, 7)]; }

AGotteshand::AGotteshand() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")); }
APlayerController* AGotteshand::PC() const { return GetWorld()->GetFirstPlayerController(); }
FVector AGotteshand::Grund(float X, float Z) const { return FVector(Z, X, FMath::Max(0.f, Insel->Hoehe(FMath::Clamp(X, -599.f, 599.f), FMath::Clamp(Z, -599.f, 599.f)))); }
void AGotteshand::Beginne(AInsel& I, AGottKamera& K)
{
	Insel = &I; Kamera = &K; AVolk* V = I.Volk;
	if (V && V->Mann)
	{
		HandStoff = DuplicateObject<UMaterialInstanceDynamic>(V->MannStoff, this); Hand = NewObject<USkeletalMeshComponent>(this); Hand->SetMobility(EComponentMobility::Movable); Hand->SetSkeletalMeshAsset(V->Mann); Hand->SetCollisionEnabled(ECollisionEnabled::NoCollision); Hand->SetupAttachment(RootComponent); Hand->SetBoundsScale(2); Hand->bAffectDynamicIndirectLighting = false; Hand->SetVisibleInRayTracing(false); Hand->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; Hand->RegisterComponent();
		Hand->SetAnimInstanceClass(UMenschAnim::StaticClass()); if (UMenschAnim* A = Cast<UMenschAnim>(Hand->GetAnimInstance())) { A->H.Bau = &V->BauMann; A->H.Tat = ETat::Hand; } for (int32 N = 0; N < Hand->GetNumMaterials(); N++) Hand->SetMaterial(N, HandStoff); Hand->SetCustomPrimitiveDataFloat(5, 5); Hand->SetCustomPrimitiveDataFloat(7, 0); HandStoff->SetScalarParameterValue(TEXT("Seite"), 1); Hand->SetVisibility(false);
	}
	Schein = NewObject<UPointLightComponent>(this); Schein->SetMobility(EComponentMobility::Movable); Schein->SetupAttachment(RootComponent); Schein->IntensityUnits = ELightUnits::Candelas; Schein->SetLightColor(FLinearColor(1, .74f, .42f)); Schein->SetCastShadows(false); Schein->SetIntensity(0); Schein->RegisterComponent();
	if (UMaterialInterface* W = Form::Stoff(TEXT("M_Vorschau"))) Schimmer = UMaterialInstanceDynamic::Create(W, this); Anzeige = MakeShared<FAnzeige>(*this); Anzeige->Baue(); Boden = Ort = Alt = Grund(I.Karte().start.x, I.Karte().start.z);
}
void AGotteshand::EndPlay(const EEndPlayReason::Type Warum) { if (Warum == EEndPlayReason::Quit && bLaeuft && !bFertig && Insel && Kamera) FSpielstand::Speichere(*Insel, *Kamera, 0); if (Anzeige) Anzeige->Weg(); Anzeige.Reset(); Super::EndPlay(Warum); }
bool AGotteshand::MausDrauf() const { return Anzeige && Anzeige->MausDrauf(); }
void AGotteshand::Melde(const FString& T, bool bRot) { if (Anzeige) Anzeige->Melde(T, bRot); }
void AGotteshand::Klang(const TCHAR* Name, float Laut) { if (Insel->Ton) Insel->Ton->Sage(Name, Laut); }
void AGotteshand::Los(float Schwere) { Insel->Spiel().schwere = Schwere; bLaeuft = Insel->bLaeuft = true; Kamera->Los(); Klang(TEXT("glocke")); if (Anzeige) Anzeige->Los(); }
void AGotteshand::Weiter() { bLaeuft = Insel->bLaeuft = true; if (Anzeige) Anzeige->Los(); Melde(FString::Printf(TEXT("Willkommen zurück. Tag %d"), Insel->Spiel().tagZahl), false); }
bool AGotteshand::Pause() const { return Anzeige && Anzeige->Menue && Anzeige->Menue->Offen(); }
void AGotteshand::Ruhe() { if (Gehalten || Ding) { Tempo = FVector::ZeroVector; Loslassen(); } Abbrechen(); bGedrueckt = bRahmen = false; Ringe.Reset(); LotKraft = 0; Unter = FZiel(); Hinweis.Empty(); if (Hand) Hand->SetVisibility(false); Schein->SetIntensity(0); Insel->Handring.W = 0; Insel->Volk->Handort = FVector(0, 0, 9999); PC()->bShowMouseCursor = true; }
void AGotteshand::Neustart() { UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this))); }

// ---------- Auswahl ----------
std::vector<Mensch*> AGotteshand::Auswahl() const { std::vector<Mensch*> A; for (Mensch* M : Insel->Spiel().leute) if (M->gewaehlt && M->Lebt() && M->team == 0) A.push_back(M); return A; }
void AGotteshand::KeineAuswahl() { for (Mensch* M : Insel->Spiel().leute) M->gewaehlt = false; WahlBau = nullptr; WahlOrt = nullptr; }
void AGotteshand::Heimgehen() { for (Mensch* M : Auswahl()) { M->posten.reset(); M->ort = nullptr; M->ziel = nullptr; M->feind = nullptr; } KeineAuswahl(); }
void AGotteshand::WaehleSoldaten() { KeineAuswahl(); int32 N = 0; for (Mensch* M : Insel->Spiel().leute) if (M->team == 0 && M->Lebt() && M->Soldat()) { M->gewaehlt = true; N++; } Melde(N ? FString::Printf(TEXT("%d Soldaten ausgewählt"), N) : TEXT("Noch keine Soldaten"), N == 0); }
void AGotteshand::Befehl(V2 P)
{
	const std::vector<Mensch*> A = Auswahl(); if (A.empty()) { Melde(TEXT("Erst Leute auswählen: Rahmen mit links ziehen"), false); return; } const FString S = Wort(Insel->Spiel().Befehl(A, P)); BefehlP = Grund(P.x, P.z); BefehlT = 1; if (!S.IsEmpty() && Anzeige) Anzeige->Schwebe(BefehlP + FVector(0, 0, 2), S, FLinearColor::White); Klang(TEXT("klick"));
}
void AGotteshand::Abbrechen() { Plan = nullptr; Wunder = nullptr; if (Vorschau) Vorschau->DestroyComponent(); Vorschau = nullptr; }
void AGotteshand::WaehlePlan(const BauArt& A)
{
	Abbrechen(); KeineAuswahl(); if (!Insel->Spiel().Erlaubt(A)) { const int32 N = Simulation::ForschungNr(A.forschung.c_str()); Melde(TEXT("Erst erforschen: ") + (N >= 0 ? FString(UTF8_TO_TCHAR(Daten::Forschung()[size_t(N)].name)) : Wort(A.forschung)), true); return; } Plan = &A; UStaticMesh* M = Form::Bauteil(Wort(A.id)); if (!M) M = Form::Bauteil(TEXT("lager")); Vorschau = Form::Neu(this, RootComponent, M); Form::Kleide(*Vorschau); Vorschau->SetCustomPrimitiveDataFloat(3, 1); if (Schimmer) Vorschau->SetOverlayMaterial(Schimmer);
}
void AGotteshand::WaehleWunder(const WunderArt& W)
{
	Abbrechen(); Simulation& S = Insel->Spiel(); if (S.glaube < S.WunderKosten(W)) { Melde(TEXT("Nicht genug Glaube für ") + Wort(W.name), true); return; }
	if (W.radius <= 0) { const FString F = Wort(S.Wirke(W.id, {float(Kamera->Mitte.X), float(Kamera->Mitte.Y)})); if (!F.IsEmpty()) Melde(F, true); else Zauber = 1; } else Wunder = &W;
}

// ---------- Was liegt unter der Maus? ----------
Mensch* AGotteshand::MenschBei(const FVector& A, const FVector& D, float Max) const
{
	Mensch* B = nullptr; for (Mensch* M : Insel->Spiel().leute) { if (!M->Lebt() || M->tun == Tun::Gehalten || M->drin) continue; const FVector P(M->p.z, M->p.x, (M->tun == Tun::Flug ? M->hoehe : Insel->Hoehe(M->p.x, M->p.z)) + 1); const float T = float(FVector::DotProduct(P - A, D)); if (T < 0) continue; if (FVector::Dist(A + D * T, P) < 1.0f + T * .011f && T < Max + 6) { Max = T; B = M; } } return B;
}
int32 AGotteshand::BaumBei(const FVector& A, const FVector& D, float Max) const
{
	int32 B = -1; float Bt = Max + 8; const auto& L = Insel->Karte().baeume; for (size_t I = 0; I < L.size(); I++) { const Baum& T = L[I]; if (!T.lebt) continue; const FVector F(T.p.z, T.p.x, T.h); const float S = float(FVector::DotProduct(F + FVector(0, 0, 3.5) - A, D)); if (S < 0 || S > Bt) continue; const FVector P = A + D * S; const double Dh = P.Z - T.h, Dw = FVector::Dist2D(P, F); if (Dh > -.5 && Dh < 9 * T.groesse && Dw < (Dh < 2.5 ? 1.1 : 2.1) * T.groesse) { Bt = S; B = int32(I); } } return B;
}
Bau* AGotteshand::BauBei(V2 P) const { for (Bau* B : Insel->Spiel().bauten) if (B->steht && Abstand(B->p, P) < B->art->radius) return B; return nullptr; }
/** Dieselbe Suche für Anzeige und Griff: Was leuchtet, wird auch gegriffen. */
AGotteshand::FZiel AGotteshand::Suche(const FVector& A, const FVector& D, float Weit) const
{
	FZiel Z; Simulation& S = Insel->Spiel(); const V2 Bp = K2(Boden); const auto AmStrahl = [&](const FVector& P) { return A + D * FVector::DotProduct(P - A, D); };
	if (Mensch* M = MenschBei(A, D, Weit); M && Weit < 260 && !(M->gewaehlt && PC()->IsInputKeyDown(EKeys::LeftShift)))
	{
		Z.Art = EZiel::Person; Z.M = M; Z.Fuss = FVector(M->p.z, M->p.x, Insel->Hoehe(M->p.x, M->p.z)); Z.Halt = AmStrahl(Z.Fuss + FVector(0, 0, 1)); Z.R = M->art == Kaempfer::Reiter ? 1.6f : .85f;
		Z.Name = Wort(M->name) + TEXT(", ") + (M->Soldat() ? Wort(S.Titel(*M)) : FString(UTF8_TO_TCHAR(Daten::RolleName[int(M->rolle)]))) + (M->team == 0 ? TEXT("") : TEXT(" (Feind)")); return Z;
	}
	if (!bTrifft) return Z;
	if (FVector::Dist2D(Boden, Insel->Volk->Wolf) < 1.5 + S.kreatur.groesse) { Z.Art = EZiel::Gefaehrte; Z.Fuss = Insel->Volk->Wolf; Z.Halt = AmStrahl(Z.Fuss + FVector(0, 0, 1.6 * S.kreatur.groesse)); Z.R = 1.2f + S.kreatur.groesse; Z.Name = FString(UTF8_TO_TCHAR(Daten::Tier(S.kreatur.art).name)) + TEXT(", ") + Wort(S.kreatur.tut) + TEXT(" (klicken zum Streicheln)"); return Z; }
	Z.B = BauBei(Bp); if (Weit < 200)
	{
		if (!Z.B) if (const int32 N = BaumBei(A, D, Weit); N >= 0) { const Baum& T = Insel->Karte().baeume[size_t(N)]; Z.Art = EZiel::Baum; Z.Nr = N; Z.Fuss = FVector(T.p.z, T.p.x, T.h); Z.Halt = AmStrahl(Z.Fuss + FVector(0, 0, 3.5)); Z.R = 1.5f * T.groesse; Z.Name = TEXT("Baum greifen"); return Z; }
		for (Goetter::Ort& O : S.orte) if ((O.art == OrtArt::Erzader || O.art == OrtArt::Wildgrund) && O.brocken >= 1 && Abstand(O.p, Bp) < 5.5f) { Z.Art = EZiel::Brocken; Z.O = &O; Z.Fuss = Z.Halt = Boden; Z.R = 1.1f; Z.Name = FString(O.art == OrtArt::Erzader ? TEXT("Erz greifen") : TEXT("Nahrung greifen")) + FString::Printf(TEXT(" (noch %d)"), int32(O.brocken)); return Z; }
		if (const int32 N = Insel->Bewuchs->SteinBei(Bp.x, Bp.z, 2.2f); N >= 0) { const FVector2D P = Insel->Bewuchs->SteinOrt(N); Z.Art = EZiel::Stein; Z.Nr = N; Z.Fuss = Grund(float(P.X), float(P.Y)); Z.Halt = AmStrahl(Z.Fuss + FVector(0, 0, .3)); Z.R = 1; Z.Name = TEXT("Stein greifen"); return Z; }
	}
	if (Z.B) { Z.Art = EZiel::Haus; Z.Fuss = Grund(Z.B->p.x, Z.B->p.z); Z.Halt = Boden; Z.R = Z.B->art->radius; Z.Name = Wort(Z.B->art->name); return Z; }
	for (Goetter::Ort& O : S.orte) if (Abstand(O.p, Bp) < 7) { Z.Art = EZiel::Platz; Z.O = &O; Z.Fuss = Grund(O.p.x, O.p.z); Z.Halt = Boden; Z.R = 8; Z.Name = UTF8_TO_TCHAR(Daten::OrtName[int(O.art)]); if ((O.art == OrtArt::Erzader || O.art == OrtArt::Wildgrund) && O.brocken < 1) Z.Name += TEXT(" (für die Hand gerade leer, wächst nach)"); return Z; }
	return Z;
}

// ---------- Maus ----------
void AGotteshand::Steuere(float Dt)
{
	APlayerController* C = PC(); FVector O, D; if (!C) return; if (!C->DeprojectMousePositionToWorld(O, D)) { O = Kamera->GetActorLocation(); D = Kamera->GetActorForwardVector(); } const FVector A = O * .01; Simulation& S = Insel->Spiel(); FVector T; bTrifft = Insel->Strahl(A, D, T); if (bTrifft) Boden = T; const V2 Bp = K2(Boden); S.handPunkt = Bp; const bool bUI = MausDrauf(); const float Weit = float(FVector::Dist(Kamera->GetActorLocation() * .01, Boden)); Hinweis.Empty();
	const bool bLinks = C->WasInputKeyJustPressed(EKeys::LeftMouseButton) && !bUI, bHoch = C->WasInputKeyJustReleased(EKeys::LeftMouseButton); bool bRechts = C->WasInputKeyJustPressed(EKeys::RightMouseButton) && !bUI; const bool bEsc = C->WasInputKeyJustPressed(EKeys::Escape), bUm = C->IsInputKeyDown(EKeys::LeftShift); float MX = 0, MY = 0; C->GetMousePosition(MX, MY); const FVector2D Maus(MX, MY); Unter = FZiel(); if (!bUI && !Plan && !Wunder && !Gehalten && !Ding && !bGedrueckt) Unter = Suche(A, D, Weit);
	if (bEsc || (bRechts && (Plan || Wunder))) { if (Plan || Wunder) { Abbrechen(); bRechts = false; } else KeineAuswahl(); }
	if (Plan) Plane(bLinks, Dt);
	else if (Wunder)
	{
		Hinweis = Wort(Wunder->name) + TEXT(": Ziel anklicken, Rechtsklick bricht ab"); if (bLinks && bTrifft) { const FRotator R(0, Kamera->Dreh, 0); const FVector V = R.Vector(); const WunderArt* W = Wunder; const FString F = Wort(S.Wirke(W->id, Bp, {float(V.Y), float(V.X)})); if (!F.IsEmpty()) Melde(F, true); else { Zauber = 1; if (!bUm || S.glaube < S.WunderKosten(*W)) Abbrechen(); } }
	}
	else
	{
		if (bLinks) { RahmenA = RahmenB = Maus; Druecke(); } if (bGedrueckt) { RahmenB = Maus; if (FVector2D::Distance(RahmenA, Maus) > 9) bRahmen = true; }
		if (bHoch) { if (Gehalten || Ding) Loslassen(); else if (bRahmen) NimmRahmen(); else if (bGedrueckt) Klick(); bGedrueckt = bRahmen = false; }
		if (bRechts && bTrifft) Befehl(Bp);
		if (Unter.Art != EZiel::Nichts) Hinweis = Unter.Name;
		if (Gehalten || Ding)
		{
			const V2 U = K2(Ort); if (Ding) Hinweis = S.IstLager(U, DingWas) ? FString::Printf(TEXT("Loslassen: +14 %s"), UTF8_TO_TCHAR(Daten::VorratName[int(DingWas)])) : DingWas == Vorrat::Nahrung ? FString(TEXT("Zum Lagerfeuer, Lagerhaus oder Kornspeicher tragen")) : FString(TEXT("Am Lager loslassen gibt Vorrat, geworfen ist es eine Waffe"));
			else if (Gehalten->team == 0) { Hinweis = Wort(Gehalten->name) + TEXT(", ") + Wort(S.Titel(*Gehalten)); for (const Bau* B : S.bauten) if (B->team == 0 && B->steht && B->Fertig() && B->art->schule && Abstand(B->p, U) < B->art->radius + 3) { const int32 Sc = B->art->schule; if (!Gehalten->Soldat() && Sc == SchuleWeihe) break; if (Gehalten->schulen & Sc) { Hinweis += TEXT(": hat das schon gelernt"); break; } Mensch Neu = *Gehalten; Neu.schulen |= Sc; Hinweis = TEXT("Loslassen: ") + Wort(Gehalten->name) + TEXT(" wird ") + Wort(S.Titel(Neu)) + TEXT(" (") + Wort(S.Lehrgeld(*Gehalten, Sc).Text()) + TEXT(")"); break; } }
		}
	}
	Bewege(Dt, A, D, Weit, bUI); Zeichne();
}
void AGotteshand::Filmhand(float Dt) { const FVector A = Kamera->GetActorLocation() * .01, D = Kamera->GetActorForwardVector(); bTrifft = FilmWeit > 0; if (bTrifft) Boden = FilmZiel; Bewege(Dt, A, D, FMath::Max(10.f, FilmWeit), !bTrifft); Unter = FZiel(); LotKraft = 0; Ringe.Reset(); Insel->Handring.W = 0; Insel->Grenze = 0; }
void AGotteshand::FilmNimm(int32 Nr) { if (Nr < 0 || Ding) return; Baum& T = Insel->Karte().baeume[size_t(Nr)]; if (!T.lebt) return; T.lebt = false; T.nachwuchs = 300; Ding = Insel->Bewuchs->NimmBaum(Nr, this, RootComponent); DingWas = Vorrat::Holz; const FVector P(T.p.z, T.p.x, T.h); Insel->Ton->Spiele(TEXT("fall"), P, .9f); Insel->Effekte->Staub(P, 34, 1.4f, 1.6f); }
void AGotteshand::FilmWirf(const FVector& V) { if (!Ding) return; Tempo = V; Loslassen(); Insel->Ton->Spiele(TEXT("pfeil"), Ort, 1); }
void AGotteshand::Druecke()
{
	Simulation& S = Insel->Spiel(); const FZiel Z = Unter; Unter = FZiel(); switch (Z.Art)
	{
	case EZiel::Person: Gehalten = Z.M; S.Greife(*Z.M); Klang(TEXT("greif")); return;
	case EZiel::Gefaehrte: S.Streichle(); Insel->Ton->Spiele(Tierlaut(S.kreatur.art), Z.Fuss, .8f); Insel->Effekte->Glut(Z.Fuss + FVector(0, 0, 2.5), 12, FLinearColor(1, .5f, .6f, 1), 1, 2, .12f, 1.2f); return;
	case EZiel::Baum: { Baum& T = Insel->Karte().baeume[size_t(Z.Nr)]; T.lebt = false; T.nachwuchs = 300; Ding = Insel->Bewuchs->NimmBaum(Z.Nr, this, RootComponent); DingWas = Vorrat::Holz; Klang(TEXT("greif")); Insel->Effekte->Staub(Z.Fuss, 14, .8f); break; }
	case EZiel::Stein: Ding = Insel->Bewuchs->NimmStein(Z.Nr, this, RootComponent); DingWas = Vorrat::Stein; if (Ding) Klang(TEXT("greif")); break;
	case EZiel::Brocken: if (S.NimmBrocken(*Z.O)) { const bool bErz = Z.O->art == OrtArt::Erzader; Ding = Form::Neu(this, RootComponent, Form::Bauteil(bErz ? TEXT("erzbrocken") : TEXT("korb"))); Form::Kleide(*Ding); Ding->SetCustomPrimitiveDataFloat(2, -1000); Ding->SetCustomPrimitiveDataFloat(3, 1); if (!bErz) Ding->SetWorldScale3D(FVector(1.8)); Ding->SetWorldLocation(Z.Fuss * 100); DingWas = bErz ? Vorrat::Erz : Vorrat::Nahrung; Klang(TEXT("greif")); if (bErz) { Insel->Ton->Spiele(TEXT("klirr"), Z.Fuss, .6f); Insel->Effekte->Glut(Z.Fuss + FVector(0, 0, .5), 14, FLinearColor(1, .7f, .3f, 1), .5f, 2.5f, .08f, .6f); } Insel->Effekte->Staub(Z.Fuss, 10, .8f); } break;
	default: break;
	}
	if (!Ding) bGedrueckt = true;
}
void AGotteshand::Klick() { const V2 P = K2(Boden); Bau* B = BauBei(P); Goetter::Ort* O = nullptr; for (Goetter::Ort& Q : Insel->Spiel().orte) if (Abstand(Q.p, P) < 7) O = &Q; KeineAuswahl(); if (B) WahlBau = B; else WahlOrt = O; if (B || O) Klang(TEXT("klick")); }
void AGotteshand::NimmRahmen()
{
	const FVector2D A = FVector2D::Min(RahmenA, RahmenB), B = FVector2D::Max(RahmenA, RahmenB); APlayerController* C = PC(); if (!C->IsInputKeyDown(EKeys::LeftShift)) KeineAuswahl(); int32 N = 0;
	for (Mensch* M : Insel->Spiel().leute) { if (M->team != 0 || !M->Lebt() || M->drin) continue; FVector2D P; if (C->ProjectWorldLocationToScreen((Grund(M->p.x, M->p.z) + FVector(0, 0, 1)) * 100, P) && P.X > A.X && P.Y > A.Y && P.X < B.X && P.Y < B.Y) { M->gewaehlt = true; N++; } }
	if (N) { Klang(TEXT("klick")); Melde(FString::Printf(TEXT("%d ausgewählt. Rechtsklick gibt den Befehl."), N), false); }
}
void AGotteshand::Loslassen()
{
	FVector V = Tempo.GetClampedToMaxSize(42); if (V.Size() < 5) V = FVector::ZeroVector; const FVector P = Ort - FVector(0, 0, 1.6);
	if (Gehalten) { if (Gehalten->Lebt()) Insel->Spiel().Lasse(*Gehalten, K2(P), FMath::Max(float(P.Z), float(Grund(P.Y, P.X).Z) + .3f), float(V.Y), float(V.Z) + (V.IsZero() ? 0 : 4), float(V.X)); Gehalten = nullptr; }
	else if (Ding) { Wuerfe.Add({Ding, Ding->GetComponentLocation() * .01, V + (V.IsZero() ? FVector::ZeroVector : FVector(0, 0, 5)), FMath::VRand() * V.Size() * 9, DingWas}); Ding = nullptr; }
}
void AGotteshand::Fliegen(float Dt)
{
	for (int32 I = Wuerfe.Num() - 1; I >= 0; I--)
	{
		FWurf& W = Wuerfe[I]; W.T += Dt; W.V.Z -= 19 * Dt; W.P += W.V * Dt; W.C->SetWorldLocation(W.P * 100); W.C->AddWorldRotation(FRotator(W.Achse.X * Dt, W.Achse.Y * Dt, W.Achse.Z * Dt)); const FVector B = Grund(W.P.Y, W.P.X); if (W.P.Z > B.Z && W.T < 9) continue;
		const float Wucht = float(W.V.Size()); if (FMath::Abs(W.P.X) < 595 && FMath::Abs(W.P.Y) < 595) Insel->Spiel().Aufschlag(W.Was, K2(W.P), Wucht); Insel->Ton->Spiele(TEXT("dumpf"), B, FMath::Clamp(Wucht / 20, .2f, 1.f)); if (Insel->Hoehe(W.P.Y, W.P.X) < .2f) { Insel->Effekte->Spritzer(B, 40, 6); Insel->Ton->Spiele(TEXT("platsch"), B, .8f); } else Insel->Effekte->Staub(B, 16, 1.4f, 1.6f); if (Wucht > 14) Insel->Effekte->Ruettle(Wucht * .018f, B); W.C->DestroyComponent(); Wuerfe.RemoveAt(I);
	}
}
void AGotteshand::Plane(bool bLinks, float Dt)
{
	APlayerController* C = PC(); Simulation& S = Insel->Spiel(); const V2 Bp = K2(Boden); if (C->IsInputKeyDown(EKeys::R)) PlanDreh += 110 * Dt; if (C->WasInputKeyJustPressed(EKeys::T)) PlanDreh = FMath::RoundToFloat(PlanDreh / 45) * 45 + 45;
	const FString F = bTrifft ? Wort(S.BauHindernis(*Plan, Bp)) : TEXT("Kein Boden"); Vorschau->SetVisibility(bTrifft && !MausDrauf()); Vorschau->SetWorldLocationAndRotation((Boden + FVector(0, 0, .05)) * 100, Form::Blick(PlanDreh)); Vorschau->SetCustomPrimitiveDataFloat(2, float(Boden.Z)); if (Schimmer) Schimmer->SetScalarParameterValue(TEXT("Gut"), F.IsEmpty() ? 1 : 0); Hinweis = F.IsEmpty() ? Wort(Plan->name) + TEXT(": klicken zum Bauen, R dreht") : F;
	if (!bLinks) return; if (!F.IsEmpty()) { Melde(F, true); return; } S.Baue(Plan->id, Bp, PlanDreh); Insel->Ton->Spiele(TEXT("dumpf"), Boden, .7f); Insel->Effekte->Staub(Boden, 18, Plan->radius * .7f, 1.5f); if (!C->IsInputKeyDown(EKeys::LeftShift) && Plan->id != "mauer" && Plan->id != "tor") Abbrechen();
}
/** Führt das Handmodell. Es ist eine echte Hand, auf Göttergröße gebracht. */
void AGotteshand::Bewege(float Dt, const FVector& A, const FVector& D, float Weit, bool bUI)
{
	const bool bHat = Gehalten || Ding, bZauber = Wunder || Zauber > 0; const float Gr = FMath::Clamp(Weit * .021f, .35f, 4.2f); HandGr = Gr; const bool bFasst = Unter.Art == EZiel::Person || Unter.Art == EZiel::Baum || Unter.Art == EZiel::Gefaehrte; const FVector Ziel = bFasst ? Unter.Halt + FVector(0, 0, .5 * Gr) : bTrifft ? Boden + FVector(0, 0, bHat ? 4.2 + Gr * 1.6 : 1.5 * Gr + .5) : A + D * FMath::Min(Weit, 80.f); Ort = FMath::Lerp(Ort, Ziel, 1 - FMath::Exp(-20.0 * Dt)); if (Dt > 1e-4f) Tempo = FMath::Lerp(Tempo, (Ort - Alt) / Dt, 1 - FMath::Exp(-14.0 * Dt)); Alt = Ort; Zauber = FMath::Max(0.f, Zauber - Dt * .8f);
	Griff = FMath::FInterpConstantTo(Griff, bHat ? .62f : bGedrueckt ? .40f : bZauber ? .02f : .20f, Dt, 4.f); const bool bDa = !bUI && !Plan && Hand; PC()->bShowMouseCursor = !bDa; const FKoerperbau& K = Insel->Volk->BauMann;
	if (Hand)
	{
		Hand->SetVisibility(bDa); const FVector Wu = K.R(GHandR).GetLocation(), Mi = K.R(GMitteR).GetLocation(), Vor = (Mi - Wu).GetSafeNormal(), Fl = K.Handflaeche(true); const FQuat Ruhe = FRotationMatrix::MakeFromXZ(Vor, -Fl).ToQuat(); const FVector Seit = FRotator(0, -Kamera->Dreh, 0).RotateVector(Tempo);
		// Man soll stets auf den Handrücken sehen, nie von hinten ins Handgelenk
		const float Neig = FMath::Clamp(float(Kamera->GetActorRotation().Pitch) + 58, -12.f, 42.f); const FQuat Q = FRotator(0, Kamera->Dreh, 0).Quaternion() * FRotator(Neig + (bZauber ? 10 : 0) + FMath::Clamp(float(Seit.X) * -.5f, -16.f, 16.f), -24,FMath::Clamp(float(Seit.Y) * .6f, -20.f, 20.f)).Quaternion() * Ruhe.Inverse(); const float Gross = 15 * Gr; Hand->SetWorldTransform(FTransform(Q, Ort * 100 - Q.RotateVector((FMath::Lerp(Wu, Mi, .85) + Fl * 1.5) * Gross), FVector(Gross)));
		if (UMenschAnim* An = Cast<UMenschAnim>(Hand->GetAnimInstance())) { An->H.GriffR = Griff; An->H.Daumen = FMath::Clamp(Griff * 1.5f, .1f, 1.f); An->H.Zeit = GetWorld()->GetTimeSeconds(); } HandStoff->SetScalarParameterValue(TEXT("Glanz"), FMath::FInterpTo(HandStoff->K2_GetScalarParameterValue(TEXT("Glanz")), bZauber ? 1.f : 0.f, Dt, 6.f));
	}
	const float N = Insel->Spiel().Nacht(); Schein->SetWorldLocation(Ort * 100 + FVector(0, 0, 160 + 260 * Gr));Schein->SetAttenuationRadius(900 + 900 * Gr); Schein->SetIntensity(bDa ? (N * 9 + (bZauber ? 14 + Insel->Leucht * .05f : 0)) * FMath::Square(Gr + .4f) : 0); Insel->Volk->Handort = bLaeuft && bDa ? Ort : FVector(0, 0, 9999);
	if (Gehalten) { if (!Gehalten->Lebt()) Gehalten = nullptr; else { Gehalten->p = {float(FMath::Clamp(Ort.Y, -598., 598.)), float(FMath::Clamp(Ort.X, -598., 598.))}; Gehalten->hoehe = float(Ort.Z) - 1.8f - Gr * .7f; } }
	if (Ding) { const float H = DingWas == Vorrat::Holz ? 2.2f : .5f; Ding->SetWorldLocation((Ort - FVector(0, 0, H + Gr * .8)) * 100); const FRotator R = Ding->GetComponentRotation(); Ding->SetWorldRotation(FMath::RInterpTo(R, FRotator(FMath::Clamp(float(Tempo.X) * 1.3f, -35.f, 35.f), R.Yaw, FMath::Clamp(float(-Tempo.Y) * 1.3f, -35.f, 35.f)), Dt, 6)); if (DingWas == Vorrat::Holz && FMath::FRand() < Dt * 9) Insel->Effekte->Staub(Ding->GetComponentLocation() * .01, 1, .5f, .35f); }
	if (bZauber && FMath::FRand() < Dt * 50) { const bool bBoese = Wunder && Wunder->gesinnung < 0; Insel->Effekte->Glut(Ort, 1, bBoese ? FLinearColor(1, .30f, .10f, 1) : FLinearColor(1, .82f, .42f, 1), Gr * .8f, 1.2f, .07f * Gr, .9f); }
}
void AGotteshand::Zeichne()
{
	Ringe.Reset(); const Simulation& S = Insel->Spiel(); const FLinearColor Gold(1, .78f, .32f, .9f); Insel->Grenze = Plan ? 1.f : .03f; Insel->Handring.W = 0;
	if (Wunder) Insel->Handring = FVector4f(float(Boden.X), float(Boden.Y), Wunder->radius, 1); else if (Plan) { Insel->Handring = FVector4f(float(Boden.X), float(Boden.Y), Plan->radius, .6f); if (Plan->reichweite > 0) Ringe.Add({Boden, Plan->reichweite, FLinearColor(1, .42f, .25f, .6f), 1.5f}); }
	// Wo die Hand den Boden berührt: Ring im Gelände, Lot von der Hand herab und ein heller Ring um das, was sie fassen würde
	LotKraft = 0; if (!Plan && !Wunder && !MausDrauf() && (bTrifft || Gehalten || Ding || Unter.Art != EZiel::Nichts))
	{
		const bool bHat = Gehalten || Ding, bGreif = Unter.Art != EZiel::Nichts && Unter.Art != EZiel::Haus && Unter.Art != EZiel::Platz; const FVector P = bHat ? Grund(float(Ort.Y), float(Ort.X)) : bGreif ? Unter.Fuss : Boden; const bool bGut = bHat && Ding && S.IstLager(K2(P), DingWas); const FLinearColor Farbe = bGut ? FLinearColor(.45f, 1, .40f, .95f) : bGreif && Unter.M && Unter.M->team == 1 ? FLinearColor(1, .30f, .18f, .95f) : FLinearColor(1, .88f, .55f, .95f);
		const float R = bHat ? 1.1f + .35f * HandGr : bGreif ? Unter.R : .45f + .35f * HandGr; Insel->Handring = FVector4f(float(P.X), float(P.Y), R, bHat || bGreif ? .9f : .45f); LotA = bHat ? Ort - FVector(0, 0, 1.2) : Ort; LotB = P; LotKraft = bHat ? .9f : bGreif ? .8f : .35f; if (bHat || bGreif) { Ringe.Add({P, R, Farbe, 2.6f}); Ringe.Add({P, .16f, Farbe, 3.f}); }
	}
	if (BefehlT > 0) Ringe.Add({BefehlP, BefehlT * 2.5f, FLinearColor(1, .86f, .45f, BefehlT), 2.5f});
	if (WahlBau && !WahlBau->steht) WahlBau = nullptr; if (WahlBau) { const FVector P = Grund(WahlBau->p.x, WahlBau->p.z); Ringe.Add({P, WahlBau->art->radius, Gold, 2.f}); if (WahlBau->art->reichweite > 0) Ringe.Add({P, WahlBau->art->reichweite, FLinearColor(1, .5f, .3f, .5f), 1.5f}); }
	if (WahlOrt) Ringe.Add({Grund(WahlOrt->p.x, WahlOrt->p.z), 8, Gold, 2.f}); for (const Mensch* M : S.leute) if (M->gewaehlt && M->Lebt() && !M->drin) Ringe.Add({FVector(M->p.z, M->p.x, M->tun == Tun::Flug || M->tun == Tun::Gehalten ? M->hoehe : Grund(M->p.x, M->p.z).Z), M->art == Kaempfer::Reiter ? 1.5f : .75f, Gold, 1.8f});
}

// ---------- Ereignisse der Regeln ----------
void AGotteshand::Ereignisse()
{
	Simulation& S = Insel->Spiel(); AEffekte* E = Insel->Effekte; ATon* T = Insel->Ton; int32 Kampf = 0;
	while (!S.ereignisse.empty())
	{
		const Ereignis X = S.ereignisse.front(); S.ereignisse.pop_front(); const FVector A = Grund(X.a.x, X.a.z), B = Grund(X.b.x, X.b.z), Ah(A.X, A.Y, X.h); const FString Te = Wort(X.text);
		switch (X.was)
		{
		case Was::Meldung: case Was::Geburt: Melde(Te, false); break;
		case Was::Alarm: Melde(Te, true); T->Sage(TEXT("alarm"), .55f); T->Spannung = 1; break;
		case Was::Auftrag: case Was::Erobert: Melde(Te, false); T->Sage(TEXT("fertig"), .7f); if (X.was == Was::Erobert && X.a.Laenge() > 1) { E->Saeule(A, FLinearColor(.5f, .75f, 1, .6f), 8, 3); E->Glut(A + FVector(0, 0, 1), 80, FLinearColor(1, .85f, .45f, 1), 5, 7, .18f, 2); Insel->Volk->Jubel(A, 45, 9); } break;
		case Was::Fertig: Melde(Te, false); T->Sage(TEXT("fertig"), .45f); Insel->Volk->Jubel(A, 16, 4); break;
		case Was::Ertrag: if (Anzeige) Anzeige->Schwebe(A + FVector(0, 0, 2), Te, FLinearColor(1, .85f, .45f)); break;
		case Was::Treffer: Kampf++; T->Spiele(TEXT("klirr"), B, .4f); E->Glut(B + FVector(0, 0, 1.2), 4, FLinearColor(1, .75f, .4f, 1), .2f, 2, .05f, .35f); break;
		case Was::Pfeil: { Kampf++; const Bau* Q = BauBei(X.a); const bool bBolzen = Q && Q->Ist("balliste"); T->Spiele(TEXT("pfeil"), A, .4f); E->Schiesse(bBolzen ? EGeschoss::Bolzen : EGeschoss::Pfeil, Ah, B + FVector(0, 0, 1.2)); if (Q) Insel->Siedlung->Schoss(X.a, X.b); break; }
		case Was::Feuerkugel: Kampf++; T->Spiele(TEXT("pfeil"), A, .5f); E->Schiesse(EGeschoss::Feuerkugel, Ah, B + FVector(0, 0, 1.2)); break;
		case Was::Fels: if (X.text == "einschlag") E->Explosion(A, X.id == "meteor" ? 24 : 10); else { E->Schiesse(EGeschoss::Fels, Ah, B); Insel->Siedlung->Schoss(X.a, X.b); } break;
		case Was::Tod: Melde(Te, true); T->Spiele(TEXT("schrei"), A, .5f); E->Glut(A + FVector(0, 0, 1), 10, FLinearColor(.75f, .85f, 1, .8f), .3f, 3, .10f, 1.6f); break;
		case Was::Baumfall: T->Spiele(TEXT("fall"), A, .6f); E->Staub(A, 10, 1.3f); break;
		case Was::Zerstoert: { Melde(Te, true); float R = 5; for (const Bau* Q : S.bauten) if (Q->p.x == X.a.x && Q->p.z == X.a.z) R = Q->art->radius; Insel->Siedlung->Zerstoert(A, R); T->Spiele(TEXT("fall"), A, 1); break; }
		case Was::Wunder: E->Wunder(X.id, A); if (X.id != "blitz") { const WunderArt& W = Daten::FindeWunder(X.id); if (W.gesinnung > 0) Insel->Volk->Jubel(A, FMath::Max(25.f, W.radius * 1.5f), 6); } break;
		case Was::Aufstieg: { const int32 N = FMath::Clamp(FCString::Atoi(*Wort(X.id)), 1, 4); const FLinearColor C = N > 2 ? FLinearColor(1, .72f, .25f, .8f) : FLinearColor(.75f, .85f, 1, .6f); Melde(Te, false); T->Sage(N > 2 ? TEXT("glocke") : TEXT("fertig"), .4f + .1f * N); E->Saeule(A, C, 2.f + N, 1.6f + .5f * N); E->Glut(A + FVector(0, 0, 1), 20 * N, C, 1, 3.5f, .10f, 1.6f); if (N > 2) Insel->Volk->Jubel(A, 25, 5); break; }
		case Was::Forschung: Melde(Te, false); T->Sage(TEXT("glocke"), .55f); Insel->Volk->Jubel(A, 30, 5); E->Glut(A + FVector(0, 0, 2), 60, FLinearColor(1, .85f, .45f, 1), 3, 5, .14f, 2); break;
		case Was::Gabe: { const int32 N = FCString::Atoi(*Wort(X.id)); static const FLinearColor Cs[] = {{.7f, .8f, 1, 1}, {1, .75f, .3f, 1}, {.9f, .5f, .25f, 1}, {.45f, 1, .45f, 1}, {1, .4f, .25f, 1}, {.8f, .65f, .4f, 1}, {.5f, .35f, .9f, 1}, {1, .35f, .1f, 1}}; T->Spiele(Tierlaut(N), A, 1); E->Glut(A + FVector(0, 0, 1.5), 45, Cs[FMath::Clamp(N, 0, 7)], 2.5f, 4, .13f, 1.5f); if (N == 2 || N == 4 || N == 5) { E->Staub(A, 20, 3, 1.6f); E->Ruettle(.25f, A); } break; }
		case Was::Blitz: E->Blitz(A); break; default: break;
		}
	}
	T->Spannung = FMath::Clamp(T->Spannung + Kampf * .06f - GetWorld()->GetDeltaSeconds() * .05f, 0.f, 1.f);
}

/** Nimmt jedes Gebäude einmal auf; die Bilder erscheinen im Baufenster. */
void AGotteshand::Fotografiere(float Dt)
{
	const auto& L = Daten::Bauten(); if (BildNr > int32(L.size()) || (BildRuhe -= Dt) > 0) return; BildRuhe = .05f; constexpr int32 N = 256, M = 128; const FVector Platz(0, 0, 90000);
	if (!Fotograf)
	{
		// Farbe und Richtung getrennt aufnehmen und selbst beleuchten: so sieht jedes Bild gleich aus, auch nachts
		const auto Neu = [this](UTextureRenderTarget2D* F, ESceneCaptureSource Q) { F->RenderTargetFormat = RTF_RGBA16f; F->ClearColor = FLinearColor::Black; F->InitAutoFormat(N, N); F->UpdateResourceImmediate(true); USceneCaptureComponent2D* K = NewObject<USceneCaptureComponent2D>(this); K->SetupAttachment(RootComponent); K->TextureTarget = F; K->bCaptureEveryFrame = false; K->bCaptureOnMovement = false; K->CaptureSource = Q; K->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList; K->FOVAngle = 22; K->ShowFlags.SetAtmosphere(false); K->ShowFlags.SetFog(false); K->ShowFlags.SetCloud(false); K->RegisterComponent(); return K; };
		Film = NewObject<UTextureRenderTarget2D>(this); FilmN = NewObject<UTextureRenderTarget2D>(this); Fotograf = Neu(Film, ESceneCaptureSource::SCS_BaseColor); FotografN = Neu(FilmN, ESceneCaptureSource::SCS_Normal);
	}
	if (Muster)
	{
		TArray<FFloat16Color> P, Ri; FTextureRenderTargetResource* R = Film->GameThread_GetRenderTargetResource(); FTextureRenderTargetResource* RN = FilmN->GameThread_GetRenderTargetResource(); if (R && RN && R->ReadFloat16Pixels(P) && RN->ReadFloat16Pixels(Ri) && P.Num() == N * N && Ri.Num() == N * N)
		{
			TArray<FLinearColor> B; B.SetNum(M * M); TArray<float> Hell; for (int32 Y = 0; Y < M; Y++) for (int32 X = 0; X < M; X++) { FLinearColor C(0, 0, 0, 0); for (int32 K = 0; K < 4; K++) { const int32 Nr = (Y * 2 + K / 2) * N + X * 2 + K % 2; const FFloat16Color &Q = P[Nr], &W = Ri[Nr]; const FVector3f No(W.R.GetFloat(), W.G.GetFloat(), W.B.GetFloat()); const float La = No.Size(); if (La > .5f && La < 1.5f && Q.R.GetFloat() + Q.G.GetFloat() + Q.B.GetFloat() > 1e-4f) { const float Li = .32f + .22f * No.Z / La + 1.05f * FMath::Max(0.f, FVector3f::DotProduct(No / La, FVector3f(.75f, -.35f, .62f).GetSafeNormal())); FLinearColor F(Q.R.GetFloat(), Q.G.GetFloat(), Q.B.GetFloat(), 0); F *= Li; F.A = .25f; C += F; } } C.R *= .25f; C.G *= .25f; C.B *= .25f; if (C.A > .9f) Hell.Add(C.GetLuminance()); B[Y * M + X] = C; }
			if (Hell.Num() > 50) { Hell.Sort(); const float F = .30f /FMath::Max(1e-6f, Hell[Hell.Num() * 88 / 100]); TArray<FColor> Aus; Aus.SetNum(M * M); for (int32 K = 0; K < M * M; K++) { FLinearColor C = B[K]; const float De = C.A; if (De > 0) { C *= F / De; C.R = C.R * 1.25f / (C.R + .35f); C.G = C.G * 1.25f / (C.G + .35f); C.B = C.B * 1.25f / (C.B + .35f); } C.A = De; Aus[K] = C.GetClamped().ToFColor(true); } UTexture2D* T = UTexture2D::CreateTransient(M, M, PF_B8G8R8A8); T->SRGB = true; void* Z = T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE); FMemory::Memcpy(Z, Aus.GetData(), Aus.Num() * 4); T->GetPlatformData()->Mips[0].BulkData.Unlock(); T->UpdateResource(); Bilder.Add(FName(*Wort(L[size_t(BildNr)].id)), T); }
		}
		Muster->DestroyComponent(); Muster = nullptr; BildNr++; if (BildNr >= int32(L.size())) { BildNr = 999; Fotograf->DestroyComponent(); FotografN->DestroyComponent(); Fotograf = FotografN = nullptr; if (Anzeige) Anzeige->NeueBilder(); return; }
	}
	UStaticMesh* Me = Form::Bauteil(Wort(L[size_t(BildNr)].id)); if (!Me) { BildNr++; if (BildNr >= int32(L.size())) { BildNr = 999; if (Anzeige) Anzeige->NeueBilder(); } return; }
	Muster = Form::Neu(this, RootComponent, Me); Form::Kleide(*Muster); Muster->SetWorldLocation(Platz); Muster->SetCustomPrimitiveDataFloat(2, 896); Muster->SetCustomPrimitiveDataFloat(3, 1); const FBoxSphereBounds G = Muster->Bounds; const FVector Blick = FVector(.62, -1, .62).GetSafeNormal(); for (USceneCaptureComponent2D* K : {Fotograf.Get(), FotografN.Get()}) { K->SetWorldLocationAndRotation(G.Origin + Blick * G.SphereRadius * 4.9, (-Blick).Rotation()); K->ShowOnlyComponents.Reset(); K->ShowOnlyComponent(Muster); K->CaptureSceneDeferred(); } BildRuhe = .12f;
}

/** Nur mit -Selbsttest: baut alles, bildet aus, wirft und wirkt jedes Wunder, damit Fehler vor dem Spielen auffallen. */
void AGotteshand::Selbsttest(float Dt)
{
	Simulation& S = Insel->Spiel(); const V2 St = S.welt.start; S.glaube = 999; for (float& V : S.vorrat) V = 5000; S.wetterRest = 60; S.wissen = (1u << Daten::Forschung().size()) - 1;
	if (TestZeit < 0)
	{
		TestZeit = 0; int32 N = 0; for (const BauArt& A : Daten::Bauten()) { if (!A.baubar) continue; bool bDa = false; for (int32 K = 20; K < 2600 && !bDa; K++) { const float W = K * 2.39996f, R = 2.2f * FMath::Sqrt(float(K)); const V2 P{St.x + FMath::Cos(W) * R, St.z + FMath::Sin(W) * R}; if (S.BauHindernis(A, P, false).empty()) { if (Bau* B = S.Baue(A.id, P, FMath::RoundToFloat(W * 4) * 15)) { B->fortschritt = 1; B->leben = A.leben; N++; bDa = true; } } } if (!bDa) UE_LOG(LogTemp, Display, TEXT("SELBSTTEST kein Platz: %s"), *Wort(A.id)); } UE_LOG(LogTemp, Display, TEXT("SELBSTTEST %d Gebäude gesetzt"), N);
	}
	TestZeit += Dt; for (size_t I = 0; I < S.bauten.size(); I++) { Bau* B = S.bauten[I]; if (B->team || !B->steht || !B->Fertig()) continue; if (B->ausbildung > .2f) B->ausbildung = .2f; if (TestZeit < 8 && B->schlange.empty()) for (size_t K = 0; K < B->art->ausbildung.size(); K++) S.Ausbilden(*B, int(K)); }
	for (Mensch* M : S.leute) if (M->drin && M->zeit > .3f) M->zeit = .3f;
	const Stadt& Z = S.staedte.front(); if ((TestTakt -= Dt) > 0) return; TestTakt = 1.5f; if (TestZeit < 60) for (size_t I = 0; I < S.bauten.size(); I++) { Bau* B = S.bauten[I]; if (B->team == 0 && B->steht && B->Fertig() && B->art->schule) { if (TestZeit < 12) S.Rufe(*B, false); S.Rufe(*B, true); } } { int32 N[5] = {}; for (const Mensch* M : S.leute) if (M->team == 0 && M->Lebt()) N[FMath::CountBits64(uint64(M->schulen))]++; UE_LOG(LogTemp, Display, TEXT("SELBSTTEST Ausbildung: %d ohne, %d einfach, %d zweifach, %d dreifach, %d Meister"), N[0], N[1], N[2], N[3], N[4]); } const auto& Wu = Daten::Wunder(); const V2 Ziel = TestNr % 2 ? Z.p : V2{St.x + 22, St.z + 10};
	static uint64 Bilder0 = GFrameCounter; const double N0 = FMath::Max<double>(1, double(GFrameCounter - Bilder0)) / 1000; Bilder0 = GFrameCounter; const double* Q = Insel->Mess; UE_LOG(LogTemp, Display, TEXT("SELBSTTEST ms je Bild: Regeln %.1f Karte %.1f Effekte %.1f Volk %.1f Siedlung %.1f Bewuchs %.1f, Bilder %.0f"), Q[0] / N0, Q[1] / N0, Q[2] / N0, Q[3] / N0, Q[4] / N0, Q[5] / N0, N0 * 1000); for (double& V : Insel->Mess) V = 0;
	if (TestZeit > 9) { WaehleSoldaten(); const auto A = Auswahl(); UE_LOG(LogTemp, Display, TEXT("SELBSTTEST %.0f s, %d Soldaten, Volk %d, Stadt %.0f %%"), TestZeit, int32(A.size()), S.Volk(), Z.glaube); if (TestZeit > 60) S.Befehl(A, Z.p); const WunderArt& W = Wu[size_t(TestNr) % Wu.size()]; const FString F = Wort(S.Wirke(W.id, Ziel, {1, 0})); UE_LOG(LogTemp, Display, TEXT("SELBSTTEST Wunder %s %s"), *Wort(W.id), *F); TestNr++; }
	for (size_t I = 0; I < S.welt.baeume.size(); I += 97) { Baum& T = S.welt.baeume[(I + size_t(TestNr) * 13) % S.welt.baeume.size()]; if (T.lebt && !Ding && !Gehalten && Abstand(T.p, St) < 160) { T.lebt = false; T.nachwuchs = 300; Ding = Insel->Bewuchs->NimmBaum(int32(&T - S.welt.baeume.data()), this, RootComponent); DingWas = Vorrat::Holz; Tempo = FVector(15, 10, 8); if (Ding) Loslassen(); break; } }
	if (TestNr % 3 == 0) for (Mensch* M : S.leute) if (M->team == 0 && M->Lebt() && M->tun != Tun::Flug) { Gehalten = M; S.Greife(*M); Tempo = FVector(6, 9, 6); Loslassen(); break; }
}

void AGotteshand::Tick(float Dt)
{
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("Selbsttest")); if (bTest && bLaeuft && !bFertig && Insel && !Insel->bGeladen && !Pause()) Selbsttest(Dt);
	Super::Tick(Dt); if (!Insel || !PC()) return; Dt = FMath::Min(Dt, .1f); Fotografiere(Dt); Simulation& S = Insel->Spiel();
	const bool bVorher = Pause(); if (Anzeige && Anzeige->Menue) Anzeige->Menue->Tasten(*PC());
	if (bLaeuft && !bFertig)
	{
		if (Anzeige && !bVorher && !Pause()) Anzeige->Tasten(*PC()); if (!Pause()) { BefehlT -= Dt * 1.4f; if (Kamera->bFilm) Filmhand(Dt); else if (!bVorher) Steuere(Dt); Fliegen(Dt); } Ereignisse();
		// Prüfung mit -Selbsttest -Speichertest: nach 20 Sekunden speichern, laden und weiterspielen
		static bool bGeprueft = !FParse::Param(FCommandLine::Get(), TEXT("Speichertest")); if (!bGeprueft && TestZeit > 20) { bGeprueft = true; UE_LOG(LogTemp, Display, TEXT("SPEICHERTEST vorher: Volk %d, Leute %d, Bauten %d, Orte %d, Glaube %.1f, Zeit %.2f"), S.Volk(), int32(S.leute.size()), int32(S.bauten.size()), int32(S.orte.size()), S.glaube, S.zeit); const bool bGut = FSpielstand::Speichere(*Insel, *Kamera, 2); UE_LOG(LogTemp, Display, TEXT("SPEICHERTEST gespeichert: %d"), bGut ? 1 : 0); Anzeige->Menue->Lade(2); }
		if (S.gewonnen || S.verloren) { bFertig = true; if (Hand) Hand->SetVisibility(false); PC()->bShowMouseCursor = true; if (Anzeige) Anzeige->Ende(S.gewonnen); }
	}
	if (Anzeige) Anzeige->Lauf(Dt);
}
