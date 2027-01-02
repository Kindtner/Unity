#include "Ablage.h"
#include "GoetterSpiel.h"
#include "Insel.h"
#include "Ton.h"
#include "Kern/Speichern.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/Compression.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Scalability.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UnrealClient.h"

/** Im Benutzerordner, damit eine neue Fassung des Spiels nichts überschreibt. Probeläufe bekommen einen eigenen Ordner. */
static FString AblageOrdner()
{
	FString A; const bool bProbe = FParse::Param(FCommandLine::Get(), TEXT("Selbsttest")) || FParse::Param(FCommandLine::Get(), TEXT("Film")) || FParse::Value(FCommandLine::Get(), TEXT("Ansicht="), A, false);
	return bProbe ? FPaths::ProjectSavedDir() / TEXT("Probe") : FString(FPlatformProcess::UserSettingsDir()) / TEXT("Goetterhand");
}

// ---------- Einstellungen ----------
template <class F> void FEinstellungen::Jede(F&& f)
{
	static const TCHAR* const N[Teile] = {TEXT("Sichtweite"), TEXT("Schatten"), TEXT("Licht"), TEXT("Texturen"), TEXT("Effekte"), TEXT("Bildwirkung"), TEXT("Pflanzen"), TEXT("Kanten")};
	f(TEXT("Stufe"), Stufe, -1, 3); for (int32 K = 0; K < Teile; K++) f(N[K], Werte[K], 0, 3);
	f(TEXT("Schaerfe"), Schaerfe, 50, 100); f(TEXT("Fenster"), Fenster, 0, 2); f(TEXT("Breite"), Breite, 0, 16384); f(TEXT("Hoehe"), Hoehe, 0, 16384); f(TEXT("Bildrate"), Bildrate, 0, 1000); f(TEXT("Auto"), Auto, 0, 60);
	f(TEXT("Helligkeit"), Helligkeit, -1, 1); f(TEXT("Gesamt"), Gesamt, 0, 1); f(TEXT("Musik"), Musik, 0, 1); f(TEXT("Klaenge"), Klaenge, 0, 1); f(TEXT("Kamera"), Kamera, .3f, 2.5f); f(TEXT("Rad"), Rad, .3f, 2.5f);
	f(TEXT("VSync"), bVSync, 0, 1); f(TEXT("Unschaerfe"), bUnschaerfe, 0, 1); f(TEXT("ZeigeRate"), bZeigeRate, 0, 1); f(TEXT("Rand"), bRand, 0, 1); f(TEXT("FensterGesetzt"), bFensterGesetzt, 0, 1);
}
FEinstellungen& FEinstellungen::Hole() { static FEinstellungen E; static bool bDa = false; if (!bDa) { bDa = true; E.Lade(); } return E; }
void FEinstellungen::Lade()
{
	TArray<FString> Z; if (!FFileHelper::LoadFileToStringArray(Z, *(AblageOrdner() / TEXT("Einstellungen.txt")))) return; TMap<FString, double> M; for (const FString& L : Z) { FString A, B; if (L.Split(TEXT("="), &A, &B)) M.Add(A, FCString::Atod(*B)); }
	Jede([&M](const TCHAR* N, auto& V, double Min, double Max) { if (const double* W = M.Find(N)) if (FMath::IsFinite(*W)) V = static_cast<std::remove_reference_t<decltype(V)>>(FMath::Clamp(*W, Min, Max)); });
}
void FEinstellungen::Sichere() { FString T; Jede([&T](const TCHAR* N, auto& V, double, double) { T += FString::Printf(TEXT("%s=%g\r\n"), N, double(V)); }); FFileHelper::SaveStringToFile(T, *(AblageOrdner() / TEXT("Einstellungen.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); }
void FEinstellungen::Wende(AInsel* Insel)
{
	Scalability::FQualityLevels Q; Q.SetFromSingleQualityLevel(Stufe < 0 ? 3 : Stufe); Q.ViewDistanceQuality = Q.LandscapeQuality = Werte[0]; Q.ShadowQuality = Werte[1]; Q.GlobalIlluminationQuality = Q.ReflectionQuality = Q.ShadingQuality = Werte[2]; Q.TextureQuality = Werte[3]; Q.EffectsQuality = Werte[4]; Q.PostProcessQuality = Werte[5]; Q.FoliageQuality = Werte[6]; Q.AntiAliasingQuality = Werte[7]; Q.ResolutionQuality = float(Schaerfe);
	if (!(Scalability::GetQualityLevels() == Q)) Scalability::SetQualityLevels(Q); if (GEngine) GEngine->SetMaxFPS(float(Bildrate)); if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) V->Set(bVSync ? 1 : 0, ECVF_SetByGameSetting);
	if (!Insel) return; Insel->Bildwerte(Helligkeit, bUnschaerfe); if (Insel->Ton) { Insel->Ton->Gesamt = Gesamt; Insel->Ton->Musik = Musik; Insel->Ton->Klaenge = Klaenge; }
}
void FEinstellungen::WendeFenster()
{
	UGameUserSettings* G = GEngine ? GEngine->GetGameUserSettings() : nullptr; if (!G) return; const EWindowMode::Type M = Fenster == 1 ? EWindowMode::Windowed : Fenster == 2 ? EWindowMode::Fullscreen : EWindowMode::WindowedFullscreen; const FIntPoint A = Fenster == 0 || Breite <= 0 || Hoehe <= 0 ? G->GetDesktopResolution() : FIntPoint(Breite, Hoehe);
	if (G->GetFullscreenMode() != M || G->GetScreenResolution() != A) { G->SetFullscreenMode(M); G->SetScreenResolution(A); G->ApplyResolutionSettings(false); G->SaveSettings(); }
}

// ---------- Spielstände ----------
TArray<uint8> FSpielstand::Inhalt, FSpielstand::KameraInhalt; TArray<FColor> FSpielstand::Bild;
static constexpr uint32 StandMarke = 0x50534847; static constexpr int32 StandFassung = 2;

FString FSpielstand::Ordner() { return AblageOrdner() / TEXT("Spielstaende"); }
FString FSpielstand::Pfad(int32 P) { return Ordner() / FString::Printf(TEXT("Stand_%d.gott"), P); }
FString FSpielstand::Name(int32 P) { return P == 0 ? FString(TEXT("Automatisch")) : P == 1 ? FString(TEXT("Schnellspeicher")) : FString::Printf(TEXT("Platz %d"), P - 1); }
bool FSpielstand::LiesDatei(int32 P, FStandKopf& K, TArray<uint8>* Aus)
{
	TArray<uint8> D; const FString F = Pfad(P); K = FStandKopf(); if (!IFileManager::Get().FileExists(*F)) return false; K.bDa = true; if (!FFileHelper::LoadFileToArray(D, *F, FILEREAD_Silent)) return false;
	FMemoryReader A(D); uint32 Marke = 0, Pruef = 0; int32 Fassung = 0, Roh = 0; TArray<uint8> Packung; A << Marke << Fassung; if (A.IsError() || Marke != StandMarke || Fassung != StandFassung) return false;
	A << K.Zeit << K.Tag << K.Volk << K.Staedte << K.Jahr << K.Bild << Roh << Pruef << Packung; if (A.IsError() || Roh <= 0 || Roh > (256 << 20) || Packung.IsEmpty() || FCrc::MemCrc32(Packung.GetData(), Packung.Num()) != Pruef) return false;
	if (K.Bild.Num() != BildB * BildH) K.Bild.Reset(); K.bGut = true; if (!Aus) return true; Aus->SetNumUninitialized(Roh); return FCompression::UncompressMemory(NAME_Zlib, Aus->GetData(), Roh, Packung.GetData(), Packung.Num());
}
FStandKopf FSpielstand::Lies(int32 P) { FStandKopf K; LiesDatei(P, K, nullptr); return K; }
int32 FSpielstand::Neuester() { int32 B = -1; FDateTime Z(0); for (int32 P = 0; P < Plaetze; P++) { const FStandKopf K = Lies(P); if (K.bGut && K.Zeit > Z) { Z = K.Zeit; B = P; } } return B; }
void FSpielstand::Loesche(int32 P) { IFileManager::Get().Delete(*Pfad(P), false, true, true); }
bool FSpielstand::Speichere(AInsel& I, AGottKamera& Ka, int32 P)
{
	Goetter::Simulation& S = I.Spiel(); Goetter::Band B; if (!S.Tausche(B)) return false;
	TArray<uint8> Roh, Spiel, Kam; Spiel.Append(reinterpret_cast<const uint8*>(B.daten.data()), int32(B.daten.size())); { FMemoryWriter K(Kam); Ka.Stand(K); } FMemoryWriter R(Roh); R << Spiel << Kam; I.Spuren(R);
	int32 N = FCompression::CompressMemoryBound(NAME_Zlib, Roh.Num()); TArray<uint8> Packung; Packung.SetNumUninitialized(N); if (!FCompression::CompressMemory(NAME_Zlib, Packung.GetData(), N, Roh.GetData(), Roh.Num())) return false; Packung.SetNum(N);
	uint32 Marke = StandMarke, Pruef = FCrc::MemCrc32(Packung.GetData(), Packung.Num()); int32 Fassung = StandFassung, Gr = Roh.Num(), Tag = S.tagZahl, Volk = S.Volk(), Staedte = 0; for (const Goetter::Stadt& T : S.staedte) Staedte += T.bekehrt; FDateTime Zeit = FDateTime::Now(); float Jahr = S.jahr;
	TArray<uint8> D; FMemoryWriter A(D); A << Marke << Fassung << Zeit << Tag << Volk << Staedte << Jahr << Bild << Gr << Pruef << Packung;
	// Erst daneben schreiben, dann tauschen: so geht bei einem Absturz nie ein alter Stand verloren
	const FString Neu = Pfad(P) + TEXT(".neu"); return FFileHelper::SaveArrayToFile(D, *Neu) && IFileManager::Get().Move(*Pfad(P), *Neu, true, true);
}
bool FSpielstand::Bereite(int32 P) { FStandKopf K; TArray<uint8> D; if (!LiesDatei(P, K, &D)) return false; Inhalt = MoveTemp(D); return true; }
bool FSpielstand::Hole(AInsel& I)
{
	const TArray<uint8> D = MoveTemp(Inhalt); Inhalt.Reset(); KameraInhalt.Reset(); FMemoryReader A(D); TArray<uint8> Spiel, Kam; A << Spiel << Kam; if (A.IsError()) return false;
	Goetter::Band B; B.liest = true; B.daten.assign(reinterpret_cast<const char*>(Spiel.GetData()), size_t(Spiel.Num())); if (!I.Spiel().Tausche(B)) return false; I.Spuren(A); KameraInhalt = MoveTemp(Kam);
	if (FParse::Param(FCommandLine::Get(), TEXT("Selbsttest"))) { Goetter::Band C; I.Spiel().Tausche(C); int32 Anders = 0; for (size_t K = 0; K < FMath::Min(C.daten.size(), B.daten.size()); K++) Anders += C.daten[K] != B.daten[K]; UE_LOG(LogTemp, Display, TEXT("SPEICHERTEST geladen: %d Bytes vorher, %d nachher, %d verschieden"), int32(B.daten.size()), int32(C.daten.size()), Anders); }
	return !A.IsError();
}
void FSpielstand::Hole(AGottKamera& K) { if (KameraInhalt.IsEmpty()) return; FMemoryReader A(KameraInhalt); K.Stand(A); KameraInhalt.Reset(); }
void FSpielstand::Knipse()
{
	static bool bWartet = false; static FDelegateHandle Griff; if (FScreenshotRequest::IsScreenshotRequested()) return; if (!bWartet)
	{
		bWartet = true; Griff = UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W, int32 H, const TArray<FColor>& P)
		{
			if (W >= BildB && H >= BildH && P.Num() >= W * H)
			{
				const float M = FMath::Min(float(W) / BildB, float(H) / BildH), X0 = (W - M * BildB) * .5f, Y0 = (H - M * BildH) * .5f; Bild.SetNum(BildB * BildH);
				for (int32 Y = 0; Y < BildH; Y++) for (int32 X = 0; X < BildB; X++) { int32 R = 0, G = 0, B = 0; for (int32 K = 0; K < 16; K++) { const FColor& C = P[FMath::Min(H - 1, int32(Y0 + (Y + (K / 4 + .5f) / 4) * M)) * W + FMath::Min(W - 1, int32(X0 + (X + (K % 4 + .5f) / 4) * M))]; R += C.R; G += C.G; B += C.B; } Bild[Y * BildB + X] = FColor(uint8(R / 16), uint8(G / 16), uint8(B / 16), 255); }
			}
			bWartet = false; const FDelegateHandle Alt = Griff; Griff.Reset(); UGameViewportClient::OnScreenshotCaptured().Remove(Alt);
		});
	}
	FScreenshotRequest::RequestScreenshot(FString(TEXT("Spielstand")), false, false);
}
