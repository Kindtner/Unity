#pragma once
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Koerper.generated.h"

class UAnimSequence; class USkeletalMesh;

/** Berechnete Bewegungen, die über die Grundanimation gelegt werden. */
enum class ETat : uint8 { Keine, Hacken, Hauen, Haemmern, Ernten, Beten, Tragen, Stechen, Schlagen, Bogen, Baumeln, Sitzen, Reiten, Jubeln, Halten, Liegen, Hand };
enum EGlied : int32 { GBecken, GRuecken1, GRuecken3, GRuecken5, GHals, GKopf, GOberarmL, GOberarmR, GUnterarmL, GUnterarmR, GHandL, GHandR, GSchenkelL, GSchenkelR, GWadeL, GWadeR, GFussL, GFussR, GZeigerL, GZeigerR, GMitteL, GMitteR, GKleinerL, GKleinerR, GZahl };

/** Was man über ein Körpermodell wissen muss: Gelenke, Ruhehaltung und wie die Hand greift. Modellachsen: Y vorn, X links, Z oben. */
struct FKoerperbau
{
	int32 Glied[GZahl]; TArray<FTransform> Ruhe; int32 Finger[2][15]; FVector FingerAchse[2][15]; float Groesse = 180;
	void Beginne(const USkeletalMesh& M);
	const FTransform& R(EGlied G) const { return Ruhe[FMath::Max(0, Glied[G])]; }
	/** Lage eines Werkzeugs in der Faust: Stiel zum Daumen, Schneide nach vorn. */
	FTransform Griff(bool bRechts) const;
	/** Innenseite der Hand. */
	FVector Handflaeche(bool bRechts) const;
	/** Umrechnung einer Lage am ruhenden Körper in eine Befestigung am Gelenk. */
	FTransform An(EGlied G, const FTransform& Lage) const { return Lage.GetRelativeTransform(R(G)); }
};
struct FHaltung
{
	const UAnimSequence *A = nullptr, *B = nullptr; float ZeitA = 0, ZeitB = 0, Misch = 1; ETat Tat = ETat::Keine; float Phase = 0, Gewicht = 0, Zeit = 0, GriffL = .25f, GriffR = .25f, Daumen = .2f, KopfDreh = 0, KopfNick = 0; const FKoerperbau* Bau = nullptr;
};

USTRUCT()
struct FMenschProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()
	FMenschProxy() {}
	explicit FMenschProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	virtual void PreUpdate(UAnimInstance* I, float Dt) override;
	virtual bool Evaluate(FPoseContext& Aus) override;
	FHaltung H;
};
UCLASS(Transient)
class UMenschAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	FHaltung H;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FMenschProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override { delete P; }
};
