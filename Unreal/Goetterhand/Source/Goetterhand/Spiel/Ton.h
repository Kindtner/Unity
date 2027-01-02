#pragma once
#include "GameFramework/Actor.h"
#include "Ton.generated.h"

class AInsel; class UAudioComponent; class USoundWaveProcedural; class USoundAttenuation;

/** Alle Klänge und die Musik werden beim Start berechnet. Es gibt keine Tondateien. */
UCLASS()
class ATon : public AActor
{
	GENERATED_BODY()
public:
	ATon();
	void Beginne(AInsel& I);
	virtual void Tick(float Dt) override;
	/** Klang an einem Ort (Meter, Unreal-Achsen). */
	void Spiele(const TCHAR* Name, const FVector& P, float Laut = 1);
	/** Klang ohne Ort, für die Oberfläche. */
	void Sage(const TCHAR* Name, float Laut = .6f);
	float Gesamt = .8f, Musik = .7f, Klaenge = 1;
	/** 0 friedlich bis 1 Kampf; die Musik richtet sich danach. */
	float Spannung = 0;
	/** Für den Trailer: Klänge nicht abspielen, sondern Bild für Bild mischen. Mische hängt N Paare (48 kHz, links und rechts) an Aus an. */
	bool bFilm = false; bool FilmBereit() const { return Rechnet.IsEmpty() && Proben.Contains(TEXT("f_rechts")) && Proben.Contains(TEXT("f_links")); } void Mische(TArray<float>& Aus, int32 N, bool bMusik);

private:
	typedef TSharedPtr<TArray<int16>, ESPMode::ThreadSafe> FProbe;
	struct FSchleife { UAudioComponent* K = nullptr; FProbe D; float Ist = 0, Soll = 0; double Stelle = 0; };
	struct FStimme { FProbe D; double Stelle = 0, Tempo = 1; float L = 0, R = 0; }; TArray<FStimme> Stimmen; double FilmStelle = 0;
	TMap<FName, FProbe> Proben; TMap<FName, double> Zuletzt; TMap<FName, FSchleife> Schleifen; TMap<FName, TFuture<FProbe>> Rechnet; double NaechstesTier = 0;
	UPROPERTY() TObjectPtr<AInsel> Insel; UPROPERTY() TObjectPtr<USoundAttenuation> Abfall; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Halte;
	USoundWaveProcedural* Welle(const FProbe& D, bool bSchleife); void Umgebung(float Dt); void Setze(const TCHAR* Name, float Laut);
};
