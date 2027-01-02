#pragma once
#include "Form.h"

/** Köpfe, Haare, Gewänder und einfaches Werkzeug als berechnete Netze. Achsen: Y vorn, X links, Z oben; Zentimeter. */
namespace Kleidung
{
	enum class EHaar : uint8 { Kurz, Locken, Glatze, Lang, Knoten, Helmhaar };
	/** Mitte des Kopfes ist der Nullpunkt. Eckfarbe: rot Haut, grün Haar, blau Augenweiß. */
	FNetzdaten Kopf(bool bFrau, EHaar Haar, float Bart, int32 Saat);
	/** Gewand ab der Hüfte (Nullpunkt: Hüftgelenk) bis Laenge nach unten. */
	FNetzdaten Rock(float Laenge, float Weite, int32 Falten, float Tiefe, float Oben = 10);
	/** Umhang ab den Schultern. */
	FNetzdaten Umhang(float Laenge);
	/** Lendentuch: je eine Bahn vorn und hinten. */
	FNetzdaten Lendentuch(float Laenge);
	FNetzdaten Stiel(float Unten, float Oben, float R);
	FNetzdaten Axtblatt();
	/** Kopfbedeckungen der Völker, Nullpunkt in der Kopfmitte. */
	FNetzdaten Strohhut(); FNetzdaten Nemes(); FNetzdaten Haube();
}
