#include "Film.h"
#include "GoetterSpiel.h"
#include "Gotteshand.h"
#include "Insel.h"
#include "Ton.h"
#include "Video.h"
#include "Async/ParallelFor.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Scalability.h"
#include "Slate/WidgetRenderer.h"
#include "TextureResource.h"
#include "UnrealClient.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace Goetter;
static constexpr int32 Takt = 60, Balken = 132, KB = 384, KH = 216; // Bilder je Sekunde, schwarzer Rand oben und unten, Größe im Kontaktbogen
static float Sanft(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }

AFilm::AFilm() { PrimaryActorTick.bCanEverTick = true; }
void AFilm::Beginne(AInsel& I, AGottKamera& K, AGotteshand& H)
{
	Insel = &I; Kamera = &K; Hand = &H; I.Ton->bFilm = true; FApp::SetUseFixedTimeStep(true); FApp::SetFixedDeltaTime(1.0 / Takt); Drehbuch();
	Griff = UGameViewportClient::OnScreenshotCaptured().AddUObject(this, &AFilm::Aufnahme); Szenen[0].Auf(); Szenen[0].Lauf(0, 0);
}
void AFilm::EndPlay(const EEndPlayReason::Type Warum) { UGameViewportClient::OnScreenshotCaptured().Remove(Griff); Video.Reset(); Super::EndPlay(Warum); }

