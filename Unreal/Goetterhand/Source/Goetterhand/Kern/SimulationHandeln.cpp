#include "Simulation.h"
#include <algorithm>

namespace Goetter
{
static const char* OrtTitel(const Ort& o) { return Daten::OrtName[int(o.art)]; }
static float Blick(V2 a, V2 b) { return std::atan2(b.x - a.x, b.z - a.z); }
static void DreheWinkel(float& blick, float z, float f) { float d = std::fmod(z - blick, 6.28318f); if (d > 3.14159f) d -= 6.28318f; if (d < -3.14159f) d += 6.28318f; blick += d * std::min(1.f, f); }
static void Drehe(Mensch& m, float z, float dt) { DreheWinkel(m.blick, z, dt * 9); }
/** Nächstes Element nach einem Maß; bei Gleichstand gewinnt das erste. */
template <class L, class F, class M> static auto Naechstes(const L& liste, F passt, M mass) -> typename L::value_type
{
	typename L::value_type best = nullptr; float bd = 0;
	for (auto* x : liste) if (passt(*x)) { const float d = mass(*x); if (!best || d < bd) { best = x; bd = d; } }
	return best;
}
template <class F, class M> static Ort* NaechsterOrt(std::deque<Ort>& orte, F passt, M mass)
{
	Ort* best = nullptr; float bd = 0; for (Ort& o : orte) if (passt(o)) { const float d = mass(o); if (!best || d < bd) { best = &o; bd = d; } }
	return best;
}

// ---------- Leute ----------
void Simulation::Denke(Mensch& m, float t) { m.tun = Tun::Denken; m.zeit = t; m.hatWeg = false; m.laeuft = false; }
bool Simulation::GeheZu(Mensch& m, V2 z, Tun danach)
{
	m.hatWeg = wege.Suche(m.p, z, m.weg); m.wegI = 0; m.stau = 0; m.letzte = m.p; if (!m.hatWeg) { Denke(m, 2); return false; }
	m.tun = danach; return true;
}
/** Ein Stück des Wegs gehen. Liefert true, wenn das Ziel bis auf nah erreicht ist. */
bool Simulation::Laufe(Mensch& m, float nah, float dt, float f)
{
	if (m.AmZiel()) { m.laeuft = false; return true; }
	const V2 z = m.weg[size_t(m.wegI)]; const bool letzter = m.wegI == int(m.weg.size()) - 1; const V2 d = z - m.p; const float l = d.Laenge();
	if (l < (letzter ? nah : 1.6f)) { m.wegI++; if (letzter) { m.laeuft = false; return true; } return false; }
	const float v = m.tempo * f * (m.team == 0 && m.Soldat() && stamm == 1 ? 1.f : 1 - .35f * schnee) * (m.team == 1 && wetter == Wetter::Schnee ? .75f : 1) * (m.menge > 0 ? .85f : 1); const V2 n = d * (1 / l);
	V2 q = m.p + n * std::min(l, v * dt);
	if (!welt.Begehbar(q)) { const V2 s = V2{-n.z, n.x} * float((m.id & 1) * 2 - 1); q = m.p + (n * .3f + s) * (v * dt); if (!welt.Begehbar(q)) q = m.p; }
	if (m.team == 1 && VorWall(m, q)) { m.laeuft = false; return false; }
	m.p = q; m.hoehe = welt.H(q); Drehe(m, std::atan2(n.x, n.z), dt); m.laeuft = true; m.stau += dt;
	if (m.stau > 3)
	{
		if (Abstand(m.p, m.letzte) < 1.5f) { const V2 r{w.Von(-2, 2), w.Von(-2, 2)}; m.p += r; if (!welt.Begehbar(m.p)) m.p = m.letzte; m.hatWeg = false; m.laeuft = false; Denke(m, .5f); }
		m.stau = 0; m.letzte = m.p;
	}
	return false;
}
void Simulation::HalteAbstand()
{
	// Nachbarn sanft auseinanderschieben
	std::set<std::pair<int, Mensch*>> g; static constexpr float Feld = 1.1f;
	for (Mensch* m : leute)
	{
		if (!m->Lebt() || m->drin || m->tun == Tun::Gehalten || m->tun == Tun::Flug) continue;
		const int k = int((m->p.x + 600) / Feld) * 4096 + int((m->p.z + 600) / Feld); const auto it = g.lower_bound({k, nullptr});
		if (it == g.end() || it->first != k) { g.insert({k, m}); continue; }
		const V2 d = m->p - it->second->p, n = d.Laenge() < .01f ? V2{.7f, .7f} : d.Norm(), q = m->p + n * .05f; if (welt.Begehbar(q)) { m->p = q; m->hoehe = welt.H(q); }
	}
}
Mensch* Simulation::NaechsterFeind(const Mensch& m, float r) const
{
	Mensch* b = nullptr; float bd = r;
	for (Mensch* o : leute) { if ((o->team == m.team && (m.wirr <= 0 || o == &m)) || !o->Lebt() || o->drin || o->tun == Tun::Gehalten || o->tun == Tun::Flug) continue; const float d = Abstand(o->p, m.p); if (d < bd) { bd = d; b = o; } }
	return b;
}
Bau* Simulation::Sammelstelle(V2 p, Vorrat v) const
{
	Bau* b = nullptr; float bd = Abstand(p, Feuerstelle());
	for (Bau* q : bauten) if (q->team == 0 && q->Fertig() && q->steht && (q->Ist("lager") || (q->Ist("saegewerk") && v == Vorrat::Holz) || (q->Ist("speicher") && v == Vorrat::Nahrung))) { const float d = Abstand(q->p, p); if (d < bd) { bd = d; b = q; } }
	return b;
}
void Simulation::SchrittMensch(Mensch& m, float dt)
{
	if (m.tun == Tun::Tot || m.tun == Tun::Gehalten) return;
	if (m.restzeit > 0) { m.restzeit -= dt; if (m.restzeit <= 0) { Stirb(m, false); return; } }
	if (m.tun == Tun::Flug) { Fliege(m, dt); return; }
	if (m.gefroren > 0) { m.gefroren -= dt; m.laeuft = false; return; }
	if (m.bann > 0) { m.bann -= dt; m.laeuft = false; return; }
	if (m.mut > 0) m.mut -= dt;
	m.takt -= dt; m.zeit -= dt;
	if (m.irrt > 0)
	{
		m.irrt -= dt; if (m.AmZiel() || m.tun != Tun::Gehen) { const V2 r{w.Von(-12, 12), w.Von(-12, 12)}; GeheZu(m, m.p + r); }
		if (m.tun == Tun::Gehen) Laufe(m, 1, dt, .5f);
		if (m.irrt <= 0) Denke(m, .2f);
		return;
	}
	if (m.lehre) { Lerne(m, dt); return; }
	if (m.Soldat() || (m.ort && m.team == 0)) { if (Kaempfe(m, dt)) return; }
	else if (m.tun != Tun::Schlafen && m.takt < -1.5f) { m.takt = 0; if (Mensch* f = NaechsterFeind(m, 4)) { m.takt = 1.2f; Treffe(m, *f); } }
	switch (m.tun)
	{
	case Tun::Denken: m.laeuft = false; if (m.zeit <= 0) Entscheide(m); break;
	case Tun::Gehen: if (Laufe(m, .8f, dt)) { m.zeit = w.Von(1.5f, 4); m.tun = Tun::Denken; } break;
	case Tun::Abliefern: if (Laufe(m, 4.2f, dt)) { vorrat[int(m.traegt)] += float(m.menge); m.menge = 0; Denke(m, .3f); } break;
	case Tun::Schlafen: if (Laufe(m, 3, dt) && Nacht() < .5f) Denke(m, w.Von(0, 4)); break;
	case Tun::Beten:
		if (Laufe(m, 1, dt))
		{
			Drehe(m, Blick(m.p, m.bau ? m.bau->p : Feuerstelle()), dt); glaube = std::min(float(MaxGlaube()), glaube + dt * (Habe("tempel") ? .15f : .075f) * (m.bau ? 1.2f : 1) * (1 + .08f * float(std::min(5, Zahl("statue")))) * Daten::Stamm(stamm).gebet * (Kann("riten") ? 1.2f : 1));
			if (m.zeit <= 0 || m.rolle != Rolle::Gebet) Denke(m, .2f);
		}
		break;
	case Tun::Arbeiten: Arbeite(m, dt); break;
	default: break;
	}
}
int Simulation::ZaehleBau(const Bau* b, const Mensch* ausser, bool nurLebende) const { int n = 0; for (const Mensch* o : leute) if (o != ausser && o->bau == b && (!nurLebende || o->Lebt())) n++; return n; }
void Simulation::Entscheide(Mensch& m)
{
	if (m.team == 1)
	{
		if (m.ueberfall)
		{
			V2 z = m.ort ? m.ort->p : m.ziel ? m.ziel->p : Feuerstelle();
			if (!m.ort && (!m.ziel || !m.ziel->steht)) { m.ziel = ZielFuer(m); z = m.ziel ? m.ziel->p : Feuerstelle(); }
			if (Abstand(m.p, z) > 5) GeheZu(m, z); else Denke(m, 1);
			return;
		}
		const V2 mitte = m.ort ? m.ort->p : m.stadt ? m.stadt->p : m.p; const float a = w.Von(0, 6.28f), r = m.ort ? w.Von(3, 9) : w.Von(13, m.stadt ? m.stadt->Radius() : 20);
		GeheZu(m, mitte + V2{std::cos(a) * r, std::sin(a) * r}); return;
	}
	const V2 eigen = Richtung(float(m.id));
	if (m.menge > 0) { Trage(m); return; }
	if (m.posten)
	{
		const V2 po = *m.posten;
		if (Abstand(m.p, po) > 2.5f) { if (!GeheZu(m, po)) m.posten.reset(); }
		else if (m.ort && m.ort->team == 0 && !m.Soldat()) { if (m.ort->art != OrtArt::HeiligeQuelle) { m.tun = Tun::Arbeiten; m.zeit = 7; } else Denke(m, 3); }
		else { if (!m.ort && !m.Soldat()) m.posten.reset(); Denke(m, 2); }
		return;
	}
	if (m.Soldat()) { m.posten = Feuerstelle() + eigen * 16; return; }
	if (Nacht() > .8f && m.id % 3 != 0 && m.rolle != Rolle::Gebet)
	{
		const Bau* h = Naechstes(bauten, [](const Bau& b) { return b.team == 0 && b.Fertig() && b.art->wohnen > 0; }, [&](const Bau& b) { return Abstand(b.p, m.p); });
		GeheZu(m, h ? h->p + eigen * (h->art->radius + 1) : Feuerstelle() + eigen * 5, Tun::Schlafen); return;
	}
	if (m.rolle == Rolle::Bau || (m.rolle != Rolle::Gebet && std::none_of(leute.begin(), leute.end(), [](const Mensch* o) { return o->team == 0 && o->rolle == Rolle::Bau && o->Lebt(); })))
	{
		Bau* b = Naechstes(bauten, [](const Bau& x) { return x.team == 0 && x.steht && (!x.Fertig() || (x.leben < x.art->leben * .9f && x.feuer <= 0)); }, [&](const Bau& x) { return Abstand(x.p, m.p) + (x.Fertig() ? 60.f : 0.f); });
		if (b) { m.bau = b; if (GeheZu(m, Rand(*b, m), Tun::Arbeiten)) m.zeit = 30; return; }
	}
	switch (m.rolle == Rolle::Bau ? Rolle::Holz : m.rolle)
	{
	case Rolle::Gebet:
	{
		if (!m.bau || !m.bau->steht || m.bau->art->gruppe != Gruppe::Glaube)
		{
			m.bau = nullptr; Bau* neu = nullptr;
			for (Bau* b : bauten) if (b->team == 0 && b->Fertig() && b->art->gruppe == Gruppe::Glaube && ZaehleBau(b, nullptr, false) < b->art->plaetze && (!neu || b->art->plaetze > neu->art->plaetze)) neu = b;
			m.bau = neu;
		}
		const float a = float(m.id) * .9f, r = m.bau ? m.bau->art->radius + 2.5f : 4.5f + float(m.id % 3);
		GeheZu(m, (m.bau ? m.bau->p : Feuerstelle()) + V2{std::cos(a) * r, std::sin(a) * r}, Tun::Beten); m.zeit = 25; break;
	}
	case Rolle::Holz:
		if (!m.baum || !m.baum->lebt) m.baum = welt.NaechsterBaum(m.p, 260);
		if (m.baum && GeheZu(m, m.baum->p, Tun::Arbeiten)) m.zeit = 6.5f; else Denke(m, 3);
		break;
	case Rolle::Erz:
	{
		// Wer keinen festen Platz hat, geht dorthin, wo mehr fehlt
		if (!m.bau || !m.bau->steht || !(m.bau->Ist("mine") || m.bau->Ist("steinbruch"))) { const bool stein = vorrat[int(Vorrat::Stein)] < vorrat[1]; m.bau = FreierPlatz(stein ? "steinbruch" : "mine", m); if (!m.bau) m.bau = FreierPlatz(stein ? "mine" : "steinbruch", m); }
		if (m.bau) { if (GeheZu(m, Rand(*m.bau, m), Tun::Arbeiten)) m.zeit = 6; return; }
		const Ort* o = NaechsterOrt(orte, [&](const Ort& x) { return x.art == OrtArt::Erzader && x.team != 1 && Abstand(x.p, Feuerstelle()) < 130; }, [&](const Ort& x) { return Abstand(x.p, m.p); });
		if (o) { if (GeheZu(m, o->p + eigen * 4, Tun::Arbeiten)) m.zeit = 9; } else Denke(m, 4);
		break;
	}
	case Rolle::Nahrung:
	{
		m.bau = m.bau && m.bau->steht && (m.bau->Ist("farm") || m.bau->Ist("fischer")) ? m.bau : FreierPlatz("farm", m);
		if (!m.bau || ErnteFaktor() <= .3f) if (Bau* f = FreierPlatz("fischer", m)) m.bau = f;
		if (m.bau && m.bau->Ist("fischer")) { if (GeheZu(m, Rand(*m.bau, m), Tun::Arbeiten)) m.zeit = 8; return; }
		if (m.bau && ErnteFaktor() > .3f) { const float a = w.Von(0, 6.28f); const V2 r = Richtung(a) * w.Von(1, 5); if (GeheZu(m, m.bau->p + r, Tun::Arbeiten)) m.zeit = 7; return; }
		m.bau = nullptr; const Ort* o = NaechsterOrt(orte, [](const Ort& x) { return x.art == OrtArt::Wildgrund && x.team != 1; }, [&](const Ort& x) { return Abstand(x.p, m.p); });
		if (o && Abstand(o->p, m.p) < 170) { if (GeheZu(m, o->p + eigen * 4, Tun::Arbeiten)) m.zeit = 8; } else Denke(m, 4);
		break;
	}
	default: break;
	}
}
Bau* Simulation::FreierPlatz(const char* id, const Mensch& m) const
{
	return Naechstes(bauten, [&](const Bau& b) { return b.team == 0 && b.Fertig() && b.steht && b.Ist(id) && ZaehleBau(&b, &m, true) < b.art->plaetze; }, [&](const Bau& b) { return Abstand(b.p, m.p); });
}
V2 Simulation::Rand(const Bau& b, const Mensch& m) const { return b.p + Richtung(std::atan2(m.p.z - b.p.z, m.p.x - b.p.x) + float(m.id % 7 - 3) * .22f) * (b.art->radius + .8f); }
void Simulation::Arbeite(Mensch& m, float dt)
{
	if (!m.AmZiel()) { m.zeit += dt; Laufe(m, 1.4f, dt); return; }
	if (m.ort && m.ort->team == 0 && m.posten)
	{
		if (m.zeit <= 0) { m.traegt = m.ort->art == OrtArt::Erzader ? (vorrat[int(Vorrat::Stein)] < vorrat[1] ? Vorrat::Stein : Vorrat::Erz) : m.ort->art == OrtArt::Wildgrund ? Vorrat::Nahrung : Vorrat::Holz; m.menge = 9; Trage(m); }
		return;
	}
	if (m.bau && (!m.bau->Fertig() || m.rolle == Rolle::Bau) && m.bau->team == 0)
	{
		Bau& b = *m.bau; if (!b.steht) { m.bau = nullptr; Denke(m, .2f); return; }
		Drehe(m, Blick(m.p, b.p), dt); const float aufwand = (14 + float(b.art->holz + b.art->erz + b.art->stein + b.art->metall) * .22f) / (Daten::Stamm(stamm).bauen * (Kann("baukunst") ? 1.4f : 1));
		if (!b.Fertig()) { b.fortschritt += dt / aufwand; if (b.fortschritt >= 1) { b.fortschritt = 1; Melde(Was::Fertig, b.p, b.art->name + " ist fertig"); } } else b.leben = std::min(b.art->leben, b.leben + dt * 9);
		if ((b.Fertig() && b.leben >= b.art->leben) || m.zeit <= 0) { m.bau = nullptr; Denke(m, .2f); }
		return;
	}
	if (m.rolle == Rolle::Holz || m.rolle == Rolle::Bau)
	{
		if (!m.baum || !m.baum->lebt) { Denke(m, .2f); return; }
		Drehe(m, Blick(m.p, m.baum->p), dt);
		if (m.zeit <= 0) { m.menge = (Habe("saegewerk") ? 9 : 6) * (Kann("werkzeug") ? 4 : 3) / 3; m.traegt = Vorrat::Holz; m.baum->holz -= float(m.menge); if (m.baum->holz <= 0) { Faelle(*m.baum); m.baum = nullptr; } Trage(m); }
		return;
	}
	if (m.zeit > 0) return;
	if (m.rolle == Rolle::Erz) { m.traegt = (m.bau ? m.bau->Ist("steinbruch") : vorrat[int(Vorrat::Stein)] < vorrat[1]) ? Vorrat::Stein : Vorrat::Erz; m.menge = (!m.bau ? 4 : m.bau->Ist("steinbruch") ? 5 : 7) + (Kann("werkzeug") ? 2 : 0) + (m.traegt == Vorrat::Stein && Kann("steinmetz") ? 3 : 0); Trage(m); }
	else if (m.rolle == Rolle::Nahrung) { m.traegt = Vorrat::Nahrung; m.menge = std::max(1, int(std::nearbyint(!m.bau ? 5.f : m.bau->Ist("fischer") ? 7.f : 7 * ErnteFaktor()))); Trage(m); }
	else Denke(m, .2f);
}
void Simulation::Faelle(Baum& t) { t.lebt = false; t.nachwuchs = w.Von(260, 420); Melde(Was::Baumfall, t.p, {}, std::to_string(t.id)); }
void Simulation::Trage(Mensch& m)
{
	const Bau* b = Sammelstelle(m.p, m.traegt); GeheZu(m, b ? b->p : Feuerstelle(), Tun::Abliefern);
	if (b && m.hatWeg && !m.weg.empty()) m.weg.back() = b->p + (m.p - b->p).Norm() * (b->art->radius * .4f);
}

// ---------- Kampf ----------
float Simulation::Staerke(const Mensch& m) const { float s = Wert(m).schaden; if (m.team == 0 && m.Soldat()) s *= Daten::Stamm(stamm).schaden; if (m.team == 0 && Habe("schmiede")) s *= 1.35f; if (m.team == 0 && m.Soldat() && Habe("arena")) s *= 1.25f; if (m.mut > 0) s *= 2; if (m.team == 1) s *= schwere; return s; }
static Was Geschoss(const Mensch& m) { return Simulation::Wert(m).reichweite > 5 ? m.art == Kaempfer::Priester || m.art == Kaempfer::Heiler ? Was::Feuerkugel : m.art == Kaempfer::Katapult ? Was::Fels : Was::Pfeil : Was::Treffer; }
bool Simulation::Kaempfe(Mensch& m, float dt)
{
	const KampfWert& k = Wert(m);
	if (!m.feind || m.feind->drin || !m.feind->Lebt() || (m.feind->team == m.team && m.wirr <= 0) || Abstand(m.feind->p, m.p) > 34)
	{
		m.feind = nullptr; if (m.zeit <= 0 || m.tun == Tun::Kaempfen || (m.id + int(zeit * 20)) % 10 == 0) m.feind = NaechsterFeind(m, m.Soldat() ? 17.f : 6.f);
	}
	if (m.wirr > 0) m.wirr -= dt;
	V2 zp; float nah;
	if (m.feind) { zp = m.feind->p; nah = k.reichweite; }
	else if (m.ziel && m.ziel->steht && m.ziel->team != m.team) { zp = m.ziel->p; nah = m.ziel->art->radius + std::max(1.f, k.reichweite * .8f); }
	else { m.ziel = nullptr; if (m.tun == Tun::Kaempfen) Denke(m, .3f); return false; }
	if (Abstand(zp, m.p) > nah)
	{
		if (m.tun != Tun::Kaempfen || m.AmZiel() || Abstand(m.weg.back(), zp) > 4)
		{
			m.hatWeg = wege.Suche(m.p, zp, m.weg); m.wegI = 0; m.stau = 0; m.letzte = m.p; if (!m.hatWeg) { m.feind = nullptr; m.ziel = nullptr; Denke(m, 1); return false; }
			if (m.tun != Tun::Kaempfen) m.zeit = 40;
			m.tun = Tun::Kaempfen;
		}
		if (m.zeit < 0) { m.feind = nullptr; m.ziel = nullptr; if (!m.ueberfall && !m.Soldat()) m.posten.reset(); Denke(m, 3); return true; }
		Laufe(m, .5f, dt, 1.25f); return true;
	}
	m.tun = Tun::Kaempfen; m.zeit = 40; m.hatWeg = false; m.laeuft = false; Drehe(m, Blick(m.p, zp), dt);
	if (m.takt <= 0)
	{
		m.takt = k.takt * w.Von(.9f, 1.15f);
		if (m.feind) Treffe(m, *m.feind);
		else { Melde(Geschoss(m), m.p, {}, {}, zp, m.hoehe + 1.5f); SchadeBau(*m.ziel, Staerke(m) * (m.art == Kaempfer::Katapult ? 1.8f : .8f)); if (m.art == Kaempfer::Priester && w.Wert() < .2f) m.ziel->feuer = std::max(m.ziel->feuer, 10.f); }
	}
	return true;
}
/** Azteken müssen Mauern einreißen, statt hindurchzugehen. */
bool Simulation::VorWall(Mensch& m, V2 q)
{
	for (Bau* b : bauten) if (b->team == 0 && b->steht && b->Fertig() && b->Wall() && Abstand(q, b->p) < 3.6f && Abstand(m.p, b->p) > Abstand(q, b->p)) { if (m.Soldat()) { m.feind = nullptr; m.ziel = b; } return true; }
	return false;
}
void Simulation::Treffe(Mensch& a, Mensch& z)
{
	Melde(Geschoss(a), a.p, {}, {}, z.p, a.hoehe + 1.5f);
	if (a.art == Kaempfer::Katapult || a.art == Kaempfer::Bestie || a.art == Kaempfer::Waechter) for (Mensch* o : leute) if (o != &z && o->team == z.team && o->Lebt() && Abstand(o->p, z.p) < 3.5f) Verletze(*o, Staerke(a) * .5f);
	Verletze(z, Staerke(a) * w.Von(.8f, 1.2f)); if (z.Lebt() && z.Soldat() && !z.feind) z.feind = &a;
}
bool Simulation::Geschuetzt(V2 p, int team) const { if (team == 0) for (const Schild& s : schilde) if (Abstand(s.p, p) < s.r) return true; return false; }
void Simulation::Verletze(Mensch& m, float s) { if (!m.Lebt() || m.drin || Geschuetzt(m.p, m.team)) return; m.leben -= s; if (m.leben <= 0) Stirb(m, true); }
void Simulation::Stirb(Mensch& m, bool kampf)
{
	m.tun = Tun::Tot; m.gestorben = zeit; m.laeuft = false; Melde(Was::Tod, m.p, m.team == 0 && m.art != Kaempfer::Ahne ? m.name + " ist gestorben" : std::string(), {}, {}, m.hoehe);
	if (kampf && m.team == 1 && m.stadt && !m.stadt->bekehrt) m.stadt->glaube = std::min(100.f, m.stadt->glaube + (m.art == Kaempfer::Haeuptling ? 22 : 1.1f / float(m.stadt->stufe)));
}
void Simulation::SchadeBau(Bau& b, float s)
{
	if (!b.steht || Geschuetzt(b.p, b.team)) return;
	b.leben -= s; if (b.leben > 0) return;
	b.steht = false; Melde(Was::Zerstoert, b.p, b.team == 0 ? b.art->name + " wurde zerstört" : std::string(), {}, {}, welt.H(b.p));
	if (b.stadt && !b.stadt->bekehrt) b.stadt->glaube = std::min(100.f, b.stadt->glaube + (b.Ist("pyramide") ? 60 : 9.f / float(b.stadt->stufe)));
}
/** Flächenschaden durch den Gott; trifft auch eigene Leute, aber schwächer. */
void Simulation::Schaden(V2 p, float r, float s, float bauFaktor)
{
	for (Mensch* m : leute) { const float d = Abstand(m->p, p); if (d < r && m->Lebt()) Verletze(*m, s * (1 - .6f * d / r) * (m->team == 0 ? .5f : 1)); }
	if (bauFaktor > 0) for (Bau* b : bauten) { const float d = Abstand(b->p, p) - b->art->radius; if (d < r) SchadeBau(*b, s * bauFaktor * (1 - .5f * std::max(0.f, d) / r) * (b->team == 0 ? .4f : 1)); }
}
void Simulation::SchrittBau(Bau& b, float dt)
{
	if (!b.steht) return;
	if (b.restzeit > 0) { b.restzeit -= dt; if (b.restzeit <= 0) { b.steht = false; Melde(Was::Zerstoert, b.p, {}, b.art->id, {}, welt.H(b.p)); return; } }
	if (b.feuer > 0) { b.feuer -= dt * (1 + 4 * regen); SchadeBau(b, dt * 7); if (Habe("brunnen") && b.team == 0) b.feuer -= dt; }
	if (!b.Fertig()) return;
	if (b.team == 0) if (const Rezept* r = AktivesRezept(b)) { b.werk += dt; if (b.werk >= r->dauer) b.werk = Verarbeite(b, *r) ? 0 : r->dauer - 2; }
	b.takt -= dt;
	if (b.art->schaden > 0 && b.takt <= 0)
	{
		b.takt = .3f; Mensch* z = nullptr; float bd = b.art->reichweite; for (Mensch* m : leute) if (m->team != b.team && m->Lebt() && m->tun != Tun::Flug) { const float d = Abstand(m->p, b.p); if (d < bd) { bd = d; z = m; } }
		if (z)
		{
			const bool kat = b.Ist("katapult"); b.takt = b.art->takt; Melde(kat ? Was::Fels : b.Ist("obelisk") ? Was::Blitz : Was::Pfeil, b.Ist("obelisk") ? z->p : b.p, {}, b.art->id, b.Ist("obelisk") ? b.p : z->p, welt.H(b.p) + b.art->groesse * 1.1f); const float s = b.art->schaden * (b.team == 1 ? schwere * .7f : 1);
			if (kat) { for (Mensch* m : leute) if (m->team != b.team && m->Lebt() && Abstand(m->p, z->p) < 5) Verletze(*m, s); } else Verletze(*z, s);
		}
	}
	if (b.Ist("brunnen")) for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && m->leben < m->maxLeben && Abstand(m->p, b.p) < 22) m->leben = std::min(m->maxLeben, m->leben + dt * 2.5f);
	if (!b.schlange.empty() && b.team == 0)
	{
		b.ausbildung -= dt; if (b.ausbildung > 0) return;
		const Kaempfer a = b.schlange.front(); b.schlange.erase(b.schlange.begin()); Mensch& m = NeuerMensch(0, b.p + V2{0, -b.art->radius - 2}, Rolle::Soldat, a, nullptr);
		const float px = w.Von(-7, 7), pz = -b.art->radius - w.Von(4, 9); m.posten = b.p + V2{px, pz}; Melde(Was::Meldung, b.p, std::string(Daten::Kampf(a).name) + " " + m.name + " ist bereit");
		if (!b.schlange.empty()) for (const Ausbildung& x : b.art->ausbildung) if (x.art == b.schlange.front()) b.ausbildung = x.dauer;
	}
}

