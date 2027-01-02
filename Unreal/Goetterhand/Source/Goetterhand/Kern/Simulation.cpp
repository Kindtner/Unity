#include "Simulation.h"
#include <algorithm>

namespace Goetter
{
static const Rolle Berufe[] = {Rolle::Holz, Rolle::Erz, Rolle::Nahrung, Rolle::Bau, Rolle::Gebet};
static const char* OrtName(const Ort& o) { return Daten::OrtName[int(o.art)]; }
static Rolle OrtRolle(OrtArt a) { return a == OrtArt::Erzader ? Rolle::Erz : a == OrtArt::UralterHain ? Rolle::Holz : a == OrtArt::Wildgrund ? Rolle::Nahrung : Rolle::Gebet; }

Simulation::Simulation(Welt& welt_, uint32_t saat) : welt(welt_), wege(welt_), w(saat)
{
	static const Rolle wunsch[] = {Rolle::Holz, Rolle::Holz, Rolle::Nahrung, Rolle::Holz, Rolle::Nahrung, Rolle::Erz, Rolle::Nahrung, Rolle::Bau, Rolle::Gebet, Rolle::Bau};
	kreatur.p = kreatur.ziel = welt.start + V2{9, 6};
	for (int i = 0; i < 10; i++) NeuerMensch(0, welt.start + V2{std::cos(float(i) * .63f) * 7, std::sin(float(i) * .63f) * 7}, wunsch[i], Kaempfer::Keiner, nullptr);
	for (const Stadtplatz& s : welt.staedte) BaueStadt(s.p, s.stufe, s.name);
	LegeOrte();
}

// ---------- Aufbau ----------
Mensch& Simulation::NeuerMensch(int team, V2 p, Rolle r, Kaempfer a, Stadt* s)
{
	const KampfWert& k = Daten::Kampf(a); Mensch& m = alleLeute.emplace_back();
	m.id = naechsteId++; m.team = team; m.p = p; m.hoehe = welt.H(p); m.rolle = r; m.art = a; m.name = w.Aus(Daten::StammNamen(team == 1 ? 4 : stamm)); m.leben = k.leben; m.maxLeben = k.leben;
	m.tempo = k.tempo * w.Von(.93f, 1.07f); m.aussehen = w.Ganz(1000); m.stadt = s; m.zeit = w.Von(0, 1.5f); m.blick = w.Von(0, 6.28f); m.letzte = p;
	leute.push_back(&m); return m;
}
Bau& Simulation::NeuerBau(const char* id, V2 p, float dreh, int team, bool fertig, Stadt* s)
{
	Bau& b = alleBauten.emplace_back(); b.id = naechsteId++; b.art = &Daten::FindeBau(id); b.p = p; b.dreh = dreh; b.team = team; b.leben = b.art->leben; b.fortschritt = fertig ? 1.f : 0.f; b.stadt = s;
	bauten.push_back(&b); return b;
}
void Simulation::BaueStadt(V2 p, int st, const char* name)
{
	Stadt& s = staedte.emplace_back(); s.id = int(staedte.size()) - 1; s.p = p; s.stufe = st; s.name = name;
	NeuerBau("pyramide", p, w.Von(0, 360), 1, true, &s).leben = float(900 + st * 500);
	const int n = 5 + st * 3;
	for (int i = 0; i < n; i++)
	{
		const float a = float(i) * 6.283f / float(n), r = float(20 + (i % 2) * 6 + st * 2);
		Bau& b = NeuerBau(i % 4 == 0 ? (st > 1 ? "turm" : "schrein") : i % 4 == 2 ? "villa" : "haus", p + V2{std::cos(a) * r, std::sin(a) * r}, 90 - a * 57.3f + 180, 1, true, &s);
		b.leben *= .8f + float(st) * .25f;
	}
	for (int i = 0; i < 6 + st * 5; i++) Nachschub(s);
	if (st > 1) NeuerMensch(1, p + V2{15, 2}, Rolle::Soldat, Kaempfer::Haeuptling, &s);
}
void Simulation::Nachschub(Stadt& s)
{
	const float q = w.Wert(); const Kaempfer a = s.stufe > 1 && q < .25f ? Kaempfer::Jaguar : q > .84f ? Kaempfer::Priester : q > .62f ? Kaempfer::Schuetze : Kaempfer::Krieger;
	const float t = w.Von(0, 6.28f), r = w.Von(14, 18); NeuerMensch(1, s.p + V2{std::cos(t) * r, std::sin(t) * r}, Rolle::Soldat, a, &s);
}
void Simulation::LegeOrte()
{
	auto Neu = [this](OrtArt a, V2 p)
	{
		Ort& o = orte.emplace_back(); o.id = int(orte.size()) - 1; o.art = a; o.p = p;
		for (Stadt& s : staedte) if (Abstand(s.p, p) < 85) { o.team = 1; o.anspruch = -1; o.stadt = &s; }
	};
	Neu(OrtArt::Erzader, Nahe(welt.start + V2{-52, 26})); Neu(OrtArt::Wildgrund, Nahe(welt.start + V2{56, 38})); Neu(OrtArt::HeiligeQuelle, Nahe(welt.start + V2{20, -66})); Neu(OrtArt::Erzader, Nahe(welt.start + V2{76, -28}));
	std::vector<V2> weg;
	for (int v = 0; v < 6000 && orte.size() < 36; v++)
	{
		const V2 p{w.Von(-430, 430), w.Von(-400, 400)}; if (!welt.Begehbar(p) || welt.H(p) < 1.8f || welt.H(p) > 26 || welt.Steigung(p.x, p.z) > .3f) continue;
		if (Abstand(p, welt.start) < 100) continue;
		if (std::any_of(orte.begin(), orte.end(), [&](const Ort& o) { return Abstand(o.p, p) < 72; })) continue;
		if (std::any_of(staedte.begin(), staedte.end(), [&](const Stadt& s) { return Abstand(s.p, p) < s.Radius() + 22; })) continue;
		if (!wege.Suche(welt.start, p, weg)) continue;
		Neu(OrtArt(orte.size() % 4), p);
	}
}
V2 Simulation::Nahe(V2 p)
{
	for (int i = 0; i < 200; i++) { const V2 r{w.Von(-1, 1), w.Von(-1, 1)}; const V2 q = p + r * (float(i) * .3f); if (welt.Begehbar(q) && welt.Steigung(q.x, q.z) < .3f) return q; }
	return p;
}

// ---------- Auskünfte ----------
int Simulation::Zahl(const char* id) const { int n = 0; for (const Bau* b : bauten) if (b->team == 0 && b->steht && b->Fertig() && b->Ist(id)) n++; return n; }
bool Simulation::Habe(const char* id) const { for (const Bau* b : bauten) if (b->team == 0 && b->steht && b->Fertig() && b->Ist(id)) return true; return false; }
int Simulation::Lagerplatz() const { return 200 + 250 * Zahl("lager") + 200 * Zahl("speicher"); }
int Simulation::Wohnraum() const { int n = 10; for (const Bau* b : bauten) if (b->team == 0 && b->steht && b->Fertig()) n += b->art->wohnen; return n; }
int Simulation::Volk() const { int n = 0; for (const Mensch* m : leute) if (m->team == 0 && m->Lebt() && m->art != Kaempfer::Ahne) n++; return n; }
int Simulation::MaxGlaube() const { return 100 + (Habe("tempel") ? 100 : 0) + (Habe("koloss") ? 100 : 0) + 15 * std::min(6, Zahl("schrein")); }
float Simulation::Einfluss() const { return float(66 + (Habe("tempel") ? 32 : 0) + (Habe("koloss") ? 64 : 0) + 12 * std::min(5, Zahl("schrein")) + std::min(40, tagZahl * 2)); }
float Simulation::Nacht() const { return 1 - Weich(.21f, .29f, tag) * (1 - Weich(.73f, .81f, tag)); }
bool Simulation::ImEinfluss(V2 p) const
{
	if (Abstand(p, welt.start) < Einfluss()) return true;
	for (const Ort& o : orte) if (o.team == 0 && Abstand(o.p, p) < 26) return true;
	for (const Stadt& s : staedte) if (s.bekehrt && Abstand(s.p, p) < s.Radius() + 24) return true;
	return false;
}
int Simulation::Arbeiter(Rolle r) const { int n = 0; for (const Mensch* m : leute) if (m->team == 0 && m->Lebt() && m->rolle == r && !(r == Rolle::Soldat && m->art == Kaempfer::Ahne)) n++; return n; }
float Simulation::ErnteFaktor() const
{
	const Jahreszeit j = Zeit4(); float f = j == Jahreszeit::Fruehling ? 1.f : j == Jahreszeit::Sommer ? 1.2f : j == Jahreszeit::Herbst ? 1.35f : .18f;
	if (Habe("muehle")) f *= 1.3f;
	if (Habe("wassermuehle")) f = f * 1.2f + .12f;
	if (Kann("fruchtwechsel")) f *= 1.25f;
	return f * (1 + .3f * naesse) * Daten::Stamm(stamm).ernte;
}
void Simulation::Melde(Was x, V2 a, const std::string& t, const std::string& id, V2 b, float h) { if (ereignisse.size() < 400) { Ereignis e; e.was = x; e.a = a; e.b = b; e.h = h; e.text = t; e.id = id; ereignisse.push_back(e); } }

std::string Simulation::BauHindernis(const BauArt& a, V2 p, bool kosten) const
{
	if (!a.baubar) return "Das kann niemand bauen";
	if (!Erlaubt(a)) return std::string("Erst erforschen: ") + Daten::Forschung()[size_t(ForschungNr(a.forschung.c_str()))].name;
	if (kosten) { const std::string x = Fehlt(a.Kosten()); if (!x.empty()) return x; }
	if (!ImEinfluss(p)) return "Außerhalb deines Einflusses";
	if (!welt.Begehbar(p)) return "Hier kann niemand bauen";
	float hmin = 99, hmax = -99; for (int i = 0; i < 8; i++) { const float h = welt.H(p + Richtung(float(i) * .785f) * (a.radius * .8f)); hmin = std::min(hmin, h); hmax = std::max(hmax, h); }
	if (a.id == "fischer")
	{
		bool ufer = false; for (int i = 0; i < 16; i++) if (welt.H(p + Richtung(float(i) * .3927f) * (a.radius + 5)) < -.2f) ufer = true;
		if (!ufer) return "Muss am Ufer stehen";
	}
	else if (hmin < .3f) return "Zu nah am Wasser";
	if (hmax - hmin > a.radius * .62f) return "Zu steil";
	const bool mauer = a.id == "mauer" || a.id == "tor";
	for (const Bau* b : bauten) if (b->steht && Abstand(b->p, p) < (mauer && (b->Ist("mauer") || b->Ist("tor")) ? 6.6f : b->art->radius + a.radius)) return "Zu dicht an " + b->art->name;
	for (const Ort& o : orte) if (Abstand(o.p, p) < a.radius + 6) return "Zu dicht an einem Ressourcenort";
	if (Abstand(p, welt.start) < a.radius + 4.5f) return "Zu dicht am Lagerfeuer";
	return {};
}
Bau* Simulation::Baue(const std::string& id, V2 p, float dreh)
{
	const BauArt& a = Daten::FindeBau(id); if (!BauHindernis(a, p).empty()) return nullptr;
	Zahle(a.Kosten());
	for (Baum* t : welt.BaeumeNahe(p, a.radius + 1.5f)) { t->lebt = false; t->nachwuchs = 3e38f; Melde(Was::Baumfall, t->p); }
	return &NeuerBau(a.id.c_str(), p, dreh, 0, false);
}
std::string Simulation::Ausbilden(Bau& b, int i)
{
	const Ausbildung& x = b.art->ausbildung[size_t(i)]; if (b.schlange.size() >= 5) return "Die Schlange ist voll";
	if (Volk() >= Wohnraum()) return "Es fehlt Wohnraum";
	const Preis p{x.holz, x.erz, x.nahrung, 0, 0, 0}; const std::string f = Fehlt(p); if (!f.empty()) return f;
	Zahle(p); b.schlange.push_back(x.art); if (b.schlange.size() == 1) b.ausbildung = x.dauer;
	return {};
}
void Simulation::SetzeRolle(Rolle r, int richtung)
{
	Rolle andere = Rolle::Soldat; int beste = 0;
	for (const Rolle x : Berufe) { if (x == r) continue; const int n = Arbeiter(x); if (andere == Rolle::Soldat || (richtung > 0 ? n > beste : n < beste)) { andere = x; beste = n; } }
	const Rolle von = richtung > 0 ? andere : r, zu = richtung > 0 ? r : andere;
	for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && !m->Soldat() && !m->lehre && m->rolle == von) { GibRolle(*m, zu); return; }
}
void Simulation::GibRolle(Mensch& m, Rolle r) { if (m.Soldat()) return; BrichAb(m); m.rolle = r; m.bau = nullptr; m.baum = nullptr; m.ort = nullptr; m.posten.reset(); Denke(m, .1f); }

