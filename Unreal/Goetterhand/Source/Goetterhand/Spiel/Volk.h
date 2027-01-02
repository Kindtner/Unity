#pragma once
#include "GameFramework/Actor.h"
#include "Kern/Simulation.h"
#include "Koerper.h"
#include "Tiere.h"
#include "Volk.generated.h"

class AInsel; class USkeletalMeshComponent; class UStaticMeshComponent; class UMaterialInstanceDynamic;

/** Zeigt alle Menschen, Krieger, den Gefährten und die wilden Tiere. Liest nur aus den Regeln. */
UCLASS()
class AVolk : public AActor
{
	GENERATED_BODY()
public:
	AVolk();
	void Beginne(AInsel& I);
	virtual void Tick(float Dt) override;
	/** Menschen in der Nähe reißen die Arme hoch. */
	void Jubel(const FVector& P, float R, float Dauer) { Feiern.Add({P, R, Dauer}); }
	/** Ort der Götterhand in Metern (Unreal-Achsen): Leute schauen auf, Wild flieht. */
	FVector Handort{0, 0, 9999};
	FVector Wolf{0, 0, 0};
	/** Körpermodell des Mannes, auch für die Götterhand. */
	UPROPERTY() TObjectPtr<USkeletalMesh> Mann; UPROPERTY() TObjectPtr<USkeletalMesh> Frau; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MannStoff; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FrauStoff; FKoerperbau BauMann, BauFrau;

private:
	struct FFigur
	{
		const Goetter::Mensch* M = nullptr; Goetter::Kaempfer Art = Goetter::Kaempfer::Keiner; USceneComponent* Wurzel = nullptr; USkeletalMeshComponent* Leib = nullptr; UMenschAnim* Anim = nullptr; const FKoerperbau* Bau = nullptr; UStaticMeshComponent *Kopf = nullptr, *Rock = nullptr, *Umhang = nullptr, *Geraet = nullptr, *Blatt = nullptr, *Schild = nullptr, *Schmuck = nullptr, *Last = nullptr, *Wagen = nullptr, *Arm = nullptr, *Blech = nullptr; TUniquePtr<FTier> Tier;
		FVector Pos{0, 0, 0}, Alt{0, 0, 0}; float Yaw = 0, Takt = 0, Seit = 9, Dauer = 1, Lauf = 0, Gewicht = 0, Baumel = 0, Tempo = 0, Groesse = 1, Todeszeit = 0, Blick = 0, Nick = 0; ETat Tat = ETat::Keine; int32 Werkzeug = -2, LastArt = -1, Waffe = -1, Schulen = 0; UAnimSequence* Gang = nullptr; UAnimSequence* Vorher = nullptr; float Misch = 1, GangZeit = 0, VorherZeit = 0; bool bNeu = true, bNah = true; FTransform Rocklage;
	};
	struct FFeier { FVector P; float R, Rest; };
	struct FWild { FTier T; FVector2D P, Ziel; float Dreh = 0, Tempo = 0, Ruhe = 0; bool bFlucht = false; FVector2D Heim; };
	struct FVogel { FTier T; FVector Mitte; float R, W, Hoch, Tempo; };
	UPROPERTY() TObjectPtr<AInsel> Insel; UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Filme; UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Netze;
	TMap<int32, TUniquePtr<FFigur>> Da; TArray<FFeier> Feiern; FTier Kreatur; TArray<TUniquePtr<FWild>> Herde; TArray<TUniquePtr<FVogel>> Voegel; float Zeit = 0, WolfDreh = 0, WolfTempo = 0; int32 KreaturArt = -1, StammArt = -1;
	UAnimSequence* Film(const TCHAR* Name) const { const TObjectPtr<UAnimSequence>* F = Filme.Find(Name); return F ? F->Get() : nullptr; }
	UStaticMesh* Netz(const TCHAR* Name) const { const TObjectPtr<UStaticMesh>* F = Netze.Find(Name); return F ? F->Get() : nullptr; }
	void Lade(); void Mensch(FFigur& F); void Entferne(FFigur& F); void Zeige(FFigur& F, float Dt, const FVector& Kamera); void Belebe(FFigur& F, float Dt, double Weit); void Nimm(FFigur& F, int32 Werkzeug); void Trage(FFigur& F, int32 Art); void Tiere(float Dt, const FVector& Kamera);
	UStaticMeshComponent* Haenge(FFigur& F, UStaticMesh* M, EGlied G, const FTransform& Lage, UMaterialInterface* W = nullptr); FTransform KopfLage(const FKoerperbau& B) const; FTransform SchildLage(const FKoerperbau& B) const;
};