// ---------- Werkzeuge der Regie ----------
FVector AFilm::Punkt(float X, float Z, float H) const { return FVector(Z, X, FMath::Max(0.f, Insel->Hoehe(FMath::Clamp(X, -599.f, 599.f), FMath::Clamp(Z, -599.f, 599.f))) + H); }
void AFilm::Schau(const FVector& Von, const FVector& Nach, float Winkel, float Schaerfe, float Blende) { FVector P = Von; P.Z = FMath::Max(P.Z, Punkt(float(P.Y), float(P.X), 1.2f).Z); Kamera->Filme(P, Nach, Winkel, Schaerfe, Blende); }
void AFilm::Bahn(const FBlick& A, const FBlick& B, float S, float Winkel, float Anteil, float Hoch)
{
	const auto M = [S](float P, float Q) { return P + (Q - P) * S; }; const float X = M(A.X, B.X), Z = M(A.Z, B.Z), W = M(A.Weite, B.Weite), G = FMath::DegreesToRadians(M(A.Grad, B.Grad)), N = FMath::DegreesToRadians(M(A.Neigung, B.Neigung));
	const float Boden = M(float(Punkt(A.X, A.Z, 0).Z), float(Punkt(B.X, B.Z, 0).Z)) * Anteil + Hoch; const FVector Ziel(Z, X, Boden); Schau(Ziel + FVector(-FMath::Cos(G) * FMath::Cos(N), -FMath::Sin(G) * FMath::Cos(N), FMath::Sin(N)) * W, Ziel, Winkel);
}
void AFilm::Stimmung(float Tag, float Jahr, Wetter W, float Schnee)
{
	Simulation& S = Insel->Spiel(); S.tag = Tag; S.sonneHaelt = true; S.jahr = Jahr; S.SetzeWetter(W, 9999); S.regen = W == Wetter::Regen ? .7f : W == Wetter::Gewitter ? 1.f : 0.f; S.schneefall = W == Wetter::Schnee ? 1.f : 0.f; S.nebel = W == Wetter::Nebel ? 1.f : 0.f;
	static const float Wo[] = {.15f, .6f, .9f, 1.f, .8f, .5f}; S.wolken = Wo[int32(W)]; S.naesse = S.regen; S.schnee = Schnee;
}
/** Spult die Regeln vor. Ereignisse von unterwegs werden verworfen, damit nichts nachhallt. */
void AFilm::Vor(float Sekunden) { Simulation& S = Insel->Spiel(); for (float T = 0; T < Sekunden; T += .05f) { S.Schritt(.05f); S.ereignisse.clear(); } }
void AFilm::Zaubere(const char* Id, V2 P) { Simulation& S = Insel->Spiel(); S.glaube = 999; const std::string F = S.Wirke(Id, P, {1, 0}); if (!F.empty()) UE_LOG(LogTemp, Display, TEXT("FILM Wunder %s: %s"), UTF8_TO_TCHAR(Id), UTF8_TO_TCHAR(F.c_str())); }
/** Eine gewachsene Stadt rund um das Lagerfeuer, alle Häuser zum Platz gewandt. */
void AFilm::Dorf()
{
	Simulation& S = Insel->Spiel(); const V2 St = S.welt.start; S.wissen = 0xFFFFF; for (float& V : S.vorrat) V = 9000; int32 N = 0;
	for (const char* Id : {"brunnen", "haus", "statue", "haus", "markt", "haus", "villa", "tempel", "garten", "haus", "villa", "taverne", "haus", "baeckerei", "insula", "haus", "speicher", "villa", "theater", "schmiede", "haus", "heilhaus", "insula", "muehle", "turm", "villa", "lager", "farm", "farm", "weinberg", "farm", "saegewerk", "orakel", "kaserne", "turm", "koloss", "schiessplatz", "farm", "arena", "turm"})
	{
		const BauArt& A = Daten::FindeBau(Id);
		for (int32 K = 22; K < 3200; K++)
		{
			const float W = K * 2.39996f, R = 2.1f * FMath::Sqrt(float(K)); const V2 P{St.x + FMath::Cos(W) * R, St.z + FMath::Sin(W) * R}; bool bEng = false; for (const Bau* B : S.bauten) if (B->steht && Abstand(B->p, P) < B->art->radius + A.radius + 1.8f) { bEng = true; break; }
			if (bEng || !S.BauHindernis(A, P, false).empty()) continue; if (Bau* B = S.Baue(Id, P, 270 - FMath::RadiansToDegrees(W))) { B->fortschritt = 1; B->leben = A.leben; N++; break; }
		}
	}
	UE_LOG(LogTemp, Display, TEXT("FILM %d Gebäude"), N);
}
void AFilm::Leute(int32 N)
{
	Simulation& S = Insel->Spiel(); static const Rolle R[] = {Rolle::Holz, Rolle::Nahrung, Rolle::Gebet, Rolle::Nahrung, Rolle::Bau, Rolle::Erz, Rolle::Gebet};
	for (int32 I = 0, V = 0; I < N && V < N * 20; V++) { const float W = V * 2.4f, D = 7 + 3.2f * FMath::Sqrt(float(V)); const V2 P = S.welt.start + Richtung(W) * D; if (!S.welt.Begehbar(P)) continue; S.Neuling(0, P, R[I % 7], Kaempfer::Keiner); I++; }
}
/** Zwei Heere vor der ersten Stadt, schon auf Rufweite. */
void AFilm::Kampf()
{
	Simulation& S = Insel->Spiel(); Stadt& Z = S.staedte[0]; KampfR = (S.welt.start - Z.p).Norm(); const V2 Q{-KampfR.z, KampfR.x}, M = Z.p + KampfR * 50; KampfP = Punkt(M.x, M.z, 0); std::vector<Mensch*> Heer; int32 Platz = 0;
	const auto Stell = [&](Mensch* N, float Seite) { for (int32 V = 0; V < 40; V++) { const int32 K = Platz++; const V2 P = M + KampfR * (Seite * (7 + 2.1f * float(K / 11 % 5))) + Q * ((K % 11 - 5) * 2.3f + .7f * FMath::Sin(K * 1.7f)); if (!S.welt.Begehbar(P)) continue; N->p = P; N->hoehe = S.welt.H(P); N->hatWeg = false; N->leben = N->maxLeben = N->maxLeben * 2.2f; N->letzte = P; return; } };
	for (int32 I = 0; I < 42; I++) { Mensch& N = S.Neuling(0, M, Rolle::Soldat, I < 27 ? Kaempfer::Hoplit : I < 36 ? Kaempfer::Bogen : Kaempfer::Reiter); N.schulen = I < 14 ? SchuleNah : I < 24 ? SchuleNah | SchuleFern : I < 27 ? SchuleNah | SchuleFern | SchuleWeihe : I < 36 ? SchuleFern : SchuleNah | SchuleReiten; N.leben = N.maxLeben = Simulation::Wert(N).leben; N.tempo = Simulation::Wert(N).tempo; Stell(&N, 1); Heer.push_back(&N); }
	Platz = 0; for (Mensch* N : S.leute) if (N->team == 1 && N->stadt == &Z && N->Lebt()) Stell(N, -1); for (int32 I = 0; I < 30; I++) Stell(&S.Neuling(1, M, Rolle::Soldat, I % 4 == 0 ? Kaempfer::Jaguar : Kaempfer::Krieger, &Z), -1);
	for (Mensch* N : S.leute) if (N->team == 1 && N->stadt == &Z && N->Lebt() && N->art != Kaempfer::Haeuptling) N->ueberfall = true;
	S.Befehl(Heer, M - KampfR * 9);
}

