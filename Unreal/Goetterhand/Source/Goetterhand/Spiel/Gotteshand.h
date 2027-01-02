#pragma once
#include "GameFramework/Actor.h"
#include "Kern/Simulation.h"
#include "Gotteshand.generated.h"

class AInsel; class AGottKamera; class FAnzeige; class USkeletalMeshComponent; class UStaticMeshComponent; class UPointLightComponent; class UMaterialInstanceDynamic; class USceneCaptureComponent2D; class UTextureRenderTarget2D; class UTexture2D;

/** Die Götterhand: greifen, werfen, auswählen, bauen und Wunder wirken. Reicht auch die Ereignisse der Regeln weiter. */
UCLASS()
class AGotteshand : public AActor
{
	GENERATED_BODY()
public:
	AGotteshand();
	void Beginne(AInsel& I, AGottKamera& K);
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Grund) override;
	void Los(float Schwere); void Neustart();
	/** Geladene Partie fortsetzen. */
	void Weiter();
	/** Ist das Menü offen? */
	bool Pause() const;
	/** Alles loslassen und die Hand verbergen, bevor das Menü aufgeht. */
	void Ruhe();
	bool MausDrauf() const;

	// Für die Oberfläche
	void Abbrechen(); void WaehlePlan(const Goetter::BauArt& A); void WaehleWunder(const Goetter::WunderArt& W); void WaehleSoldaten(); void KeineAuswahl(); void Heimgehen();
	std::vector<Goetter::Mensch*> Auswahl() const; void Befehl(Goetter::V2 P);
	void Melde(const FString& T, bool bRot); void Klang(const TCHAR* Name, float Laut = .6f);
	struct FRing { FVector P; float R; FLinearColor C; float Dicke; };
	TArray<FRing> Ringe; const Goetter::BauArt* Plan = nullptr; const Goetter::WunderArt* Wunder = nullptr; Goetter::Bau* WahlBau = nullptr; Goetter::Ort* WahlOrt = nullptr; FString Hinweis; bool bRahmen = false, bLaeuft = false, bFertig = false; FVector2D RahmenA{0, 0}, RahmenB{0, 0};
	UPROPERTY() TObjectPtr<AInsel> Insel; UPROPERTY() TObjectPtr<AGottKamera> Kamera;
	/** Bilder der Gebäude für das Baufenster, entstehen beim Start. */
	UPROPERTY() TMap<FName, TObjectPtr<UTexture2D>> Bilder;

private:
	struct FWurf { UStaticMeshComponent* C; FVector P, V, Achse; bool bBaum; float T = 0; };
	TSharedPtr<FAnzeige> Anzeige; TArray<FWurf> Wuerfe; Goetter::Mensch* Gehalten = nullptr; UStaticMeshComponent* Ding = nullptr; bool bDingBaum = false, bGedrueckt = false, bTrifft = false; FVector Boden{0, 0, 0}, Ort{0, 0, 0}, Tempo{0, 0, 0}, Alt{0, 0, 0}, BefehlP{0, 0, 0}; float BefehlT = 0, Griff = .2f, Zauber = 0, PlanDreh = 0, BildRuhe = 1.5f; int32 BildNr = 0;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Hand; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HandStoff; UPROPERTY() TObjectPtr<UPointLightComponent> Schein; UPROPERTY() TObjectPtr<UStaticMeshComponent> Vorschau; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Schimmer; UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Fotograf; UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Film; UPROPERTY() TObjectPtr<UTextureRenderTarget2D> FilmN; UPROPERTY() TObjectPtr<USceneCaptureComponent2D> FotografN; UPROPERTY() TObjectPtr<UStaticMeshComponent> Muster;
	FVector Grund(float X, float Z) const; Goetter::Mensch* MenschBei(const FVector& A, const FVector& D, float Max) const; int32 BaumBei(const FVector& A, const FVector& D, float Max) const; Goetter::Bau* BauBei(Goetter::V2 P) const;
	void Steuere(float Dt); void Druecke(const FVector& A, const FVector& D, float Weit); void Klick(); void NimmRahmen(); void Loslassen(); void Fliegen(float Dt); void Plane(bool bLinks, float Dt); void Bewege(float Dt, const FVector& A, const FVector& D, float Weit, bool bUI); void Zeichne(); void Ereignisse(); void Fotografiere(float Dt); void Selbsttest(float Dt); float TestZeit = -1, TestTakt = 0; int32 TestNr = 0;
	class APlayerController* PC() const;
};
