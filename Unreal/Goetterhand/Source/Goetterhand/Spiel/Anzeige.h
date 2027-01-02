#pragma once
#include "CoreMinimal.h"
#include "Kern/Simulation.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SWidget.h"

class AGotteshand; class APlayerController; class SConstraintCanvas; class SOverlay; class STextBlock; class SBox; class UTexture2D; class SSlider;

/** Die ganze Bedienoberfläche. */
class FAnzeige
{
public:
	explicit FAnzeige(AGotteshand& H) : Hand(H) {}
	void Baue(); void Weg(); void Los(); void Lauf(float Dt); void Tasten(APlayerController& C); void Ende(bool bSieg); void NeueBilder();
	bool MausDrauf() const;
	void Melde(const FString& T, bool bRot); void Schwebe(const FVector& P, const FString& T, const FLinearColor& C);
	struct FSchweber { FVector P; FString T; FLinearColor C; float Rest; };
	TArray<FSchweber> Schweber; AGotteshand& Hand;
	struct FMeldung { FString T; bool bRot; float Rest; }; TArray<FMeldung> Meldungen;
	void KarteKlick(const FVector2D& U, bool bRechts);
	TSharedPtr<class FMenue> Menue; float Rate = 60;
	/** Die Tastenliste, für Hilfe und Menü. */
	void HilfeZeilen(TSharedRef<class SVerticalBox> V);

private:
	friend class FMenue;
	struct FTipp { TWeakPtr<SWidget> W; TFunction<FString()> T; };
	TSharedPtr<SOverlay> Wurzel; TSharedPtr<SWidget> SpielUI, EndeBild, Hilfe, BauFenster, Wahl, Forschfenster, TippKasten, HinweisFeld; TSharedPtr<SBox> WahlInhalt, BauInhalt; TSharedPtr<SConstraintCanvas> TippFeld; TSharedPtr<STextBlock> TippText; TSharedPtr<SSlider> Zeit;
	TArray<TWeakPtr<SWidget>> Flaechen; TArray<FTipp> Tipps; TMap<FName, TSharedPtr<STextBlock>> Texte; TArray<TSharedPtr<FSlateBrush>> Pinsel; TMap<FName, TSharedPtr<FSlateBrush>> BauPinsel; TStrongObjectPtr<UTexture2D> KartenBild; FSlateBrush KartenPinsel; TArray<FColor> Grund; float Takt = 0; int32 Gruppe = 0; const void* WahlWas = nullptr; int32 WahlStand = -1;
	TSharedRef<SWidget> Kasten(TSharedRef<SWidget> Inhalt, const FMargin& Rand, float Deckung = .86f); TSharedRef<SWidget> Knopf(TSharedRef<SWidget> Inhalt, TFunction<void()> Los, TFunction<FString()> Tipp = nullptr, int32 Art = 0, TFunction<bool()> Geht = nullptr, TFunction<bool()> An = nullptr); TSharedRef<SWidget> TextKnopf(const FString& T, TFunction<void()> Los, const FString& Tipp = FString(), int32 Art = 0, float Groesse = 21, TFunction<bool()> An = nullptr);
	TSharedRef<STextBlock> Text(const FString& T, float Groesse, const FLinearColor& C, int32 Schrift = 0, float Breite = 0); TSharedRef<STextBlock> Feld(FName N, float Groesse, const FLinearColor& C, int32 Schrift = 1, float Breite = 0); void Setze(FName N, const FString& T); void Farbe(FName N, const FLinearColor& C); void Tippe(TSharedRef<SWidget> W, TFunction<FString()> T);
	TSharedRef<SWidget> Oben(); TSharedRef<SWidget> ZeitFeld(); TSharedRef<SWidget> WunderLeiste(); TSharedRef<SWidget> Links(); TSharedRef<SWidget> Karte(); TSharedRef<SWidget> BauListe(); void FuelleBau(); void FuelleWahl(); void MaleKarte(); TSharedRef<SWidget> HilfeBild(); void Schalte(TSharedPtr<SWidget> W, bool bAn); bool Offen(const TSharedPtr<SWidget>& W) const; void ZeigeBau(); TSharedRef<SWidget> ForschBild(); void ZeigeForschung();
};
