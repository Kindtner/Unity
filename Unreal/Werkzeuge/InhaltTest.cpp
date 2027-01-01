// Prüft jedes Gebäude, jedes Wunder, Mauern und Ausbildung einzeln.
#include "../Goetterhand/Source/Goetterhand/Kern/Simulation.h"
#include <cstdio>
#include <functional>
using namespace Goetter;
static int fehler = 0;
static void Pruefe(bool ok, const std::string& was) { if (!ok) fehler++; std::printf("%s %s\n", ok ? "ok    " : "FEHLER", was.c_str()); }
struct Spiel
{
	Welt welt; Simulation s{welt};
	void Reich() { s.vorrat[0] = s.vorrat[1] = s.vorrat[2] = 200; s.glaube = 100; }
	void Lauf(float sek) { for (int i = 0; i < int(sek * 20); i++) s.Schritt(.05f); }
	Bau* Stelle(const std::string& id, bool fertig = true)
	{
		const BauArt& a = Daten::FindeBau(id);
		for (float r = 11; r < 300; r += 3) for (float w = 0; w < 6.28f; w += .15f) { s.vorrat[0] = s.vorrat[1] = 1000; if (Bau* b = s.Baue(a.id, welt.start + Richtung(w) * r, 0)) { if (fertig) b->fortschritt = 1; Reich(); return b; } }
		return nullptr;
	}
	float Leben(int team, V2 p, float r) { float l = 0; for (const Mensch* m : s.leute) if (m->team == team && m->Lebt() && Abstand(m->p, p) < r) l += m->leben; return l; }
	int Zahl(int team) { int n = 0; for (const Mensch* m : s.leute) if (m->team == team && m->Lebt()) n++; return n; }
};
int main()
{
	for (const BauArt& a : Daten::Bauten())
	{
		if (!a.baubar) continue;
		Spiel g; if (a.id == "fischer") g.Stelle("koloss"); Bau* b = g.Stelle(a.id, false); if (!b) { Pruefe(false, "Platz für " + a.name); continue; }
		for (int t = 0; t < 200 && !b->Fertig(); t++) g.Lauf(1);
		bool gut = b->Fertig(); std::string extra;
		for (size_t i = 0; gut && i < a.ausbildung.size(); i++)
		{
			g.Stelle("insula"); g.Reich(); const int vor = g.s.Arbeiter(Rolle::Soldat); const std::string grund = g.s.Ausbilden(*b, int(i));
			if (!grund.empty()) { gut = false; extra = grund; break; }
			g.Lauf(22); if (g.s.Arbeiter(Rolle::Soldat) <= vor) { gut = false; extra = "niemand ausgebildet"; }
		}
		Pruefe(gut, "Gebäude " + a.name + (extra.empty() ? "" : ": " + extra));
	}
	// Wirkung der neuen Gebäude
	{ Spiel g; const int vor = g.s.MaxGlaube(); const float e = g.s.Einfluss(); g.Stelle("koloss"); Pruefe(g.s.MaxGlaube() == vor + 100 && g.s.Einfluss() > e + 60, "Koloss wirkt"); }
	{ Spiel g; g.Stelle("orakel"); Pruefe(g.s.WunderKosten(Daten::FindeWunder("meteor")) == 94, "Orakel senkt Kosten"); }
	{ Spiel g; g.Stelle("koloss"); Bau* b = g.Stelle("fischer"); g.s.jahr = .8f; for (Mensch* m : g.s.leute) if (m->team == 0) { g.s.GibRolle(*m, Rolle::Nahrung); m->bau = b; } g.s.tag = .35f; g.Lauf(60); int n = 0; for (const Mensch* m : g.s.leute) n += m->team == 0 && m->bau == b; Pruefe(b && n > 0, "Fischer arbeiten im Winter"); }
	// Mauer hält auf
	for (const bool mitWall : {false, true})
	{
		Spiel g; Mensch* k = nullptr; for (Mensch* m : g.s.leute) if (m->art == Kaempfer::Krieger) { k = m; break; }
		for (Mensch* m : g.s.leute) if (m->team == 0) m->p = m->p + V2{-40, 0};
		k->p = g.welt.start + V2{45, 0}; k->stadt = nullptr; k->ueberfall = true; g.s.kreatur.p = g.welt.start + V2{-60, 0};
		if (mitWall) { g.Reich(); g.s.Wirke("felswall", g.welt.start + V2{30, 0}, V2{1, 0}); }
		g.Lauf(9); const float weit = k->p.x - g.welt.start.x; Pruefe(mitWall ? weit > 30 : weit < 28, std::string(mitWall ? "Felswall hält Krieger auf" : "ohne Wall kommt er durch") + " (x=" + std::to_string(int(weit)) + ")");
	}
	// Wunder gegen eine Aztekenstadt
	for (const WunderArt& a : Daten::Wunder())
	{
		Spiel g; const V2 stadt = g.s.staedte[0].p, feuer = g.welt.start; g.Stelle("koloss"); Bau* farm = g.Stelle("farm"); g.s.glaube = 200; g.s.vorrat[2] = 50; g.Lauf(.05f); g.s.glaube = 200;
		for (Mensch* m : g.s.leute) if (m->team == 0) m->leben = 20;
		V2 dicht = stadt; int best = -1; for (const Mensch* m : g.s.leute) if (m->stadt == &g.s.staedte[0]) { int n = 0; for (const Mensch* o : g.s.leute) n += o->team == 1 && Abstand(o->p, m->p) < std::max(6.f, a.radius * .7f); if (n > best) { best = n; dicht = m->p; } }
		const int az = g.Zahl(1), wir = g.Zahl(0); const float l0 = g.Leben(1, stadt, 80), g0 = g.s.staedte[0].glaube, n0 = g.s.vorrat[2];
		const std::string id = a.id; const bool eigen = id == "ernte" || id == "heilung" || id == "manna" || id == "segen" || id == "schild" || id == "erzader" || id == "waechter" || id == "ahnen" || id == "mut" || id == "hain";
		const size_t orte = g.s.orte.size(), bauten = g.s.bauten.size(); Bau* baustelle = nullptr; if (id == "segen") { baustelle = g.Stelle("haus", false); g.s.glaube = 200; }
		const V2 ziel = id == "ernte" ? farm->p : id == "segen" ? baustelle->p : id == "erzader" ? feuer + V2{0, 12} : eigen ? feuer : dicht;
		const std::string grund = g.s.Wirke(id, ziel, (stadt - dicht).Norm()); bool ok = grund.empty(); g.s.handPunkt = ziel; int meiste = 0; bool geflogen = false, irr = false, kampf = false; g.Lauf(.1f);
		for (const Mensch* m : g.s.leute) irr |= m->irrt > 0; 
		for (int i = 0; i < 27 * 4; i++) { g.Lauf(.25f); meiste = std::max(meiste, g.Zahl(0)); for (const Mensch* m : g.s.leute) { geflogen |= m->team == 1 && m->tun == Tun::Flug; kampf |= m->team == 1 && m->feind && m->feind->team == 1; } if (i == 2 && id == "heilung") { float l = 0; for (const Mensch* m : g.s.leute) if (m->team == 0) l = std::max(l, m->leben); ok = ok && l >= 39; } }
		const float l1 = g.Leben(1, stadt, 80); const int az1 = g.Zahl(1), wir1 = g.Zahl(0);
		if (id == "tornado" || id == "flutwelle") ok = ok && geflogen && l1 < l0;
		else if (id == "plage" || id == "vulkan" || id == "sternenfall" || id == "lichtstrahl" || id == "blitz" || id == "feuer" || id == "meteor") ok = ok && l1 < l0;
		else if (id == "sirene") ok = ok && meiste > wir + 2 && az1 < az;
		else if (id == "nebel") ok = ok && irr; else if (id == "wahnsinn") ok = ok && kampf && l1 < l0;
		else if (id == "ernte") ok = ok && g.s.vorrat[2] > n0 + 12; else if (id == "manna") ok = ok && g.s.vorrat[2] > n0 + 40;
		else if (id == "erzader") ok = ok && g.s.orte.size() == orte + 1 && g.s.orte.back().team == 0;
		else if (id == "waechter") ok = ok && wir1 == wir + 1; else if (id == "ahnen") ok = ok && wir1 >= wir + 4; else if (id == "segen") ok = ok && baustelle->Fertig();
		else if (id == "felswall") ok = ok && g.s.bauten.size() >= bauten + 3;
		char z[200]; std::snprintf(z, sizeof z, "  Azteken %d->%d, Leben %.0f->%.0f, Stadtglaube %.0f->%.0f %s", az, az1, l0, l1, g0, g.s.staedte[0].glaube, grund.c_str()); Pruefe(ok, "Wunder " + a.name + z);
	}
	std::printf("%d Fehler\n", fehler); return fehler != 0;
}
