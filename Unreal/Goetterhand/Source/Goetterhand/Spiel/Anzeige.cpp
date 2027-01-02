#include "Anzeige.h"
#include "Ablage.h"
#include "GoetterSpiel.h"
#include "Gotteshand.h"
#include "Insel.h"
#include "Menue.h"
#include "Ton.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/Parse.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace Goetter;
namespace
{
const FLinearColor Hell(1, .92f, .78f), Gold(.86f, .56f, .15f), Matt(.52f, .48f, .40f), Rot(1, .24f, .13f), Dunkel(.011f, .010f, .010f);
FString Wort(const std::string& S) { return UTF8_TO_TCHAR(S.c_str()); }
/** 0 Text, 1 fett, 2 Überschrift. Größe in Bildpunkten bei 1080 Zeilen. */
FSlateFontInfo Schrift(int32 Art, float Px)
{
	static TSharedPtr<FCompositeFont> F[3]; static const TCHAR* const N[3] = {TEXT("AlegreyaSans-Medium"), TEXT("AlegreyaSans-Bold"), TEXT("Marcellus-Regular")}; if (!F[Art]) F[Art] = MakeShared<FStandaloneCompositeFont>(NAME_None, FPaths::ProjectContentDir() / TEXT("Schrift") / N[Art] + TEXT(".ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad); return FSlateFontInfo(F[Art], Px * .75f);
}

/** Zeichen aus Strichen auf einem Feld von 32 mal 32: M Anfang, L Linie, Z schließen, C Kreis, A Bogen (Mitte, Radius, Grad von, bis). */
class SZeichen : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SZeichen) : _Groesse(32), _Farbe(FLinearColor::White) {} SLATE_ARGUMENT(FString, Bild) SLATE_ARGUMENT(float, Groesse) SLATE_ATTRIBUTE(FLinearColor, Farbe) SLATE_END_ARGS()
	void Construct(const FArguments& A)
	{
		Groesse = A._Groesse; Farbe = A._Farbe; TArray<FString> T; A._Bild.ParseIntoArrayWS(T); int32 I = 0; const auto Z = [&] { return T.IsValidIndex(I) ? FCString::Atof(*T[I++]) : 0.f; }; TArray<FVector2f> L; const auto Ab = [&] { if (L.Num() > 1) Linien.Add(L); L.Reset(); };
		while (I < T.Num()) { const TCHAR B = T[I++][0]; if (B == 'M') { Ab(); const float X = Z(); L.Add(FVector2f(X, Z())); } else if (B == 'L') { const float X = Z(); L.Add(FVector2f(X, Z())); } else if (B == 'Z') { if (L.Num()) L.Add(FVector2f(L[0])); Ab(); } else if (B == 'C' || B == 'A') { Ab(); const float X = Z(), Y = Z(), R = Z(), Von = B == 'A' ? Z() : 0, Bis = B == 'A' ? Z() : 360; for (int32 K = 0; K <= 20; K++) { const float W = FMath::DegreesToRadians(FMath::Lerp(Von, Bis, K / 20.f)); L.Add(FVector2f(X + FMath::Cos(W) * R, Y + FMath::Sin(W) * R)); } Ab(); } } Ab();
	}
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Groesse, Groesse); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Aus, int32 Lage, const FWidgetStyle& Stil, bool) const override
	{
		const float S = float(G.GetLocalSize().X) / 32; for (const TArray<FVector2f>& L : Linien) { TArray<FVector2f> P, Q; for (const FVector2f& V : L) { P.Add(V * S); Q.Add(V * S + FVector2f(0, 1.4f)); } FSlateDrawElement::MakeLines(Aus, Lage, G.ToPaintGeometry(), Q, ESlateDrawEffect::None, FLinearColor(0, 0, 0, .55f * Stil.GetColorAndOpacityTint().A), true, 2.4f); FSlateDrawElement::MakeLines(Aus, Lage + 1, G.ToPaintGeometry(), P, ESlateDrawEffect::None, Farbe.Get() * Stil.GetColorAndOpacityTint(), true, 2.0f); } return Lage + 1;
	}
private: TArray<TArray<FVector2f>> Linien; float Groesse = 32; TAttribute<FLinearColor> Farbe;
};
const FString WOLKE = TEXT("A 10 15 5 90 290 A 17 11 6.5 190 350 A 24 15 5 -80 90 M 10 20 L 24 20 ");
FString Zeichen(const std::string& Id)
{
	static const TMap<FString, FString> Z = {
		{TEXT("regen"), WOLKE + TEXT("M 11 23 L 9 28 M 17 23 L 15 28 M 23 23 L 21 28")}, {TEXT("heilung"), TEXT("C 16 16 12 M 16 9 L 16 23 M 9 16 L 23 16")}, {TEXT("hain"), TEXT("C 16 11 7.5 M 16 29 L 16 13 M 16 23 L 11 18 M 16 20 L 20 16 M 9 29 L 23 29")}, {TEXT("manna"), TEXT("A 16 18 11 180 360 Z M 5 18 L 6 26 L 26 26 L 27 18 M 11 12 L 13 17 M 16 9 L 18 15 M 21 11 L 23 17")}, {TEXT("segen"), TEXT("M 5 28 L 5 17 L 13 10 L 21 17 L 21 28 Z M 11 28 L 11 21 L 15 21 L 15 28 M 26 3 L 26 13 M 21 8 L 31 8")},
		{TEXT("schild"), TEXT("M 16 3 L 27 7 L 26 17 L 22 24 L 16 29 L 10 24 L 6 17 L 5 7 Z M 16 3 L 16 29 M 6 14 L 26 14")}, {TEXT("blitz"), TEXT("M 19 2 L 8 18 L 15 18 L 12 30 L 25 13 L 18 13 Z")}, {TEXT("feuer"), TEXT("M 16 2 L 21 9 L 25 16 L 24 23 L 19 29 L 13 29 L 8 23 L 7 17 L 11 12 L 13 15 Z M 16 29 L 13 24 L 16 18 L 19 24 Z")}, {TEXT("frost"), TEXT("M 16 3 L 16 29 M 5 10 L 27 22 M 5 22 L 27 10 M 13 5 L 16 9 L 19 5 M 13 27 L 16 23 L 19 27 M 5 14 L 9 12 L 8 8 M 27 18 L 23 20 L 24 24 M 5 18 L 9 20 L 8 24 M 27 14 L 23 12 L 24 8")}, {TEXT("ahnen"), TEXT("A 16 12 7 180 360 M 9 12 L 9 28 L 12.5 25 L 16 28 L 19.5 25 L 23 28 L 23 12 C 13.5 12 1 C 18.5 12 1")},
		{TEXT("sonne"), TEXT("C 16 16 6 M 16 2 L 16 7 M 16 25 L 16 30 M 2 16 L 7 16 M 25 16 L 30 16 M 6 6 L 9.5 9.5 M 26 6 L 22.5 9.5 M 6 26 L 9.5 22.5 M 26 26 L 22.5 22.5")}, {TEXT("gewitter"), WOLKE + TEXT("M 19 20 L 14 26 L 18 26 L 15 31")}, {TEXT("schneefall"), WOLKE + TEXT("C 11 25 1.3 C 17 28 1.3 C 23 25 1.3")}, {TEXT("jahr"), TEXT("A 16 16 12 -50 210 M 27 3 L 23.7 6.8 L 28 9 M 11 22 L 20 10 L 21 19 Z M 11 22 L 17 15")}, {TEXT("erdbeben"), TEXT("M 2 12 L 11 12 L 15 17 L 12 21 L 16 29 M 30 12 L 19 12 L 21 17 L 18 20 L 22 29 M 6 4 L 10 8 M 26 4 L 22 8 M 16 2 L 16 7")},
		{TEXT("meteor"), TEXT("C 11 21 7 C 9 20 1.6 C 13 24 1.2 M 16 14 L 28 3 M 19 19 L 30 10 M 11 12 L 20 3")}, {TEXT("ernte"), TEXT("M 16 30 L 16 4 M 16 11 L 11 6 M 16 11 L 21 6 M 16 16 L 10 11 M 16 16 L 22 11 M 16 21 L 10 16 M 16 21 L 22 16")}, {TEXT("mut"), TEXT("M 16 2 L 18.5 6 L 18.5 20 L 13.5 20 L 13.5 6 Z M 9 20 L 23 20 M 16 20 L 16 29 M 4 6 L 9 9 M 28 6 L 23 9 M 3 14 L 8 14 M 29 14 L 24 14")}, {TEXT("tornado"), TEXT("M 4 5 L 28 5 M 7 10 L 26 10 M 10 15 L 22 15 M 13 20 L 21 20 M 14 25 L 18 25 M 15 29 L 17 29")}, {TEXT("plage"), TEXT("M 4 20 L 12 21 L 23 16 L 23 11 L 12 15 Z C 26 11 2.6 M 12 15 L 8 7 L 19 12 M 10 21 L 7 28 M 16 19 L 17 27 M 21 17 L 25 25")},
		{TEXT("landregen"), WOLKE + TEXT("M 3 30 L 29 30 M 10 22 L 9 26 M 17 22 L 16 26 M 24 22 L 23 26")}, {TEXT("nebel"), TEXT("M 4 8 L 20 8 M 24 8 L 28 8 M 8 14 L 28 14 M 4 20 L 24 20 M 9 26 L 27 26")}, {TEXT("felswall"), TEXT("M 2 28 L 6 13 L 11 8 L 15 16 L 20 4 L 25 12 L 30 28 Z M 11 8 L 12 19 M 20 4 L 21 18")}, {TEXT("erzader"), TEXT("M 16 2 L 23 9 L 23 21 L 16 30 L 9 21 L 9 9 Z M 9 9 L 16 13 L 23 9 M 16 13 L 16 30")}, {TEXT("wahnsinn"), TEXT("A 16 16 2 0 180 A 17.5 16 3.5 180 360 A 16 16 5 0 180 A 17.5 16 6.5 180 360 A 16 16 8 0 180 A 17.5 16 9.5 180 360 A 16 16 11 0 150")},
		{TEXT("sirene"), TEXT("C 9 16 4 A 11 16 9 -55 55 A 11 16 14 -50 50 A 11 16 19 -42 42")}, {TEXT("vulkan"), TEXT("M 2 29 L 12 13 L 20 13 L 30 29 Z M 12 13 L 14 18 L 16 14 L 18 19 L 20 13 M 16 9 L 16 2 M 11 9 L 7 3 M 21 9 L 25 3")}, {TEXT("sternenfall"), TEXT("C 8 22 4 M 12 18 L 20 10 C 21 26 3 M 24 23 L 30 16 C 18 9 2.5 M 21 7 L 26 2")}, {TEXT("flutwelle"), TEXT("M 2 28 L 30 28 A 16 16 11 180 340 M 5 16 L 3 28 A 21 15 5.5 190 390 M 9 22 L 27 22")}, {TEXT("lichtstrahl"), TEXT("M 13 2 L 7 28 M 19 2 L 25 28 M 16 2 L 16 24 M 3 28 L 29 28 M 11 2 L 21 2")}, {TEXT("waechter"), TEXT("C 16 7 4 M 8 14 L 24 14 L 21 23 L 11 23 Z M 8 14 L 4 23 M 24 14 L 28 23 M 13 23 L 12 30 M 19 23 L 20 30")},
		{TEXT("holz"), TEXT("C 8 17 6 C 8 17 2.5 M 8 11 L 25 11 A 25 17 6 -90 90 M 25 23 L 8 23 M 16 15 L 23 15 M 17 19 L 25 19")}, {TEXT("erz"), TEXT("M 4 25 L 8 13 L 17 7 L 26 13 L 29 25 Z M 8 13 L 15 17 L 26 13 M 15 17 L 14 25")}, {TEXT("stein"), TEXT("M 3 27 L 3 19 L 14 19 L 14 27 Z M 16 27 L 16 19 L 29 19 L 29 27 Z M 9 17 L 9 9 L 22 9 L 22 17 Z")}, {TEXT("metall"), TEXT("M 3 25 L 7 16 L 15 16 L 19 25 Z M 13 14 L 17 6 L 25 6 L 29 14 Z M 21 25 L 19 20 L 21 16 L 27 16 L 30 25 Z")}, {TEXT("brot"), TEXT("A 16 16 12 180 360 M 4 16 L 5 24 L 27 24 L 28 16 M 11 8 L 13 14 M 17 7 L 19 13 M 23 10 L 24 15")}, {TEXT("raeucher"), TEXT("M 3 20 L 10 14 L 19 13 L 27 18 L 30 14 L 30 25 L 27 21 L 19 26 L 10 25 Z C 9 19 1 M 11 9 L 13 6 L 11 3 M 18 9 L 20 6 L 18 3")}, {TEXT("wissen"), TEXT("M 16 9 L 16 27 M 16 9 L 11 6 L 4 6 L 4 24 L 11 24 L 16 27 L 21 24 L 28 24 L 28 6 L 21 6 Z")},
		{TEXT("volk"), TEXT("C 16 10 5.5 A 16 29 11 180 360 Z")}, {TEXT("glaube"), TEXT("C 16 16 4.5 A 16 26 17 215 325 A 16 6 17 35 145")}};
	const FString* F = Z.Find(Wort(Id)); return F ? *F : TEXT("C 16 16 9");
}

