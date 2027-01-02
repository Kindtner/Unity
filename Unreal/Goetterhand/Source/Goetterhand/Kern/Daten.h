#pragma once
// Alle Werte des Spiels: Gebäude, Truppen, Völker, Forschung, Rezepte, Wunder und Namen.
#include <string>
#include <vector>

namespace Goetter
{
enum class Rolle { Holz, Erz, Nahrung, Bau, Gebet, Soldat };
// Neue Einträge nur hinten anfügen: Die Nummern stehen in Spielständen.
enum class Kaempfer { Keiner, Hoplit, Bogen, Reiter, Krieger, Jaguar, Priester, Haeuptling, Ahne, Langbogen, Katapult, Waechter, Schuetze, Bestie, Heiler };
enum class Jahreszeit { Fruehling, Sommer, Herbst, Winter };
enum class Wetter { Klar, Wolken, Regen, Gewitter, Schnee, Nebel };
enum class Gruppe { Wohnen, Wirtschaft, Militaer, Glaube };
enum class Vorrat { Holz, Erz, Nahrung, Stein, Metall, Brot, Raeucherware };
constexpr int Vorraete = 7, Staemme = 4, Tiere = 8;
/** Was jemand gelernt hat. Mehrere Ausbildungen zusammen ergeben eine höhere Klasse, die Reihenfolge ist egal. */
enum Schule : int { SchuleNah = 1, SchuleFern = 2, SchuleReiten = 4, SchuleWeihe = 8 };

struct Preis { int holz = 0, erz = 0, nahrung = 0, stein = 0, metall = 0, glaube = 0; std::string Text() const; };
struct Ausbildung { Kaempfer art; int holz, erz, nahrung; float dauer; };
struct BauArt
{
	std::string id, name, text, modell; Gruppe gruppe = Gruppe::Wohnen; int holz = 0, erz = 0, wohnen = 0, plaetze = 0;
	float radius = 0, groesse = 0, leben = 0, reichweite = 0, schaden = 0, takt = 1.5f; bool baubar = true; std::vector<Ausbildung> ausbildung;
	int stein = 0, metall = 0, schule = 0; std::string forschung;
	Preis Kosten() const { Preis p; p.holz = holz; p.erz = erz; p.stein = stein; p.metall = metall; return p; }
};
struct WunderArt { std::string id, name, text; int kosten = 0; float radius = 0, gesinnung = 0; char taste = ' '; };
struct KampfWert { const char* name; float leben, schaden, reichweite, takt, tempo; };
struct Gaben { float v[Vorraete]; };
struct StammArt { const char *name, *text; int tier; Gaben gaben; float ernte, schaden, gebet, lehre, tempo, bauen, forschung; const char* klassen[16]; };
struct TierArt { const char *name, *text; float tempo, schaden, leben; };
struct ForschungArt { const char *id, *name, *text; Preis preis; float dauer; const char *vor1, *vor2; };
struct Rezept { const char *bau, *name, *forschung; float dauer; Vorrat roh; int menge, holz; Vorrat aus; int ertrag; };

struct Daten
{
	static const std::vector<BauArt>& Bauten();
	static const BauArt& FindeBau(const std::string& id);
	static const std::vector<WunderArt>& Wunder();
	static const WunderArt& FindeWunder(const std::string& id);
	static const KampfWert& Kampf(Kaempfer k);
	static const StammArt& Stamm(int n); static const std::vector<const char*>& StammNamen(int n);
	static const KampfWert& Klasse(int schulen); static const TierArt& Tier(int n);
	static const std::vector<ForschungArt>& Forschung(); static const std::vector<Rezept>& Rezepte();
	static const char* const SchulName[4]; static const char* const VorratName[Vorraete];
	static const std::vector<const char*> Namen;
	static const char* const JahreszeitName[4];
	static const char* const WetterName[6];
	static const char* const RolleName[6];
	static const char* const OrtName[4];
};
}
