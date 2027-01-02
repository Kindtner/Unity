#pragma once
#include "GameFramework/Actor.h"
#include "Kern/Gelaende.h"
#include "Kern/Simulation.h"
#include <memory>
#include "Insel.generated.h"

class UDirectionalLightComponent; class USkyLightComponent; class USkyAtmosphereComponent; class UVolumetricCloudComponent; class UExponentialHeightFogComponent; class UPostProcessComponent; class UMaterialInstanceDynamic; class UStaticMeshComponent; class UMaterialParameterCollection; class UTexture2D; class UStaticMesh; class ABewuchs; class AEffekte; class ATon; class ASiedlung; class AVolk;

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
	Goetter::Boden Art(float X, float Z) const { return Gelaende->Art(X, Z); }
	/** Wie stark ist hier ein Pfad ausgetreten (0 bis 1)? */
	float Weg(float X, float Z) const { const int32 I = int32((X + 600) * Feld), J = int32((Z + 600) * Feld); return I < 0 || J < 0 || I >= KN || J >= KN ? 0 : Pfade[J * KN + I]; }
	Goetter::Simulation& Spiel() { return *Simulation; }
	Goetter::Welt& Karte() { return *Welt; }
	/** Windstärke 0 bis 1,2 und Richtung, für Ton und Teilchen. */
	FVector Wind{.8, .6, .5};
	/** Brandfleck auf dem Boden. */
	void Brenne(float X, float Z, float R, float Kraft);
	UPROPERTY() TObjectPtr<ABewuchs> Bewuchs; UPROPERTY() TObjectPtr<AEffekte> Effekte; UPROPERTY() TObjectPtr<ATon> Ton; UPROPERTY() TObjectPtr<ASiedlung> Siedlung;
	/** Wie hell selbstleuchtende Dinge sein müssen, damit sie bei dieser Tageszeit richtig wirken. */
	float Leucht = 1;
	/** Ring auf dem Boden unter der Hand: Mitte, Radius (0 = aus), Deutlichkeit. */
	FVector4f Handring{0, 0, 0, 0};
	/** Grenze des Einflusses: beim Bauen deutlich, sonst nur ein Hauch. */
	float Grenze = .12f;
	/** Spieltempo: 0 Pause, 1, 2 oder 4. */
	float Tempo = 1;
	/** Erst nach dem Startbildschirm laufen die Regeln. */
	/** Rechenzeit je Teil in Sekunden, für den Selbsttest: Regeln, Karte, Effekte, Volk, Siedlung, Bewuchs. */
	double Mess[6] = {}; struct FMess { double& Z; double S = FPlatformTime::Seconds(); explicit FMess(double& A) : Z(A) {} ~FMess() { Z += FPlatformTime::Seconds() - S; } };
	bool bLaeuft = false;
	/** Diese Insel stammt aus einem Spielstand; bFehler: Er ließ sich nicht lesen. */
	bool bGeladen = false, bFehler = false;
	/** Pfade und Brandflecken schreiben oder lesen. */
	void Spuren(FArchive& A);
	/** Helligkeit (-1 bis 1) und Bewegungsunschärfe aus dem Menü. */
	void Bildwerte(float Hell, bool bUnschaerfe); float Helligkeit = 0;
	/** Für den Trailer: Nach einem Schnitt soll sich das Auge sofort anpassen. */
	void Blende(bool bSchnell);
	UPROPERTY() TObjectPtr<AVolk> Volk;
	/** Punkt, an dem ein Strahl (Meter, Unreal-Achsen) auf Land oder Meer trifft. */
	bool Strahl(const FVector& Von, const FVector& Richtung, FVector& Treffer) const;

private:
	static constexpr int32 KN = 1024; static constexpr float Feld = KN / 1200.f;
	std::unique_ptr<Goetter::Welt> Welt; std::unique_ptr<Goetter::Gelaende> Gelaende; std::unique_ptr<Goetter::Simulation> Simulation; float Rest = 0, KartenZeit = 0, MalZeit = 0;
	TArray<float> Pfade, Brand; TArray<FColor> KartenBild; bool bKarteNeu = true;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sonne; UPROPERTY() TObjectPtr<UDirectionalLightComponent> Mond; UPROPERTY() TObjectPtr<USkyLightComponent> Himmelslicht; UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Luft;
	UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Wolken; UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Nebel; UPROPERTY() TObjectPtr<UPostProcessComponent> Bild; UPROPERTY() TObjectPtr<UStaticMeshComponent> Meer;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WolkenMat; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Boden; UPROPERTY() TObjectPtr<UMaterialParameterCollection> Werte; UPROPERTY() TObjectPtr<UTexture2D> KarteTex;
	UPROPERTY() TObjectPtr<UStaticMesh> MeerNetz; UPROPERTY() TObjectPtr<UTexture2D> TiefeTex; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MeerStoff;
	void Himmel(); void Werteblatt(); void Bodenkarte(float Dt); void Wasser();
};
