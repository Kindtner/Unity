#pragma once
#include "CoreMinimal.h"

/** Schreibt eine MP4-Datei (H.264 und AAC) mit dem Encoder, den Windows mitbringt. */
class FVideo
{
public:
	~FVideo() { Zu(); }
	bool Auf(const FString& Datei, int32 B, int32 H, int32 JeSekunde, int32 MBit);
	/** Ein Bild, oberste Zeile zuerst. */
	void Bild(const TArray<FColor>& P);
	/** Ton: 48 kHz, links und rechts im Wechsel; N Paare. */
	void Ton(const int16* P, int32 N);
	bool Zu();
	bool bGut = false; FString Fehler;
private:
	bool Pruefe(int32 Ergebnis, const TCHAR* Wobei); void Schreibe(uint32 Spur, const void* Daten, uint32 Bytes, int64 Zeit, int64 Dauer);
	struct IMFSinkWriter* Schreiber = nullptr; unsigned long SpurBild = 0, SpurTon = 0; int32 Breite = 0, Hoehe = 0, Rate = 60; int64 Bilder = 0, Proben = 0; TArray<uint8> Farben;
};