// ---------- Drehbuch: 24 Takte zu 2,5 Sekunden, passend zur Musik ----------
void AFilm::Drehbuch()
{
	const auto Titel = [](const TCHAR* T, float Dauer) { return TArray<FTitel>{FTitel{T, 52, 838, .5f, Dauer - .15f}}; }; Simulation& S = Insel->Spiel(); const V2 St = S.welt.start; const auto Stadt = [&S](int32 K) { return S.staedte[size_t(K)].p; };
	const auto Neu = [this](float Dauer, TArray<FTitel> T, TFunction<void()> Auf, TFunction<void(float, float)> Lauf, int32 Vor_ = 100) { Szenen.Add({Dauer, Vor_, MoveTemp(T), MoveTemp(Auf), MoveTemp(Lauf)}); };
	// 1 Sonnenaufgang: dicht über dem Meer auf die Insel zu
	Neu(5, Titel(TEXT("Eine vergessene Insel"), 5), [this] { Stimmung(.262f, .1f, Wetter::Klar); }, [this](float T, float A) { Insel->Spiel().tag = .262f + .010f * A; Schau(FVector(-330 + 50 * A, -585 + 75 * A, 5 + 13 * A), FVector(-225, -215, 34), 46); });
	// 2 Der große Berg
	Neu(5, {}, [this] { Stimmung(.34f, .1f, Wetter::Wolken); }, [this](float T, float A) { Bahn({105, -255, 205, 20, 9}, {105, -255, 170, 44, 13}, A, 46, .62f); });
	// 3 Lagerfeuer: Der kleine Stamm betet
	Neu(5, Titel(TEXT("Ein Volk, das nach dir ruft"), 5), [this] { Stimmung(.742f, .1f); Simulation& Z = Insel->Spiel(); for (Mensch* M : Z.leute) if (M->team == 0) { Z.GibRolle(*M, Rolle::Gebet); } Vor(16); }, [this, St](float T, float A) { const float W = FMath::DegreesToRadians(200 + 24 * A), R = 13.5f - 3 * A; Schau(Punkt(St.x + FMath::Cos(W) * R, St.z + FMath::Sin(W) * R, 3.4f - 1.2f * A), Punkt(St.x, St.z, 1.1f), 38, R, 2); });
	// 4 Die Stadt wächst
	Neu(5, Titel(TEXT("Erschaffe eine Stadt"), 5), [this] { Dorf(); Leute(55); Stimmung(.41f, .3f); Vor(30); Stimmung(.41f, .3f); }, [this, St](float T, float A) { Bahn({St.x, St.z, 120, 30, 20}, {St.x, St.z, 64, 62, 15}, Sanft(-.4f, 1.3f, A), 44, 1, 3); }, 160);
	// 5 Die Hand reißt einen Baum aus
	Neu(5, Titel(TEXT("Forme die Welt mit deiner Hand"), 5), [this, St]
	{
		Stimmung(.38f, .3f); const auto& L = Insel->Karte().baeume; float Best = 1e9f; for (int32 I = 0; I < int32(L.size()); I++) { const Baum& B = L[size_t(I)]; if (!B.lebt) continue; const float D = Abstand(B.p, St); float Frei = 99; for (const Bau* H : Insel->Spiel().bauten) if (H->steht) Frei = FMath::Min(Frei, Abstand(H->p, B.p) - H->art->radius); const V2 K = B.p + (St - B.p).Norm() * 26; for (const Bau* H : Insel->Spiel().bauten) if (H->steht) Frei = FMath::Min(Frei, Abstand(H->p, K) - H->art->radius + 3); int32 Eng = 0; for (const Baum* N : Insel->Karte().BaeumeNahe(B.p + (St - B.p).Norm() * 14, 11)) Eng += N->lebt; const float Wert = D + Eng * 25 + (Frei < 7 ? 500 : 0); if (D > 40 && Wert < Best) { Best = Wert; BaumNr = I; BaumP = FVector(B.p.z, B.p.x, B.h); } }
	}, [this, St](float T, float A)
	{
		FVector Hin = (FVector(St.z, St.x, 0) - BaumP); Hin.Z = 0; Hin.Normalize(); const FVector Quer(-Hin.Y, Hin.X, 0); const float Ab = 1 - Sanft(.1f, 1.35f, T), Auf = Sanft(1.7f, 3.1f, T), Zu = Sanft(2.3f, 3.7f, T); Hand->FilmWeit = 74; Hand->FilmZiel = BaumP + FVector(0, 0, 3.2 * (1 - Auf) * (1 - Ab) + 19 * Ab + 7.5 * Auf) + Quer * (9 * Zu - 5 * Ab);
		if (Bei(1.55f, T)) Hand->FilmNimm(BaumNr); if (Bei(3.75f, T)) Hand->FilmWirf(Quer * 15 + Hin * 7 + FVector(0, 0, 7)); if (T > 4.1f) Hand->FilmZiel += FVector(0, 0, 9 * (T - 4.1f)); Schau(BaumP + Hin * (27 - 3 * A) + Quer * (5 - 7 * A) + FVector(0, 0, 6 - 2 * A), BaumP + Quer * 3 * A + FVector(0, 0, 5.5 + 2 * A), 50);
	});
	// 6 und 7 Gleicher Blick, andere Jahreszeit
	Neu(2.5f, {}, [this] { Hand->FilmWeit = 0; Stimmung(.36f, .625f); }, [this](float T, float A) { Bahn({120, 200, 265, 50, 15}, {120, 200, 235, 64, 15}, A * .5f, 46); }, 130);
	Neu(2.5f, {}, [this] { Stimmung(.36f, .875f, Wetter::Schnee, 1); }, [this](float T, float A) { Insel->Spiel().schneefall = .35f; Bahn({120, 200, 265, 50, 15}, {120, 200, 235, 64, 15}, .5f + A * .5f, 46); }, 130);
	// 8 Die Stadt der Azteken im Abendlicht
	Neu(5, Titel(TEXT("Fünf Städte stehen gegen dich"), 5), [this] { Stimmung(.705f, .4f); }, [this, P = Stadt(3)](float T, float A) { Bahn({P.x, P.z, 104, 196, 13}, {P.x, P.z, 62, 226, 9}, A, 44, 1, 7); }, 130);
	// 9 Schlacht
	Neu(5, Titel(TEXT("Zieh in den Krieg"), 5), [this] { Stimmung(.665f, .4f); Kampf(); }, [this](float T, float A)
	{
		FVector M(0, 0, 0); int32 N = 0; for (const Mensch* X : Insel->Spiel().leute) if (X->Lebt() && X->Soldat() && FVector2D::Distance(FVector2D(X->p.z, X->p.x), FVector2D(KampfP)) < 22) { M += FVector(X->p.z, X->p.x, 0); N++; } if (N) { M /= N; M.Z = KampfP.Z; KampfP = FMath::Lerp(KampfP, M, .012); } KampfP.Z = Punkt(float(KampfP.Y), float(KampfP.X), 0).Z;
		const FVector R(KampfR.z, KampfR.x, 0), Q(KampfR.x, -KampfR.z, 0); Schau(KampfP + Q * (19 - 6 * A) + R * (7 - 12 * A) + FVector(0, 0, 4.6 - 2.0 * A), KampfP + FVector(0, 0, 1.3), 42, 19 - 5 * A, 3.2f);
	});
	// 10 Gewitter bei Nacht
	Neu(2.5f, {}, [this] { Stimmung(.97f, .4f, Wetter::Gewitter); }, [this, P = Stadt(0)](float T, float A) { if (Bei(.25f, T)) Zaubere("blitz", P + V2{6, -9}); if (Bei(.95f, T)) Zaubere("blitz", P + V2{-16, 8}); if (Bei(1.6f, T)) Zaubere("blitz", P + V2{13, 14}); if (Bei(1.85f, T)) Zaubere("blitz", P + V2{-4, -20}); Bahn({P.x, P.z, 92, 140, 11}, {P.x, P.z, 80, 150, 10}, A, 46, 1, 9); });
	// 11 Tornado
	Neu(2.5f, Titel(TEXT("Entfessle deinen Zorn"), 2.5f), [this, P = Stadt(2)] { Stimmung(.44f, .4f, Wetter::Wolken); Zaubere("tornado", P + V2{-16, 10}); }, [this, P = Stadt(2)](float T, float A) { Bahn({P.x, P.z, 88, 60, 9}, {P.x, P.z, 70, 74, 8}, A, 48, 1, 11); }, 130);
	// 12 Meteor in der Dämmerung, Einschlag auf den Schlag bei 1,25 s
	Neu(2.5f, {}, [this] { Stimmung(.765f, .4f); }, [this, P = Stadt(3)](float T, float A) { if (Bei(-1.35f, T)) Zaubere("meteor", P + V2{4, 3}); Bahn({P.x, P.z, 150, 250, 9}, {P.x, P.z, 138, 256, 9}, A, 50, 1, 17); });
	// 13 Ein brennendes Dorf
	const auto Brand = [this](V2 P) { for (Bau* B : Insel->Spiel().bauten) if (B->team == 1 && B->steht && Abstand(B->p, P) < 60) { B->feuer = 6; B->leben = FMath::Max(B->leben, B->art->leben * .5f); } };
	Neu(2.5f, {}, [this] { Stimmung(.95f, .4f); }, [this, Brand, P = Stadt(1)](float T, float A) { Brand(P); Bahn({P.x, P.z, 74, 20, 11}, {P.x, P.z, 62, 31, 9}, A, 46, 1, 5); }, 260);
	// 14 Vulkan
	Neu(2.5f, {}, [this, P = Stadt(4)] { Stimmung(.80f, .4f, Wetter::Wolken); Zaubere("vulkan", P + V2{10, -8}); }, [this, P = Stadt(4)](float T, float A) { Bahn({P.x + 10, P.z - 8, 92, 300, 12}, {P.x + 10, P.z - 8, 76, 310, 10}, A, 48, 1, 9); }, 220);
	// 15 Abend über der eigenen Stadt, Titel
	Neu(7.5f, {FTitel{TEXT("GÖTTERHAND"), 168, 420, 1.6f, 99}, FTitel{TEXT("Werde geliebt. Oder gefürchtet."), 46, 640, 3.4f, 99}}, [this] { Stimmung(.752f, .3f); }, [this, St](float T, float A) { Bahn({St.x, St.z, 120, 262, 11}, {St.x, St.z, 158, 272, 13}, A, 44, 1, 12); }, 180);
}

