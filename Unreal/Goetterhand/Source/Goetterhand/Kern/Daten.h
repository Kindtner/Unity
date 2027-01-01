#pragma once
// Alle Werte des Spiels: Gebäude, Truppen, Wunder und Namen.
#include <string>
#include <vector>

namespace Goetter
{
enum class Rolle { Holz, Erz, Nahrung, Bau, Gebet, Soldat };
enum class Kaempfer { Keiner, Hoplit, Bogen, Reiter, Krieger, Jaguar, Priester, Haeuptling, Ahne, Langbogen, Katapult, Waechter, Schuetze, Bestie };
enum class Jahreszeit { Fruehling, Sommer, Herbst, Winter };
enum class Wetter { Klar, Wolken, Regen, Gewitter, Schnee, Nebel };
enum class Gruppe { Wohnen, Wirtschaft, Militaer, Glaube };

struct Ausbildung { Kaempfer art; int holz, erz, nahrung; float dauer; };
struct BauArt
{
	std::string id, name, text, modell; Gruppe gruppe = Gruppe::Wohnen; int holz = 0, erz = 0, wohnen = 0, plaetze = 0;
	float radius = 0, groesse = 0, leben = 0, reichweite = 0, schaden = 0, takt = 1.5f; bool baubar = true; std::vector<Ausbildung> ausbildung;
};
struct WunderArt { std::string id, name, text; int kosten = 0; float radius = 0, gesinnung = 0; char taste = ' '; };
struct KampfWert { const char* name; float leben, schaden, reichweite, takt, tempo; };

struct Daten
{
	static const std::vector<BauArt>& Bauten();
	static const BauArt& FindeBau(const std::string& id);
	static const std::vector<WunderArt>& Wunder();
	static const WunderArt& FindeWunder(const std::string& id);
	static const KampfWert& Kampf(Kaempfer k);
	static const std::vector<const char*> Namen;
	static const char* const JahreszeitName[4];
	static const char* const WetterName[6];
	static const char* const RolleName[6];
	static const char* const OrtName[4];
};
}
