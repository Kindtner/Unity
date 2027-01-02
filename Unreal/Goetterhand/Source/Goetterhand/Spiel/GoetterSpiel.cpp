#include "GoetterSpiel.h"
#include "Ablage.h"
#include "Effekte.h"
#include "Film.h"
#include "GameFramework/PlayerInput.h"
#include "Gotteshand.h"
#include "Insel.h"
#include "Camera/CameraComponent.h"
#include "EngineGlobals.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

AGoetterSpiel::AGoetterSpiel() { DefaultPawnClass = AGottKamera::StaticClass(); }
void AGoetterSpiel::StartPlay() { GetWorld()->SpawnActor<AInsel>(); Super::StartPlay(); }

AGottKamera::AGottKamera() { PrimaryActorTick.bCanEverTick = true; Kamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera")); RootComponent = Kamera; Kamera->SetFieldOfView(52); }
void AGottKamera::BeginPlay()
{
	GAreScreenMessagesEnabled = false; // keine gelben Entwicklerhinweise im Bild
	Super::BeginPlay(); for (TActorIterator<AInsel> I(GetWorld()); I; ++I) Insel = *I;
	if (APlayerController* C = Cast<APlayerController>(GetController())) { C->bShowMouseCursor = true; FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); C->SetInputMode(M); }
	if (Insel) { const Goetter::V2 S = Insel->Karte().start; Mitte = MitteZiel = FVector2D(S.x, S.z); }
	// Bilder zum Prüfen: -Ansicht=x,z,weite,grad,neigung (mehrere mit + getrennt), dazu -Bild=name für Dateien in Saved/Bilder
	FString A; if (FParse::Value(FCommandLine::Get(), TEXT("Ansicht="), A, false)) { A.ParseIntoArray(Ansichten, TEXT("+")); if (Ansichten.Num()) Richte(Ansichten[0]); }
	FParse::Value(FCommandLine::Get(), TEXT("Bild="), BildName); FParse::Value(FCommandLine::Get(), TEXT("Ruhe="), BildRuhe); BildZeit = -12;
	if (const APlayerController* C = Cast<APlayerController>(GetController())) if (C->PlayerInput) C->PlayerInput->DebugExecBindings.Empty(); // F1 bis F9 gehören dem Spiel, nicht den Entwicklerhilfen
	if (Insel && Insel->bGeladen) FSpielstand::Hole(*this);
	bFilm = FParse::Param(FCommandLine::Get(), TEXT("Film"));
	if (Insel) { Stelle(10); Hand = GetWorld()->SpawnActor<AGotteshand>(); Hand->Beginne(*Insel, *this); if (bFilm) { Hand->Los(1); GetWorld()->SpawnActor<AFilm>()->Beginne(*Insel, *this, *Hand); } else if (Insel->bGeladen) Hand->Weiter(); else if (Ansichten.Num() && !FParse::Param(FCommandLine::Get(), TEXT("Start"))) Hand->Los(1); }
}
void AGottKamera::Stand(FArchive& A) { A << MitteZiel << WeiteZiel << DrehZiel << KippZusatz; if (A.IsLoading()) { Mitte = MitteZiel; Weite = WeiteZiel; Dreh = DrehZiel; } }
void AGottKamera::Richte(const FString& A) { TArray<FString> T; A.ParseIntoArray(T, TEXT(",")); if (T.Num() == 5) Zeige(FCString::Atof(*T[0]), FCString::Atof(*T[1]), FCString::Atof(*T[2]), FCString::Atof(*T[3]), FCString::Atof(*T[4])); }
void AGottKamera::Zeige(float X, float Z, float W, float Grad, float Neigen) { Mitte = MitteZiel = FVector2D(X, Z); Weite = WeiteZiel = W; Dreh = DrehZiel = Grad; Kipp = Neigen; bFest = true; }
void AGottKamera::Filme(const FVector& Von, const FVector& Nach, float Winkel, float Schaerfe, float Blende)
{
	const FRotator R = (Nach - Von).Rotation(); SetActorLocationAndRotation((Von + (Insel->Effekte ? Insel->Effekte->Beben : FVector::ZeroVector)) * 100, R); if (AController* C = GetController()) C->SetControlRotation(R); Kamera->SetFieldOfView(Winkel); Dreh = DrehZiel = float(R.Yaw); Mitte = MitteZiel = FVector2D(Nach.Y, Nach.X);
	FPostProcessSettings& P = Kamera->PostProcessSettings; P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldSensorWidth = Schaerfe > 0; P.DepthOfFieldFocalDistance = Schaerfe * 100; P.DepthOfFieldFstop = Blende; P.DepthOfFieldSensorWidth = 36;
}
void AGottKamera::Fotografiere(float Dt)
{
	if (BildName.IsEmpty() || Ansichten.IsEmpty()) return; BildZeit += FMath::Min(Dt, .1f);
	if (BildNr >= Ansichten.Num()) { if (BildZeit > 1.5f) FPlatformMisc::RequestExit(false); return; }
	if (BildZeit < BildRuhe) return;
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Bilder") / FString::Printf(TEXT("%s_%d.png"), *BildName, BildNr), true, false); BildNr++; BildZeit = -.4f;
	if (Ansichten.IsValidIndex(BildNr)) { FTimerHandle H; GetWorldTimerManager().SetTimer(H, [this] { Richte(Ansichten[BildNr]); Stelle(10); }, .3f, false); }
}
void AGottKamera::Tick(float Dt)
{
	Super::Tick(Dt); const APlayerController* C = Cast<APlayerController>(GetController()); if (!C || !Insel || bFilm) return; Fotografiere(Dt);
	if (!bFest && Hand && !Hand->bLaeuft) DrehZiel += Dt * 3;
	else if (!bFest && Hand && !Hand->bFertig && !Hand->Pause())
	{
		const FEinstellungen& E = FEinstellungen::Hole(); const float Zoom = FMath::Pow(.84f, E.Rad);
		const bool bUI = Hand->MausDrauf();
		const auto Taste = [C](const FKey& K) { return C->IsInputKeyDown(K) ? 1.f : 0.f; }; float V = Taste(EKeys::W) + Taste(EKeys::Up) - Taste(EKeys::S) - Taste(EKeys::Down), R = Taste(EKeys::D) + Taste(EKeys::Right) - Taste(EKeys::A) - Taste(EKeys::Left), MX = 0, MY = 0; int32 B = 0, H = 0; C->GetViewportSize(B, H);
		if (E.bRand && C->GetMousePosition(MX, MY) && B > 0) { R += (MX > B - 6 ? 1 : 0) - (MX < 5 ? 1 : 0); V += (MY < 5 ? 1 : 0) - (MY > H - 6 ? 1 : 0); }
		DrehZiel += (Taste(EKeys::Q) - Taste(EKeys::E)) * 75 * Dt; if (C->IsInputKeyDown(EKeys::MiddleMouseButton)) { float DX, DY; C->GetInputMouseDelta(DX, DY); DrehZiel += DX * 2.2f; KippZusatz = FMath::Clamp(KippZusatz - DY * 1.4f, -45.f, 45.f); }
		if (!bUI && C->WasInputKeyJustPressed(EKeys::MouseScrollUp)) WeiteZiel *= Zoom;
		if (!bUI && C->WasInputKeyJustPressed(EKeys::MouseScrollDown)) WeiteZiel /= Zoom;
		if (C->WasInputKeyJustPressed(EKeys::SpaceBar)) { const Goetter::V2 S = Insel->Karte().start; Springe(S.x, S.z); KippZusatz = 0; }
		WeiteZiel = FMath::Clamp(WeiteZiel, 5.f, 620.f); const float W = FMath::DegreesToRadians(Dreh), T = (8 + WeiteZiel * .95f) * E.Kamera * (C->IsInputKeyDown(EKeys::LeftShift) ? 2 : 1) * Dt; const FVector2D Vor(FMath::Sin(W), FMath::Cos(W)), Re(FMath::Cos(W), -FMath::Sin(W));
		MitteZiel += (Vor * FMath::Clamp(V, -1.f, 1.f) + Re * FMath::Clamp(R, -1.f, 1.f)) * T; MitteZiel.X = FMath::Clamp(MitteZiel.X, -560., 560.); MitteZiel.Y = FMath::Clamp(MitteZiel.Y, -560., 560.);
	}
	Stelle(Dt);
}
/** Je näher am Boden, desto flacher der Blick: unten steht man mitten im Dorf, oben schaut man wie ein Gott herab. */
void AGottKamera::Stelle(float Dt)
{
	const float F = 1 - FMath::Exp(-7 * Dt); Mitte += (MitteZiel - Mitte) * F; Weite += (WeiteZiel - Weite) * F; Dreh += (DrehZiel - Dreh) * F;
	const float Neigen = bFest ? Kipp : FMath::Clamp(KippZusatz + FMath::Lerp(9.f, 58.f, FMath::SmoothStep(0.f, 1.f, FMath::LogX(620.f / 5, Weite / 5))), 2.f, 86.f); const float W = FMath::DegreesToRadians(Dreh), N = FMath::DegreesToRadians(Neigen);
	Boden += (FMath::Max(0.f, Insel->Hoehe(Mitte.X, Mitte.Y)) - Boden) * (1 - FMath::Exp(-5 * Dt)); const float X = Mitte.X - FMath::Sin(W) * FMath::Cos(N) * Weite, Z = Mitte.Y - FMath::Cos(W) * FMath::Cos(N) * Weite;
	const float H = FMath::Max(Boden + 1.5f + FMath::Sin(N) * Weite, FMath::Max(0.f, Insel->Hoehe(X, Z)) + 1.6f); const FVector P = AInsel::Ort(X, Z, H), Ziel = AInsel::Ort(Mitte.X, Mitte.Y, Boden + 1.5f);
	SetActorLocationAndRotation(P + (Insel->Effekte ? Insel->Effekte->Beben * 100 : FVector::ZeroVector), (Ziel - P).Rotation()); if (AController* C = GetController()) C->SetControlRotation(GetActorRotation());
}
