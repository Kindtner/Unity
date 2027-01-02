#pragma once
#include "CoreMinimal.h"

class AInsel; class AGottKamera;

/** Alles, was man im Menü einstellen kann. Liegt als kleine Textdatei im Benutzerordner. */
struct FEinstellungen
{
	static constexpr int32 Teile = 8;
	int32 Stufe = 3;                       // 0 niedrig bis 3 sehr hoch, -1 eigene Mischung
	int32 Werte[Teile] = {3, 3, 3, 3, 3, 3, 3, 3}; // Sichtweite, Schatten, Licht, Texturen, Effekte, Bildwirkung, Pflanzen, Kanten
	int32 Schaerfe = 100, Fenster = 0, Breite = 0, Hoehe = 0, Bildrate = 0, Auto = 5; // Fenster: 0 randlos, 1 Fenster, 2 Vollbild
	float Helligkeit = 0, Gesamt = .8f, Musik = .7f, Klaenge = 1, Kamera = 1, Rad = 1;
	bool bVSync = false, bUnschaerfe = true, bZeigeRate = false, bRand = true, bFensterGesetzt = false;

	static FEinstellungen& Hole();
	void Lade(); void Sichere();
	/** Grafik, Ton und Helligkeit sofort anwenden. */
	void Wende(AInsel* Insel); void WendeFenster();
	void WaehleStufe(int32 S) { Stufe = S; for (int32& W : Werte) W = S; }
	template <class F> void Jede(F&& f);
};

/** Was die Spielstandliste zeigt, ohne die Partie zu laden. */
struct FStandKopf { bool bDa = false, bGut = false; FDateTime Zeit; int32 Tag = 0, Volk = 0, Staedte = 0; float Jahr = 0; TArray<FColor> Bild; };

/** Spielstände: Platz 0 automatisch, 1 Schnellspeicher, ab 2 frei. */
class FSpielstand
{
public:
	static constexpr int32 Plaetze = 8, BildB = 256, BildH = 144;
	static FString Name(int32 Platz); static FString Ordner();
	static FStandKopf Lies(int32 Platz); static int32 Neuester();
	static bool Speichere(AInsel& I, AGottKamera& K, int32 Platz); static void Loesche(int32 Platz);
	/** Prüft die Datei und legt sie bereit; die Insel holt sie sich beim nächsten Aufbau. */
	static bool Bereite(int32 Platz); static bool Wartet() { return Inhalt.Num() > 0; }
	static bool Hole(AInsel& I); static void Hole(AGottKamera& K);
	/** Macht ein kleines Bild der Welt ohne Bedienoberfläche, für den nächsten Spielstand. */
	static void Knipse();

private:
	static TArray<uint8> Inhalt, KameraInhalt; static TArray<FColor> Bild;
	static FString Pfad(int32 Platz); static bool LiesDatei(int32 Platz, FStandKopf& K, TArray<uint8>* Aus);
};
