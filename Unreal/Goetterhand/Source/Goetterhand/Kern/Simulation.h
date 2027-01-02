#pragma once
// Die ganze Spiellogik, ohne Unreal. Die Darstellung liest nur mit und reagiert auf Ereignisse.
#include "Daten.h"
#include "Welt.h"
#include <deque>
#include <memory>
#include <optional>

namespace Goetter
{
enum class Tun { Denken, Gehen, Arbeiten, Abliefern, Beten, Schlafen, Kaempfen, Gehalten, Flug, Tot, Lernen };
struct Bau; struct Ort; struct Stadt;

struct Mensch
{
	int id = 0, team = 0; std::string name; Rolle rolle = Rolle::Holz; Kaempfer art = Kaempfer::Keiner; float leben = 0, maxLeben = 0, blick = 0, tempo = 0; int aussehen = 0;
	V2 p; float hoehe = 0; Tun tun = Tun::Denken; float zeit = 0, takt = 0, gefroren = 0, wirr = 0, irrt = 0, mut = 0, bann = 0, restzeit = -1; int menge = 0; Vorrat traegt = Vorrat::Holz;
	bool hatWeg = false; std::vector<V2> weg; int wegI = 0; float stau = 0; V2 letzte;
	Baum* baum = nullptr; Bau* bau = nullptr; Ort* ort = nullptr; Mensch* feind = nullptr; Bau* ziel = nullptr; std::optional<V2> posten; bool ueberfall = false, gewaehlt = false;
	Stadt* stadt = nullptr; float vx = 0, vy = 0, vz = 0; bool laeuft = false; float gestorben = 0; int wellenId = 0;
	/** schulen: was jemand kann (Summe aus Schule). lehre: was gerade gelernt wird, schule: wo. drin: steckt im Gebäude und ist nicht zu sehen. */
	int schulen = 0, lehre = 0; Bau* schule = nullptr; bool drin = false; Preis lehrgeld;
	bool Soldat() const { return art != Kaempfer::Keiner; }
	bool Lebt() const { return tun != Tun::Tot; }
	/** Zu schwer, um geworfen, gebannt oder fortgerissen zu werden. */
	bool Schwer() const { return art == Kaempfer::Haeuptling || art == Kaempfer::Katapult || art == Kaempfer::Waechter || art == Kaempfer::Bestie; }
	bool AmZiel() const { return !hatWeg || wegI >= int(weg.size()); }
};
struct Bau
{
	int id = 0, team = 0; const BauArt* art = nullptr; V2 p; float dreh = 0, leben = 0, fortschritt = 0, feuer = 0, takt = 0, restzeit = -1; bool steht = true; Stadt* stadt = nullptr;
	std::vector<Kaempfer> schlange; float ausbildung = 0, werk = 0;
	bool Fertig() const { return fortschritt >= 1; }
	bool Wall() const { return art->id == "mauer" || art->id == "tor" || art->id == "felswall"; }
	bool Ist(const char* was) const { return art->id == was; }
};
struct Ort { int id = 0; OrtArt art = OrtArt::Erzader; V2 p; int team = -1; float anspruch = 0; int stufe = 1, meine = 0, fremde = 0; Stadt* stadt = nullptr; float brocken = 6; };
struct Stadt { int id = 0, stufe = 1; std::string name; V2 p; float glaube = 0, truppZeit = 0; bool bekehrt = false; float Radius() const { return float(30 + stufe * 7); } };
struct Kreatur { V2 p; float blick = 0, groesse = 1, laune = .8f, hunger = 0, zeit = 0, leben = 900, takt = 0, mut = 0; V2 ziel; bool laeuft = false, kaempft = false; std::string tut = "schaut sich um"; int art = 0; float kraft = 8; };
struct Schild { V2 p; float rest = 0, r = 0; };
enum class Was { Meldung, Alarm, Treffer, Pfeil, Fels, Feuerkugel, Tod, Baumfall, Fertig, Zerstoert, Geburt, Wunder, Blitz, Erobert, Ertrag, Auftrag, Aufstieg, Forschung, Gabe };
struct Ereignis { Was was = Was::Meldung; V2 a, b; float h = 0; std::string text, id; };
struct AuftragText { const char* titel; const char* text; };

class Simulation
{
public:
	Welt& welt; Wege wege; Wuerfel w;
	// Gestorbene und Zerstörtes bleiben im Speicher, damit Verweise darauf gültig sind.
	std::vector<Mensch*> leute; std::vector<Bau*> bauten; std::deque<Ort> orte; std::deque<Stadt> staedte; std::vector<Schild> schilde; Kreatur kreatur;
	std::deque<Ereignis> ereignisse;
	float vorrat[Vorraete] = {90, 25, 90, 30, 0, 0, 0};
	int stamm = 0, forscht = -1; uint32_t wissen = 0; float forschRest = 0;
	static constexpr float Satt = 1.5f;    // Haltbares macht satter als Frisches
	float glaube = 60, gesinnung = 0, zeit = 0, tag = .32f, tagTempo = 1, jahr = 0; int tagZahl = 1, welle = 0; bool sonneHaelt = false, gewonnen = false, verloren = false;
	Wetter wetter = Wetter::Klar; float wetterRest = 90, regen = 0, schneefall = 0, wolken = 0, nebel = 0, schnee = 0, naesse = 0, schwere = 1; int auftrag = 0, gaben = 0, gewirkt = 0, adern = 0;
	V2 handPunkt;                          // folgt der Götterhand, für den Lichtstrahl
	static constexpr float Tageslaenge = 300, Jahreslaenge = 960;
	static const std::vector<AuftragText> Auftraege;