// ---------- Ressourcenorte ----------
void Simulation::SchrittOrte(float dt)
{
	for (Ort& o : orte)
	{
		o.brocken = std::min(6.f, o.brocken + dt * .04f); o.meine = o.fremde = 0; for (const Mensch* m : leute) if (m->Lebt() && m->tun != Tun::Flug && m->tun != Tun::Gehalten && Abstand(m->p, o.p) < 12) { if (m->team == 0) o.meine++; else o.fremde++; }
		float v = o.anspruch;
		if (o.meine > 0 && o.fremde == 0) v += dt * .045f * float(std::min(5, o.meine));
		else if (o.fremde > 0 && o.meine == 0) v -= dt * .05f * float(std::min(5, o.fremde));
		else if (o.meine == 0) { const float z = o.team == 0 ? 1.f : o.team == 1 ? -1.f : 0.f; v += Klemm(z - v, -dt * .02f, dt * .02f); }
		v = Klemm(v, -1, 1); const std::string name = OrtTitel(o);
		if (v >= 1 && o.team != 0) { o.team = 0; o.stadt = nullptr; Melde(Was::Erobert, o.p, name + " gehört jetzt dir"); glaube = std::min(float(MaxGlaube()), glaube + 8); }
		if (v <= -1 && o.team != 1) { if (o.team == 0) Melde(Was::Alarm, o.p, name + " verloren!"); o.team = 1; o.stufe = 1; }
		if (o.team == 0 && v < 0) { o.team = -1; o.stufe = 1; Melde(Was::Alarm, o.p, name + " verloren!"); }
		if (o.team == 1 && v > 0) { o.team = -1; o.stadt = nullptr; }
		o.anspruch = v; if (o.team != 0) continue;
		const float e = dt * .22f * float(o.stufe);
		if (o.art == OrtArt::HeiligeQuelle) glaube = std::min(float(MaxGlaube()), glaube + e * .8f); else vorrat[o.art == OrtArt::Erzader ? 1 : o.art == OrtArt::UralterHain ? 0 : 2] += e;
		if (o.art == OrtArt::Erzader) vorrat[int(Vorrat::Stein)] += e * .35f;
	}
}
std::string Simulation::BaueAussenposten(Ort& o)
{
	if (o.team != 0) return "Der Ort gehört dir nicht";
	if (o.stufe > 1) return "Der Außenposten steht schon";
	const Preis p{40, 0, 0, 20, 0, 0}; if (!Fehlt(p).empty()) return "Kostet 40 Holz und 20 Stein";
	Zahle(p); o.stufe = 2; Melde(Was::Fertig, o.p, "Außenposten errichtet: doppelter Ertrag"); return {};
}

