#include "GoetterSpiel.h"
#include "Insel.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"

AGoetterSpiel::AGoetterSpiel() { DefaultPawnClass = AGottKamera::StaticClass(); }
void AGoetterSpiel::StartPlay() { GetWorld()->SpawnActor<AInsel>(); Super::StartPlay(); }

AGottKamera::AGottKamera() { PrimaryActorTick.bCanEverTick = true; Kamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera")); RootComponent = Kamera; Kamera->SetFieldOfView(52); }
void AGottKamera::BeginPlay()
{
	Super::BeginPlay(); for (TActorIterator<AInsel> I(GetWorld()); I; ++I) Insel = *I;
	if (APlayerController* C = Cast<APlayerController>(GetController())) { C->bShowMouseCursor = true; FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); C->SetInputMode(M); }
	if (Insel) { const Goetter::V2 S = Insel->Karte().start; Mitte = MitteZiel = FVector2D(S.x, S.z); }
	// Bilder zum Prüfen: -Ansicht=x,z,weite,grad,neigung
	FString A; if (FParse::Value(FCommandLine::Get(), TEXT("Ansicht="), A, false)) { TArray<FString> T; A.ParseIntoArray(T, TEXT(",")); if (T.Num() == 5) Zeige(FCString::Atof(*T[0]), FCString::Atof(*T[1]), FCString::Atof(*T[2]), FCString::Atof(*T[3]), FCString::Atof(*T[4])); }
	if (Insel) Stelle(10);
}
void AGottKamera::Zeige(float X, float Z, float W, float Grad, float Neigen) { Mitte = MitteZiel = FVector2D(X, Z); Weite = WeiteZiel = W; Dreh = DrehZiel = Grad; Kipp = Neigen; bFest = true; }
void AGottKamera::Tick(float Dt)
{
	Super::Tick(Dt); const APlayerController* C = Cast<APlayerController>(GetController()); if (!C || !Insel) return;
	if (!bFest)
	{
		const auto Taste = [C](const FKey& K) { return C->IsInputKeyDown(K) ? 1.f : 0.f; }; float V = Taste(EKeys::W) - Taste(EKeys::S), R = Taste(EKeys::D) - Taste(EKeys::A), MX = 0, MY = 0; int32 B = 0, H = 0; C->GetViewportSize(B, H);
		if (C->GetMousePosition(MX, MY) && B > 0) { R += (MX > B - 6 ? 1 : 0) - (MX < 5 ? 1 : 0); V += (MY < 5 ? 1 : 0) - (MY > H - 6 ? 1 : 0); }
		DrehZiel += (Taste(EKeys::Q) - Taste(EKeys::E)) * 75 * Dt; if (C->IsInputKeyDown(EKeys::MiddleMouseButton)) { float DX, DY; C->GetInputMouseDelta(DX, DY); DrehZiel += DX * 2.2f; }
		if (C->WasInputKeyJustPressed(EKeys::MouseScrollUp)) WeiteZiel *= .84f;
		if (C->WasInputKeyJustPressed(EKeys::MouseScrollDown)) WeiteZiel /= .84f;
		WeiteZiel = FMath::Clamp(WeiteZiel, 5.f, 620.f); const float W = FMath::DegreesToRadians(Dreh), T = WeiteZiel * .95f * Dt; const FVector2D Vor(FMath::Sin(W), FMath::Cos(W)), Re(FMath::Cos(W), -FMath::Sin(W));
		MitteZiel += (Vor * FMath::Clamp(V, -1.f, 1.f) + Re * FMath::Clamp(R, -1.f, 1.f)) * T; MitteZiel.X = FMath::Clamp(MitteZiel.X, -560., 560.); MitteZiel.Y = FMath::Clamp(MitteZiel.Y, -560., 560.);
	}
	Stelle(Dt);
}
/** Je näher am Boden, desto flacher der Blick: unten steht man mitten im Dorf, oben schaut man wie ein Gott herab. */
void AGottKamera::Stelle(float Dt)
{
	const float F = 1 - FMath::Exp(-7 * Dt); Mitte += (MitteZiel - Mitte) * F; Weite += (WeiteZiel - Weite) * F; Dreh += (DrehZiel - Dreh) * F;
	const float Neigen = bFest ? Kipp : FMath::Lerp(9.f, 58.f, FMath::SmoothStep(0.f, 1.f, FMath::LogX(620.f / 5, Weite / 5))); const float W = FMath::DegreesToRadians(Dreh), N = FMath::DegreesToRadians(Neigen);
	Boden += (FMath::Max(0.f, Insel->Hoehe(Mitte.X, Mitte.Y)) - Boden) * (1 - FMath::Exp(-5 * Dt)); const float X = Mitte.X - FMath::Sin(W) * FMath::Cos(N) * Weite, Z = Mitte.Y - FMath::Cos(W) * FMath::Cos(N) * Weite;
	const float H = FMath::Max(Boden + 1.5f + FMath::Sin(N) * Weite, FMath::Max(0.f, Insel->Hoehe(X, Z)) + 1.6f); const FVector P = AInsel::Ort(X, Z, H), Ziel = AInsel::Ort(Mitte.X, Mitte.Y, Boden + 1.5f);
	SetActorLocationAndRotation(P, (Ziel - P).Rotation()); if (AController* C = GetController()) C->SetControlRotation(GetActorRotation());
}
