// Spielt die Simulation ohne Unreal durch. Aufruf: Schwierigkeit, Minuten, "spiel"/"afk", "spur"/"kurz", Startwert.
#include "../Goetterhand/Source/Goetterhand/Kern/Simulation.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace Goetter;

static uint32_t Mische(uint32_t h, float f) { uint32_t u; std::memcpy(&u, &f, 4); return (h ^ u) * 16777619u; }
int main(int n, char** arg)
{
	const float schwere = n > 1 ? float(std::atof(arg[1])) : 1; const int minuten = n > 2 ? std::atoi(arg[2]) : 20; const bool spielt = !(n > 3 && !std::strcmp(arg[3], "afk")), spur = n > 4 && !std::strcmp(arg[4], "spur");
	Welt welt; Simulation s(welt, n > 5 ? uint32_t(std::atoi(arg[5])) : 11); s.schwere = schwere; const V2 start = welt.start; std::vector<V2> weg;
	for (const Stadt& t : s.staedte) if (!s.wege.Suche(start, t.p, weg)) { std::printf("FEHLER: kein Weg nach %s\n", t.name.c_str()); return 1; }
	const char* const plan[] = {"lager", "zelt", "farm", "haus", "schrein", "farm", "haus", "turm", "kaserne", "haus", "saegewerk", "mine", "farm", "schiessplatz", "tempel", "haus", "weinberg", "speicher", "baeckerei", "schmiede", "muehle", "lager", "villa", "grossturm", "villa", "farm", "taverne", "weinberg", "heilhaus", "katapult", "markt", "brunnen", "villa", "wassermuehle", "fischer", "arena", "burg", "villa", "villa"};
	size_t pi = 0; double gesamt = 0, laengster = 0; int schritte = 0;
	auto Ziel = [&]() -> Stadt* { Stadt* b = nullptr; for (Stadt& x : s.staedte) if (!x.bekehrt && (!b || Abstand(x.p, start) < Abstand(b->p, start))) b = &x; return b; };
	for (int sek = 0; sek < minuten * 60 && !s.gewonnen && !s.verloren; sek++)
	{
		for (int i = 0; i < 20; i++) { const auto v = std::chrono::steady_clock::now(); s.Schritt(.05f); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - v).count(); gesamt += ms; laengster = std::max(laengster, ms); schritte++; }
		s.ereignisse.clear(); for (const Mensch* m : s.leute) if (std::isnan(m->p.x)) { std::printf("FEHLER: NaN\n"); return 1; }
		if (spielt && sek % 3 == 0)
		{
			if (sek == 6) s.Aufschlag(true, start, 5);
			if (pi < std::size(plan) && std::none_of(s.bauten.begin(), s.bauten.end(), [](const Bau* b) { return b->team == 0 && !b->Fertig(); }))
			{
				const BauArt& a = Daten::FindeBau(plan[pi]);
				if (s.vorrat[0] >= float(a.holz) && s.vorrat[1] >= float(a.erz)) { bool ok = false; for (float r = 11; r < 80 && !ok; r += 3) for (float w = 0; w < 6.28f && !ok; w += .3f) ok = s.Baue(a.id, start + V2{std::cos(w + r) * r, std::sin(w + r) * r}, 0) != nullptr; pi++; }
			}
			for (Bau* b : s.bauten) if (b->team == 0 && b->Fertig() && !b->stadt && !b->art->ausbildung.empty() && b->schlange.empty() && float(s.Arbeiter(Rolle::Soldat)) < float(s.Volk()) * .5f && s.vorrat[2] > 40) s.Ausbilden(*b, sek % int(b->art->ausbildung.size()));
			if (sek > 80 && sek % 45 == 0)
			{
				Ort* o = nullptr; for (Ort& x : s.orte) if (x.team != 0 && !x.stadt && (!o || Abstand(x.p, start) < Abstand(o->p, start))) o = &x;
				if (o && Abstand(o->p, start) < 230) { std::vector<Mensch*> l; for (Mensch* m : s.leute) if (l.size() < 3 && m->team == 0 && m->Lebt() && !m->posten && !m->Soldat() && m->rolle != Rolle::Bau) l.push_back(m); s.Befehl(l, o->p); }
			}
			std::vector<Mensch*> f; for (Mensch* m : s.leute) if (m->ueberfall && m->Lebt() && Abstand(m->p, start) < 70) f.push_back(m);
			static const char* const gut[] = {"heilung", "regen", "hain", "frost"};
			if (f.size() > 1 && s.glaube > 24) s.Wirke(s.glaube > 48 ? "feuer" : "blitz", f[0]->p);
			else if (s.glaube > float(s.MaxGlaube()) * .9f) { if (const Stadt* t = Ziel()) s.Wirke(gut[sek % 4], t->p); }
			std::vector<Mensch*> heer; for (Mensch* m : s.leute) if (m->team == 0 && m->Lebt() && m->Soldat()) heer.push_back(m);
			if (heer.size() >= 14 && sek % 60 == 0) if (const Stadt* t = Ziel()) { const Bau* z = nullptr; for (const Bau* b : s.bauten) if (b->stadt == t && b->team == 1 && (!z || Abstand(b->p, start) < Abstand(z->p, start))) z = b; if (z) s.Befehl(heer, z->p); }
		}
		if (spur) { uint32_t h = 2166136261u; for (const Mensch* m : s.leute) { h = Mische(h, m->p.x); h = Mische(h, m->p.z); h = Mische(h, m->leben); } for (const float v : s.vorrat) h = Mische(h, v); h = Mische(h, s.glaube); h = Mische(h, s.kreatur.p.x); std::printf("%d %08x %d %d\n", sek, h, int(s.leute.size()), int(s.bauten.size())); }
		else if (sek % 300 == 299) { int st = 0; for (const Stadt& x : s.staedte) st += x.bekehrt; std::printf("%3d min Volk %d/%d Soldaten %d Holz %.0f Erz %.0f Nahrung %.0f Glaube %.0f Welle %d Städte %d Auftrag %d\n", (sek + 1) / 60, s.Volk(), s.Wohnraum(), s.Arbeiter(Rolle::Soldat), s.vorrat[0], s.vorrat[1], s.vorrat[2], s.glaube, s.welle, st, s.auftrag); }
	}
	if (!spur) std::printf("Ende: gewonnen=%d verloren=%d | %.3f ms je Schritt, längster %.1f ms\n", s.gewonnen, s.verloren, gesamt / schritte, laengster);
	return 0;
}