// ---------- Gegner ----------
Bau* Simulation::ZielFuer(const Mensch& m) const { return Naechstes(bauten, [](const Bau& b) { return b.team == 0 && b.steht && !b.stadt && !b.Wall(); }, [&](const Bau& b) { return Abstand(b.p, m.p); }); }
Stadt* Simulation::NaechsteStadt(V2 p) { Stadt* best = nullptr; float bd = 0; for (Stadt& s : staedte) if (!s.bekehrt) { const float d = Abstand(s.p, p); if (!best || d < bd) { best = &s; bd = d; } } return best; }
void Simulation::SchrittFeinde(float dt)
{
	ueberfallIn -= dt; truppIn -= dt;
	if (ueberfallIn <= 0)
	{
		welle++; ueberfallIn = w.Von(190, 250) / schwere; const int n = int((2 + float(welle) * 1.5f) * schwere);
		Stadt* s = nullptr; float bd = 0; for (Stadt& x : staedte) if (!x.bekehrt) { const float d = Abstand(x.p, Feuerstelle()) + w.Von(0, 260); if (!s || d < bd) { s = &x; bd = d; } }
		if (!s) return;
		Sende(*s, std::min(n, 30), nullptr); const bool bestie = welle >= 6 && welle % 3 == 0;
		if (bestie) { Mensch& m = NeuerMensch(1, Nahe(s->p + V2{16, 0}), Rolle::Soldat, Kaempfer::Bestie, s); m.leben = m.maxLeben = 1100 + float(welle) * 100; m.ueberfall = true; }
		Melde(Was::Alarm, s->p, bestie ? "Die Bestie kommt aus " + s->name + "!" : "Überfall aus " + s->name + "!");
	}
	if (truppIn <= 0)
	{
		truppIn = w.Von(150, 220) / schwere; std::vector<Ort*> l; for (Ort& o : orte) if (o.team == 0 && Abstand(o.p, Feuerstelle()) > 70) l.push_back(&o);
		if (l.empty()) return;
		Ort* o = w.Aus(l); Stadt* s = NaechsteStadt(o->p); if (!s) return;
		Sende(*s, 2 + std::min(5, welle / 2), o); Melde(Was::Alarm, o->p, std::string(OrtTitel(*o)) + " in Gefahr: Krieger aus " + s->name);
	}
	for (Stadt& s : staedte)
	{
		if (s.bekehrt) continue;
		s.truppZeit -= dt; if (s.truppZeit > 0) continue;
		s.truppZeit = 26 / schwere; int n = 0; for (const Mensch* m : leute) if (m->stadt == &s && m->Lebt()) n++;
		if (n < 7 + s.stufe * 6) Nachschub(s);
	}
}
void Simulation::Sende(Stadt& s, int n, Ort* o)
{
	std::vector<Mensch*> l; for (Mensch* m : leute) if (int(l.size()) < n && m->stadt == &s && m->Lebt() && !m->ueberfall && m->art != Kaempfer::Haeuptling) l.push_back(m);
	while (int(l.size()) < n) { Nachschub(s); l.push_back(leute.back()); }
	for (Mensch* m : l) { m->ueberfall = true; m->ort = o; m->ziel = nullptr; Denke(*m, w.Von(0, 2)); }
}

