#pragma once
#include "CoreMinimal.h"

class UMaterialInterface; class UMaterialInstanceDynamic; class UPrimitiveComponent; class USceneComponent; class UStaticMesh; class UStaticMeshComponent;

/** Ein Netz, das das Spiel selbst berechnet. Maße in Zentimetern. */
struct FNetzdaten
{
	TArray<FVector3f> P, N; TArray<FVector2f> UV; TArray<FColor> C; TArray<int32> I;
	int32 Ecke(const FVector3f& Ort, const FVector2f& U = FVector2f::ZeroVector, FColor F = FColor::White) { UV.Add(U); C.Add(F); return P.Add(Ort); }
	void Drei(int32 A, int32 B, int32 D) { I.Add(A); I.Add(B); I.Add(D); }
	/** Weiche Normalen aus der Form. */
	void Glaette();
};

/** Helfer für Modelle und Materialien. */
namespace Form
{
	UMaterialInterface* Stoff(const FString& Name);
	UStaticMesh* Bauteil(const FString& Name);
	UStaticMesh* Natur(const TCHAR* Ordner, const TCHAR* Name);
	/** Gibt einem Modell die Materialien, die wie seine Plätze heißen. bBaustelle: mit wachsender Höhe. */
	void Kleide(UStaticMeshComponent& C, bool bBaustelle = false);
	void KleideNatur(UStaticMeshComponent& C);
	UStaticMeshComponent* Neu(UObject* Besitzer, USceneComponent* An, UStaticMesh* Mesh, UMaterialInterface* W = nullptr, bool bSchatten = true);
	UStaticMesh* Netz(UObject* Besitzer, const FNetzdaten& D, UMaterialInterface* W);
	/** Ein Modell aus mehreren Stoffen; die Plätze heißen wie die Schlüssel. */
	UStaticMesh* Netz(UObject* Besitzer, const TMap<FName, FNetzdaten>& Teile);
	/** Modelle schauen nach -Y; Blickrichtung im Spiel in Grad von Norden nach Osten. */
	inline FRotator Blick(float Grad) { return FRotator(0, Grad + 90, 0); }
	/** Runde Form entlang einer Linie: Punkte und Radien (Breite, Tiefe). */
	void Schlauch(FNetzdaten& D, const TArray<FVector3f>& Linie, const TArray<FVector2f>& Radien, int32 Seiten, float Falten = 0, int32 Zahl = 0);
}
