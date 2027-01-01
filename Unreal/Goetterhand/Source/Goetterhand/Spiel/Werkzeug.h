#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Werkzeug.generated.h"

/** Baut im Editor das Gelände als Nanite-Kacheln nach /Game/Welt. Aufruf aus Python: unreal.Werkzeug.baue_gelaende(...) */
UCLASS()
class GOETTERHAND_API UWerkzeug : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	static constexpr int32 Kacheln = 8;
	/** Schritt in Metern zwischen zwei Punkten. Liefert die Zahl der gebauten Kacheln ab Nummer Von. */
	UFUNCTION(BlueprintCallable, Category = "Goetterhand") static int32 BaueGelaende(UMaterialInterface* Material, float Schritt, int32 Von, int32 Anzahl);
};