std::string Simulation::Befehl(const std::vector<Mensch*>& wer, V2 p)
{
	Mensch* feind = nullptr; float bd = 4; for (Mensch* m : leute) if (m->team == 1 && m->Lebt()) { const float d = Abstand(m->p, p); if (d < bd) { bd = d; feind = m; } }
	Bau* haus = nullptr; for (Bau* b : bauten) if (b->steht && Abstand(b->p, p) < b->art->radius + 1.5f) { haus = b; break; }
	Ort* ort = nullptr; for (Ort& o : orte) if (Abstand(o.p, p) < 8) { ort = &o; break; }
	std::string t; int i = 0;
	for (Mensch* mz : wer)
	{
		Mensch& m = *mz; if (m.team != 0 || !m.Lebt() || m.tun == Tun::Gehalten || m.tun == Tun::Flug || m.drin) continue;
		BrichAb(m); const float a = float(i) * 2.4f, r = std::sqrt(float(i++)) * 1.7f; const V2 q = p + Richtung(a) * r;
		m.feind = nullptr; m.ziel = nullptr; m.ort = nullptr; m.posten = q;
		if (feind || (haus && haus->team == 1)) { m.feind = feind; m.ziel = feind ? nullptr : haus; m.posten = p; t = "Angriff!"; }
		else if (ort) { if (!m.Soldat()) GibRolle(m, OrtRolle(ort->art)); m.ort = ort; m.posten = ort->p + Richtung(a) * (3 + r); t = std::string(OrtName(*ort)) + (ort->team == 0 ? " bewachen" : " beanspruchen"); }
		else if (haus && haus->Fertig() && haus->art->schule && (m.Soldat() || haus->art->schule != SchuleWeihe))
		{
			// In eine Schule geschickt: lernen, was dort gelehrt wird
			const std::string x = Schicke(m, *haus); if (x.empty()) { t = "Ausbildung: " + haus->art->name; continue; }
			t = x; if (!m.Soldat()) m.posten.reset();
		}
		else if (haus && !m.Soldat())
		{
			m.posten.reset();
			if (!haus->Fertig()) GibRolle(m, Rolle::Bau);
			else if (haus->Ist("farm") || haus->Ist("fischer")) { GibRolle(m, Rolle::Nahrung); m.bau = haus; }
			else if (haus->Ist("mine") || haus->Ist("steinbruch")) { GibRolle(m, Rolle::Erz); m.bau = haus; }
			else if (haus->art->gruppe == Gruppe::Glaube) { GibRolle(m, Rolle::Gebet); m.bau = haus; }
			t = Daten::RolleName[int(m.rolle)];
		}
		else if (!m.Soldat() && !welt.BaeumeNahe(p, 4).empty()) { m.posten.reset(); GibRolle(m, Rolle::Holz); m.baum = welt.BaeumeNahe(p, 6).front(); t = "Holz fällen"; }
		else t = "Hierher";
		Denke(m, 0);
	}
	return t;
}