// ---------- Ablauf ----------
void AFilm::Tick(float Dt)
{
	Super::Tick(Dt); if (!Insel || bFertig) return; static TArray<float> Muell;
	if (Nr < 0)
	{
		Szenen[0].Lauf(0, 0); if (++Warte < 700 || !Insel->Ton->FilmBereit()) return;
		// Hier zählt nur das Bild, nicht die Geschwindigkeit
		Scalability::FQualityLevels Q; Q.SetFromSingleQualityLevel(4); Scalability::SetQualityLevels(Q, true); const auto Setz = [](const TCHAR* N, float W) { if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(N)) V->Set(W, ECVF_SetByConsole); }; Setz(TEXT("r.ScreenPercentage"), 125); Setz(TEXT("r.VSync"), 0); Setz(TEXT("t.MaxFPS"), 0);
		for (FSzene& S : Szenen) for (FTitel& T : S.Titel) Male(T, 1920, 1080); Video = MakeShared<FVideo>(); if (!Video->Auf(FPaths::ProjectSavedDir() / TEXT("Film/Goetterhand_Trailer.mp4"), 1920, 1080, Takt, 18)) { UE_LOG(LogTemp, Display, TEXT("FILM Fehler: %s"), *Video->Fehler); bFertig = true; FPlatformMisc::RequestExit(false); return; }
		Bogen.Init(FColor::Black, KB * 8 * KH * 6); Nr = 0; Vorlauf = 200; UE_LOG(LogTemp, Display, TEXT("FILM beginnt")); return;
	}
	FSzene& S = Szenen[Nr]; if (Vorlauf > 0) { const float T = -float(Vorlauf) / Takt; Vorlauf--; Insel->Blende(true); S.Lauf(T, T / S.Dauer); Muell.Reset(); Insel->Ton->Mische(Muell, 48000 / Takt, false); return; }
	Insel->Blende(false); const float T = float(BildNr) / Takt; S.Lauf(T, T / S.Dauer); FScreenshotRequest::RequestScreenshot(FString(TEXT("Film")), false, false);
}
void AFilm::Weiter()
{
	UE_LOG(LogTemp, Display, TEXT("FILM Szene %d fertig, Bild %d"), Nr + 1, FilmBild); BildNr = 0; if (++Nr >= Szenen.Num()) { Schluss(); return; }
	Vorlauf = Szenen[Nr].Vorlauf; Szenen[Nr].Auf(); if (const APlayerController* C = GetWorld()->GetFirstPlayerController()) if (C->PlayerCameraManager) C->PlayerCameraManager->SetGameCameraCutThisFrame();
}
/** Ein fertiges Bild: Ränder, Blenden und Schrift darüber, dann Bild und Ton in die Datei. */
void AFilm::Aufnahme(int32 B, int32 H, const TArray<FColor>& P)
{
	if (Nr < 0 || Vorlauf > 0 || bFertig || B != 1920 || H != 1080 || P.Num() < B * H) return; const FSzene& S = Szenen[Nr]; const float T = float(BildNr) / Takt, F = float(FilmBild) / Takt; const bool bEnde = Nr == Szenen.Num() - 1;
	const float Hell = Sanft(0, 1.4f, F) * (bEnde ? Sanft(.25f, 1.6f, T) * (1 - Sanft(S.Dauer - 1.3f, S.Dauer - .15f, T)) : 1), Schrift = bEnde ? 1 - Sanft(S.Dauer - 1.3f, S.Dauer - .15f, T) : 1; TArray<float, TInlineAllocator<4>> A; for (const FTitel& Q : S.Titel) A.Add(Sanft(Q.Von, Q.Von + .7f, T) * (1 - Sanft(Q.Bis - .5f, Q.Bis, T)) * Schrift);
	Puffer.SetNumUninitialized(B * H); ParallelFor(H, [&](int32 Y)
	{
		for (int32 X = 0; X < B; X++)
		{
			const int32 I = Y * B + X; if (Y < Balken || Y >= H - Balken) { Puffer[I] = FColor::Black; continue; } const FColor& C = P[I]; float R = C.R * Hell, G = C.G * Hell, Bl = C.B * Hell;
			for (int32 K = 0; K < A.Num(); K++) if (A[K] > 0) { const FTitel& Q = S.Titel[K]; const float D = 1 - Q.Schatten[I] / 255.f * .55f * A[K], W = Q.Schrift[I] / 255.f * A[K]; R = R * D * (1 - W) + 255 * W; G = G * D * (1 - W) + 246 * W; Bl = Bl * D * (1 - W) + 228 * W; }
			Puffer[I] = FColor(uint8(R + .5f), uint8(G + .5f), uint8(Bl + .5f));
		}
	});
	Video->Bild(Puffer); static TArray<float> Ton; static TArray<int16> Aus; Ton.Reset(); Insel->Ton->Mische(Ton, 48000 / Takt, true); Aus.SetNumUninitialized(Ton.Num()); const float Laut = 1 - Sanft(58.8f, 59.95f, F); for (int32 K = 0; K < Ton.Num(); K++) Aus[K] = int16(FMath::Tanh(Ton[K] * Laut) * 32000); Video->Ton(Aus.GetData(), Aus.Num() / 2);
	if (FilmBild % 75 == 37) { const int32 K = FilmBild / 75; if (K < 48) for (int32 Y = 0; Y < KH; Y++) for (int32 X = 0; X < KB; X++) Bogen[((K / 8) * KH + Y) * KB * 8 + (K % 8) * KB + X] = Puffer[(Y * 5 + 2) * B + X * 5 + 2]; }
	FilmBild++; if (++BildNr >= FMath::RoundToInt(S.Dauer * Takt)) Weiter();
}
void AFilm::Schluss()
{
	bFertig = true; const bool bGut = Video->Zu(); TArray64<uint8> D; FImageUtils::PNGCompressImageArray(KB * 8, KH * 6, TArrayView64<const FColor>(Bogen.GetData(), Bogen.Num()), D); FFileHelper::SaveArrayToFile(D, *(FPaths::ProjectSavedDir() / TEXT("Film/Kontaktbogen.png")));
	UE_LOG(LogTemp, Display, TEXT("FILM fertig: %d Bilder, %s %s"), FilmBild, bGut ? TEXT("gut") : TEXT("Fehler"), *Video->Fehler); FPlatformMisc::RequestExit(false);
}
/** Zeichnet die Schrift einmal groß auf eine Maske und weicht daraus einen Schatten auf. */
void AFilm::Male(FTitel& T, int32 B, int32 H)
{
	UTextureRenderTarget2D* Z = NewObject<UTextureRenderTarget2D>(this); Z->RenderTargetFormat = RTF_RGBA8; Z->ClearColor = FLinearColor::Black; Z->InitAutoFormat(B, H); Z->UpdateResourceImmediate(true);
	static const TSharedPtr<FCompositeFont> Form = MakeShared<FStandaloneCompositeFont>(NAME_None, FPaths::ProjectContentDir() / TEXT("Schrift/Marcellus-Regular.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad); FSlateFontInfo F(Form, T.Px * .75f); F.LetterSpacing = T.Px > 100 ? 120 : 60;
	const TSharedRef<SWidget> W = SNew(SOverlay) + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, T.Y, 0, 0)[SNew(STextBlock).Text(FText::FromString(T.T)).Font(F).ColorAndOpacity(FLinearColor::White)];
	FWidgetRenderer* R = new FWidgetRenderer(false); for (int32 K = 0; K < 2; K++) { R->DrawWidget(Z, W, FVector2D(B, H), 0); FlushRenderingCommands(); } TArray<FColor> P; if (FTextureRenderTargetResource* Q = Z->GameThread_GetRenderTargetResource()) Q->ReadPixels(P); BeginCleanup(R);
	T.Schrift.SetNumZeroed(B * H); T.Schatten.SetNumZeroed(B * H); if (P.Num() != B * H) return; for (int32 K = 0; K < P.Num(); K++) T.Schrift[K] = P[K].R;
	const int32 U = T.Px > 100 ? 26 : 14; TArray<float> V; V.SetNumUninitialized(B * H); for (int32 K = 0; K < V.Num(); K++) V[K] = T.Schrift[K]; const auto Weich = [U](float* D, int32 N, int32 Schritt) { TArray<float> A; A.SetNumUninitialized(N); float S = 0; for (int32 K = 0; K < N; K++) A[K] = D[K * Schritt]; for (int32 K = 0; K < U && K < N; K++) S += A[K]; for (int32 K = 0; K < N; K++) { if (K + U < N) S += A[K + U]; if (K - U - 1 >= 0) S -= A[K - U - 1]; D[K * Schritt] = S / (2 * U + 1); } };
	for (int32 G = 0; G < 2; G++) { ParallelFor(H, [&](int32 Y) { Weich(V.GetData() + Y * B, B, 1); }); ParallelFor(B, [&](int32 X) { Weich(V.GetData() + X, H, B); }); } for (int32 K = 0; K < V.Num(); K++) T.Schatten[K] = uint8(FMath::Clamp(V[K] * 2.6f, 0.f, 255.f));
}
