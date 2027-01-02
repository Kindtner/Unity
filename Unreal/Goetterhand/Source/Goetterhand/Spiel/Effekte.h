#pragma once
#include "GameFramework/Actor.h"
#include "Kern/Simulation.h"
#include "Effekte.generated.h"

class AInsel; class ATon; class UInstancedStaticMeshComponent; class UStaticMesh; class UStaticMeshComponent; class UPointLightComponent; class USpotLightComponent; class UMaterialInterface;

enum class ETeil : uint8 { Feuer, Rauch, Explosion, Funke, Anzahl };
enum class EGeschoss : uint8 { Pfeil, Fels, Feuerkugel, Bolzen, Feuerball, Meteor, Stern };

/** Teilchen, Geschosse, Blitze, Licht und alle Wunder. Orte in Metern, Achsen wie in Unreal (X Norden, Y Osten, Z oben). */
UCLASS()
class AEffekte : public AActor
{
	GENERATED_BODY()
public:
	AEffekte();
	void Beginne(AInsel& I, ATon* T);
	virtual void Tick(float Dt) override;
	void Wirf(ETeil Art, const FVector& P, const FVector& V, const FLinearColor& C, float Groesse, float Leben, float Wachsen = 1, float Schwere = 0, float Breite = 1);
	void Glut(const FVector& P, int32 N, const FLinearColor& C, float Streu, float Auf, float Groesse = .35f, float Leben = 1);
	void Rauch(const FVector& P, int32 N, const FLinearColor& C, float Streu, float Auf, float Groesse = 2, float Leben = 3);
	void Staub(const FVector& P, int32 N, float Streu, float Groesse = 1.2f);
	void Spritzer(const FVector& P, int32 N, float Kraft);
	/** Ein Bild lang brennen: ruft man jeden Tick auf. */
	void Flamme(const FVector& P, float R, float Staerke, float Dt);
	void Blinke(const FVector& P, const FLinearColor& C, float Staerke, float Reichweite, float Dauer);
	void Saeule(const FVector& P, const FLinearColor& C, float Breite, float Dauer);
	void Blitz(const FVector& P); void Explosion(const FVector& P, float R);
	void Schiesse(EGeschoss Art, const FVector& A, const FVector& B);
	void Wunder(const std::string& Id, const FVector& P);
	void Ruettle(float Staerke, const FVector& P);
	/** Wackeln der Kamera in diesem Bild, in Metern. */
	FVector Beben{0, 0, 0};
	/** Blitzschein am Himmel, klingt ab. */
	float Himmelblitz = 0;

private:
	struct FTeilchen { FVector3f P, V; FLinearColor C; float Groesse, Alter, Leben, Dreh, Wachsen, Schwere, Breite; };
	struct FSchar { TArray<FTeilchen> Da; UInstancedStaticMeshComponent* Netz = nullptr; int32 Zuletzt = 0, Max = 0; };
	struct FGeschoss { UStaticMeshComponent* Netz; FVector A, B; float T, Dauer, Bogen; EGeschoss Art; };
	struct FLicht { UPointLightComponent* L; float Rest, Dauer, Staerke; };
	struct FStrahl { USpotLightComponent* L; FVector P; FLinearColor C; float Rest, Dauer, Breite; };
	struct FDauer { std::string Id; FVector P; float Rest, R; };
	FSchar Scharen[int32(ETeil::Anzahl)]; TArray<FGeschoss> Fliegt; TArray<FLicht> Lichter; TArray<FStrahl> Strahlen; TArray<FDauer> Dauer;
	UPROPERTY() TObjectPtr<AInsel> Insel; UPROPERTY() TObjectPtr<ATon> Ton; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Regen; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Kuppeln; UPROPERTY() TObjectPtr<UStaticMeshComponent> Welle;
	UPROPERTY() TMap<uint8, TObjectPtr<UStaticMesh>> Netze; TMap<uint8, TArray<UStaticMeshComponent*>> Lager; TArray<FVector3f> Tropfen; float Bebt = 0, Zeit = 0;
	void Zeichne(FSchar& S, const FVector& Kamera, const FVector& Blick, float Dt); void Niederschlag(float Dt, const FVector& Kamera, const FVector& Blick); void Laufend(float Dt); void Schirme();
	float Boden(const FVector& P) const;
};