// ---------- Takt ----------
void Simulation::Schritt(float dt)
{
	if (gewonnen || verloren) return;
	zeit += dt; Himmel(dt);
	for (size_t i = 0; i < leute.size(); i++) SchrittMensch(*leute[i], dt);
	leute.erase(std::remove_if(leute.begin(), leute.end(), [this](const Mensch* m) { return m->tun == Tun::Tot && zeit - m->gestorben > 6; }), leute.end());
	HalteAbstand(); for (size_t i = 0; i < bauten.size(); i++) SchrittBau(*bauten[i], dt);
	bauten.erase(std::remove_if(bauten.begin(), bauten.end(), [](const Bau* b) { return !b->steht; }), bauten.end());
	SchrittOrte(dt); SchrittKreatur(dt); SchrittWunder(dt); SchrittFeinde(dt); SchrittForschung(dt);
	sekunde -= dt; if (sekunde <= 0) { sekunde = 1; JedeSekunde(); }
}
void Simulation::Himmel(float dt)
{
	if (!sonneHaelt) { tag += dt / Tageslaenge * tagTempo * (Nacht() > .6f ? 1.6f : 1); if (tag >= 1) { tag -= 1; tagZahl++; } }
	const Jahreszeit vorher = Zeit4(); jahr = std::fmod(jahr + dt / Jahreslaenge, 1.f);
	if (Zeit4() != vorher)
	{
		static const char* const texte[] = {"Frühling: Alles blüht", "Der Sommer beginnt", "Herbst: Zeit für die große Ernte", "Der Winter kommt. Die Felder ruhen"};
		Melde(Was::Meldung, {}, texte[int(Zeit4())]); wetterRest = std::min(wetterRest, 8.f);
	}
	wetterRest -= dt; if (wetterRest <= 0) NeuesWetter();
	auto Zu = [dt](float& v, float z, float r) { v += Klemm(z - v, -r * dt, r * dt); };
	const bool re = wetter == Wetter::Regen || wetter == Wetter::Gewitter;
	Zu(regen, wetter == Wetter::Regen ? .7f : wetter == Wetter::Gewitter ? 1.f : 0.f, .12f); Zu(schneefall, wetter == Wetter::Schnee ? 1.f : 0.f, .1f); Zu(nebel, wetter == Wetter::Nebel ? 1.f : 0.f, .08f);
	Zu(wolken, wetter == Wetter::Klar ? .1f : wetter == Wetter::Wolken ? .55f : wetter == Wetter::Nebel ? .5f : 1.f, .1f); Zu(naesse, re ? 1.f : 0.f, re ? .05f : .012f);
	Zu(schnee, wetter == Wetter::Schnee ? 1.f : Zeit4() == Jahreszeit::Winter ? .55f : 0.f, wetter == Wetter::Schnee ? .04f : .012f);
	if (wetter == Wetter::Gewitter && w.Wert() < dt * .16f)
	{
		std::vector<Mensch*> z; for (Mensch* m : leute) if (m->team == 1 && m->Lebt() && m->ueberfall) z.push_back(m);
		V2 p; if (!z.empty() && w.Wert() < .7f) p = w.Aus(z)->p; else p = V2{w.Von(-420, 420), w.Von(-420, 420)};
		Melde(Was::Blitz, p, {}, {}, {}, welt.H(p)); Schaden(p, 5, 45, 0);
	}
}
void Simulation::NeuesWetter()
{
	const float q = w.Wert(); const Jahreszeit z = Zeit4(); Wetter n;
	if (z == Jahreszeit::Winter) n = q < .42f ? Wetter::Schnee : q < .65f ? Wetter::Wolken : q < .75f ? Wetter::Nebel : Wetter::Klar;
	else if (z == Jahreszeit::Herbst) n = q < .3f ? Wetter::Regen : q < .4f ? Wetter::Gewitter : q < .58f ? Wetter::Nebel : q < .78f ? Wetter::Wolken : Wetter::Klar;
	else n = q < .2f ? Wetter::Regen : q < (z == Jahreszeit::Sommer ? .32f : .25f) ? Wetter::Gewitter : q < .5f ? Wetter::Wolken : Wetter::Klar;
	SetzeWetter(n, w.Von(55, 120));
}
void Simulation::JedeSekunde()
{
	const int lp = Lagerplatz(); for (float& v : vorrat) v = Klemm(v, 0, float(lp));
	const int volk = Volk(); vorrat[2] -= vorrat[2] * Verderb(); const float hunger = Iss(float(volk) * .012f * (Habe("speicher") ? .8f : 1));
	if (hunger > 0 &&w.Wert() < .05f) for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && !m->Soldat()) { Verletze(*m, 12); Melde(Was::Alarm, m->p, "Dein Volk hungert!"); break; }
	// In der Not hilft sich das Volk selbst: Wer entbehrlich ist, sucht Nahrung.
	notruf -= 1;
	if (Essbar() < 12 + float(volk) * .25f && notruf <= 0)
	{
		notruf = 4; Rolle von = Rolle::Nahrung; int meiste = 1; for (const Rolle r : {Rolle::Erz, Rolle::Holz, Rolle::Gebet}) { const int n = Arbeiter(r); if (n > meiste) { meiste = n; von = r; } }
		if (von != Rolle::Nahrung) for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && !m->Soldat() && !m->lehre && m->rolle == von && !m->ort && m->menge == 0 && m->tun != Tun::Gehalten && m->tun != Tun::Flug) { GibRolle(*m, Rolle::Nahrung); if (!notGemeldet) Melde(Was::Alarm, m->p, "Die Nahrung geht aus. Einige Leute suchen jetzt Essen"); notGemeldet = true; break; }
	}
	if (Essbar() > 90) notGemeldet = false;
	// Geweihte Heiler versorgen alle in ihrer Nähe
	for (const Mensch* h : leute) if (h->team == 0 && h->schulen == SchuleWeihe && h->Lebt() && !h->drin) for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && m->leben < m->maxLeben && Abstand(m->p, h->p) < 13) m->leben = std::min(m->maxLeben, m->leben + 4);
	geburt -= (Habe("taverne") ? 1.5f : 1) + (Habe("garten") ? .15f : 0);
	vorrat[2] = std::min(float(lp), vorrat[2] + .16f * float(Zahl("weinberg")) * (Zeit4() == Jahreszeit::Winter ? .3f : 1));
	const bool heilhaus = Habe("heilhaus"), arena = Habe("arena");
	if (heilhaus || arena) for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && m->leben < m->maxLeben) m->leben = std::min(m->maxLeben, m->leben + (heilhaus ? 1.5f : 0) + (arena && m->Soldat() ? 2.f : 0));
	if (geburt <= 0)
	{
		geburt = 24;
		if (volk < Wohnraum() && Essbar() > 25 && volk > 0)
		{
			Iss(10); std::vector<Bau*> h; for (Bau* b : bauten) if (b->team == 0 && b->Fertig() && b->art->wohnen > 0) h.push_back(b);
			const V2 p = h.empty() ? Feuerstelle() + V2{4, 0} : w.Aus(h)->p + V2{0, -5};
			static const std::pair<Rolle, float> anteil[] = {{Rolle::Holz, .26f}, {Rolle::Nahrung, .32f}, {Rolle::Erz, .16f}, {Rolle::Bau, .12f}, {Rolle::Gebet, .14f}};
			Rolle r = Rolle::Holz; float best = 1e9f; for (const auto& x : anteil) { const float q = float(Arbeiter(x.first)) / x.second; if (q < best) { best = q; r = x.first; } }
			const Mensch& m = NeuerMensch(0, p, r, Kaempfer::Keiner, nullptr); Melde(Was::Geburt, p, m.name + " gehört jetzt zu deinem Volk");
		}
	}
	glaube = Klemm(glaube + .10f + .09f * float(Zahl("schrein")) + .35f * float(Zahl("theater")), 0, float(MaxGlaube()));
	if (Habe("markt"))
	{
		int a = 0, b = 0; for (int i = 1; i < 4; i++) { if (vorrat[i] > vorrat[a]) a = i; if (vorrat[i] < vorrat[b]) b = i; }
		if (vorrat[a] > 80 && vorrat[a] > vorrat[b] * 2) { vorrat[a] -= 1.6f; vorrat[b] += 1; }
	}
	for (Baum& t : welt.baeume) if (!t.lebt && t.nachwuchs < 1e6f) { t.nachwuchs -= 1 + naesse; if (t.nachwuchs <= 0) { t.lebt = true; t.holz = 14; } }
	for (Stadt& s : staedte) if (!s.bekehrt && s.glaube >= 100) Bekehre(s);
	if (volk == 0) { verloren = true; Melde(Was::Alarm, {}, "Dein Volk ist ausgelöscht"); }
	if (!gewonnen && std::all_of(staedte.begin(), staedte.end(), [](const Stadt& s) { return s.bekehrt; })) { gewonnen = true; Melde(Was::Erobert, {}, "Die ganze Insel glaubt an dich!"); }
	PruefeAuftrag();
}
void Simulation::Beeindrucke(V2 p, float punkte)
{
	for (Stadt& s : staedte) if (!s.bekehrt) { const float d = Abstand(s.p, p) - s.Radius(); if (d < 45) s.glaube = Klemm(s.glaube + punkte * (1 - Klemm(d / 45, 0, 1)) / (.6f + float(s.stufe) * .4f), 0, 100); }
}
void Simulation::Bekehre(Stadt& s)
{
	s.bekehrt = true; s.glaube = 100; for (Bau* b : bauten) if (b->stadt == &s) { b->team = 0; b->feuer = 0; }
	int i = 0;
	for (Mensch* m : leute)
	{
		if (m->stadt != &s || !m->Lebt()) continue;
		m->team = 0; m->ueberfall = false; m->stadt = nullptr; m->ort = nullptr; m->feind = nullptr; m->ziel = nullptr;
		if (m->art == Kaempfer::Krieger && i++ % 2 == 0) { m->art = Kaempfer::Keiner; m->rolle = Rolle(i % 5); m->maxLeben = 40; m->leben = 40; } else m->posten = m->p;
	}
	for (Ort& o : orte) if (o.stadt == &s) { o.stadt = nullptr; o.team = 0; o.anspruch = 1; }
	Melde(Was::Erobert, s.p, s.name + " gehört jetzt zu dir!");
}
const std::vector<AuftragText> Simulation::Auftraege{
	{"Die erste Gabe", "Greif einen Baum mit der linken Maustaste und lass ihn am Lagerfeuer fallen."}, {"Ein Dach", "Baue ein Lagerhaus und ein Wohnhaus (Taste B)."},
	{"Brot", "Baue ein Kornfeld."}, {"Das ist meins", "Schicke Leute zu einem Ressourcenort: Rahmen ziehen, dann Rechtsklick."}, {"Himmlische Macht", "Wirke ein Wunder."},
	{"Zu den Waffen", "Baue eine Kaserne oder einen Schießplatz und schicke 4 Leute hinein."}, {"Wissen", "Baue eine Akademie und erforsche etwas (Taste F)."}, {"Vorsorge", "Lege 20 Brot oder Räucherware für den Winter zurück."},
	{"Doppelt gelernt", "Schicke einen Soldaten in eine zweite Schule: markieren, dann Rechtsklick auf das Gebäude."}, {"Glaube", "Errichte einen Tempel."}, {"Die erste Stadt", "Gewinne eine Aztekenstadt: durch Wunder in ihrer Nähe oder mit Soldaten."}, {"Herr der Insel", "Gewinne alle fünf Städte."}};
