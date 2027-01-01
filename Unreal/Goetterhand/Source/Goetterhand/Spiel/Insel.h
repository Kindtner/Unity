#pragma once
#include "GameFramework/Actor.h"
#include "Kern/Gelaende.h"
#include "Kern/Simulation.h"
#include <memory>
#include "Insel.generated.h"

class UDirectionalLightComponent; class USkyLightComponent; class USkyAtmosphereComponent; class UVolumetricCloudComponent; class UExponentialHeightFogComponent; class UPostProcessComponent; class UMaterialInstanceDynamic; class UStaticMeshComponent;

/** Die Insel: hält die Regeln am Laufen und stellt Gelände, Meer, Himmel und Licht dar. */
UCLASS()
class AInsel : public AActor
{
	GENERATED_BODY()
public:
	AInsel();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	/** Karte (x Osten, z Norden, Meter) in Unreal-Koordinaten (X Norden, Y Osten, Zentimeter). */
	static FVector Ort(float X, float Z, float H) { return FVector(Z, X, H) * 100.0; }
	float Hoehe(float X, float Z) const { return Gelaende->H(X, Z); }
	Goetter::Simulation& Spiel() { return *Simulation; }
	Goetter::Welt& Karte() { return *Welt; }

private:
	std::unique_ptr<Goetter::Welt> Welt; std::unique_ptr<Goetter::Gelaende> Gelaende; std::unique_ptr<Goetter::Simulation> Simulation; float Rest = 0;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sonne; UPROPERTY() TObjectPtr<UDirectionalLightComponent> Mond; UPROPERTY() TObjectPtr<USkyLightComponent> Himmelslicht; UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Luft;
	UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Wolken; UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Nebel; UPROPERTY() TObjectPtr<UPostProcessComponent> Bild; UPROPERTY() TObjectPtr<UStaticMeshComponent> Meer;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WolkenMat;
	void Himmel();
};