/** Zeichnet über die Welt: Ringe, Lebensbalken, schwebende Zahlen, Meldungen, Auswahlrahmen. */
class SWelt : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SWelt) {} SLATE_END_ARGS()
	void Construct(const FArguments&, FAnzeige* Z) { A = Z; SetVisibility(EVisibility::HitTestInvisible); SetCanTick(false); ForceVolatile(true); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Aus, int32 Lage, const FWidgetStyle&, bool) const override
	{
		const AGotteshand& H = A->Hand; const APlayerController* C = H.GetWorld() ? H.GetWorld()->GetFirstPlayerController() : nullptr; if (!C || !H.Insel || !H.bLaeuft) return Lage; const float S = 1.f / G.Scale; const auto Punkt = [&](const FVector& P, FVector2f& Q) { FVector2D X; if (!C->ProjectWorldLocationToScreen(P * 100, X)) return false; Q = FVector2f(X) * S; return true; };
		if (H.LotKraft > 0) for (int32 K = 0; K < 9; K++) { FVector2f P, Q; if (Punkt(FMath::Lerp(H.LotA, H.LotB, K / 9.), P) && Punkt(FMath::Lerp(H.LotA, H.LotB, (K + .55) / 9.), Q)) FSlateDrawElement::MakeLines(Aus, Lage, G.ToPaintGeometry(), TArray<FVector2f>{P, Q}, ESlateDrawEffect::None, FLinearColor(1, .90f, .62f, H.LotKraft), true, 2.2f); }
		const auto Kasten = [&](const FVector2f& P, const FVector2f& Gr, const FLinearColor& F) { FSlateDrawElement::MakeBox(Aus, Lage, G.ToPaintGeometry(Gr, FSlateLayoutTransform(P)), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, F); };
		for (const AGotteshand::FRing& R : H.Ringe) { TArray<FVector2f> L; const int32 N = R.R > 6 ? 64 : 24; for (int32 K = 0; K <= N; K++) { const float W = 2 * PI * K / N; FVector P = R.P + FVector(FMath::Cos(W) * R.R, FMath::Sin(W) * R.R, 0); if (R.R > 3) P.Z = FMath::Max(0.f, H.Insel->Hoehe(P.Y, P.X)); P.Z += .12; FVector2f Q; if (Punkt(P, Q)) L.Add(Q); else { if (L.Num() > 1) FSlateDrawElement::MakeLines(Aus, Lage, G.ToPaintGeometry(), L, ESlateDrawEffect::None, R.C, true, R.Dicke); L.Reset(); } } if (L.Num() > 1) FSlateDrawElement::MakeLines(Aus, Lage, G.ToPaintGeometry(), L, ESlateDrawEffect::None, R.C, true, R.Dicke); }
		const FVector Kam = C->PlayerCameraManager ? C->PlayerCameraManager->GetCameraLocation() * .01 : FVector::ZeroVector; for (const Mensch* M : H.Insel->Spiel().leute) { if (!M->Lebt() || M->drin || M->leben >= M->maxLeben * .98f || !(M->Soldat() || M->gewaehlt)) continue; const float Gr = M->art == Kaempfer::Bestie || M->art == Kaempfer::Waechter ? 7.5f : M->art == Kaempfer::Haeuptling || M->art == Kaempfer::Reiter ? 3.2f : 2.2f; const FVector P(M->p.z, M->p.x, FMath::Max(0.f, M->tun == Tun::Flug ? M->hoehe : H.Insel->Hoehe(M->p.x, M->p.z)) + Gr); const double W = FVector::Dist(P, Kam); if (W > 190) continue; FVector2f Q; if (!Punkt(P, Q)) continue; const float B = FMath::Clamp(900.f / float(W), 14.f, 54.f) * (Gr > 3 ? 1.6f : 1); Kasten(Q - FVector2f(B / 2 + 1, 1), FVector2f(B + 2, 6), FLinearColor(0, 0, 0, .6f)); Kasten(Q - FVector2f(B / 2, 0), FVector2f(B * FMath::Clamp(M->leben / M->maxLeben, 0.f, 1.f), 4), M->team == 0 ? FLinearColor(.16f, .65f, .14f) : FLinearColor(.80f, .08f, .04f)); }
		const auto Schreibe = [&](const FString& T, FVector2f P, const FSlateFontInfo& F, FLinearColor Fa) { const FVector2f Gr(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, F)); P.X -= Gr.X / 2; for (const FVector2f& V : {FVector2f(1.5f, 1.5f), FVector2f(-1, 1), FVector2f(0, 2.5f)}) FSlateDrawElement::MakeText(Aus, Lage + 1, G.ToPaintGeometry(Gr, FSlateLayoutTransform(P + V)), T, F, ESlateDrawEffect::None, FLinearColor(0, 0, 0, Fa.A * .6f)); FSlateDrawElement::MakeText(Aus, Lage + 2, G.ToPaintGeometry(Gr, FSlateLayoutTransform(P)), T, F, ESlateDrawEffect::None, Fa); };
		for (const FAnzeige::FSchweber& W : A->Schweber) { FVector2f Q; if (Punkt(W.P, Q)) { FLinearColor F = W.C; F.A = FMath::Min(1.f, W.Rest); Schreibe(W.T, Q, Schrift(1, 24), F); } }
		float Y = 96; const float Mitte = float(G.GetLocalSize().X) / 2; for (int32 K = A->Meldungen.Num() - 1; K >= 0; K--) { const FAnzeige::FMeldung& M = A->Meldungen[K]; FLinearColor F = M.bRot ? Rot : Hell; F.A = FMath::Clamp(M.Rest, 0.f, 1.f); Schreibe(M.T, FVector2f(Mitte, Y), Schrift(1, 25), F); Y += 34; }
		if (!H.Hinweis.IsEmpty()) Schreibe(H.Hinweis, FVector2f(Mitte, float(G.GetLocalSize().Y) - 256), Schrift(1, 24), Hell);
		if (FEinstellungen::Hole().bZeigeRate) Schreibe(FString::Printf(TEXT("%d Bilder/s"), FMath::RoundToInt(A->Rate)), FVector2f(float(G.GetLocalSize().X) - 70, 190), Schrift(1, 19), FLinearColor(.55f, 1, .5f));
		if (H.bRahmen) { const FVector2f P(FVector2D::Min(H.RahmenA, H.RahmenB) * S), Q(FVector2D::Max(H.RahmenA, H.RahmenB) * S); Kasten(P, Q - P, FLinearColor(1, .7f, .2f, .12f)); FSlateDrawElement::MakeLines(Aus, Lage + 1, G.ToPaintGeometry(), TArray<FVector2f>{P, FVector2f(Q.X, P.Y), Q, FVector2f(P.X, Q.Y), P}, ESlateDrawEffect::None, FLinearColor(1, .78f, .35f, .9f), true, 1.5f); }
		return Lage + 2;
	}
