#pragma once
#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SWidget.h"

class AGotteshand; class APlayerController; class FAnzeige; class SBox; class SVerticalBox; class UTexture2D;

enum class ESeite { Zu, Haupt, Schwere, Laden, Speichern, Einstellungen, Tasten, Frage, Warten, Volk };

/** Hauptmenü und Spielmenü: neues Spiel, Spielstände, Einstellungen, Tasten. Solange es offen ist, steht die Welt still. */
class FMenue
{
public:
	FMenue(FAnzeige& Z, AGotteshand& H) : A(Z), Hand(H) {}
	TSharedRef<SWidget> Baue();
	void Zeige(ESeite S); void Schliesse(); void Lauf(float Dt); void Tasten(APlayerController& C);
	bool Offen() const { return Seite != ESeite::Zu || Ziel != ESeite::Zu; }
	void Lade(int32 Platz); void Schnellspeichern(); void ZumHauptmenue(); void Beenden();

private:
	FAnzeige& A; AGotteshand& Hand; TSharedPtr<SBox> Inhalt; TSharedPtr<SWidget> Grund, Schwarz; ESeite Seite = ESeite::Zu, Ziel = ESeite::Zu, Zurueck = ESeite::Haupt; bool bNeu = false; int32 Reiter = 0, Warten = 0, Stamm = 0, Gefaehrte = 0; float AltesTempo = 1, AutoZeit = 0; bool bGeknipst = false;
	FString FrageText, FrageKnopf; TFunction<void()> FrageTat, Tat; TArray<FIntPoint> Aufloesungen; TArray<TStrongObjectPtr<UTexture2D>> Bilder; TArray<TSharedPtr<FSlateBrush>> BilderPinsel;
	bool Speichere(int32 Platz, bool bLeise); void Frage(const FString& T, const FString& Knopf, ESeite Nachher, TFunction<void()> Was); void Nachher(const FString& Text, TFunction<void()> Was); void Uebernimm();
	TSharedRef<SWidget> Haupt(); TSharedRef<SWidget> Schwere(); TSharedRef<SWidget> Volk(); TSharedRef<SWidget> Staende(bool bSpeichern); TSharedRef<SWidget> Einstellungen(); TSharedRef<SWidget> Tastenseite(); TSharedRef<SWidget> Fragebild(); TSharedRef<SWidget> Wartebild();
	TSharedRef<SWidget> Knopf(const FString& T, TFunction<void()> Los, const FString& Tipp = FString(), int32 Art = 0, float B = 340, float H = 54); void Zeile(TSharedRef<SVerticalBox> V, const FString& Name, TSharedRef<SWidget> W, const FString& Tipp);
	void Wahl(TSharedRef<SVerticalBox> V, const FString& Name, int32& Wert, TArray<int32> Werte, TArray<FString> Namen, const FString& Tipp, TFunction<void()> Danach = nullptr); void Schalter(TSharedRef<SVerticalBox> V, const FString& Name, bool& Wert, const FString& Tipp); void Regler(TSharedRef<SVerticalBox> V, const FString& Name, float& Wert, float Min, float Max, const FString& Tipp);
	TSharedRef<SWidget> Schritte(TFunction<FString()> Text, TFunction<void(int32)> Schritt);
};
