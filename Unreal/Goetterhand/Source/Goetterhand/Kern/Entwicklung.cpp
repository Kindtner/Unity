// Alles, was ein Volk ausmacht und womit es wächst: Völker, Ausbildungswege, Gefährten, Forschung, Rezepte und haltbare Vorräte.
#include "Simulation.h"
#include <algorithm>

namespace Goetter
{
// ---------- Werte ----------
const StammArt& Daten::Stamm(int n)
{
	// Die Laufbahnen sind nach Ausbildung nummeriert: 1 Kaserne, 2 Schießplatz, 4 Reitstall, 8 Tempel, Summen sind Verbindungen daraus.
	static const StammArt l[Staemme] = {
		{"Hellenen", "Baumeister und Denker. Gebete bringen 20 % mehr Glauben, die Forschung geht 20 % schneller.", 0, {{20, 0, 0, 50, 0, 10, 0}}, 1, 1, 1.2f, 1, 1, 1, 1.2f,
			{"Dorfbewohner", "Hoplit", "Bogenschütze", "Ritter", "Reiter", "Lanzenreiter", "Bogenreiter", "Hipparch", "Heiler", "Tempelwächter", "Sonnenschütze", "Myrmidone", "Sonnenreiter", "Löwenreiter", "Sturmreiter", "Halbgott"}},
		{"Nordleute", "Harte Krieger aus dem Eis. Truppen treffen 15 % härter, Schnee bremst sie nicht, Vorräte halten im Winter doppelt so lange.", 2, {{60, 10, 0, 10, 0, 0, 35}}, 1, 1.15f, 1, 1, 1, 1, 1,
			{"Dorfbewohner", "Speerträger", "Jäger", "Huskarl", "Reiter", "Jarlreiter", "Jagdreiter", "Jarl", "Seher", "Runenwächter", "Runenschütze", "Berserker", "Himmelsreiter", "Walkürenreiter", "Odinsjäger", "Einherjer"}},
		{"Nilvolk", "Meister der Felder. Ernten bringen 25 % mehr, Gebäude stehen 25 % schneller.", 1, {{0, 0, 30, 30, 0, 45, 0}}, 1.25f, 1, 1, 1, 1, 1.25f, 1,
			{"Dorfbewohner", "Sichelkrieger", "Nilschütze", "Medjai", "Reiter", "Lanzenreiter", "Wüstenreiter", "Feldherr", "Heilpriester", "Tempelwache", "Sonnenschütze", "Auserwählter des Ra", "Horusreiter", "Anubisreiter", "Falkenreiter", "Pharaonenheld"}},
		{"Yamato", "Schüler der Kampfkunst. Die Ausbildung dauert 30 % kürzer, Truppen laufen 10 % schneller.", 7, {{20, 20, 0, 10, 25, 0, 10}}, 1, 1, 1, .7f, 1.1f, 1, 1,
			{"Dorfbewohner", "Soldat", "Bogenschütze", "Ritter", "Reiter", "Samurai zu Pferd", "Bogenreiter", "Daimyo", "Mönch", "Kriegermönch", "Zenschütze", "Ronin", "Windreiter", "Tempelritter", "Yabusame", "Shogun"}}};
	return l[KlemmI(n, 0, Staemme - 1)];
}
const std::vector<const char*>& Daten::StammNamen(int n)
{
	// Immer abwechselnd Mann und Frau
	static const std::vector<const char*> l[] = {Namen,
		{"Bjorn", "Astrid", "Leif", "Sigrid", "Torsten", "Freydis", "Ragnar", "Ingrid", "Ulf", "Helga", "Sven", "Gudrun", "Erik", "Solveig", "Hakon", "Thyra", "Knut", "Ylva", "Arne", "Runa"},
		{"Amenhotep", "Nofret", "Ramose", "Merit", "Djoser", "Isis", "Chufu", "Hatschepsut", "Nebi", "Kija", "Seti", "Anchesa", "Pepi", "Teje", "Imhotep", "Neith", "Horemheb", "Satra", "Senmut", "Tuja"},
		{"Kenji", "Hana", "Takeshi", "Yuki", "Haru", "Aiko", "Ichiro", "Sakura", "Jiro", "Mei", "Daichi", "Emi", "Goro", "Kaede", "Shin", "Naomi", "Masato", "Rin", "Hideo", "Chiyo"},
		{"Cuauhtli", "Xochitl", "Itzcoatl", "Citlali", "Tenoch", "Izel", "Ocelotl", "Papalotl", "Tlaloc", "Nenetl"}};
	return l[KlemmI(n, 0, 4)];
}
const KampfWert& Daten::Klasse(int s)
{
	static const KampfWert l[16] = {{"", 40, 4, 1.6f, 1.2f, 3.4f}, {"", 130, 15, 2, 1.1f, 3.5f}, {"", 70, 13, 21, 1.7f, 3.6f}, {"", 215, 24, 2.1f, 1.1f, 3.7f}, {"", 150, 18, 2.6f, 1.1f, 7.2f}, {"", 250, 28, 2.8f, 1.1f, 7.2f}, {"", 135, 17, 20, 1.5f, 7.4f}, {"", 340, 38, 2.8f, 1, 7.4f},
		{"", 80, 9, 14, 2, 3.5f}, {"", 235, 21, 2.1f, 1.1f, 3.6f}, {"", 115, 24, 27, 1.6f, 3.8f}, {"", 370, 46, 2.3f, .85f, 4.7f}, {"", 210, 24, 2.7f, 1, 7.7f}, {"", 340, 36, 2.8f, 1, 7.4f}, {"", 205, 28, 24, 1.4f, 7.7f}, {"", 580, 70, 3, .8f, 7.8f}};
	return l[s & 15];
}
const char* const Daten::SchulName[4] = {"Kaserne", "Schießplatz", "Reitstall", "Tempel"};
const char* const Daten::VorratName[Vorraete] = {"Holz", "Erz", "Nahrung", "Stein", "Metall", "Brot", "Räucherware"};
const TierArt& Daten::Tier(int n)
{
	static const TierArt l[Tiere] = {
		{"Wolf", "Sein Heulen macht deinen Soldaten Mut: Sie treffen doppelt so hart.", 1, 24, 900}, {"Löwe", "Sein Gebrüll jagt Feinde in die Flucht.", 1, 30, 1000}, {"Bär", "Seine Pranken treffen alle Feinde ringsum.", .85f, 30, 1700}, {"Hirsch", "Wo er geht, heilen Wunden und wachsen Früchte.", 1.15f, 15, 800},
		{"Stier", "Rennt Feinde um und schleudert sie durch die Luft.", 1.1f, 34, 1500}, {"Eber", "Wühlt Erz und Stein aus dem Boden.", .95f, 24, 1100}, {"Panther", "Schnell und lautlos. Wittert Feinde von Weitem und trifft sehr hart.", 1.4f, 44, 800}, {"Drache", "Speit Feuer über ganze Gruppen.", .95f, 36, 1400}};
	return l[KlemmI(n, 0, Tiere - 1)];
}
const std::vector<ForschungArt>& Daten::Forschung()
{
	// Vier Reihen zu fünf: Nahrung, Handwerk, Krieg, Glaube. Preise: Holz, Erz, Nahrung, Stein, Metall, Glaube.
	static const std::vector<ForschungArt> l = {
		{"vorrat", "Vorratshaltung", "Frische Nahrung verdirbt nur noch halb so schnell.", {30, 0, 0, 10, 0, 0}, 40, "", ""},
		{"backen", "Backkunst", "Neues Gebäude: Bäckerei. Brot verdirbt nie und macht satter.", {40, 0, 20, 25, 0, 0}, 50, "vorrat", ""},
		{"raeuchern", "Räuchern", "Neues Gebäude: Räucherhaus. Räucherware bringt dich durch den Winter.", {50, 0, 30, 30, 0, 0}, 55, "vorrat", ""},
		{"fruchtwechsel", "Fruchtwechsel", "Jede Feldernte bringt 25 % mehr.", {60, 0, 50, 0, 0, 0}, 70, "backen", ""},
		{"poekeln", "Salz und Honig", "Bessere Rezepte: Honigbrot und Pökelfleisch ergeben deutlich mehr.", {60, 0, 60, 0, 20, 0}, 90, "raeuchern", "backen"},
		{"steinmetz", "Steinmetzkunst", "Neues Gebäude: Mietshaus. Arbeiter bringen mehr Stein.", {40, 10, 0, 20, 0, 0}, 45, "", ""},
		{"metallguss", "Metallguss", "Neues Gebäude: Schmelzofen. Er macht aus Erz Metall.", {50, 40, 0, 40, 0, 0}, 60, "steinmetz", ""},
		{"werkzeug", "Gutes Werkzeug", "Holzfäller und Bergleute tragen ein Drittel mehr.", {60, 20, 0, 0, 20, 0}, 70, "metallguss", ""},
		{"stahl", "Stahl", "Besseres Rezept: Der Schmelzofen liefert doppelt so viel Metall.", {60, 40, 0, 40, 30, 0}, 90, "metallguss", ""},
		{"baukunst", "Baukunst", "Gebäude stehen 40 % schneller.", {120, 0, 0, 120, 30, 0}, 110, "werkzeug", ""},
		{"kriegskunst", "Kriegskunst", "Jede Ausbildung dauert ein Drittel kürzer.", {30, 30, 30, 0, 0, 0}, 50, "", ""},
		{"belagerung", "Belagerung", "Neue Gebäude: Belagerungswerk und Katapultturm.", {70, 50, 0, 30, 0, 0}, 70, "kriegskunst", ""},
		{"festung", "Festungsbau", "Neue Gebäude: Wehrturm, Ballistenturm und Zitadelle.", {80, 0, 0, 120, 20, 0}, 100, "belagerung", "steinmetz"},
		{"ruestung", "Plattenrüstung", "Alle ausgebildeten Truppen halten 25 % mehr aus.", {0, 60, 0, 0, 40, 0}, 90, "kriegskunst", "metallguss"},
		{"meister", "Meisterschule", "Jede Ausbildung kostet nur noch die Hälfte.", {0, 0, 80, 0, 50, 60}, 120, "ruestung", ""},
		{"riten", "Heilige Riten", "Gebete bringen 20 % mehr Glauben.", {30, 0, 0, 20, 0, 20}, 45, "", ""},
		{"schauspiel", "Schauspiel", "Neue Gebäude: Theater und Arena.", {60, 0, 0, 40, 0, 20}, 60, "riten", ""},
		{"sternkunde", "Sternkunde", "Neue Gebäude: Orakel und Zornobelisk.", {40, 0, 0, 60, 0, 50}, 80, "riten", ""},
		{"tierbund", "Bund mit dem Tier", "Dein Gefährte wächst doppelt so schnell und setzt seine Gabe öfter ein.", {0, 0, 80, 0, 0, 50}, 80, "riten", ""},
		{"weltwunder", "Weltwunder", "Neues Gebäude: der Koloss.", {150, 0, 0, 200, 40, 100}, 150, "sternkunde", "baukunst"}};
	return l;
}
const std::vector<Rezept>& Daten::Rezepte()
{
	static const std::vector<Rezept> l = {
		{"baeckerei", "Brot", "", 8, Vorrat::Nahrung, 3, 0, Vorrat::Brot, 4}, {"baeckerei", "Honigbrot", "poekeln", 8, Vorrat::Nahrung, 3, 0, Vorrat::Brot, 6},
		{"raeucherhaus", "Räucherfleisch", "", 9, Vorrat::Nahrung, 3, 1, Vorrat::Raeucherware, 5}, {"raeucherhaus", "Pökelfleisch", "poekeln", 9, Vorrat::Nahrung, 3, 1, Vorrat::Raeucherware, 7},
		{"schmelze", "Eisen", "", 10, Vorrat::Erz, 3, 2, Vorrat::Metall, 2}, {"schmelze", "Stahl", "stahl", 10, Vorrat::Erz, 3, 2, Vorrat::Metall, 4}};
	return l;
}
std::string Preis::Text() const
{
	std::string t; const std::pair<int, const char*> l[] = {{holz, "Holz"}, {stein, "Stein"}, {erz, "Erz"}, {metall, "Metall"}, {nahrung, "Nahrung"}, {glaube, "Glaube"}};
	for (const auto& x : l) if (x.first > 0) t += (t.empty() ? "" : ", ") + std::to_string(x.first) + " " + x.second;
	return t.empty() ? "nichts" : t;
}

// ---------- Volk und Gefährte ----------
void Simulation::WaehleStamm(int n, int tier)
{
	stamm = KlemmI(n, 0, Staemme - 1); kreatur.art = KlemmI(tier, 0, Tiere - 1); kreatur.leben = KreaturLeben(); const auto& l = Daten::StammNamen(stamm); int i = 0;
	for (Mensch* m : leute) if (m->team == 0) m->name = l[size_t(i++) % l.size()];
}
void Simulation::Startgaben() { for (int i = 0; i < Vorraete; i++) vorrat[i] += Daten::Stamm(stamm).gaben.v[i]; }
std::string Simulation::Titel(const Mensch& m) const { return m.team == 0 && m.schulen ? Daten::Stamm(stamm).klassen[m.schulen & 15] : Daten::Kampf(m.art).name; }
const KampfWert& Simulation::Wert(const Mensch& m) { return m.team == 0 && m.schulen ? Daten::Klasse(m.schulen) : Daten::Kampf(m.art); }

// ---------- Vorräte ----------
float Simulation::Essbar() const { return vorrat[2] + (vorrat[int(Vorrat::Brot)] + vorrat[int(Vorrat::Raeucherware)]) * Satt; }
/** Erst wird Frisches gegessen, dann Haltbares. Liefert, was gefehlt hat. */
float Simulation::Iss(float menge)
{
	float n = std::min(menge, vorrat[2]); vorrat[2] -= n; menge -= n;
	for (const Vorrat v : {Vorrat::Brot, Vorrat::Raeucherware}) { n = std::min(menge, vorrat[int(v)] * Satt); vorrat[int(v)] -= n / Satt; menge -= n; }
	return std::max(0.f, menge);
}
float Simulation::Verderb() const
{
	const Jahreszeit j = Zeit4(); float f = j == Jahreszeit::Winter ? .0032f : j == Jahreszeit::Sommer ? .0012f : .0008f; if (Kann("vorrat")) f *= .5f;
	if (Habe("speicher")) f *= .6f;
	if (stamm == 1 && j == Jahreszeit::Winter) f *= .5f;
	return f;
}
std::string Simulation::Fehlt(const Preis& p) const
{
	if (vorrat[0] < float(p.holz)) return "Es fehlt Holz";
	if (vorrat[int(Vorrat::Stein)] < float(p.stein)) return "Es fehlt Stein";
	if (vorrat[1] < float(p.erz)) return "Es fehlt Erz";
	if (vorrat[int(Vorrat::Metall)] < float(p.metall)) return "Es fehlt Metall";
	if (Essbar() < float(p.nahrung)) return "Es fehlt Nahrung";
	if (glaube < float(p.glaube)) return "Es fehlt Glaube";
	return {};
}
void Simulation::Zahle(const Preis& p, float f)
{
	vorrat[0] -= float(p.holz) * f; vorrat[1] -= float(p.erz) * f; vorrat[int(Vorrat::Stein)] -= float(p.stein) * f; vorrat[int(Vorrat::Metall)] -= float(p.metall) * f; glaube = std::min(float(MaxGlaube()), glaube - float(p.glaube) * f);
	if (f > 0) Iss(float(p.nahrung) * f); else vorrat[2] -= float(p.nahrung) * f;
}
const Rezept* Simulation::AktivesRezept(const Bau& b) const { const Rezept* r = nullptr; for (const Rezept& x : Daten::Rezepte()) if (b.Ist(x.bau) && (!*x.forschung || Kann(x.forschung))) r = &x; return r; }
/** Ein Arbeitsgang. Etwas Frisches bleibt immer übrig, damit niemand vor vollen Backöfen hungert. */
bool Simulation::Verarbeite(const Bau& b, const Rezept& r)
{
	float &roh = vorrat[int(r.roh)], &aus = vorrat[int(r.aus)]; const float rest = r.roh == Vorrat::Nahrung && Essbar() < 60 ? 20.f : 0.f;
	if (roh < float(r.menge) + rest || vorrat[0] < float(r.holz) || aus + float(r.ertrag) > float(Lagerplatz())) return false;
	roh -= float(r.menge); vorrat[0] -= float(r.holz); aus += float(r.ertrag); Melde(Was::Ertrag, b.p, "+" + std::to_string(r.ertrag) + " " + r.name, {}, {}, b.art->groesse); return true;
}

// ---------- Forschung ----------
int Simulation::ForschungNr(const char* id) { const auto& l = Daten::Forschung(); for (size_t i = 0; i < l.size(); i++) if (std::string(l[i].id) == id) return int(i); return -1; }
bool Simulation::Kann(const char* id) const { const int n = ForschungNr(id); return n >= 0 && (wissen >> n & 1); }
float Simulation::ForschTempo() const { const int n = Zahl("akademie"); return (n ? std::min(2.f, 1 + .25f * float(n - 1)) : .5f) * Daten::Stamm(stamm).forschung; }
std::string Simulation::Erforsche(int n)
{
	const auto& l = Daten::Forschung(); if (n < 0 || n >= int(l.size())) return "Das gibt es nicht";
	const ForschungArt& f = l[size_t(n)]; if (wissen >> n & 1) return "Das wisst ihr schon";
	if (forscht >= 0) return std::string("Erst wird fertig erforscht: ") + l[size_t(forscht)].name;
	for (const char* v : {f.vor1, f.vor2}) if (*v && !Kann(v)) return std::string("Erst erforschen: ") + l[size_t(ForschungNr(v))].name;
	const std::string x = Fehlt(f.preis); if (!x.empty()) return x;
	Zahle(f.preis); forscht = n; forschRest = f.dauer; return {};
}
void Simulation::SchrittForschung(float dt)
{
	if (forscht < 0) return;
	forschRest -= dt * ForschTempo(); if (forschRest > 0) return;
	const ForschungArt& f = Daten::Forschung()[size_t(forscht)]; wissen |= 1u << forscht; forscht = -1; Melde(Was::Forschung, Feuerstelle(), std::string("Erforscht: ") + f.name);
	if (std::string(f.id) == "ruestung") for (Mensch* m : leute) if (m->team == 0 && m->schulen && m->Lebt()) Miss(*m);
}

// ---------- Ausbildung ----------
static int Bits(int s) { int n = 0; for (; s; s &= s - 1) n++; return n; }
/** Jede weitere Ausbildung verlangt mehr: erst Erz, für die dritte und vierte auch Metall. */
Preis Simulation::Lehrgeld(const Mensch& m, int schule) const
{
	Preis p = schule == SchuleNah ? Preis{0, 20, 15, 0, 0, 0} : schule == SchuleFern ? Preis{25, 0, 15, 0, 0, 0} : schule == SchuleReiten ? Preis{20, 10, 35, 0, 0, 0} : Preis{0, 0, 20, 0, 0, 20};
	const int n = Bits(m.schulen); if (n == 1) p.erz += 15; else if (n == 2) { p.metall += 12; p.nahrung += 10; } else if (n >= 3) { p.metall += 30; p.nahrung += 25; p.glaube += 20; }
	if (Kann("meister")) for (int* v : {&p.holz, &p.erz, &p.nahrung, &p.metall, &p.glaube}) *v = (*v + 1) / 2;
	return p;
}
float Simulation::LehrDauer(const Mensch& m, const Bau& b) const { return (10 + 5 * float(Bits(m.schulen))) * Daten::Stamm(stamm).lehre * (Kann("kriegskunst") ? .67f : 1) * (b.Ist("burg") ? .6f : 1); }
std::string Simulation::Schicke(Mensch& m, Bau& b)
{
	const int s = b.art->schule; if (!s || b.team != 0 || !b.steht || !b.Fertig()) return "Hier wird niemand ausgebildet";
	if (m.Schwer() || m.art == Kaempfer::Ahne) return "Das passt nicht durch die Tür";
	if (m.schulen & s) return m.name + " hat das schon gelernt";
	if (m.lehre) return m.name + " lernt schon";
	const Preis p = Lehrgeld(m, s); const std::string x = Fehlt(p); if (!x.empty()) return x + " (Ausbildung: " + p.Text() + ")";
	if (m.menge > 0) { vorrat[int(m.traegt)] += float(m.menge); m.menge = 0; }
	Zahle(p); m.lehrgeld = p; m.lehre = s; m.schule = &b; m.drin = false; m.posten.reset(); m.ort = nullptr; m.feind = nullptr; m.ziel = nullptr; m.baum = nullptr; m.bau = nullptr; Denke(m, 0); return {};
}
/** Knopf am Gebäude: holt den nächsten passenden Menschen. */
std::string Simulation::Rufe(Bau& b, bool soldat)
{
	Mensch* z = nullptr; float bd = 0; int n = 0;
	for (Mensch* m : leute)
	{
		if (m->team != 0 || !m->Lebt() || m->tun == Tun::Gehalten || m->tun == Tun::Flug) continue;
		if (!m->Soldat() && !m->lehre) n++;
		if (m->lehre || m->Soldat() != soldat || (m->schulen & b.art->schule) || m->Schwer() || m->art == Kaempfer::Ahne) continue;
		const float d = Abstand(m->p, b.p) + (soldat ? 0.f : 25.f * float(6 - std::min(6, Arbeiter(m->rolle)))); if (!z || d < bd) { z = m; bd = d; }
	}
	if (!z) return soldat ? "Kein Soldat, der das noch lernen kann" : "Niemand ist frei";
	if (!soldat && n <= 3) return "Drei Leute müssen für die Arbeit bleiben";
	return Schicke(*z, b);
}
void Simulation::BrichAb(Mensch& m) { if (!m.lehre) return; Zahle(m.lehrgeld, -1); m.lehre = 0; m.schule = nullptr; m.drin = false; }
void Simulation::Lerne(Mensch& m, float dt)
{
	if (!m.schule || !m.schule->steht || m.schule->team != 0) { BrichAb(m); Denke(m, .2f); return; }
	if (!m.drin)
	{
		if (m.tun != Tun::Lernen) { m.laeuft = false; if (m.zeit <= 0) GeheZu(m, Rand(*m.schule, m), Tun::Lernen); return; }
		if (!Laufe(m, 1.2f, dt) || m.tun != Tun::Lernen) return;
		int n = 0; for (const Mensch* o : leute) if (o->schule == m.schule && o->drin && o->Lebt()) n++;
		if (n >= 4) { Denke(m, 1.5f); return; }
		m.drin = true; m.zeit = LehrDauer(m, *m.schule); m.gewaehlt = false; return;
	}
	m.laeuft = false; if (m.zeit > 0) return;
	const Bau& b = *m.schule; m.schulen |= m.lehre; m.lehre = 0; m.schule = nullptr; m.drin = false; m.rolle = Rolle::Soldat;
	// Das Aussehen folgt der Ausbildung: Wer reiten kann, reitet; wer nur schießen kann, trägt den Bogen
	const int s = m.schulen; m.art = s & SchuleReiten ? Kaempfer::Reiter : s & SchuleNah ? Kaempfer::Hoplit : s & SchuleFern ? Kaempfer::Bogen : Kaempfer::Heiler;
	const KampfWert& k = Wert(m); m.tempo = k.tempo * w.Von(.95f, 1.05f) * Daten::Stamm(stamm).tempo; Miss(m); m.leben = m.maxLeben; m.posten = b.p + (m.p - b.p).Norm() * (b.art->radius + w.Von(3, 7)); Denke(m, .1f);
	Melde(Was::Aufstieg, m.p, m.name + " ist jetzt " + Titel(m), std::to_string(Bits(s)), {}, m.hoehe);
}
void Simulation::Miss(Mensch& m) { const float anteil = m.maxLeben > 0 ? m.leben / m.maxLeben : 1; m.maxLeben = Wert(m).leben * (Kann("ruestung") ? 1.25f : 1); m.leben = m.maxLeben * anteil; }

// ---------- Gaben für die Hand ----------
bool Simulation::NimmBrocken(Ort& o) { if ((o.art != OrtArt::Erzader && o.art != OrtArt::Wildgrund) || o.brocken < 1) return false; o.brocken -= 1; return true; }
bool Simulation::IstLager(V2 p, Vorrat v) const
{
	if (Abstand(p, Feuerstelle()) < 9) return true;
	for (const Bau* b : bauten) if (b->team == 0 && b->steht && b->Fertig() && (b->Ist("lager") || (v == Vorrat::Holz && b->Ist("saegewerk")) || (v == Vorrat::Nahrung && b->Ist("speicher")) || (v == Vorrat::Stein && b->Ist("steinbruch")) || (v == Vorrat::Erz && (b->Ist("mine") || b->Ist("schmelze")))) && Abstand(b->p, p) < b->art->radius + 4) return true;
	return false;
}

// ---------- Gabe des Gefährten ----------
float Simulation::KreaturLeben() const { return Daten::Tier(kreatur.art).leben * kreatur.groesse; }
void Simulation::Gabe(Mensch* f)
{
	Kreatur& k = kreatur; if (k.kraft > 0) return;
	const float neu = (Kann("tierbund") ? 11.f : 20.f) * (k.art == 3 || k.art == 5 ? 2.f : 1.f), s = Daten::Tier(k.art).schaden * k.groesse; const bool nah = f && Abstand(f->p, k.p) < 16;
	const auto Jeder = [this](V2 p, float r, auto&& tat) { for (size_t i = 0; i < leute.size(); i++) { Mensch* m = leute[i]; if (m->team == 1 && m->Lebt() && m->tun != Tun::Gehalten && m->tun != Tun::Flug && Abstand(m->p, p) < r) tat(*m); } };
	switch (k.art)
	{
	case 0: if (!nah) return; for (Mensch* m : leute) if (m->team == 0 && m->Soldat() && m->Lebt() && Abstand(m->p, k.p) < 28) m->mut = std::max(m->mut, 12.f); k.tut = "heult, deine Truppen fassen Mut"; break;
	case 1: if (!nah) return; Jeder(k.p, 15, [](Mensch& m) { if (!m.Schwer()) { m.irrt = 5; m.feind = nullptr; } }); k.tut = "brüllt, Feinde fliehen"; break;
	case 2: if (!nah) return; Jeder(k.p, 7 + k.groesse, [&](Mensch& m) { Verletze(m, s * 1.6f); }); k.tut = "schlägt um sich"; break;
	case 3: if (f) return; for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && Abstand(m->p, k.p) < 20) m->leben = std::min(m->maxLeben, m->leben + 25); vorrat[2] = std::min(float(Lagerplatz()), vorrat[2] + 6); Melde(Was::Ertrag, k.p, "+6 Nahrung"); k.tut = "lässt Früchte wachsen"; break;
	case 4: if (!nah) return; Jeder(k.p, 7 + k.groesse, [&](Mensch& m) { Verletze(m, s * .8f); if (m.Lebt() && !m.Schwer()) Schleudere(m, (m.p - k.p).Norm() * 9, 9); }); k.tut = "rennt alles um"; break;
	case 5: { if (f) return; for (const Vorrat v : {Vorrat::Erz, Vorrat::Stein}) vorrat[int(v)] = std::min(float(Lagerplatz()), vorrat[int(v)] + 5); Melde(Was::Ertrag, k.p, "+5 Erz, +5 Stein"); k.tut = "wühlt im Boden"; break; }
	case 6: if (!nah) return; Verletze(*f, s * 2); k.tut = "springt aus dem Schatten"; break;
	default: { if (!f || Abstand(f->p, k.p) > 24) return; const V2 z = f->p; for (int i = 0; i < 3; i++) Melde(Was::Feuerkugel, k.p, {}, {}, z + Richtung(float(i) * 2.1f) * (i ? 3.f : 0.f), welt.H(k.p) + 2.2f * k.groesse); Jeder(z, 8, [&](Mensch& m) { Verletze(m, s * 1.5f); }); for (Bau* b : bauten) if (b->team == 1 && Abstand(b->p, z) < 9 + b->art->radius) b->feuer = std::max(b->feuer, 8.f); k.tut = "speit Feuer"; break; }
	}
	k.kraft = neu; Melde(Was::Gabe, k.p, {}, std::to_string(k.art), {}, welt.H(k.p));
}
}
