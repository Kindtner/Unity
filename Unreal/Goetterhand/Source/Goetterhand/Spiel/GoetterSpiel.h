#pragma once
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GoetterSpiel.generated.h"

class AInsel; class AGotteshand; class UCameraComponent;

UCLASS()
class AGoetterSpiel : public AGameModeBase
{
	GENERATED_BODY()
public:
	AGoetterSpiel();
	virtual void StartPlay() override;
};

/** Der Blick des Gottes: frei vom Himmel bis ins Dorf. */
UCLASS()
class AGottKamera : public APawn
{
	GENERATED_BODY()
public:
	AGottKamera();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Feste Ansicht für Bilder; Meter auf der Karte. */
	void Zeige(float X, float Z, float Weite, float Grad, float Neigen);
	/** Blick auf einen Ort der Karte richten. */
	void Springe(float X, float Z, float Abstand = -1) { MitteZiel = FVector2D(X, Z); if (Abstand > 0) WeiteZiel = Abstand; }
	void Los() { DrehZiel = Dreh + 25; WeiteZiel = 42; }
	/** Blick für den Spielstand schreiben oder lesen. */
	void Stand(FArchive& A);
	/** Kamera für den Trailer, Orte in Metern (Unreal-Achsen). Schaerfe: Abstand, auf den scharf gestellt ist; 0 = alles scharf. */
	void Filme(const FVector& Von, const FVector& Nach, float Winkel, float Schaerfe, float Blende); bool bFilm = false;
	FVector2D Mitte{0, 0}; float Weite = 60, Dreh = 40;
private:
	UPROPERTY() TObjectPtr<UCameraComponent> Kamera;
	UPROPERTY() TObjectPtr<AInsel> Insel; UPROPERTY() TObjectPtr<AGotteshand> Hand;
	FVector2D MitteZiel{0, 0}; float WeiteZiel = 60, DrehZiel = 40, Kipp = 0, KippZusatz = 0; bool bFest = false; float Boden = 0;
	TArray<FString> Ansichten; FString BildName; int32 BildNr = 0; float BildZeit = 0, BildRuhe = 8;
	void Stelle(float Dt); void Fotografiere(float Dt); void Richte(const FString& A);
};