private: FAnzeige* A = nullptr;
};
/** Kasten, der Mausklicks abfängt. */
class SFlaeche : public SBorder
{
public:
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); } virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); } virtual FReply OnMouseButtonDoubleClick(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); } virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
};
class SKarte : public SImage
{
public:
	FAnzeige* A = nullptr; bool bZug = false; void Melde(const FGeometry& G, const FPointerEvent& E, bool bR) { A->KarteKlick(G.AbsoluteToLocal(E.GetScreenSpacePosition()) / G.GetLocalSize(), bR); }
	virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override { const bool bR = E.GetEffectingButton() == EKeys::RightMouseButton; Melde(G, E, bR); bZug = !bR; return FReply::Handled().CaptureMouse(SharedThis(this)); } virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { bZug = false; return FReply::Handled().ReleaseMouseCapture(); } virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override { if (bZug) Melde(G, E, false); return FReply::Handled(); }
};
}

// ---------- Bausteine ----------
TSharedRef<STextBlock> FAnzeige::Text(const FString& T, float G, const FLinearColor& C, int32 S, float B) { TSharedRef<STextBlock> W = SNew(STextBlock).Text(FText::FromString(T)).Font(Schrift(S, G)).ColorAndOpacity(C).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .6f)); if (B > 0) W->SetWrapTextAt(B); return W; }
TSharedRef<STextBlock> FAnzeige::Feld(FName N, float G, const FLinearColor& C, int32 S, float B) { TSharedRef<STextBlock> W = Text(FString(), G, C, S, B); Texte.Add(N, W); return W; }
void FAnzeige::Setze(FName N, const FString& T) { if (const auto* W = Texte.Find(N)) (*W)->SetText(FText::FromString(T)); }
void FAnzeige::Farbe(FName N, const FLinearColor& C) { if (const auto* W = Texte.Find(N)) (*W)->SetColorAndOpacity(C); }
void FAnzeige::Tippe(TSharedRef<SWidget> W, TFunction<FString()> T) { Tipps.Add({W, MoveTemp(T)}); }
TSharedRef<SWidget> FAnzeige::Kasten(TSharedRef<SWidget> I, const FMargin& R, float De)
{
	TSharedPtr<FSlateBrush> B = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(Dunkel.R, Dunkel.G, Dunkel.B, De), 9.f, FLinearColor(.48f, .29f, .08f, .55f), 1.2f); Pinsel.Add(B); TSharedRef<SFlaeche> F = SNew(SFlaeche).BorderImage(B.Get()).Padding(R)[I]; Flaechen.RemoveAll([](const TWeakPtr<SWidget>& W) { return !W.IsValid(); }); Flaechen.Add(F); return F;
}
TSharedRef<SWidget> FAnzeige::Knopf(TSharedRef<SWidget> I, TFunction<void()> L, TFunction<FString()> T, int32 Art, TFunction<bool()> Geht, TFunction<bool()> An)
{
	// Art: 0 schlicht, 1 golden
	static FButtonStyle Stil[3]; static bool bDa = false; if (!bDa) { bDa = true; const auto M = [](FLinearColor F, FLinearColor R) { return FSlateRoundedBoxBrush(F, 6.f, R, 1.f); }; for (int32 K = 0; K < 3; K++) { const FLinearColor F = K == 0 ? FLinearColor(.10f, .085f, .065f, .62f) : FLinearColor(.50f, .28f, .055f, K == 1 ? .85f : .75f), R = K == 2 ? FLinearColor(1, .7f, .25f, 1) : FLinearColor(.5f, .33f, .12f, .5f); Stil[K].SetNormal(M(F, R)).SetHovered(M(FLinearColor(F.R * 1.7f, F.G * 1.7f, F.B * 1.7f, .95f), FLinearColor(1, .72f, .30f, .95f))).SetPressed(M(F * .6f, R)).SetDisabled(M(FLinearColor(.03f, .03f, .03f, .5f), FLinearColor(.1f, .1f, .1f, .4f))).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0, 1, 0, 0)); } }
	TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&Stil[Art]).ContentPadding(FMargin(0)).HAlign(HAlign_Center).VAlign(VAlign_Center).IsFocusable(false).OnClicked_Lambda([this, L] { Hand.Klang(TEXT("klick")); L(); return FReply::Handled(); })[I]; if (Geht) B->SetEnabled(TAttribute<bool>::CreateLambda([Geht] { return Geht(); })); if (T) Tippe(B, T);
	if (!An) return B; TSharedRef<FSlateBrush> R = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(.9f, .5f, .08f, .30f), 6.f, FLinearColor(1, .75f, .3f, 1), 2.f); Pinsel.Add(R); return SNew(SOverlay) + SOverlay::Slot()[B] + SOverlay::Slot()[SNew(SImage).Image(&R.Get()).Visibility_Lambda([An] { return An() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })];
}
TSharedRef<SWidget> FAnzeige::TextKnopf(const FString& T, TFunction<void()> L, const FString& Ti, int32 Art, float G, TFunction<bool()> An) { return Knopf(Text(T, G, Hell, 1), MoveTemp(L), Ti.IsEmpty() ? TFunction<FString()>() : TFunction<FString()>([Ti] { return Ti; }), Art, nullptr, MoveTemp(An)); }
void FAnzeige::Schalte(TSharedPtr<SWidget> W, bool bAn) { if (W) W->SetVisibility(bAn ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed); }
bool FAnzeige::Offen(const TSharedPtr<SWidget>& W) const { return W && W->GetVisibility() != EVisibility::Collapsed; }
bool FAnzeige::MausDrauf() const { for (const TWeakPtr<SWidget>& F : Flaechen) if (const TSharedPtr<SWidget> W = F.Pin()) if (W->IsHovered()) return true; return false; }
static TSharedRef<SWidget> Fest(TSharedRef<SWidget> I, float B, float H) { return SNew(SBox).WidthOverride(B).HeightOverride(H)[I]; }
static TSharedRef<SWidget> Bild(const std::string& Id, float G, const FLinearColor& C) { return SNew(SZeichen).Bild(Zeichen(Id)).Groesse(G).Farbe(C); }

