#include "Menue.h"
#include "Ablage.h"
#include "Anzeige.h"
#include "GoetterSpiel.h"
#include "Gotteshand.h"
#include "Insel.h"
#include "Ton.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FLinearColor MHell(1, .92f, .78f), MGold(1, .72f, .28f), MMatt(.60f, .55f, .46f);
TSharedRef<SWidget> Mass(TSharedRef<SWidget> I, float B, float H) { return SNew(SBox).WidthOverride(B).HeightOverride(H)[I]; }
const TCHAR* const Jahreszeiten[] = {TEXT("Frühling"), TEXT("Sommer"), TEXT("Herbst"), TEXT("Winter")};
}

// ---------- Ablauf ----------
TSharedRef<SWidget> FMenue::Baue()
{
	// Der Grund liegt hinter den Seiten, dunkelt die Welt ab und fängt Klicks
	return SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot()[SAssignNew(Grund, SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity_Lambda([this] { return FLinearColor(0, 0, 0, Seite == ESeite::Warten ? 1.f : !Hand.bLaeuft && (Seite == ESeite::Haupt || Seite == ESeite::Schwere) ? .12f : .50f); }).Visibility(EVisibility::Collapsed)]
		+ SOverlay::Slot()[SAssignNew(Inhalt, SBox).Visibility(EVisibility::Collapsed)];
}
void FMenue::Zeige(ESeite S)
{
	if (S == ESeite::Zu || (S == ESeite::Haupt && Hand.bFertig)) { Schliesse(); return; } if (!Offen() && Hand.bLaeuft) { AltesTempo = Hand.Insel->Tempo; Hand.Insel->Tempo = 0; Hand.Ruhe(); FSpielstand::Knipse(); }
	if (Seite == ESeite::Einstellungen) Uebernimm(); Ziel = S; bNeu = true;
}
void FMenue::Uebernimm() { FEinstellungen::Hole().Sichere(); }
void FMenue::Schliesse()
{
	if (Seite == ESeite::Einstellungen) Uebernimm(); if (Offen() && Hand.bLaeuft) Hand.Insel->Tempo = AltesTempo > 0 ? AltesTempo : 1; Seite = Ziel = ESeite::Zu; bNeu = true;
}
void FMenue::Nachher(const FString& Text, TFunction<void()> Was) { FrageText = Text; Tat = MoveTemp(Was); Warten = 4; Zeige(ESeite::Warten); }
void FMenue::Frage(const FString& T, const FString& K, ESeite Danach, TFunction<void()> Was) { FrageText = T; FrageKnopf = K; Zurueck = Danach; FrageTat = MoveTemp(Was); Zeige(ESeite::Frage); }
/** Seiten wechseln erst hier, nie mitten im Klick auf einen Knopf, der dabei verschwindet. */
void FMenue::Lauf(float Dt)
{
	if (!Inhalt) return;
	// Zum Prüfen: -Menue=seite und -Reiter=nummer öffnen eine Seite für ein Bild
	static int32 Probe = -2; if (Probe == -2) { Probe = -1; FParse::Value(FCommandLine::Get(), TEXT("Menue="), Probe); } if (Probe > 0) { const ESeite S = Probe == int32(ESeite::Volk) ? ESeite::Volk : ESeite(FMath::Min(Probe, int32(ESeite::Tasten))); Probe = -1; FParse::Value(FCommandLine::Get(), TEXT("Reiter="), Reiter); Zeige(S); }
	if (bNeu)
	{
		bNeu = false; Seite = Ziel; const bool bAuf = Seite != ESeite::Zu; Grund->SetVisibility(bAuf ? EVisibility::Visible : EVisibility::Collapsed); Inhalt->SetVisibility(bAuf ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed); const bool bSeite = !Hand.bLaeuft && (Seite == ESeite::Haupt || Seite == ESeite::Schwere); Inhalt->SetHAlign(bSeite ? HAlign_Left : HAlign_Center); Inhalt->SetVAlign(VAlign_Center); Inhalt->SetPadding(bSeite ? FMargin(110, 0, 0, 0) : FMargin(0));
		TSharedRef<SWidget> W = SNew(SBox); switch (Seite) { case ESeite::Haupt: W = Haupt(); break; case ESeite::Schwere: W = Schwere(); break; case ESeite::Volk: W = Volk(); break; case ESeite::Laden: W = Staende(false); break; case ESeite::Speichern: W = Staende(true); break; case ESeite::Einstellungen: W = Einstellungen(); break; case ESeite::Tasten: W = Tastenseite(); break; case ESeite::Frage: W = Fragebild(); break; case ESeite::Warten: W = Wartebild(); break; default: break; } Inhalt->SetContent(W);
	}
	if (Seite == ESeite::Warten && Warten > 0 && --Warten == 0 && Tat) { const TFunction<void()> T = MoveTemp(Tat); T(); return; }
	// Automatisch speichern: kurz vorher ein Bild machen, dann schreiben
	const int32 Auto = FEinstellungen::Hole().Auto; if (Offen() || !Hand.bLaeuft || Hand.bFertig || Auto <= 0) return; AutoZeit += Dt; if (AutoZeit > Auto * 60 - .5f && !bGeknipst) { bGeknipst = true; FSpielstand::Knipse(); } if (AutoZeit > Auto * 60) { AutoZeit = 0; bGeknipst = false; Speichere(0, true); }
}
void FMenue::Tasten(APlayerController& C)
{
	if (Seite == ESeite::Warten) return;
	if (Hand.bLaeuft && !Hand.bFertig) { if (C.WasInputKeyJustPressed(EKeys::F5)) { Schnellspeichern(); return; } if (C.WasInputKeyJustPressed(EKeys::F9)) { if (FSpielstand::Lies(1).bGut) Frage(TEXT("Den Schnellspeicher laden? Alles seit dem letzten Speichern geht verloren."), TEXT("Laden"), ESeite::Zu, [this] { Lade(1); }); else if (!Offen()) Hand.Melde(TEXT("Noch kein Schnellspeicher. F5 legt ihn an."), true); return; } }
	if (!Offen() || !C.WasInputKeyJustPressed(EKeys::Escape)) return; if (Seite == ESeite::Haupt) { if (Hand.bLaeuft) Schliesse(); } else Zeige(Seite == ESeite::Frage ? Zurueck : Seite == ESeite::Schwere ? ESeite::Volk : ESeite::Haupt);
}
bool FMenue::Speichere(int32 P, bool bLeise)
{
	if (!Hand.bLaeuft || Hand.bFertig) return false; const bool bGut = FSpielstand::Speichere(*Hand.Insel, *Hand.Kamera, P); if (!bGut) Hand.Melde(TEXT("Speichern hat nicht geklappt. Ist die Festplatte voll?"), true); else { AutoZeit = 0; Hand.Melde(bLeise ? FString(TEXT("Automatisch gespeichert")) : TEXT("Gespeichert: ") + FSpielstand::Name(P), false); } return bGut;
}
void FMenue::Schnellspeichern() { if (!Offen()) FSpielstand::Knipse(); Speichere(1, false); }
void FMenue::Lade(int32 P)
{
	if (!FSpielstand::Bereite(P)) { Hand.Melde(TEXT("Dieser Spielstand ist beschädigt"), true); Frage(TEXT("Dieser Spielstand ist beschädigt und lässt sich nicht laden."), TEXT("Gut"), ESeite::Laden, [this] { Zeige(ESeite::Laden); }); return; } Nachher(TEXT("Die Insel erwacht ..."), [this] { Hand.Neustart(); });
}
void FMenue::ZumHauptmenue() { if (Hand.bLaeuft && !Hand.bFertig && !Speichere(0, true)) { Frage(TEXT("Das Speichern hat nicht geklappt. Trotzdem zum Hauptmenü? Der Fortschritt geht verloren."), TEXT("Trotzdem"), ESeite::Haupt, [this] { Nachher(TEXT("Die Insel schläft ein ..."), [this] { Hand.Neustart(); }); }); return; } Nachher(TEXT("Die Insel schläft ein ..."), [this] { Hand.Neustart(); }); }
void FMenue::Beenden() { if (Hand.bLaeuft && !Hand.bFertig && !Speichere(0, true)) { Frage(TEXT("Das Speichern hat nicht geklappt. Trotzdem beenden? Der Fortschritt geht verloren."), TEXT("Trotzdem"), ESeite::Haupt, [] { FPlatformMisc::RequestExit(false); }); return; } FPlatformMisc::RequestExit(false); }

// ---------- Bausteine ----------
TSharedRef<SWidget> FMenue::Knopf(const FString& T, TFunction<void()> L, const FString& Ti, int32 Art, float B, float H) { return Mass(A.TextKnopf(T, MoveTemp(L), Ti, Art, H > 48 ? 25 : 21), B, H); }
void FMenue::Zeile(TSharedRef<SVerticalBox> V, const FString& N, TSharedRef<SWidget> W, const FString& Ti)
{
	TSharedRef<SWidget> T = A.Text(N, 22, MHell); T->SetVisibility(EVisibility::Visible); if (!Ti.IsEmpty()) A.Tippe(T, [Ti] { return Ti; });
	V->AddSlot().AutoHeight().Padding(0, 4)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[T] + SHorizontalBox::Slot().AutoWidth()[Mass(W, 380, 38)]];
}
TSharedRef<SWidget> FMenue::Schritte(TFunction<FString()> T, TFunction<void(int32)> S)
{
	TSharedRef<STextBlock> W = A.Text(FString(), 22, MGold, 1); W->SetText(TAttribute<FText>::CreateLambda([T] { return FText::FromString(T()); }));
	return SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Mass(A.TextKnopf(TEXT("<"), [S] { S(-1); }, FString(), 0, 22), 44, 38)] + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[W] + SHorizontalBox::Slot().AutoWidth()[Mass(A.TextKnopf(TEXT(">"), [S] { S(1); }, FString(), 0, 22), 44, 38)];
}
void FMenue::Wahl(TSharedRef<SVerticalBox> V, const FString& N, int32& Wert, TArray<int32> Werte, TArray<FString> Namen, const FString& Ti, TFunction<void()> Danach)
{
	int32* W = &Wert; Zeile(V, N, Schritte([W, Werte, Namen] { const int32 I = Werte.Find(*W); return Namen.IsValidIndex(I) ? Namen[I] : FString(TEXT("Eigene")); }, [this, W, Werte, Danach](int32 R) { const int32 I = Werte.Find(*W); *W = Werte[I < 0 ? Werte.Num() - 1 : FMath::Clamp(I + R, 0, Werte.Num() - 1)]; if (Danach) Danach(); FEinstellungen::Hole().Wende(Hand.Insel); }), Ti);
}
void FMenue::Schalter(TSharedRef<SVerticalBox> V, const FString& N, bool& Wert, const FString& Ti) { bool* W = &Wert; Zeile(V, N, Schritte([W] { return FString(*W ? TEXT("An") : TEXT("Aus")); }, [this, W](int32) { *W = !*W; FEinstellungen::Hole().Wende(Hand.Insel); }), Ti); }
void FMenue::Regler(TSharedRef<SVerticalBox> V, const FString& N, float& Wert, float Min, float Max, const FString& Ti)
{
	float* W = &Wert; TSharedRef<STextBlock> T = A.Text(FString(), 21, MGold, 1); T->SetText(TAttribute<FText>::CreateLambda([W, Min] { return FText::FromString(Min < 0 ? FString::Printf(TEXT("%+d"), FMath::RoundToInt(*W * 10)) : FString::Printf(TEXT("%d %%"), FMath::RoundToInt(*W * 100))); }));
	Zeile(V, N, SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SSlider).Value((Wert - Min) / (Max - Min)).SliderHandleColor(MGold).SliderBarColor(FLinearColor(1, 1, 1, .35f)).IsFocusable(false).OnValueChanged_Lambda([this, W, Min, Max](float X) { *W = FMath::Lerp(Min, Max, X); FEinstellungen::Hole().Wende(Hand.Insel); })] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(78).HAlign(HAlign_Right)[T]], Ti);
}