void Simulation::PruefeAuftrag()
{
	bool ok = false;
	switch (auftrag)
	{
	case 0: ok = gaben > 0; break;
	case 1: ok = Habe("lager") && Habe("haus"); break;
	case 2: ok = Habe("farm"); break;
	case 3: ok = std::any_of(orte.begin(), orte.end(), [](const Ort& o) { return o.team == 0; }); break;
	case 4: ok = gewirkt > 0; break;
	case 5: ok = Arbeiter(Rolle::Soldat) >= 4; break;
	case 6: ok = Habe("akademie") && wissen; break;
	case 7: ok = vorrat[int(Vorrat::Brot)] + vorrat[int(Vorrat::Raeucherware)] >= 20; break;
	case 8: ok = std::any_of(leute.begin(), leute.end(), [](const Mensch* m) { return m->team == 0 && (m->schulen & (m->schulen - 1)); }); break;
	case 9: ok = Habe("tempel"); break;
	case 10: ok = std::any_of(staedte.begin(), staedte.end(), [](const Stadt& s) { return s.bekehrt; }); break;
	default: break;
	}
	if (!ok) return;
	Melde(Was::Auftrag, {}, std::string(Auftraege[size_t(auftrag)].titel) + " erfüllt"); auftrag++; glaube = std::min(float(MaxGlaube()), glaube + 25);
}
}