// ---------- Teile ----------
TSharedRef<SWidget> FAnzeige::Oben()
{
	TSharedRef<SHorizontalBox> Z = SNew(SHorizontalBox); AGotteshand* H = &Hand; const struct { const char* Id; const TCHAR *N, *T; } V[] = {{"holz", TEXT("Holz"), TEXT("Holzfäller und Bäume aus deiner Hand")}, {"stein", TEXT("Stein"), TEXT("Steinbruch, Felsorte und Steine aus deiner Hand. Für Häuser und Mauern.")}, {"erz", TEXT("Erz"), TEXT("Minen, Erzadern und Brocken aus deiner Hand")}, {"metall", TEXT("Metall"), TEXT("Der Schmelzofen macht es aus Erz und Holz. Für starke Gebäude und hohe Ausbildungen.")}, {"ernte", TEXT("Nahrung"), TEXT("Frisches wird zuerst gegessen und verdirbt, im Winter am schnellsten. Kornfelder, Fischer, Wildgründe, Manna.")}, {"brot", TEXT("Brot"), TEXT("Backt die Bäckerei aus Nahrung. Verdirbt nie und macht satter.")}, {"raeucher", TEXT("Rauchware"), TEXT("Macht das Räucherhaus aus Nahrung. Verdirbt nie und macht satter: der beste Wintervorrat.")}, {"volk", TEXT("Volk"), TEXT("Wohnhäuser schaffen Platz für Kinder")}};
	for (const auto& Q : V) { const FString T = Q.T; const bool bVolk = FCStringAnsi::Strcmp(Q.Id, "volk") == 0; TSharedRef<SWidget> W = SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 7, 0)[Bild(Q.Id, 28, Gold)] + SHorizontalBox::Slot().AutoWidth()[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Text(Q.N, 14, Matt)] + SVerticalBox::Slot().AutoHeight()[Feld(Q.Id, 22, Hell)]]; W->SetVisibility(EVisibility::Visible); Tippe(W, [T, H, bVolk] { return bVolk ? T : T + FString::Printf(TEXT("\nPlatz im Lager: %d"), H->Insel->Spiel().Lagerplatz()); }); Z->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(bVolk || FCStringAnsi::Strcmp(Q.Id, "raeucher") == 0 ? 103 : 84)[W]]; }
	TSharedPtr<FSlateBrush> G0 = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(1, 1, 1, .09f), 6.f), G1 = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(.92f, .55f, .12f), 6.f); Pinsel.Add(G0); Pinsel.Add(G1);
	TSharedRef<SWidget> Gl = SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 9, 0)[Bild("glaube", 34, Gold)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Feld(TEXT("glaube"), 20, FLinearColor(1, .72f, .28f))] + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[SNew(SBox).WidthOverride(190).HeightOverride(12)[SNew(SOverlay) + SOverlay::Slot()[SNew(SImage).Image(G0.Get())] + SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride_Lambda([H] { const Simulation& S = H->Insel->Spiel(); return FOptionalSize(FMath::Clamp(190 * S.glaube / FMath::Max(1, S.MaxGlaube()), 12.f, 190.f)); })[SNew(SImage).Image(G1.Get())]]]]];
	Gl->SetVisibility(EVisibility::Visible); Tippe(Gl, [] { return FString(TEXT("Glaube bezahlt Wunder. Betende, Tempel und Schreine bringen ihn.")); }); Z->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(236)[Gl]]; Z->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(262)[Feld(TEXT("zeit"), 18, Hell, 0)]]; return Kasten(Z, FMargin(20, 7));
}
TSharedRef<SWidget> FAnzeige::ZeitFeld()
{
	AGotteshand* H = &Hand; TSharedRef<SSlider> Sl = SAssignNew(Zeit, SSlider).Value(.32f).SliderHandleColor(FLinearColor(1, .68f, .22f)).SliderBarColor(FLinearColor(1, 1, 1, .35f)).IsFocusable(false).OnValueChanged_Lambda([H](float V) { H->Insel->Spiel().tag = FMath::Min(V, .999f); }); Tippe(Sl, [] { return FString(TEXT("Tag und Nacht selbst einstellen")); });
	TSharedRef<SHorizontalBox> T = SNew(SHorizontalBox); const float V[] = {0, 1, 2, 4}; const TCHAR* const N[] = {TEXT("II"), TEXT("1x"), TEXT("2x"), TEXT("4x")}; for (int32 K = 0; K < 4; K++) { const float W = V[K]; T->AddSlot().FillWidth(1).Padding(2, 0)[SNew(SBox).HeightOverride(30)[TextKnopf(N[K], [H, W] { H->Insel->Tempo = W; }, K ? TEXT("Spieltempo") : TEXT("Pause (P)"), 0, 19, [H, W] { return H->Insel->Tempo == W; })]]; }
	TSharedRef<SWidget> Halt = Knopf(Feld(TEXT("halt"), 19, Hell), [H] { bool& B = H->Insel->Spiel().sonneHaelt; B = !B; }, [] { return FString(TEXT("Hält die Sonne an, das Leben geht weiter")); });
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(2, 0, 2, 6)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Text(TEXT("Tageszeit"), 18, Matt)] + SHorizontalBox::Slot().FillWidth(1).Padding(12, 0, 0, 0).VAlign(VAlign_Center)[Sl]] + SVerticalBox::Slot().AutoHeight().Padding(2, 0, 2, 6)[SNew(SBox).HeightOverride(30)[Halt]] + SVerticalBox::Slot().AutoHeight()[T], FMargin(12, 9))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Kasten(SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 4, 0)[SNew(SBox).HeightOverride(32)[TextKnopf(TEXT("Menü"), [this] { Menue->Zeige(ESeite::Haupt); }, TEXT("Speichern, Laden, Einstellungen (Esc)"), 1, 18)]] + SHorizontalBox::Slot().FillWidth(.7f)[SNew(SBox).HeightOverride(32)[TextKnopf(TEXT("Hilfe"), [this] { Schalte(Hilfe, !Offen(Hilfe)); }, TEXT("Alle Tasten (F1)"), 0, 18)]], FMargin(8, 7))];
}
TSharedRef<SWidget> FAnzeige::WunderLeiste()
{
	AGotteshand* H = &Hand; TSharedRef<SUniformGridPanel> G = SNew(SUniformGridPanel).SlotPadding(FMargin(2.5f)); int32 N = 0; for (const WunderArt& W : Daten::Wunder())
	{
		const WunderArt* P = &W; const auto Geht = [H, P] { const Simulation& S = H->Insel->Spiel(); return S.glaube >= S.WunderKosten(*P); }; const FLinearColor C = W.gesinnung < 0 ? FLinearColor(1, .36f, .16f) : FLinearColor(1, .74f, .32f);
		TSharedRef<SWidget> I = SNew(SBox).WidthOverride(56).HeightOverride(56)[SNew(SOverlay) + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 7)[SNew(SZeichen).Bild(Zeichen(W.id)).Groesse(34).Farbe_Lambda([Geht, C] { return Geht() ? C : FLinearColor(.28f, .26f, .23f); })] + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 5, 1)[SNew(STextBlock).Font(Schrift(1, 15)).ColorAndOpacity(Hell).Text_Lambda([H, P] { return FText::AsNumber(H->Insel->Spiel().WunderKosten(*P)); })] + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(5, 0, 0, 0)[Text(W.taste == ' ' ? FString() : FString::Chr(TCHAR(W.taste)), 14, Matt, 1)]];
		G->AddSlot(N % 11, N / 11)[Knopf(I, [H, P] { H->WaehleWunder(*P); }, [H, P] { return FString::Printf(TEXT("%s   %d Glaube\n%s"), *Wort(P->name), H->Insel->Spiel().WunderKosten(*P), *Wort(P->text)); }, 0, nullptr, [H, P] { return H->Wunder == P; })]; N++;
	}
	return Kasten(SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[G] + SHorizontalBox::Slot().AutoWidth().Padding(9, 2, 2, 2)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Fest(TextKnopf(TEXT("Bauen (B)"), [this] { ZeigeBau(); }, TEXT("Gebäude auswählen"), 1, 23), 152, 56)] + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)[Fest(TextKnopf(TEXT("Forschung (F)"), [this] { ZeigeForschung(); }, TEXT("Neue Gebäude, Rezepte und Fähigkeiten"), 1, 21), 152, 56)] + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)[Fest(TextKnopf(TEXT("Soldaten (G)"), [H] { H->WaehleSoldaten(); }, TEXT("Alle Soldaten auswählen"), 0, 21), 152, 56)]], FMargin(8, 7));
}
TSharedRef<SWidget> FAnzeige::Links()
{
	AGotteshand* H = &Hand; TSharedRef<SVerticalBox> A = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[Text(TEXT("Wer macht was?"), 19, Matt)]; const TCHAR* const RN[] = {TEXT("Holz"), TEXT("Erz"), TEXT("Nahrung"), TEXT("Bau"), TEXT("Gebet"), TEXT("Soldaten")};
	for (int32 K = 0; K < 6; K++)
	{
		TSharedRef<SHorizontalBox> Z = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Text(RN[K], 21, Hell)]; const auto Kn = [&](const TCHAR* T, int32 R, const TCHAR* Ti) { Z->AddSlot().AutoWidth()[Fest(TextKnopf(T, [H, K, R] { H->Insel->Spiel().SetzeRolle(Rolle(K), R); }, Ti, 0, 22), 34, 28)]; }; if (K < 5) Kn(TEXT("-"), -1, TEXT("Eine Person abziehen"));
		Z->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(50).HAlign(HAlign_Center)[Feld(*FString::Printf(TEXT("r%d"), K), 22, Hell)]]; if (K < 5) Kn(TEXT("+"), 1, TEXT("Eine Person mehr")); else Z->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(34)]; A->AddSlot().AutoHeight().Padding(0, 2)[Z];
	}
	TSharedRef<SVerticalBox> B = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[Text(TEXT("Aztekenstädte"), 19, Matt)]; int32 N = 0;
	for (const Stadt& S : Hand.Insel->Spiel().staedte) { const V2 P = S.p; B->AddSlot().AutoHeight().Padding(0, 2)[Knopf(SNew(SBox).WidthOverride(286).HeightOverride(31).Padding(FMargin(10, 0)).VAlign(VAlign_Center)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Text(Wort(S.name), 20, Hell)] + SHorizontalBox::Slot().AutoWidth()[Feld(*FString::Printf(TEXT("s%d"), N), 20, FLinearColor(1, .72f, .28f))]], [H, P] { H->Kamera->Springe(P.x, P.z, 90); }, [] { return FString(TEXT("Hinspringen. Wunder in der Nähe und Siege machen Eindruck.")); })]; N++; }
	TSharedRef<SWidget> Auf = Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Feld(TEXT("auftrag"), 23, FLinearColor(1, .72f, .28f), 2)] + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)[Feld(TEXT("auftragT"), 19, Hell, 0, 284)], FMargin(16, 10));
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Auf] + SVerticalBox::Slot().AutoHeight().Padding(0, 9, 0, 0)[Kasten(A, FMargin(16, 9))] + SVerticalBox::Slot().AutoHeight().Padding(0, 9, 0, 0)[Kasten(B, FMargin(15, 9))];
}
TSharedRef<SWidget> FAnzeige::Karte()
{
	constexpr int32 N = 240; Grund.SetNum(N * N); const Welt& W = Hand.Insel->Karte(); KartenBild = TStrongObjectPtr<UTexture2D>(UTexture2D::CreateTransient(N, N, PF_B8G8R8A8)); KartenBild->SRGB = true; KartenBild->UpdateResource(); KartenPinsel.SetResourceObject(KartenBild.Get()); KartenPinsel.ImageSize = FVector2D(N, N); KartenPinsel.DrawAs = ESlateBrushDrawType::Image;
	for (int32 J = 0; J < N; J++) for (int32 I = 0; I < N; I++) { const float X = (I + .5f) / N * 1200 - 600, Z = 600 - (J + .5f) / N * 1200, H = W.H(X, Z); FLinearColor C; if (H < 0) C = FMath::Lerp(FLinearColor(.06f, .22f, .26f), FLinearColor(.008f, .035f, .07f), FMath::Clamp(-H / 9, 0.f, 1.f)); else { C = H < 2 ? FLinearColor(.58f, .46f, .25f) : H > 34 ? FLinearColor(.62f, .64f, .68f) : FMath::Lerp(FLinearColor(.085f, .15f, .032f), FLinearColor(.20f, .17f, .11f), FMath::Clamp((H - 8) / 22, 0.f, 1.f)); C *= FMath::Clamp(1 + (W.H(X - 4, Z + 4) - W.H(X + 4, Z - 4)) * .09f, .4f, 1.6f); } C.A = 1; Grund[J * N + I] = C.ToFColor(true); }
	for (const Baum& B : W.baeume) { const int32 I = int32((B.p.x + 600) / 1200 * N), J = int32((600 - B.p.z) / 1200 * N); if (I < 0 || J < 0 || I >= N || J >= N) continue; FColor& C = Grund[J * N + I]; C = FColor(uint8(C.R * .72f), uint8(C.G * .84f), uint8(C.B * .68f)); }
	TSharedRef<SKarte> K = SNew(SKarte).Image(&KartenPinsel); K->A = this; return Kasten(Fest(K, 246, 246), FMargin(8));
}
void FAnzeige::KarteKlick(const FVector2D& U, bool bR) { const V2 P{FMath::Clamp(float(U.X) * 1200 - 600, -560.f, 560.f), FMath::Clamp(600 - float(U.Y) * 1200, -560.f, 560.f)}; if (bR) { if (!Hand.Auswahl().empty()) Hand.Befehl(P); } else Hand.Kamera->Springe(P.x, P.z); }
void FAnzeige::MaleKarte()
{
	constexpr int32 N = 240; if (!KartenBild) return; FColor* B = static_cast<FColor*>(FMemory::Malloc(N * N * 4)); FMemory::Memcpy(B, Grund.GetData(), N * N * 4); const auto P = [&](V2 O, int32 R, FColor C) { const int32 X = int32((O.x + 600) / 1200 * N), Y = int32((600 - O.z) / 1200 * N); for (int32 J = -R; J <= R; J++) for (int32 I = -R; I <= R; I++) if (X + I >= 0 && Y + J >= 0 && X + I < N && Y + J < N) B[(Y + J) * N + X + I] = C; };
	const FColor Blau(80, 170, 255), Ro(255, 70, 50), Grau(235, 225, 190); const Simulation& S = Hand.Insel->Spiel(); for (const Ort& O : S.orte) { P(O.p, 2, FColor(20, 20, 20)); P(O.p, 1, O.team == 0 ? Blau : O.team == 1 ? Ro : Grau); } for (const Bau* Q : S.bauten) if (Q->steht) P(Q->p, Q->art->id == "pyramide" ? 3 : 1, Q->team == 0 ? FColor(190, 225, 255) : FColor(190, 50, 35)); for (const Mensch* M : S.leute) if (M->Lebt() && (M->team == 0 || M->ueberfall)) P(M->p, 0, M->team == 0 ? M->gewaehlt ? FColor(255, 220, 80) : Blau : Ro); P(S.welt.start, 2, FColor(255, 200, 80));
	const FVector2D Z = Hand.Kamera->Mitte; const float D = FMath::Clamp(Hand.Kamera->Weite * .55f, 14.f, 200.f), Dr = FMath::DegreesToRadians(Hand.Kamera->Dreh); for (int32 K = 0; K < 60; K++) P({float(Z.X) + FMath::Cos(K * .105f) * D, float(Z.Y) + FMath::Sin(K * .105f) * D}, 0, FColor::White); for (int32 K = 0; K < 9; K++) P({float(Z.X) + FMath::Sin(Dr) * D * (1 + K * .05f), float(Z.Y) + FMath::Cos(Dr) * D * (1 + K * .05f)}, 0, FColor(255, 210, 90));
	FUpdateTextureRegion2D* R = new FUpdateTextureRegion2D(0, 0, 0, 0, N, N); KartenBild->UpdateTextureRegions(0, 1, R, N * 4, 4, reinterpret_cast<uint8*>(B), [](uint8* Da, const FUpdateTextureRegion2D* Re) { FMemory::Free(Da); delete Re; });
}
TSharedRef<SWidget> FAnzeige::BauListe()
{
	TSharedRef<SHorizontalBox> R = SNew(SHorizontalBox); const TCHAR* const N[] = {TEXT("Wohnen"), TEXT("Wirtschaft"), TEXT("Militär"), TEXT("Glaube")}; for (int32 K = 0; K < 4; K++) R->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[Fest(TextKnopf(N[K], [this, K] { Gruppe = K; FuelleBau(); }, FString(), 0, 22, [this, K] { return Gruppe == K; }), 172, 40)]; R->AddSlot().FillWidth(1).HAlign(HAlign_Right)[Fest(TextKnopf(TEXT("Schließen"), [this] { Schalte(BauFenster, false); }, FString(), 0, 21), 140, 40)];
	return Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[R] + SVerticalBox::Slot().AutoHeight()[SAssignNew(BauInhalt, SBox).WidthOverride(1078)], FMargin(16, 14), .95f);
}
void FAnzeige::FuelleBau()
{
	AGotteshand* H = &Hand; TSharedRef<SUniformGridPanel> G = SNew(SUniformGridPanel).SlotPadding(FMargin(3)); int32 N = 0; for (const BauArt& A : Daten::Bauten())
	{
		if (int32(A.gruppe) != Gruppe || !A.baubar) continue; const BauArt* P = &A; const FName Id(*Wort(A.id)); TSharedRef<SWidget> Bi = SNew(SBox); if (const TObjectPtr<UTexture2D>* T = Hand.Bilder.Find(Id)) { TSharedPtr<FSlateBrush>& B = BauPinsel.FindOrAdd(Id); if (!B) { B = MakeShared<FSlateBrush>(); B->SetResourceObject(T->Get()); B->ImageSize = FVector2D(104, 104); } Bi = SNew(SImage).Image(B.Get()); }
		const FString Ko = Wort(A.Kosten().Text()); const int32 Fo = A.forschung.empty() ? -1 : Simulation::ForschungNr(A.forschung.c_str()); const FString Erst = Fo >= 0 ? FString(UTF8_TO_TCHAR(Daten::Forschung()[size_t(Fo)].name)) : FString(); const auto Frei = [H, P] { return H->Insel->Spiel().Erlaubt(*P); };
		TSharedRef<SWidget> Blass = SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush")).Padding(0).Visibility(EVisibility::HitTestInvisible).ColorAndOpacity_Lambda([Frei] { return Frei() ? FLinearColor::White : FLinearColor(.30f, .30f, .34f, .75f); })[Bi];
		G->AddSlot(N % 8, N / 8)[Knopf(SNew(SBox).WidthOverride(128).HeightOverride(154)[SNew(SVerticalBox) + SVerticalBox::Slot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Fest(Blass, 92, 92)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(Wort(A.name), 17, Hell, 1)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 5)[SNew(STextBlock).Font(Schrift(0, 14)).WrapTextAt(122).Justification(ETextJustify::Center).Text_Lambda([Frei, Ko, Erst] { return FText::FromString(Frei() ? Ko : TEXT("Erst: ") + Erst); }).ColorAndOpacity_Lambda([H, P, Frei] { return FSlateColor(!Frei() ? FLinearColor(.55f, .62f, .85f) : H->Insel->Spiel().Fehlt(P->Kosten()).empty() ? Matt : Rot); })]], [this, H, P, Frei] { Schalte(BauFenster, false); if (Frei()) H->WaehlePlan(*P); else ZeigeForschung(); }, [P, Frei, Erst] { return Wort(P->name) + TEXT("\n") + Wort(P->text) + (Frei() ? FString() : TEXT("\nGesperrt: Erst ") + Erst + TEXT(" erforschen.")); })]; N++;
	}
	BauInhalt->SetContent(G);
}
void FAnzeige::NeueBilder() { BauPinsel.Empty(); FuelleBau(); }
void FAnzeige::ZeigeBau() { const bool b = !Offen(BauFenster); Schalte(BauFenster, b); if (b) { Schalte(Forschfenster, false); Hand.Abbrechen(); FuelleBau(); } }
static FString BauText(const Bau& B, const Simulation& S)
{
	FString T; if (B.Fertig()) { T = FString::Printf(TEXT("Zustand %d %%"), FMath::CeilToInt(B.leben / B.art->leben * 100)); if (B.art->plaetze) { int32 N = 0; for (const Mensch* M : S.leute) if (M->Lebt() && M->bau == &B) N++; T += FString::Printf(TEXT(", %d/%d Leute"), N, B.art->plaetze); } } else T = FString::Printf(TEXT("Im Bau: %d %%"), FMath::FloorToInt(B.fortschritt * 100));
	if (B.team == 0 && B.Fertig() && B.art->schule) { int32 N = 0; float R = 1e9f; for (const Mensch* M : S.leute) if (M->Lebt() && M->schule == &B) { N++; if (M->drin) R = FMath::Min(R, M->zeit); } if (N) T += FString::Printf(TEXT(", %d lernen"), N) + (R < 1e8f ? FString::Printf(TEXT(", noch %d s"), FMath::CeilToInt(FMath::Max(0.f, R))) : FString()); }
	if (B.team == 0 && B.Fertig()) if (const Rezept* R = S.AktivesRezept(B)) T += FString::Printf(TEXT("\nRezept: %s (%d %s%s ergeben %d %s)"), UTF8_TO_TCHAR(R->name), R->menge, UTF8_TO_TCHAR(Daten::VorratName[int(R->roh)]), R->holz ? *FString::Printf(TEXT(" und %d Holz"), R->holz) : TEXT(""), R->ertrag, UTF8_TO_TCHAR(Daten::VorratName[int(R->aus)]));
	if (B.team == 0 && B.Ist("akademie") && S.forscht >= 0) T += FString::Printf(TEXT("\nErforscht wird: %s, noch %d s"), UTF8_TO_TCHAR(Daten::Forschung()[size_t(S.forscht)].name), FMath::CeilToInt(S.forschRest / S.ForschTempo()));
	return T + (B.schlange.empty() ? TEXT("\n") + Wort(B.art->text) : FString::Printf(TEXT("\nAusbildung: noch %d s"), FMath::CeilToInt(B.ausbildung)));
}
/** Wer ist ausgewählt? Einer mit Werdegang, mehrere nach Klassen gezählt. */
static FString LeuteText(const std::vector<Mensch*>& L, const Simulation& S)
{
	const FString Ende = TEXT("\nRechtsklick auf Boden, Ort, Gebäude oder Feinde gibt den Befehl. Auf eine Schule: ausbilden."); if (L.size() == 1) { const Mensch& M = *L[0]; FString T = Wort(M.name) + TEXT(", ") + Wort(S.Titel(M)) + FString::Printf(TEXT(", Leben %d / %d"), FMath::CeilToInt(M.leben), FMath::RoundToInt(M.maxLeben)), G; for (int32 K = 0; K < 4; K++) if (M.schulen >> K & 1) G += (G.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(UTF8_TO_TCHAR(Daten::SchulName[K])); return T + (G.IsEmpty() ? FString(TEXT("\nNoch ohne Ausbildung")) : TEXT("\nAusgebildet: ") + G) + Ende; }
	TMap<FString, int32> Z; for (const Mensch* M : L) Z.FindOrAdd(Wort(S.Titel(*M)))++; Z.ValueSort([](int32 A, int32 B) { return A > B; }); FString T; int32 N = 0; for (const auto& P : Z) { if (N++ == 5) { T += TEXT(" ..."); break; } T += (T.IsEmpty() ? TEXT("") : TEXT(", ")) + FString::Printf(TEXT("%d "), P.Value) + P.Key; } return T + Ende;
}
/** Was aus wem an dieser Schule wird, für den Hinweis am Knopf. */
static FString WegText(int32 Schule, bool bSoldat, int32 Stamm)
{
	const StammArt& St = Daten::Stamm(Stamm); if (!bSoldat) return FString(TEXT("Ein Dorfbewohner wird ")) + UTF8_TO_TCHAR(St.klassen[Schule]); FString T = TEXT("Der nächste Soldat lernt dazu:"); for (const int32 S : {1, 2, 4, 8, 3, 5, 9, 11}) if (!(S & Schule)) T += TEXT("\n") + FString(UTF8_TO_TCHAR(St.klassen[S])) + TEXT(" wird ") + UTF8_TO_TCHAR(St.klassen[S | Schule]); return T;
}
static FString OrtText(const Ort& O) { return O.team == 0 ? FString(TEXT("Gehört dir.")) + (O.stufe > 1 ? TEXT(" Außenposten steht.") : TEXT("")) + TEXT(" Leute hier arbeiten von selbst.") : O.team == 1 ? FString(TEXT("Von Azteken besetzt. Schicke Soldaten.")) : FString::Printf(TEXT("Frei. Schicke Leute hin, um ihn zu beanspruchen: %d %%"), FMath::RoundToInt(FMath::Max(0.f, O.anspruch) * 100)); }
void FAnzeige::FuelleWahl()
{
	AGotteshand* H = &Hand; Simulation& S = Hand.Insel->Spiel(); Bau* B = Hand.WahlBau; Ort* O = B ? nullptr : Hand.WahlOrt; const int32 N = B || O ? 0 : int32(Hand.Auswahl().size()); const void* Was = B ? static_cast<const void*>(B) : O; const int32 Stand = B ? (B->Fertig() ? 1 : 0) + int32(B->schlange.size()) * 2 + B->team * 100 : O ? O->team + O->stufe * 10 : N; const FString T = B ? BauText(*B, S) : O ? OrtText(*O) : N ? LeuteText(Hand.Auswahl(), S) : FString();
	if (Was == WahlWas && Stand == WahlStand) { Setze(TEXT("wahl"), T); return; } WahlWas = Was; WahlStand = Stand; Schalte(Wahl, Was || N); if (!Was && !N) return;
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Text(B ? Wort(B->art->name) : O ? FString(UTF8_TO_TCHAR(Daten::OrtName[int(O->art)])) : FString::Printf(TEXT("%d ausgewählt"), N), 26, FLinearColor(1, .72f, .28f), 2)] + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[Feld(TEXT("wahl"), 19, Hell, 0, 326)]; TSharedRef<SHorizontalBox> K = SNew(SHorizontalBox);
	if (B && B->team == 0 && B->Fertig() && B->art->schule) for (const bool bSo : {false, true}) K->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Fest(Knopf(Text(bSo ? TEXT("Soldat") : TEXT("Dorfbewohner"), 20, Hell, 1), [H, B, bSo] { const FString F = Wort(H->Insel->Spiel().Rufe(*B, bSo)); if (!F.IsEmpty()) H->Melde(F, true); }, [H, B, bSo] { Simulation& Q = H->Insel->Spiel(); Mensch Probe; FString T2 = WegText(B->art->schule, bSo, Q.stamm); if (!bSo) T2 += TEXT("\nKostet ") + Wort(Q.Lehrgeld(Probe, B->art->schule).Text()); return T2; }, 1), 159, 46)];
	else if (B && B->team == 0 && B->Fertig()) for (int32 I = 0; I < int32(B->art->ausbildung.size()); I++) { const Ausbildung& X = B->art->ausbildung[size_t(I)]; int32 C = 0; for (const Kaempfer Q : B->schlange) C += Q == X.art; const FString Na = FString(UTF8_TO_TCHAR(Daten::Kampf(X.art).name)) + (C ? FString::Printf(TEXT(" (%d)"), C) : FString()); K->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Fest(TextKnopf(Na, [H, B, I] { const FString F = Wort(H->Insel->Spiel().Ausbilden(*B, I)); if (!F.IsEmpty()) H->Melde(F, true); }, FString::Printf(TEXT("Kostet %d Holz, %d Erz, %d Nahrung"), X.holz, X.erz, X.nahrung), 1, 20), 159, 46)]; }
	if (O && O->team == 0 && O->stufe < 2) K->AddSlot().AutoWidth()[Fest(TextKnopf(TEXT("Außenposten (40 Holz, 20 Stein)"), [H, O] { const FString F = Wort(H->Insel->Spiel().BaueAussenposten(*O)); if (!F.IsEmpty()) H->Melde(F, true); }, TEXT("Mehr Ertrag und ein Wachturm am Ort"), 1, 20), 326, 46)];
	if (!Was) { K->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Fest(TextKnopf(TEXT("Heimgehen"), [H] { H->Heimgehen(); }, TEXT("Wieder an die gewohnte Arbeit")), 159, 46)]; K->AddSlot().AutoWidth()[Fest(TextKnopf(TEXT("Abwählen"), [H] { H->KeineAuswahl(); }), 159, 46)]; }
	V->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[K]; WahlInhalt->SetContent(V); Setze(TEXT("wahl"), T);
}