	explicit Simulation(Welt& welt, uint32_t saat = 11);
	Simulation(const Simulation&) = delete; Simulation& operator=(const Simulation&) = delete;
	void Schritt(float dt);
	/** Ganze Partie auf ein Band schreiben oder von dort lesen. false: Das Band passt nicht. */
	bool Tausche(class Band& b);

	// Auskünfte
	V2 Feuerstelle() const { return welt.start; }
	int Zahl(const char* id) const; bool Habe(const char* id) const;
	int Lagerplatz() const, Wohnraum() const, Volk() const, MaxGlaube() const, Arbeiter(Rolle r) const;
	float Einfluss() const, Nacht() const, ErnteFaktor() const; bool ImEinfluss(V2 p) const;
	Jahreszeit Zeit4() const { return Jahreszeit(int(jahr * 4) % 4); }

	// Volk, Ausbildung, Vorräte und Forschung (Entwicklung.cpp)
	void WaehleStamm(int n, int tier); void Startgaben(); std::string Titel(const Mensch& m) const; static const KampfWert& Wert(const Mensch& m);
	float Essbar() const, Verderb() const, ForschTempo() const, KreaturLeben() const; std::string Fehlt(const Preis& p) const; const Rezept* AktivesRezept(const Bau& b) const;
	static int ForschungNr(const char* id); bool Kann(const char* id) const; bool Erlaubt(const BauArt& a) const { return a.forschung.empty() || Kann(a.forschung.c_str()); } std::string Erforsche(int n);
	Preis Lehrgeld(const Mensch& m, int schule) const; float LehrDauer(const Mensch& m, const Bau& b) const; std::string Schicke(Mensch& m, Bau& b), Rufe(Bau& b, bool soldat);
	bool NimmBrocken(Ort& o), IstLager(V2 p, Vorrat v) const;