// ---------- Seiten ----------
TSharedRef<SWidget> FMenue::Haupt()
{
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox); const auto K = [&](const TCHAR* T, TFunction<void()> L, const FString& Ti = FString(), int32 Art = 0) { V->AddSlot().AutoHeight().Padding(0, 5)[Knopf(T, MoveTemp(L), Ti, Art)]; };
	if (Hand.bLaeuft)
	{
		V->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)[A.Text(TEXT("Pause"), 56, MGold, 2)]; K(TEXT("Weiterspielen"), [this] { Schliesse(); }, TEXT("Esc"), 1); K(TEXT("Spiel speichern"), [this] { Zeige(ESeite::Speichern); }, TEXT("Schneller geht es jederzeit mit F5")); K(TEXT("Spiel laden"), [this] { Zeige(ESeite::Laden); }); K(TEXT("Einstellungen"), [this] { Zeige(ESeite::Einstellungen); }); K(TEXT("Steuerung"), [this] { Zeige(ESeite::Tasten); }); K(TEXT("Zum Hauptmenü"), [this] { ZumHauptmenue(); }, TEXT("Deine Partie wird dabei automatisch gespeichert")); K(TEXT("Spiel beenden"), [this] { Beenden(); }, TEXT("Deine Partie wird dabei automatisch gespeichert"));
		return A.Kasten(V, FMargin(38, 26), .92f);
	}
	const int32 N = FSpielstand::Neuester(); V->AddSlot().AutoHeight()[A.Text(TEXT("Götterhand"), 88, FLinearColor(1, .66f, .22f), 2)]; V->AddSlot().AutoHeight().Padding(4, 6, 0, 26)[A.Text(Hand.Insel->bFehler ? TEXT("Der Spielstand ließ sich nicht öffnen. Er passt nicht zu dieser Fassung des Spiels.") : TEXT("Zehn Menschen, ein Lagerfeuer und du. Gewinne die Insel: mit Güte oder mit Furcht."), 24, MHell, 0, 430)];
	if (N >= 0) { const FStandKopf S = FSpielstand::Lies(N); K(TEXT("Fortsetzen"), [this, N] { Lade(N); }, FString::Printf(TEXT("%s: Tag %d, %d Leute, %d Städte"), *FSpielstand::Name(N), S.Tag, S.Volk, S.Staedte), 1); } K(TEXT("Neues Spiel"), [this] { Zeige(ESeite::Volk); }, FString(), N < 0 ? 1 : 0); if (N >= 0) K(TEXT("Spiel laden"), [this] { Zeige(ESeite::Laden); }); K(TEXT("Einstellungen"), [this] { Zeige(ESeite::Einstellungen); }); K(TEXT("Steuerung"), [this] { Zeige(ESeite::Tasten); }); K(TEXT("Beenden"), [this] { Beenden(); });
	return A.Kasten(V, FMargin(40, 30), .72f);
}
TSharedRef<SWidget> FMenue::Schwere()
{
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 16)[A.Text(TEXT("Wie schwer?"), 52, MGold, 2)]; const struct { const TCHAR *N, *U; float S; } G[] = {{TEXT("Friedlich"), TEXT("Schwache Überfälle, viel Zeit zum Bauen"), .65f}, {TEXT("Ausgewogen"), TEXT("So ist es gedacht"), 1.f}, {TEXT("Hart"), TEXT("Starke Azteken, die oft angreifen"), 1.5f}};
	for (const auto& Q : G) { const float S = Q.S; V->AddSlot().AutoHeight().Padding(0, 6)[Mass(A.Knopf(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[A.Text(Q.N, 28, MHell, 1)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[A.Text(Q.U, 19, MHell)], [this, S] { Goetter::Simulation& Si = Hand.Insel->Spiel(); Si.WaehleStamm(Stamm, Gefaehrte); Si.Startgaben(); Schliesse(); Hand.Los(S); }, nullptr, S == 1.f ? 1 : 0), 430, 92)]; }
	V->AddSlot().AutoHeight().Padding(0, 20, 0, 0)[Knopf(TEXT("Zurück"), [this] { Zeige(ESeite::Volk); }, FString(), 0, 180, 44)]; return A.Kasten(V, FMargin(40, 30), .80f);
}
/** Volk und Gefährten wählen. */
TSharedRef<SWidget> FMenue::Volk()
{
	using namespace Goetter; const auto W = [](const char* T) { return FString(UTF8_TO_TCHAR(T)); }; TSharedRef<SUniformGridPanel> G = SNew(SUniformGridPanel).SlotPadding(FMargin(7)); static const TCHAR* const Land[] = {TEXT("Griechenland"), TEXT("Der Norden"), TEXT("Ägypten"), TEXT("Japan")};
	for (int32 K = 0; K < Staemme; K++)
	{
		const StammArt& S = Daten::Stamm(K); const auto Mitte = [&](const FString& T, float Gr, const FLinearColor& C, int32 Art) { TSharedRef<STextBlock> X = A.Text(T, Gr, C, Art, 262); X->SetJustification(ETextJustify::Center); return X; }; const FString Weg = W(S.klassen[1]) + TEXT("  >  ") + W(S.klassen[3]) + TEXT("  >  ") + W(S.klassen[11]) + TEXT("  >  ") + W(S.klassen[15]);
		G->AddSlot(K, 0)[Mass(A.Knopf(SNew(SBox).Padding(FMargin(12, 12))[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Mitte(W(S.name), 32, MGold, 2)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Mitte(Land[K], 17, MMatt, 0)] + SVerticalBox::Slot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Mitte(W(S.text), 20, MHell, 0)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Mitte(Weg, 17, MMatt, 1)]], [this, K] { Stamm = K; Gefaehrte = Daten::Stamm(K).tier; }, nullptr, 0, nullptr, [this, K] { return Stamm == K; }), 292, 286)];
	}
	TSharedRef<SUniformGridPanel> T = SNew(SUniformGridPanel).SlotPadding(FMargin(7, 4)); for (int32 K = 0; K < Goetter::Tiere; K++) T->AddSlot(K, 0)[Mass(A.TextKnopf(W(Daten::Tier(K).name), [this, K] { Gefaehrte = K; }, FString(), 0, 22, [this, K] { return Gefaehrte == K; }), 139, 46)];
	TSharedRef<STextBlock> Ti = A.Text(FString(), 21, MHell); Ti->SetText(TAttribute<FText>::CreateLambda([this] { return FText::FromString(UTF8_TO_TCHAR(Daten::Tier(Gefaehrte).text)); }));
	return A.Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 8)[A.Text(TEXT("Wähle dein Volk"), 46, MGold, 2)] + SVerticalBox::Slot().AutoHeight()[G] + SVerticalBox::Slot().AutoHeight().Padding(8, 14, 0, 4)[A.Text(TEXT("Dein göttlicher Gefährte"), 30, MGold, 2)] + SVerticalBox::Slot().AutoHeight()[T] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 14)[Ti] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(7, 0)[Knopf(TEXT("Zurück"), [this] { Zeige(ESeite::Haupt); }, FString(), 0, 220, 52)] + SHorizontalBox::Slot().AutoWidth().Padding(7, 0)[Knopf(TEXT("Weiter"), [this] { Zeige(ESeite::Schwere); }, FString(), 1, 300, 52)]], FMargin(26, 20), .93f);
}
TSharedRef<SWidget> FMenue::Staende(bool bSp)
{
	TArray<TStrongObjectPtr<UTexture2D>> AlteBilder = MoveTemp(Bilder); TArray<TSharedPtr<FSlateBrush>> AltePinsel = MoveTemp(BilderPinsel); Bilder.Reset(); BilderPinsel.Reset();
	TSharedRef<SUniformGridPanel> G = SNew(SUniformGridPanel).SlotPadding(FMargin(7));
	for (int32 P = 0; P < FSpielstand::Plaetze; P++)
	{
		const FStandKopf S = FSpielstand::Lies(P); TSharedRef<SWidget> Bi = SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[A.Text(S.bDa ? (S.bGut ? TEXT("Ohne Bild") : TEXT("Beschädigt")) : TEXT("Leer"), 22, MMatt)];
		if (S.bGut && S.Bild.Num())
		{
			UTexture2D* T = UTexture2D::CreateTransient(FSpielstand::BildB, FSpielstand::BildH, PF_B8G8R8A8); T->SRGB = true; void* Z = T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE); FMemory::Memcpy(Z, S.Bild.GetData(), S.Bild.Num() * 4); T->GetPlatformData()->Mips[0].BulkData.Unlock(); T->UpdateResource(); Bilder.Add(TStrongObjectPtr<UTexture2D>(T));
			TSharedPtr<FSlateBrush> B = MakeShared<FSlateBrush>(); B->SetResourceObject(T); B->ImageSize = FVector2D(FSpielstand::BildB, FSpielstand::BildH); BilderPinsel.Add(B); Bi = SNew(SImage).Image(B.Get());
		}
		const FString I1 = S.bGut ? FString::Printf(TEXT("Tag %d, %s"), S.Tag, Jahreszeiten[FMath::Clamp(int32(S.Jahr * 4), 0, 3)]) : FString(TEXT(" ")), I2 = S.bGut ? FString::Printf(TEXT("%d Leute, %d von 5 Städten"), S.Volk, S.Staedte) : FString(TEXT(" ")), I3 = S.bGut ? FString::Printf(TEXT("%02d.%02d.%d, %02d:%02d Uhr"), S.Zeit.GetDay(), S.Zeit.GetMonth(), S.Zeit.GetYear(), S.Zeit.GetHour(), S.Zeit.GetMinute()) : FString(TEXT(" "));
		const bool bDa = S.bDa; const auto Los = [this, P, bSp, bDa]
		{
			if (bSp) { const auto Tu = [this, P] { Speichere(P, false); Zeige(ESeite::Speichern); }; if (bDa) Frage(FString::Printf(TEXT("%s überschreiben? Der alte Stand geht verloren."), *FSpielstand::Name(P)), TEXT("Überschreiben"), ESeite::Speichern, Tu); else Tu(); }
			else if (Hand.bLaeuft) Frage(FString::Printf(TEXT("%s laden? Alles, was du seit dem letzten Speichern getan hast, geht verloren."), *FSpielstand::Name(P)), TEXT("Laden"), ESeite::Laden, [this, P] { Lade(P); }); else Lade(P);
		};
		const bool bGeht = bSp ? P > 0 : S.bGut; TSharedRef<SWidget> Karte = A.Knopf(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Mass(Bi, 256, 144)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[A.Text(FSpielstand::Name(P), 22, MGold, 1)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[A.Text(I1, 18, MHell)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[A.Text(I2, 18, MHell)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[A.Text(I3, 16, MMatt)], Los, nullptr, 0, [bGeht] { return bGeht; });
		TSharedRef<SWidget> Weg = SNew(SBox).HeightOverride(30); if (bDa) Weg = Knopf(TEXT("Löschen"), [this, P, bSp] { const ESeite Hin = bSp ? ESeite::Speichern : ESeite::Laden; Frage(FString::Printf(TEXT("%s wirklich löschen?"), *FSpielstand::Name(P)), TEXT("Löschen"), Hin, [this, P, Hin] { FSpielstand::Loesche(P); Zeige(Hin); }); }, FString(), 0, 110, 30);
		G->AddSlot(P % 4, P / 4)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Mass(Karte, 272, 264)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5, 0, 0)[Weg]];
	}
	return A.Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 10)[A.Text(bSp ? TEXT("Spiel speichern") : TEXT("Spiel laden"), 46, MGold, 2)] + SVerticalBox::Slot().AutoHeight()[G] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 0)[Knopf(TEXT("Zurück"), [this] { Zeige(ESeite::Haupt); }, FString(), 0, 220, 46)], FMargin(26, 20), .95f);
}
TSharedRef<SWidget> FMenue::Einstellungen()
{
	FEinstellungen& E = FEinstellungen::Hole(); TSharedRef<SVerticalBox> V = SNew(SVerticalBox); TSharedRef<SHorizontalBox> R = SNew(SHorizontalBox); const TCHAR* const RN[] = {TEXT("Grafik"), TEXT("Bildschirm"), TEXT("Ton"), TEXT("Spiel")};
	for (int32 K = 0; K < 4; K++) R->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Mass(A.TextKnopf(RN[K], [this, K] { Reiter = K; Zeige(ESeite::Einstellungen); }, FString(), 0, 23, [this, K] { return Reiter == K; }), 186, 44)];
	const TArray<int32> Vier = {0, 1, 2, 3}; const TArray<FString> VierN = {TEXT("Niedrig"), TEXT("Mittel"), TEXT("Hoch"), TEXT("Sehr hoch")}; FEinstellungen* P = &E;
	if (Reiter == 0)
	{
		Wahl(V, TEXT("Gesamtqualität"), E.Stufe, Vier, VierN, TEXT("Stellt alle Punkte darunter auf einmal ein"), [P] { P->WaehleStufe(P->Stufe); });
		const TCHAR* const N[][2] = {{TEXT("Sichtweite"), TEXT("Wie weit Bäume, Felsen und Häuser genau zu sehen sind")}, {TEXT("Schatten"), TEXT("Kostet viel Leistung")}, {TEXT("Licht und Spiegelungen"), TEXT("Kostet am meisten Leistung und prägt das Aussehen am stärksten")}, {TEXT("Oberflächen"), TEXT("Braucht vor allem Grafikspeicher")}, {TEXT("Effekte"), TEXT("Feuer, Rauch, Wolken und Nebel")}, {TEXT("Bildwirkung"), TEXT("Leuchten, Tiefe und Farbgebung")}, {TEXT("Pflanzen"), TEXT("Gras und Büsche")}, {TEXT("Kantenglättung"), TEXT("Ruhigere Kanten und feine Linien")}};
		for (int32 K = 0; K < FEinstellungen::Teile; K++) Wahl(V, N[K][0], E.Werte[K], Vier, VierN, N[K][1], [P] { const int32 W = P->Werte[0]; bool bGleich = true; for (const int32 X : P->Werte) bGleich &= X == W; P->Stufe = bGleich ? W : -1; });
		Wahl(V, TEXT("Bildschärfe"), E.Schaerfe, {50, 60, 70, 80, 90, 100}, {TEXT("50 %"), TEXT("60 %"), TEXT("70 %"), TEXT("80 %"), TEXT("90 %"), TEXT("100 %")}, TEXT("Weniger macht das Spiel deutlich schneller. Die Anzeige bleibt scharf."));
	}
	else if (Reiter == 1)
	{
		if (Aufloesungen.IsEmpty()) { UKismetSystemLibrary::GetSupportedFullscreenResolutions(Aufloesungen); Aufloesungen.RemoveAll([](const FIntPoint& X) { return X.X < 1280 || X.Y < 720; }); for (const FIntPoint X : {FIntPoint(1280, 720), FIntPoint(1600, 900), FIntPoint(1920, 1080)}) Aufloesungen.AddUnique(X); Aufloesungen.Sort([](const FIntPoint& X, const FIntPoint& Y) { return X.X != Y.X ? X.X < Y.X : X.Y < Y.Y; }); } if (E.Breite <= 0) { E.Breite = 1920; E.Hoehe = 1080; }
		Wahl(V, TEXT("Darstellung"), E.Fenster, {0, 1, 2}, {TEXT("Randlos"), TEXT("Fenster"), TEXT("Vollbild")}, TEXT("Randlos füllt den Bildschirm und lässt dich schnell zu anderen Programmen wechseln"));
		Zeile(V, TEXT("Auflösung"), Schritte([P] { return P->Fenster == 0 ? FString(TEXT("Wie Bildschirm")) : FString::Printf(TEXT("%d x %d"), P->Breite, P->Hoehe); }, [this, P](int32 S) { if (P->Fenster == 0) return; int32 I = Aufloesungen.Find(FIntPoint(P->Breite, P->Hoehe)); I = FMath::Clamp((I < 0 ? 0 : I) + S, 0, Aufloesungen.Num() - 1); P->Breite = Aufloesungen[I].X; P->Hoehe = Aufloesungen[I].Y; }), TEXT("Gilt für Fenster und Vollbild"));
		Zeile(V, FString(), A.TextKnopf(TEXT("Darstellung anwenden"), [P] { P->bFensterGesetzt = true; P->WendeFenster(); P->Sichere(); }, FString(), 1, 21), FString());
		Wahl(V, TEXT("Höchste Bildrate"), E.Bildrate, {0, 30, 60, 90, 120, 144}, {TEXT("Unbegrenzt"), TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144")}, TEXT("Eine Grenze macht den Rechner leiser und kühler")); Schalter(V, TEXT("Bildrate an Bildschirm anpassen"), E.bVSync, TEXT("Hilft gegen zerrissene Bilder")); Regler(V, TEXT("Helligkeit"), E.Helligkeit, -1, 1, FString()); Schalter(V, TEXT("Bewegungsunschärfe"), E.bUnschaerfe, FString()); Schalter(V, TEXT("Bildrate anzeigen"), E.bZeigeRate, TEXT("Kleine Zahl oben rechts"));
	}
	else if (Reiter == 2) { Regler(V, TEXT("Gesamtlautstärke"), E.Gesamt, 0, 1, FString()); Regler(V, TEXT("Musik"), E.Musik, 0, 1, FString()); Regler(V, TEXT("Geräusche"), E.Klaenge, 0, 1, TEXT("Wind, Meer, Stimmen, Kampf und Knöpfe")); }
	else { Wahl(V, TEXT("Automatisch speichern"), E.Auto, {0, 3, 5, 10, 15}, {TEXT("Aus"), TEXT("Alle 3 Minuten"), TEXT("Alle 5 Minuten"), TEXT("Alle 10 Minuten"), TEXT("Alle 15 Minuten")}, TEXT("Beim Beenden wird immer gespeichert")); Regler(V, TEXT("Kameratempo"), E.Kamera, .3f, 2.5f, TEXT("WASD und Bildrand")); Regler(V, TEXT("Zoomtempo"), E.Rad, .3f, 2.5f, TEXT("Mausrad")); Schalter(V, TEXT("Kamera am Bildrand bewegen"), E.bRand, FString()); }
	return A.Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[A.Text(TEXT("Einstellungen"), 46, MGold, 2)] + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[R] + SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(780).HeightOverride(470)[V]] + SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Left)[Knopf(TEXT("Standard wiederherstellen"), [this] { Frage(TEXT("Alle Einstellungen auf den Anfangswert setzen?"), TEXT("Zurücksetzen"), ESeite::Einstellungen, [this] { FEinstellungen::Hole() = FEinstellungen(); FEinstellungen::Hole().Wende(Hand.Insel); Uebernimm(); Zeige(ESeite::Einstellungen); }); }, FString(), 0, 290, 46)] + SHorizontalBox::Slot().AutoWidth()[Knopf(TEXT("Fertig"), [this] { Zeige(ESeite::Haupt); }, FString(), 1, 220, 46)]], FMargin(34, 24), .95f);
}
TSharedRef<SWidget> FMenue::Tastenseite()
{
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[A.Text(TEXT("Steuerung"), 42, MGold, 2)]; A.HilfeZeilen(V); V->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 16, 0, 0)[Knopf(TEXT("Zurück"), [this] { Zeige(ESeite::Haupt); }, FString(), 1, 220, 46)]; return A.Kasten(V, FMargin(32, 22), .95f);
}
TSharedRef<SWidget> FMenue::Fragebild()
{
	TSharedRef<STextBlock> T = A.Text(FrageText, 26, MHell, 0, 500); T->SetJustification(ETextJustify::Center);
	return A.Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 26)[T] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(7, 0)[Knopf(FrageKnopf, [this] { const TFunction<void()> F = FrageTat; if (F) F(); }, FString(), 1, 220, 50)] + SHorizontalBox::Slot().AutoWidth().Padding(7, 0)[Knopf(TEXT("Abbrechen"), [this] { Zeige(Zurueck); }, FString(), 0, 220, 50)]], FMargin(40, 30), .96f);
}
TSharedRef<SWidget> FMenue::Wartebild() { return A.Text(FrageText, 44, MGold, 2); }
