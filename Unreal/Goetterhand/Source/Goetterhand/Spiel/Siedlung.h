#pragma once
#include "GameFramework/Actor.h"
#include "Kern/Simulation.h"
#include "Siedlung.generated.h"

class AInsel; class AEffekte; class UPointLightComponent; class UStaticMeshComponent;

/** Zeigt alle Gebäude mit Baustelle, bewegten Teilen, Rauch, Licht und Brand, dazu Lagerfeuer und Ressourcenorte. */
UCLASS()
class ASiedlung : public AActor
{
	GENERATED_BODY()
public:
	ASiedlung();
	void Beginne(AInsel& I);
	virtual void Tick(float Dt) override;
	void Zerstoert(const FVector& P, float R);
	/** Ein Turm hat geschossen: Arm und Drehkranz bewegen sich. */
	void Schoss(Goetter::V2 Von, Goetter::V2 Nach);

private:
	struct FHaus { const Goetter::Bau* B = nullptr; UStaticMeshComponent *Netz = nullptr, *Teil = nullptr, *Arm = nullptr, *Geruest = nullptr; FName Art; bool bBaustelle = false; float Dreh = 0, Ziel = 0, Wurf = 0, Brand = -1, Kamin = 0, Korn = 0; FVector Schlot{0, 0, 0}; bool bSchlot = false; float Licht = 0; TArray<FVector> Schalen; UPointLightComponent* Brandlicht = nullptr; };
	struct FOrt { UStaticMeshComponent *Mast = nullptr, *Tuch = nullptr, *Posten = nullptr; int32 Team = -9, Stufe = -1; float Hoch = 0; };
	struct FTruemmer { UStaticMeshComponent* C; float Rest; float Radius; float Heiss = 0; };
	/** Hier ist gerade ein brennendes Haus eingestürzt: Die Trümmer glühen nach. */
	TArray<TPair<FVector, float>> Brandorte; int32 Brandlichter = 0; void Brennt(FHaus& H, float Dt, const FVector& P, double Weit);
	TMap<int32, FHaus> Haeuser; TArray<FOrt> Orte; TArray<FTruemmer> Reste; TArray<UPointLightComponent*> Lampen; UPointLightComponent* Glut = nullptr; float Zeit = 0, LampenZeit = 9;
	UPROPERTY() TObjectPtr<AInsel> Insel;
	void NeuesHaus(const Goetter::Bau& B); void Zeige(FHaus& H, float Dt, const FVector& Kamera); void ZeigeOrte(float Dt, const FVector& Kamera); void Leuchte(const FVector& Kamera); UStaticMeshComponent* Setze(const TCHAR* Name, const FTransform& T, bool bBaustelle = false); void Daten(UStaticMeshComponent* C, const Goetter::Bau& B, float Grund, float Hoehe);
};
