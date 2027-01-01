#pragma once
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GoetterSpiel.generated.h"

class AInsel; class UCameraComponent;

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
private:
	UPROPERTY() TObjectPtr<UCameraComponent> Kamera;
	UPROPERTY() TObjectPtr<AInsel> Insel;
	FVector2D Mitte{0, 0}, MitteZiel{0, 0}; float Weite = 60, WeiteZiel = 60, Dreh = 40, DrehZiel = 40, Kipp = 0; bool bFest = false; float Boden = 0;
	void Stelle(float Dt);
};