	// Eingriffe des Gottes. Ein Text als Antwort nennt den Grund, warum es nicht geht; leer heißt: es ging.
	std::string BauHindernis(const BauArt& a, V2 p, bool kosten = true) const;
	Bau* Baue(const std::string& id, V2 p, float dreh);
	std::string Ausbilden(Bau& b, int i);
	void SetzeRolle(Rolle r, int richtung); void GibRolle(Mensch& m, Rolle r);
	std::string Befehl(const std::vector<Mensch*>& wer, V2 p);
	std::string BaueAussenposten(Ort& o);
	/** richtung: Blickrichtung für Felswall und Flutwelle. */
	std::string Wirke(const std::string& id, V2 p, V2 richtung = {0, 1}); int WunderKosten(const WunderArt& a) const;
	void SetzeWetter(Wetter n, float dauer) { wetter = n; wetterRest = dauer; }
	/** Nur für den Trailer: stellt jemanden auf die Karte. */
	Mensch& Neuling(int team, V2 p, Rolle r, Kaempfer a, Stadt* s = nullptr) { return NeuerMensch(team, p, r, a, s); }
	void Greife(Mensch& m); void Lasse(Mensch& m, V2 p, float h, float vx, float vy, float vz);
	/** Etwas aus der Hand des Gottes schlägt auf: am Lager wird es Vorrat, sonst richtet es Schaden an. */
	void Aufschlag(Vorrat was, V2 p, float wucht); void Faelle(Baum& t); void Streichle();
	void Beeindrucke(V2 p, float punkte); void Schaden(V2 p, float r, float s, float bauFaktor); void Verletze(Mensch& m, float s);

private:
public:
	struct Wirkung { std::string id; V2 p, richtung{0, 1}; float t = 0, rest = 0; bool los = false; int nummer = 0, zahl = 0; };
	const std::vector<Wirkung>& Wirkungen() const { return wirkungen; }
private:
	std::deque<Mensch> alleLeute; std::deque<Bau> alleBauten; std::vector<Wirkung> wirkungen;
	int naechsteId = 1; float geburt = 40, ueberfallIn = 470, sekunde = 0, truppIn = 620, notruf = 0; bool notGemeldet = false;

	Mensch& NeuerMensch(int team, V2 p, Rolle r, Kaempfer a, Stadt* s); Bau& NeuerBau(const char* id, V2 p, float dreh, int team, bool fertig, Stadt* s = nullptr);
	void BaueStadt(V2 p, int st, const char* name); void Nachschub(Stadt& s); void LegeOrte(); V2 Nahe(V2 p);
	void Melde(Was x, V2 a, const std::string& t = {}, const std::string& id = {}, V2 b = {}, float h = 0);
	void Himmel(float dt); void NeuesWetter(); void JedeSekunde(); void Bekehre(Stadt& s); void PruefeAuftrag();
	float Iss(float menge); void Zahle(const Preis& p, float f = 1); bool Verarbeite(const Bau& b, const Rezept& r); void SchrittForschung(float dt); void Lerne(Mensch& m, float dt); void BrichAb(Mensch& m); void Miss(Mensch& m); void Gabe(Mensch* f);
	void Denke(Mensch& m, float t); bool GeheZu(Mensch& m, V2 z, Tun danach = Tun::Gehen); bool Laufe(Mensch& m, float nah, float dt, float f = 1); void HalteAbstand();
	Mensch* NaechsterFeind(const Mensch& m, float r) const; Bau* Sammelstelle(V2 p, Vorrat v) const; Bau* FreierPlatz(const char* id, const Mensch& m) const; V2 Rand(const Bau& b, const Mensch& m) const;
	void SchrittMensch(Mensch& m, float dt); void Entscheide(Mensch& m); void Arbeite(Mensch& m, float dt); void Trage(Mensch& m);
	float Staerke(const Mensch& m) const; bool Kaempfe(Mensch& m, float dt); void Treffe(Mensch& a, Mensch& z); bool Geschuetzt(V2 p, int team) const; void Stirb(Mensch& m, bool kampf); void SchadeBau(Bau& b, float s);
	void SchrittBau(Bau& b, float dt); void SchrittOrte(float dt); Bau* ZielFuer(const Mensch& m) const; void SchrittFeinde(float dt); void Sende(Stadt& s, int n, Ort* o);
	void Fliege(Mensch& m, float dt); void Zuweisen(Mensch& m); void SchrittKreatur(float dt); void SchrittWunder(float dt); void Schleudere(Mensch& m, V2 weg, float hoch); bool VorWall(Mensch& m, V2 q);
	Mensch* NaechsterAzteke(V2 p, float r) const;
	Stadt* NaechsteStadt(V2 p); int ZaehleBau(const Bau* b, const Mensch* ausser, bool nurLebende) const;
};
}