// ---------- Hand ----------
void Simulation::Greife(Mensch& m) { BrichAb(m); m.tun = Tun::Gehalten; m.hatWeg = false; m.laeuft = false; }
/** Loslassen mit Schwung (Meter je Sekunde). */
void Simulation::Lasse(Mensch& m, V2 p, float h, float vx, float vy, float vz) { m.p = p; m.hoehe = h; m.vx = vx; m.vy = vy; m.vz = vz; m.tun = Tun::Flug; }
void Simulation::Fliege(Mensch& m, float dt)
{
	m.vy -= 18 * dt; m.p += V2{m.vx, m.vz} * dt; m.hoehe += m.vy * dt; const float b = welt.H(m.p); if (m.hoehe > std::max(b, -1.f)) return;
	const float wucht = std::sqrt(m.vx * m.vx + m.vy * m.vy + m.vz * m.vz); m.hoehe = b; m.vx = m.vy = m.vz = 0;
	if (b < -.4f) { Verletze(m, 999); return; }
	if (!welt.Begehbar(m.p)) m.p = Nahe(m.p);
	Denke(m, .8f);
	if (wucht > 13) { Verletze(m, (wucht - 13) * 5); if (m.team == 0) gesinnung = std::max(-100.f, gesinnung - 1); return; }
	// Auf einer Schule abgesetzt: Der Gott schickt ihn in die Ausbildung
	if (m.team == 0) for (Bau* b : bauten) if (b->team == 0 && b->steht && b->Fertig() && b->art->schule && Abstand(b->p, m.p) < b->art->radius + 3 && (m.Soldat() || b->art->schule != SchuleWeihe))
	{
		const std::string x = Schicke(m, *b); Melde(Was::Meldung, m.p, x.empty() ? m.name + " lernt jetzt: " + b->art->name : x); if (x.empty()) return;
		break;
	}
	if (m.team == 0 && !m.Soldat()) Zuweisen(m);
	else if (m.team == 0) m.posten = m.p;
	else if (ImEinfluss(m.p) && m.leben < m.maxLeben * .5f)
	{
		m.team = 0; m.art = Kaempfer::Keiner; m.rolle = Rolle::Gebet; m.ueberfall = false; if (m.stadt) m.stadt->glaube = std::min(100.f, m.stadt->glaube + 4);
		m.stadt = nullptr; m.leben = m.maxLeben = 40; gesinnung += 1; Melde(Was::Meldung, m.p, m.name + " schließt sich dir an");
	}
}
void Simulation::Zuweisen(Mensch& m)
{
	std::optional<Rolle> r; Bau* b = nullptr; for (Bau* x : bauten) if (x->team == 0 && x->steht && Abstand(x->p, m.p) < x->art->radius + 3) { b = x; break; }
	Ort* o = nullptr; for (Ort& x : orte) if (Abstand(x.p, m.p) < 10) { o = &x; break; }
	if (b)
	{
		if (!b->Fertig()) r = Rolle::Bau; else if (b->Ist("farm") || b->Ist("fischer")) r = Rolle::Nahrung; else if (b->Ist("mine") || b->Ist("steinbruch")) r = Rolle::Erz; else if (b->art->gruppe == Gruppe::Glaube) r = Rolle::Gebet; else if (b->Ist("saegewerk")) r = Rolle::Holz;
	}
	else if (o)
	{
		GibRolle(m, o->art == OrtArt::Erzader ? Rolle::Erz : o->art == OrtArt::UralterHain ? Rolle::Holz : o->art == OrtArt::Wildgrund ? Rolle::Nahrung : Rolle::Gebet);
		m.ort = o; m.posten = o->p + (m.p - o->p).Norm() * 4; Melde(Was::Meldung, m.p, m.name + " beansprucht: " + OrtTitel(*o)); return;
	}
	else if (Abstand(m.p, Feuerstelle()) < 6) r = Rolle::Gebet;
	else if (!welt.BaeumeNahe(m.p, 5).empty()) r = Rolle::Holz;
	if (r) { GibRolle(m, *r); if (b && b->Fertig()) m.bau = b; Melde(Was::Meldung, m.p, m.name + ": " + Daten::RolleName[int(*r)]); }
}
void Simulation::Aufschlag(Vorrat was, V2 p, float wucht)
{
	if (IstLager(p, was)) { float& v = vorrat[int(was)]; v = std::min(float(Lagerplatz()), v + 14); gaben++; Melde(Was::Ertrag, p, std::string("+14 ") + Daten::VorratName[int(was)], {}, {}, welt.H(p)); return; }
	if (wucht > 9 && was != Vorrat::Nahrung) { Schaden(p, 4, wucht * (was == Vorrat::Holz ? 2.2f : 4), 1.2f); for (const Stadt& s : staedte) if (!s.bekehrt && Abstand(s.p, p) < s.Radius()) Beeindrucke(p, 1.5f); }
}

