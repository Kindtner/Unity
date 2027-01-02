#pragma once
#include "GameFramework/Actor.h"
#include "Bewuchs.generated.h"

class AInsel; class UStaticMeshComponent; class UInstancedStaticMeshComponent; class UStaticMesh;

/** Alles, was auf der Insel wächst und liegt: Bäume, Büsche, Farne, Blumen, Felsen und das Gras rund um den Blick. */
UCLASS()
class ABewuchs : public AActor
{
	GENERATED_BODY()
public:
	ABewuchs();
	void Beginne(AInsel& I);
	virtual void Tick(float Dt) override;
	/** Räumt Kraut und Steine für ein Gebäude oder einen Krater weg und sät das Gras dort neu. */
	void Raeume(float X, float Z, float R);
	/** Gras in diesem Umkreis neu säen (etwa nach einem Brand). */
	void Erneuere(float X, float Z, float R);
	/** Nächster loser Stein, -1 wenn keiner da ist. */
	int32 SteinBei(float X, float Z, float R) const;
	FVector2D SteinOrt(int32 Nr) const { return FVector2D(Kraut[Nr].X, Kraut[Nr].Z); }
	/** Nimmt einen Stein aus der Landschaft und gibt ihn als einzelnes Modell zurück. */
	UStaticMeshComponent* NimmStein(int32 Nr, AActor* Besitzer, USceneComponent* An);
	/** Nimmt einen Baum aus der Landschaft und gibt ihn als einzelnes Modell zurück. */
	UStaticMeshComponent* NimmBaum(int32 Nr, AActor* Besitzer, USceneComponent* An);

private:
	struct FBaum { UInstancedStaticMeshComponent* Netz = nullptr; int32 Nr = 0; float Stand = 1; };
	struct FKraut { UInstancedStaticMeshComponent* Netz; int32 Nr; float X, Z; bool bStein = false; };
	struct FFeld { FIntPoint Ort{MAX_int32, 0}; TArray<UInstancedStaticMeshComponent*, TInlineAllocator<12>> Netze; bool bNutzt = false; };
	UPROPERTY() TObjectPtr<AInsel> Insel;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Graeser;
	TMap<UStaticMesh*, UInstancedStaticMeshComponent*> Netze;
	TArray<FBaum> Baeume; TArray<FKraut> Kraut; TArray<FFeld> Felder; TMap<FIntPoint, int32> Feldnummer; int32 BaumZeiger = 0;

	UStaticMesh* Lade(const TCHAR* Ordner, const TCHAR* Name) const;
	UInstancedStaticMeshComponent* Neu(UStaticMesh* Mesh, float Sicht, bool bSchatten);
	FTransform BaumLage(int32 I, float Stand) const;
	void PflanzeBaeume(); void Streue(); void Saee(FFeld& F); void PflegeGras(float Dt); void PflegeBaeume();
};