/** Linien zwischen den Karten des Forschungsbaums. */
class SFaeden : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFaeden) {} SLATE_END_ARGS()
	static constexpr float B = 214, Hoehe = 112, DX = 26, DY = 24; AGotteshand* H = nullptr; void Construct(const FArguments&, AGotteshand* Z) { H = Z; ForceVolatile(true); SetVisibility(EVisibility::HitTestInvisible); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(5 * (B + DX) - DX, 4 * (Hoehe + DY) - DY); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Aus, int32 Lage, const FWidgetStyle&, bool) const override
	{
		const auto& L = Daten::Forschung(); const Simulation& S = H->Insel->Spiel(); for (int32 N = 0; N < int32(L.size()); N++) for (const char* V : {L[size_t(N)].vor1, L[size_t(N)].vor2})
		{
			if (!*V) continue; const int32 M = Simulation::ForschungNr(V); if (M < 0) continue; const auto Ecke = [](int32 K) { return FVector2f((K % 5) * (B + DX), (K / 5) * (Hoehe + DY)); }; const FVector2f Z = Ecke(N), W = Ecke(M); TArray<FVector2f> P; if (Z.X > W.X) { const FVector2f A(W.X + B, W.Y + Hoehe * .5f), E(Z.X, Z.Y + Hoehe * .5f); P = {A, A + FVector2f(DX * .5f, 0), FVector2f(A.X + DX * .5f, FMath::Abs(E.Y - A.Y) < 1 ? E.Y : Z.Y - DY * .5f), FVector2f(E.X - DX * .5f, FMath::Abs(E.Y - A.Y) < 1 ? E.Y : Z.Y - DY * .5f), E - FVector2f(DX * .5f, 0), E}; } else { const float X = Z.X + B + DX * .35f; P = {FVector2f(W.X + B, W.Y + Hoehe * .5f), FVector2f(X, W.Y + Hoehe * .5f), FVector2f(X, Z.Y + Hoehe * .5f), FVector2f(Z.X + B, Z.Y + Hoehe * .5f)}; }
			FSlateDrawElement::MakeLines(Aus, Lage, G.ToPaintGeometry(), P, ESlateDrawEffect::None, S.Kann(V) ? FLinearColor(1, .70f, .25f, .9f) : FLinearColor(.45f, .42f, .36f, .6f), true, 2.f);
		}
		return Lage + 1;
	}
};
TSharedRef<SWidget> FAnzeige::ForschBild()
{
	AGotteshand* H = &Hand; TSharedRef<SConstraintCanvas> C = SNew(SConstraintCanvas); const auto& L = Daten::Forschung(); for (int32 N = 0; N < int32(L.size()); N++)
	{
		const ForschungArt* Q = &L[size_t(N)]; const auto Lage = [H, N, Q] { const Simulation& S = H->Insel->Spiel(); if (S.wissen >> N & 1) return 3; if (S.forscht == N) return 2; for (const char* V : {Q->vor1, Q->vor2}) if (*V && !S.Kann(V)) return 0; return 1; }; // 3 bekannt, 2 läuft, 1 möglich, 0 gesperrt
		TSharedRef<SWidget> I = SNew(SBox).WidthOverride(SFaeden::B).HeightOverride(SFaeden::Hoehe).Padding(FMargin(10, 6))[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Font(Schrift(1, 20)).Text(FText::FromString(UTF8_TO_TCHAR(Q->name))).ColorAndOpacity_Lambda([Lage] { const int32 Z = Lage(); return FSlateColor(Z == 3 ? FLinearColor(1, .72f, .28f) : Z ? Hell : FLinearColor(.42f, .40f, .36f)); })]
			+ SVerticalBox::Slot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Font(Schrift(0, 15)).WrapTextAt(192).Justification(ETextJustify::Center).Text(FText::FromString(UTF8_TO_TCHAR(Q->text))).ColorAndOpacity_Lambda([Lage] { return FSlateColor(Lage() ? FLinearColor(.72f, .67f, .57f) : FLinearColor(.34f, .32f, .29f)); })]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[SNew(STextBlock).Font(Schrift(1, 15)).Text_Lambda([H, Lage, Q] { const int32 Z = Lage(); const Simulation& S = H->Insel->Spiel(); return FText::FromString(Z == 3 ? FString(TEXT("Erforscht")) : Z == 2 ? FString::Printf(TEXT("Noch %d s"), FMath::CeilToInt(S.forschRest / S.ForschTempo())) : Wort(Q->preis.Text())); }).ColorAndOpacity_Lambda([H, Lage, Q] { const int32 Z = Lage(); return FSlateColor(Z == 3 ? FLinearColor(.35f, .75f, .30f) : Z == 2 ? FLinearColor(1, .72f, .28f) : Z == 0 ? FLinearColor(.34f, .32f, .29f) : H->Insel->Spiel().Fehlt(Q->preis).empty() ? Hell : Rot); })]]];
		C->AddSlot().Anchors(FAnchors(0, 0)).Alignment(FVector2D(0, 0)).Offset(FMargin((N % 5) * (SFaeden::B + SFaeden::DX), (N / 5) * (SFaeden::Hoehe + SFaeden::DY), SFaeden::B, SFaeden::Hoehe))[Knopf(I, [H, N, Q] { const FString F = Wort(H->Insel->Spiel().Erforsche(N)); if (!F.IsEmpty()) H->Melde(F, true); else { H->Melde(TEXT("Erforscht wird: ") + FString(UTF8_TO_TCHAR(Q->name)), false); H->Klang(TEXT("fertig"), .4f); } }, nullptr, 0, nullptr, [Lage] { return Lage() >= 2; })];
	}
	TSharedRef<SHorizontalBox> Kopf = SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Text(TEXT("Forschung"), 36, FLinearColor(1, .72f, .28f), 2)] + SHorizontalBox::Slot().FillWidth(1).Padding(26, 0).VAlign(VAlign_Center)[Feld(TEXT("forsch"), 19, Matt, 0)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Fest(TextKnopf(TEXT("Schließen"), [this] { Schalte(Forschfenster, false); }, FString(), 0, 21), 140, 40)];
	return Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[Kopf] + SVerticalBox::Slot().AutoHeight()[SNew(SOverlay) + SOverlay::Slot()[SNew(SFaeden, H)] + SOverlay::Slot()[C]], FMargin(24, 18, 32, 22), .96f);
}
void FAnzeige::ZeigeForschung() { const bool b = !Offen(Forschfenster); Schalte(Forschfenster, b); if (b) { Schalte(BauFenster, false); Schalte(Hilfe, false); Hand.Abbrechen(); } }
void FAnzeige::HilfeZeilen(TSharedRef<SVerticalBox> V)
{
	const TCHAR* const Z[][2] = {{TEXT("Linke Maustaste"), TEXT("Greifen und werfen, was am Boden aufleuchtet: Menschen, Bäume, Steine, Erz aus Adern, Nahrung aus Wildgründen. Auf freiem Boden: Rahmen ziehen und Leute auswählen.")}, {TEXT("Rechte Maustaste"), TEXT("Befehl an die Ausgewählten: hingehen, angreifen, Ort beanspruchen, arbeiten.")}, {TEXT("Leute absetzen"), TEXT("Wer auf ein Feld, einen Wald oder eine Baustelle gesetzt wird, arbeitet dort. Auf einer Schule abgesetzt, lernt er.")}, {TEXT("Ausbildung"), TEXT("Kaserne, Schießplatz, Reitstall und Tempel lehren nacheinander: Jede weitere Schule macht aus Soldaten eine höhere Klasse, bis zum Meister aller vier.")}, {TEXT("Vorräte"), TEXT("Was die Hand am Lagerfeuer oder Lagerhaus fallen lässt, wird Vorrat. Frisches verdirbt, Brot und Räucherware halten: Sorge vor dem Winter vor.")}, {TEXT("WASD, Bildrand"), TEXT("Kamera bewegen. Umschalt macht sie schneller, Leertaste springt zum Dorf.")}, {TEXT("Q, E, mittlere Taste"), TEXT("Kamera drehen und neigen. Mausrad: näher und weiter.")}, {TEXT("B, R, T"), TEXT("Bauen, Gebäude drehen, in festen Schritten drehen. Umschalt baut mehrere.")}, {TEXT("1 bis 0, F, G, P"), TEXT("Wunder, Forschung, alle Soldaten auswählen, Pause.")}, {TEXT("Esc, F1"), TEXT("Abbrechen oder Menü öffnen, diese Hilfe.")}, {TEXT("F5, F9"), TEXT("Schnell speichern, Schnellspeicher laden.")}, {TEXT("Gewinnen"), TEXT("Jede Stadt hat einen Glaubenswert. Wunder in ihrer Nähe, besiegte Krieger und zerstörte Gebäude lassen ihn steigen. Bei 100 % gehört sie dir.")}};
	for (const auto& Q : Z) V->AddSlot().AutoHeight().Padding(0, 4)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(210)[Text(Q[0], 21, FLinearColor(1, .72f, .28f), 1)]] + SHorizontalBox::Slot().AutoWidth()[Text(Q[1], 21, Hell, 0, 590)]];
}
TSharedRef<SWidget> FAnzeige::HilfeBild()
{
	TSharedRef<SVerticalBox> V = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[Text(TEXT("So geht es"), 38, FLinearColor(1, .72f, .28f), 2)]; HilfeZeilen(V);
	V->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 18, 0, 0)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[Fest(TextKnopf(TEXT("Weiter"), [this] { Schalte(Hilfe, false); }, FString(), 1), 190, 46)] + SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[Fest(TextKnopf(TEXT("Menü"), [this] { Schalte(Hilfe, false); Menue->Zeige(ESeite::Haupt); }), 190, 46)]]; return Kasten(V, FMargin(32, 24), .95f);
}