// ---------- Kreatur ----------
void Simulation::SchrittKreatur(float dt)
{
	const bool gehege = Habe("gehege"); Kreatur& k = kreatur; const TierArt& art = Daten::Tier(k.art); k.kraft -= dt; k.zeit -= dt; k.takt -= dt; k.hunger = std::min(1.f, k.hunger + dt * .0022f); k.groesse = std::min(3.2f, k.groesse + dt * .00055f * (gehege ? 1.5f : 1) * (Kann("tierbund") ? 2.f : 1.f) * (k.hunger < .7f ? 1.f : 0.f)); k.leben = std::min(KreaturLeben(), k.leben + dt * (gehege ? 8.f : 4.f)); k.mut = std::max(0.f, k.mut - dt);
	Mensch* f = nullptr; float bd = k.art == 6 ? 70.f : 46.f; for (Mensch* m : leute) if (m->team == 1 && m->Lebt() && m->tun != Tun::Gehalten && (m->ueberfall || Abstand(m->p, k.p) < 12)) { const float d = Abstand(m->p, k.p); if (d < bd) { bd = d; f = m; } }
	k.kaempft = false;
	if (f) { k.ziel = f->p; k.tut = "kämpft"; if (bd < 2.6f + k.groesse) { k.kaempft = true; if (k.takt <= 0) { k.takt = 1.3f; Melde(Was::Treffer, k.p, {}, {}, f->p, f->hoehe); Verletze(*f, art.schaden * k.groesse * (k.mut > 0 ? 2.f : 1.f)); } } }
	else if (k.zeit <= 0)
	{
		k.zeit = w.Von(6, 14); const float q = w.Wert();
		if (k.hunger > .6f && Essbar() > 30) { Iss(8); k.hunger = 0; k.ziel = Feuerstelle() + V2{5, 3}; k.tut = "frisst aus dem Vorrat"; }
		else if (k.laune > .5f && q < .3f) { for (Bau* b : bauten) if (b->team == 0 && !b->Fertig()) { b->fortschritt = std::min(.99f, b->fortschritt + .12f); k.ziel = b->p + V2{b->art->radius + 2, 0}; k.tut = "hilft beim Bauen"; break; } }
		else { const V2 r{w.Von(-42, 42), w.Von(-42, 42)}; k.ziel = Nahe(Feuerstelle() + r); k.tut = q < .6f ? "streunt umher" : "spielt"; }
	}
	Gabe(f); const V2 v = k.ziel - k.p; const float l = v.Laenge(); k.laeuft = l > 2.2f + k.groesse; if (!k.laeuft || k.kaempft) return;
	const V2 n = v * (1 / l), p = k.p + n * (dt * art.tempo * (f ? 8.5f : 4)); if (!welt.Begehbar(p)) { k.ziel = k.p; k.laeuft = false; } else k.p = p;
	DreheWinkel(k.blick, std::atan2(n.x, n.z), dt * 5);
}
void Simulation::Streichle() { kreatur.laune = std::min(1.f, kreatur.laune + .15f); kreatur.tut = "freut sich"; gesinnung = std::min(100.f, gesinnung + .5f); }

