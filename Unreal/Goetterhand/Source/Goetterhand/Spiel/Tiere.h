#pragma once
#include "Form.h"

/** Ein rundes Körperstück von A nach B mit zwei Radien und einer Farbe. */
struct FKapsel { FVector3f A, B; float Ra, Rb; FColor F; };

namespace Tierbau
{
	/** Verschmilzt Körperstücke zu einer glatten Hülle. Weich: wie stark Übergänge verschliffen werden. bHoch: Fell läuft senkrecht (Beine). */
	FNetzdaten Huelle(const TArray<FKapsel>& T, float Zelle, float Weich, FColor Bauch, float BauchMenge, bool bHoch);
}

enum class ETier : uint8 { Wolf, Pferd, Bestie, Hirsch, Moewe, Loewe, Baer, Stier, Eber, Panther, Drache };

/** Ein Tier aus mehreren Hüllen mit Gelenken. X ist vorn. Die Netze werden je Art einmal gebaut und geteilt. */
class FTier
{
public:
	void Baue(AActor* Besitzer, USceneComponent* An, ETier Art);
	void Entferne();
	void Setze(const FVector& Ort, const FRotator& Dreh, float Groesse) { if (Wurzel) Wurzel->SetWorldTransform(FTransform(Dreh, Ort, FVector(Groesse))); }
	void Zeige(bool bAn); void Werte(int32 Nr, float W);
	/** Tempo in Körperlängen je Sekunde; Kampf 0 bis 1: springt und schnappt; Schlaf 0 bis 1; Blick: Kopfdrehung in Grad. */
	void Bewege(float Dt, float Tempo, float Kampf = 0, float Schlaf = 0, float BlickDreh = 0, float BlickNick = 0);
	USceneComponent* Wurzel = nullptr; UStaticMeshComponent* Rumpf = nullptr; float Ruecken = 0;

private:
	struct FGlied { UStaticMeshComponent* C; int32 Rolle; float Seite; FVector Gelenk; };
	TArray<FGlied> Glieder; ETier Art = ETier::Wolf; float Lauf = 0, Zeit = 0, Ist = 0, Kopf = 0, Nick = 0, KampfIst = 0;
};
