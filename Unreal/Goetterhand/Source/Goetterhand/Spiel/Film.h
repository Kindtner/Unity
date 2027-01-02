#pragma once
#include "GameFramework/Actor.h"
#include "Kern/Simulation.h"
#include "Film.generated.h"

class AInsel; class AGottKamera; class AGotteshand; class FVideo;

/** Dreht mit -Film den Trailer: 60 Sekunden, jedes Bild echt aus dem Spiel, Bild für Bild berechnet und mit Ton gemischt. */
UCLASS()
class AFilm : public AActor
{
	GENERATED_BODY()
public:
	AFilm();
	void Beginne(AInsel& I, AGottKamera& K, AGotteshand& H);
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Warum) override;

private:
	struct FTitel { FString T; float Px, Y, Von, Bis; TArray<uint8> Schrift, Schatten; };
	struct FSzene { float Dauer; int32 Vorlauf; TArray<FTitel> Titel; TFunction<void()> Auf; TFunction<void(float T, float S)> Lauf; };
	/** Blick wie im Spiel: Mitte auf der Karte, Abstand, Richtung und Neigung in Grad. */
	struct FBlick { float X, Z, Weite, Grad, Neigung; };
	TArray<FSzene> Szenen; int32 Nr = -1, Vorlauf = 0, BildNr = 0, Warte = 0, FilmBild = 0; bool bFertig = false; TSharedPtr<FVideo> Video; FDelegateHandle Griff; TArray<FColor> Puffer, Bogen; int32 BaumNr = -1; FVector BaumP{0, 0, 0}, KampfP{0, 0, 0}; Goetter::V2 KampfR;
	UPROPERTY() TObjectPtr<AInsel> Insel; UPROPERTY() TObjectPtr<AGottKamera> Kamera; UPROPERTY() TObjectPtr<AGotteshand> Hand;

	void Drehbuch(); void Weiter(); void Aufnahme(int32 B, int32 H, const TArray<FColor>& P); void Male(FTitel& T, int32 B, int32 H); void Schluss();
	FVector Punkt(float X, float Z, float H) const; void Schau(const FVector& Von, const FVector& Nach, float Winkel = 42, float Schaerfe = 0, float Blende = 2.8f); void Bahn(const FBlick& A, const FBlick& B, float S, float Winkel = 42, float Anteil = 1, float Hoch = 1.5f);
	void Stimmung(float Tag, float Jahr, Goetter::Wetter W = Goetter::Wetter::Klar, float Schnee = 0); void Vor(float Sekunden); void Dorf(); void Leute(int32 N); void Kampf(); void Zaubere(const char* Id, Goetter::V2 P);
	bool Bei(float Wann, float T) const { return T >= Wann && T - 1 / 60.f < Wann; }
};