// ---------- Wunder ----------
int Simulation::WunderKosten(const WunderArt& a) const { return Habe("orakel") ? int(float(a.kosten) * .85f + .5f) : a.kosten; }
std::string Simulation::Wirke(const std::string& id, V2 p, V2 richtung)
{
	const WunderArt& a = Daten::FindeWunder(id); const int kosten = WunderKosten(a); if (id == "erzader" && (adern >= 5 || !welt.Begehbar(p))) return adern >= 5 ? "Mehr als fünf Adern gibt der Boden nicht her" : "Hier wächst keine Erzader";
	if (glaube < float(kosten)) return "Nicht genug Glaube";
	if (a.radius > 0 && id != "ahnen" && a.gesinnung > 0 && !ImEinfluss(p) && std::none_of(staedte.begin(), staedte.end(), [&](const Stadt& s) { return Abstand(s.p, p) < s.Radius() + 45; })) return "Zu weit weg: nur in deinem Einfluss oder bei einer Stadt";
	glaube -= float(kosten); gesinnung = Klemm(gesinnung + a.gesinnung, -100, 100); gewirkt++; Beeindrucke(p, 1.4f + float(a.kosten) * .075f); Melde(Was::Wunder, p, {}, id, {}, welt.H(p));
	Wirkung wi; wi.id = id; wi.p = p; wi.richtung = richtung.Norm(); wi.nummer = gewirkt; handPunkt = p;
	if (id == "regen") { wi.rest = 14; naesse = std::min(1.f, naesse + .3f); }
	else if (id == "heilung") { for (Mensch* m : leute) if (m->team == 0 && m->Lebt() && Abstand(m->p, p) < a.radius) m->leben = m->maxLeben; if (Abstand(kreatur.p, p) < a.radius) kreatur.leben = KreaturLeben(); }
	else if (id == "hain") { for (Baum& t : welt.baeume) if (!t.lebt && t.nachwuchs < 1e6f && Abstand(t.p, p) < a.radius * 1.6f) { t.lebt = true; t.holz = 14; } vorrat[0] = std::min(float(Lagerplatz()), vorrat[0] + 25); }
	else if (id == "manna") vorrat[2] = std::min(float(Lagerplatz()), vorrat[2] + 70);
	else if (id == "segen") { for (Bau* b : bauten) if (b->team == 0 && Abstand(b->p, p) < a.radius) { if (!b->Fertig()) { b->fortschritt = 1; Melde(Was::Fertig, b->p, b->art->name + " ist fertig"); } b->leben = b->art->leben; b->feuer = 0; } }
	else if (id == "schild") { Schild s; s.p = p; s.r = a.radius; s.rest = 25; schilde.push_back(s); }
	else if (id == "blitz") { Melde(Was::Blitz, p, {}, {}, {}, welt.H(p)); Schaden(p, a.radius, 95, 1.2f); }
	else if (id == "feuer") wi.rest = 1;
	else if (id == "frost") { for (Mensch* m : leute) if (m->team == 1 && Abstand(m->p, p) < a.radius) m->gefroren = 9; }
	else if (id == "ahnen") for (int i = 0; i < 4; i++) { Mensch& m = NeuerMensch(0, Nahe(p + Richtung(float(i) * 1.57f) * 3), Rolle::Soldat, Kaempfer::Ahne, nullptr); m.restzeit = 45; m.posten = p; }
	else if (id == "sonne") SetzeWetter(Wetter::Klar, 100);
	else if (id == "gewitter") SetzeWetter(Wetter::Gewitter, 50);
	else if (id == "schneefall") SetzeWetter(Wetter::Schnee, 60);
	else if (id == "jahr") { jahr = std::fmod((std::floor(jahr * 4) + 1.002f) / 4, 1.f); wetterRest = 5; Melde(Was::Meldung, p, Daten::JahreszeitName[int(Zeit4())]); }
	else if (id == "erdbeben") wi.rest = 5;
	else if (id == "meteor") wi.rest = 2.6f;
	else if (id == "ernte") { for (const Bau* b : bauten) if (b->team == 0 && b->Ist("farm") && b->Fertig() && Abstand(b->p, p) < a.radius + b->art->radius) vorrat[2] = std::min(float(Lagerplatz()), vorrat[2] + 22); }
	else if (id == "mut") { for (Mensch* m : leute) if (m->team == 0 && m->Soldat() && m->Lebt() && Abstand(m->p, p) < a.radius) { m->leben = m->maxLeben; m->mut = 45; } if (Abstand(kreatur.p, p) < a.radius) kreatur.mut = 45; }
	else if (id == "landregen") { SetzeWetter(Wetter::Regen, 100); naesse = std::min(1.f, naesse + .4f); }
	else if (id == "nebel") { SetzeWetter(Wetter::Nebel, 60); for (Mensch* m : leute) if (m->team == 1 && m->Lebt() && Abstand(m->p, p) < a.radius) { m->irrt = 12; m->feind = nullptr; } }
	else if (id == "wahnsinn") { for (Mensch* m : leute) if (m->team == 1 && m->Lebt() && Abstand(m->p, p) < a.radius) { m->wirr = 14; m->feind = nullptr; m->ziel = nullptr; } }
	else if (id == "felswall")
	{
		const V2 quer{wi.richtung.z, -wi.richtung.x};
		for (int i = -2; i <= 2; i++) { const V2 q = p + quer * (float(i) * 5.5f); if (welt.Begehbar(q)) { Bau& b = NeuerBau("felswall", q, std::atan2(wi.richtung.x, wi.richtung.z) * 57.29578f, 0, true); b.restzeit = 75; } }
	}
	else if (id == "erzader") { adern++; Ort& o = orte.emplace_back(); o.id = int(orte.size()) - 1; o.art = OrtArt::Erzader; o.p = p; o.team = 0; o.anspruch = 1; Melde(Was::Erobert, p, "Eine neue Erzader gehört jetzt dir"); }
	else if (id == "waechter") { Mensch& m = NeuerMensch(0, Nahe(p), Rolle::Soldat, Kaempfer::Waechter, nullptr); m.restzeit = 110; m.posten = p; }
	else if (id == "sirene") { wi.rest = 12; for (Mensch* m : leute) if (m->team == 1 && m->Lebt() && !m->Schwer() && Abstand(m->p, p) < a.radius) m->bann = 12.5f; }
	else if (id == "vulkan") wi.rest = 25;
	else if (id == "tornado") wi.rest = 13;
	else if (id == "plage") wi.rest = 14;
	else if (id == "sternenfall") wi.rest = 7.5f;
	else if (id == "flutwelle") { wi.rest = 9; wi.p = p - wi.richtung * 12; }
	else if (id == "lichtstrahl") wi.rest = 10;
	if (wi.rest > 0) wirkungen.push_back(wi);
	return {};
}
void Simulation::Schleudere(Mensch& m, V2 weg, float hoch) { m.hatWeg = false; m.feind = nullptr; m.laeuft = false; Lasse(m, m.p, m.hoehe + .2f, weg.x, hoch, weg.z); }
Mensch* Simulation::NaechsterAzteke(V2 p, float r) const { Mensch* b = nullptr; for (Mensch* m : leute) if (m->team == 1 && m->Lebt() && m->tun != Tun::Flug) { const float d = Abstand(m->p, p); if (d < r) { r = d; b = m; } } return b; }
void Simulation::SchrittWunder(float dt)
{
	for (Schild& s : schilde) s.rest -= dt;
	schilde.erase(std::remove_if(schilde.begin(), schilde.end(), [](const Schild& s) { return s.rest <= 0; }), schilde.end());
	for (Wirkung& x : wirkungen)
	{
		x.rest -= dt; x.t += dt; const WunderArt& a = Daten::FindeWunder(x.id);
		if (x.id == "tornado")
		{
			if (const Mensch* z = NaechsterAzteke(x.p, 120)) { const V2 d = z->p - x.p; if (d.Laenge() > 1) x.p += d.Norm() * (8 * dt); }
			for (Mensch* m : leute) if (m->Lebt() && m->team == 1 && m->tun != Tun::Flug && m->tun != Tun::Gehalten && Abstand(m->p, x.p) < a.radius * .6f) { if (m->Schwer()) Verletze(*m, 45 * dt); else { const V2 r{w.Von(-7, 7), w.Von(-7, 7)}; Verletze(*m, 12); if (m->Lebt()) Schleudere(*m, r, 15); } }
			for (Bau* b : bauten) if (b->team == 1 && Abstand(b->p, x.p) < a.radius * .5f + b->art->radius) SchadeBau(*b, 30 * dt);
			continue;
		}
		if (x.id == "plage")
		{
			if (const Mensch* z = NaechsterAzteke(x.p, 90)) { const V2 d = z->p - x.p; if (d.Laenge() > 2) x.p += d.Norm() * (5 * dt); }
			for (Mensch* m : leute) if (m->team == 1 && m->Lebt() && Abstand(m->p, x.p) < a.radius) Verletze(*m, 10 * dt);
			continue;
		}
		if (x.id == "vulkan") { Schaden(x.p, a.radius, 22 * dt, 2.5f); if (int(x.t) != int(x.t - dt)) for (Bau* b : bauten) if (Abstand(b->p, x.p) < a.radius) b->feuer = std::max(b->feuer, 4.f); continue; }
		if (x.id == "sternenfall")
		{
			while (x.zahl < 14 && x.t > float(x.zahl) * .5f) { x.zahl++; const float q = w.Von(0, 6.28f), r = std::sqrt(w.Wert()) * a.radius; const V2 z = x.p + Richtung(q) * r; Melde(Was::Fels, z, "einschlag", "feuer", z, welt.H(z)); Schaden(z, 7, 95, 1.6f); }
			continue;
		}
		if (x.id == "flutwelle")
		{
			x.p += x.richtung * (7.5f * dt); const V2 quer{x.richtung.z, -x.richtung.x};
			auto Trifft = [&](V2 q, float rand) { const V2 d = q - x.p; return std::fabs(d.x * x.richtung.x + d.z * x.richtung.z) < 3 + rand && std::fabs(d.x * quer.x + d.z * quer.z) < a.radius * .5f + rand; };
			for (Mensch* m : leute) if (m->Lebt() && m->wellenId != x.nummer && m->tun != Tun::Flug && m->tun != Tun::Gehalten && Trifft(m->p, 0)) { m->wellenId = x.nummer; Verletze(*m, m->team == 0 ? 15.f : 60.f); if (m->Lebt() && !m->Schwer()) Schleudere(*m, x.richtung * 8, 5); }
			for (Bau* b : bauten) { b->feuer = Trifft(b->p, b->art->radius) ? 0 : b->feuer; if (Trifft(b->p, b->art->radius * .5f)) SchadeBau(*b, (b->team == 0 ? 25.f : 130.f) * dt); }
			continue;
		}
		if (x.id == "lichtstrahl")
		{
			const V2 d = handPunkt - x.p; const float l = d.Laenge(); x.p += d.Norm() * std::min(l, 22 * dt); Schaden(x.p, a.radius, 130 * dt, 1.6f);
			for (Bau* b : bauten) if (b->team == 1 && Abstand(b->p, x.p) < a.radius) b->feuer = std::max(b->feuer, 5.f);
			continue;
		}
		if (x.id == "sirene")
		{
			if (x.rest > 0) continue;
			for (Mensch* m : leute) if (m->bann > 0 && m->team == 1 && m->Lebt() && Abstand(m->p, x.p) < a.radius) { m->bann = 0; m->team = 0; m->ueberfall = false; m->stadt = nullptr; m->ort = nullptr; m->feind = nullptr; m->ziel = nullptr; m->posten = m->p; Denke(*m, .5f); }
			Beeindrucke(x.p, 12); continue;
		}
		if (x.id == "regen") { for (Bau* b : bauten) if (Abstand(b->p, x.p) < a.radius) { b->feuer = 0; if (b->team == 0 && b->Ist("farm") && b->Fertig()) vorrat[2] += dt * 1.6f; } }
		else if (x.id == "erdbeben") Schaden(x.p, a.radius, 16 * dt, 7);
		else if (x.rest <= 0 && !x.los)
		{
			const bool meteor = x.id == "meteor"; x.los = true; Melde(Was::Fels, x.p, "einschlag", x.id, x.p, welt.H(x.p)); Schaden(x.p, a.radius, meteor ? 400.f : 85.f, meteor ? 1.5f : 1.f);
			for (Bau* b : bauten) if (Abstand(b->p, x.p) < a.radius + b->art->radius) b->feuer = 12;
			for (Baum* t : welt.BaeumeNahe(x.p, a.radius * .6f)) Faelle(*t);
		}
	}
	wirkungen.erase(std::remove_if(wirkungen.begin(), wirkungen.end(), [](const Wirkung& x) { return x.rest <= 0; }), wirkungen.end());
}
}