void FAnzeige::Baue()
{
	UGameViewportClient* G = Hand.GetWorld()->GetGameViewport(); if (!G) return; Menue = MakeShared<FMenue>(*this, Hand); TSharedRef<SConstraintCanvas> C = SNew(SConstraintCanvas); const auto An = [&C](TSharedRef<SWidget> W, FVector2D A, FVector2D P) { C->AddSlot().Anchors(FAnchors(float(A.X), float(A.Y))).Alignment(A).Offset(FMargin(float(P.X), float(P.Y), 0, 0)).AutoSize(true)[W]; }; C->SetVisibility(EVisibility::SelfHitTestInvisible);
	An(Oben(), {.5, 0}, {0, 12}); An(SNew(SBox).WidthOverride(300)[ZeitFeld()], {1, 0}, {-14, 12}); An(WunderLeiste(), {.5, 1}, {0, -12}); An(SNew(SBox).WidthOverride(322)[Links()], {0, 0}, {14, 12}); An(Karte(), {1, 1}, {-14, -14});
	BauFenster = SNew(SBox)[BauListe()]; An(BauFenster.ToSharedRef(), {.5, 1}, {0, -212}); Wahl = SNew(SBox)[Kasten(SAssignNew(WahlInhalt, SBox).WidthOverride(330), FMargin(16, 12))]; An(Wahl.ToSharedRef(), {0, 1}, {14, -14}); Hilfe = SNew(SBox)[HilfeBild()]; An(Hilfe.ToSharedRef(), {.5, .5}, {0, 0}); Forschfenster = SNew(SBox)[ForschBild()]; An(Forschfenster.ToSharedRef(), {.5, .5}, {0, -10}); SpielUI = C;
	TSharedRef<FSlateBrush> TB = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(.006f, .006f, .007f, .96f), 7.f, FLinearColor(.6f, .38f, .12f, .7f), 1.f); Pinsel.Add(TB); TippFeld = SNew(SConstraintCanvas).Visibility(EVisibility::HitTestInvisible); TippKasten = SNew(SBorder).BorderImage(&TB.Get()).Padding(FMargin(14, 9))[SAssignNew(TippText, STextBlock).Font(Schrift(0, 20)).ColorAndOpacity(Hell).WrapTextAt(330)];
	Wurzel = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible) + SOverlay::Slot()[SNew(SWelt, this)] + SOverlay::Slot()[C] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SAssignNew(EndeBild, SBox)] + SOverlay::Slot()[Menue->Baue()] + SOverlay::Slot()[TippFeld.ToSharedRef()];
	Schalte(SpielUI, false); Schalte(BauFenster, false); Schalte(Wahl, false); Schalte(Hilfe, false); Schalte(Forschfenster, false); Schalte(EndeBild, false); FuelleBau(); FEinstellungen& E = FEinstellungen::Hole(); E.Wende(Hand.Insel); static bool bFenster = false; if (!bFenster && E.bFensterGesetzt && !FParse::Param(FCommandLine::Get(), TEXT("windowed"))) E.WendeFenster(); bFenster = true; Menue->Zeige(ESeite::Haupt); G->AddViewportWidgetContent(Wurzel.ToSharedRef(), 10); G->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
	if (FParse::Param(FCommandLine::Get(), TEXT("Bauen"))) Schalte(BauFenster, true); if (FParse::Param(FCommandLine::Get(), TEXT("Hilfe"))) Schalte(Hilfe, true); if (FParse::Param(FCommandLine::Get(), TEXT("Forschen"))) Schalte(Forschfenster, true);
}
void FAnzeige::Weg() { if (Wurzel && Hand.GetWorld()) if (UGameViewportClient* G = Hand.GetWorld()->GetGameViewport()) G->RemoveViewportWidgetContent(Wurzel.ToSharedRef()); Wurzel.Reset(); }
void FAnzeige::Los() { Menue->Schliesse(); Schalte(SpielUI, true); Takt = 0; }
void FAnzeige::Melde(const FString& T, bool bRot) { if (T.IsEmpty()) return; if (bRot) Hand.Klang(TEXT("nein"), .4f); Meldungen.Add({T, bRot, 5}); if (Meldungen.Num() > 5) Meldungen.RemoveAt(0); }
void FAnzeige::Schwebe(const FVector& P, const FString& T, const FLinearColor& C) { if (Schweber.Num() < 26) Schweber.Add({P, T, C, 1.8f}); }
void FAnzeige::Ende(bool bSieg)
{
	const Simulation& S = Hand.Insel->Spiel(); const FString T = bSieg ? FString::Printf(TEXT("Alle fünf Städte sind gewonnen, am Tag %d. "), S.tagZahl) + (S.gesinnung >= 0 ? TEXT("Man erzählt von deiner Güte.") : TEXT("Man flüstert deinen Namen nur.")) : FString(TEXT("Niemand ist mehr da, der zu dir betet."));TSharedRef<STextBlock> X = Text(T, 25, Hell, 0, 580); X->SetJustification(ETextJustify::Center);
	StaticCastSharedPtr<SBox>(EndeBild)->SetContent(Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(bSieg ? TEXT("Die Insel glaubt an dich") : TEXT("Dein Volk ist verloschen"), 50, FLinearColor(1, .72f, .28f), 2)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 20, 0, 28)[X] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(7, 0)[Fest(TextKnopf(TEXT("Zum Hauptmenü"), [this] { Menue->ZumHauptmenue(); }, FString(), 1, 25), 260, 60)] + SHorizontalBox::Slot().AutoWidth().Padding(7, 0)[Fest(TextKnopf(TEXT("Spielstand laden"), [this] { Menue->Zeige(ESeite::Laden); }, FString(), 0, 25), 260, 60)]], FMargin(44, 32), .9f)); Schalte(EndeBild, true);
}
void FAnzeige::Tasten(APlayerController& C)
{
	if (C.WasInputKeyJustPressed(EKeys::B)) ZeigeBau(); if (C.WasInputKeyJustPressed(EKeys::F)) ZeigeForschung(); if (C.WasInputKeyJustPressed(EKeys::G)) Hand.WaehleSoldaten(); if (C.WasInputKeyJustPressed(EKeys::P)) Hand.Insel->Tempo = Hand.Insel->Tempo > 0 ? 0 : 1; if (C.WasInputKeyJustPressed(EKeys::F1)) Schalte(Hilfe, !Offen(Hilfe)); if (C.WasInputKeyJustPressed(EKeys::Escape)) { if (Offen(BauFenster) || Offen(Hilfe) || Offen(Forschfenster)) { Schalte(BauFenster, false); Schalte(Hilfe, false); Schalte(Forschfenster, false); } else if (!Hand.Plan && !Hand.Wunder) { Menue->Zeige(ESeite::Haupt); return; } }
	static const FKey Z[10] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine}; for (const WunderArt& W : Daten::Wunder()) if (W.taste != ' ' && C.WasInputKeyJustPressed(Z[W.taste - '0'])) Hand.WaehleWunder(W);
}
void FAnzeige::Lauf(float Dt)
{
	if (!Wurzel) return; if (const float D = float(FApp::GetDeltaTime()); D > 1e-4f) Rate += (1 / D - Rate) * .05f; Menue->Lauf(Dt); if (!Wurzel) return; for (int32 K = Meldungen.Num() - 1; K >= 0; K--) if ((Meldungen[K].Rest -= Dt) <= 0) Meldungen.RemoveAt(K); for (int32 K = Schweber.Num() - 1; K >= 0; K--) { Schweber[K].P.Z += Dt * 1.6; if ((Schweber[K].Rest -= Dt) <= 0) Schweber.RemoveAt(K); }
	// Kurzer Hinweis neben der Maus
	FString Ti; for (int32 K = Tipps.Num() - 1; K >= 0; K--) { const TSharedPtr<SWidget> W = Tipps[K].W.Pin(); if (!W) { Tipps.RemoveAtSwap(K); continue; } if (W->IsHovered()) { Ti = Tipps[K].T(); break; } } TippFeld->ClearChildren();
	if (!Ti.IsEmpty()) { TippText->SetText(FText::FromString(Ti)); const FGeometry& G = TippFeld->GetCachedGeometry(); const FVector2D M = G.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos()), Gr = G.GetLocalSize(); const bool bO = M.Y > Gr.Y * .5; TippFeld->AddSlot().Anchors(FAnchors(0, 0)).Alignment(FVector2D(.5, bO ? 1 : 0)).Offset(FMargin(float(FMath::Clamp(M.X, 185., FMath::Max(186., Gr.X - 185))), float(M.Y + (bO ? -20 : 30)), 0, 0)).AutoSize(true)[TippKasten.ToSharedRef()]; }
	if (!Hand.bLaeuft) return; Simulation& S = Hand.Insel->Spiel(); if (Zeit && !Zeit->HasMouseCapture()) Zeit->SetValue(S.tag); if ((Takt -= Dt) > 0) return; Takt = .2f; const int32 Lp = S.Lagerplatz(), Vo = S.Volk(), Wr = S.Wohnraum();
	static const TCHAR* const Vn[Vorraete] = {TEXT("holz"), TEXT("erz"), TEXT("ernte"), TEXT("stein"), TEXT("metall"), TEXT("brot"), TEXT("raeucher")}; for (int32 K = 0; K < Vorraete; K++) { Setze(Vn[K], FString::FromInt(int32(S.vorrat[K]))); Farbe(Vn[K], S.vorrat[K] >= Lp - 1 ? FLinearColor(1, .72f, .28f) : Hell); } if (S.Essbar() < 15) Farbe(TEXT("ernte"), Rot);
	if (Offen(Forschfenster)) Setze(TEXT("forsch"), FString::Printf(TEXT("Tempo %d %%. "), FMath::RoundToInt(S.ForschTempo() * 100)) + (S.Habe("akademie") ? TEXT("Jede weitere Akademie hilft mit.") : TEXT("Ohne Akademie geht es nur halb so schnell.")));
	Setze(TEXT("volk"), FString::Printf(TEXT("%d / %d"), Vo, Wr)); Farbe(TEXT("volk"), Vo >= Wr ? FLinearColor(1, .72f, .28f) : Hell); Setze(TEXT("glaube"), FString::Printf(TEXT("Glaube %d / %d"), int32(S.glaube), S.MaxGlaube()));
	const int32 Mi = int32(S.tag * 1440); Setze(TEXT("zeit"), FString::Printf(TEXT("Tag %d, %02d:%02d, %s\n%s, du bist %s"), S.tagZahl, Mi / 60, Mi % 60, UTF8_TO_TCHAR(Daten::JahreszeitName[int(S.Zeit4())]), UTF8_TO_TCHAR(Daten::WetterName[int(S.wetter)]), S.gesinnung > 35 ? TEXT("gütig") : S.gesinnung < -35 ? TEXT("gefürchtet") : TEXT("ausgeglichen"))); Setze(TEXT("halt"), S.sonneHaelt ? TEXT("Zeit weiterlaufen lassen") : TEXT("Zeit anhalten"));
	const int32 Au = FMath::Min(S.auftrag, int32(Simulation::Auftraege.size()) - 1); Setze(TEXT("auftrag"), UTF8_TO_TCHAR(Simulation::Auftraege[size_t(Au)].titel)); Setze(TEXT("auftragT"), UTF8_TO_TCHAR(Simulation::Auftraege[size_t(Au)].text)); for (int32 K = 0; K < 6; K++) Setze(*FString::Printf(TEXT("r%d"), K), FString::FromInt(S.Arbeiter(Rolle(K)))); int32 N = 0; for (const Stadt& T : S.staedte) { const FName F(*FString::Printf(TEXT("s%d"), N++)); Setze(F, T.bekehrt ? FString(TEXT("gewonnen")) : FString::Printf(TEXT("%d %%"), FMath::FloorToInt(T.glaube))); Farbe(F, T.bekehrt ? FLinearColor(.25f, .7f, .25f) : FLinearColor(1, .72f, .28f)); }
	FuelleWahl(); MaleKarte();
}
