#include "Speichern.h"
#include "Simulation.h"
#include <map>

namespace Goetter
{
/** Schreibt oder liest die ganze Partie. Verweise werden als Nummern abgelegt und am Ende wieder verbunden. */
bool Simulation::Tausche(Band& b)
{
	struct Verweis { int baum = -1, bau = -1, ort = -1, feind = -1, ziel = -1, stadt = -1, schule = -1; };
	const auto OrtNr = [](const Ort* o) { return o ? o->id : -1; }; const auto StadtNr = [](const Stadt* s) { return s ? s->id : -1; };
	const auto OrtZu = [this](int n) { return n >= 0 && n < int(orte.size()) ? &orte[size_t(n)] : nullptr; }; const auto StadtZu = [this](int n) { return n >= 0 && n < int(staedte.size()) ? &staedte[size_t(n)] : nullptr; };

	for (float& v : vorrat) b & v;
	b & stamm & wissen & forscht & forschRest; if (stamm < 0 || stamm >= Staemme || forscht >= int(Daten::Forschung().size())) return false;
	b & glaube & gesinnung & zeit & tag & tagTempo & jahr & tagZahl & welle & sonneHaelt & wetter & wetterRest & regen & schneefall & wolken & nebel & schnee & naesse & schwere & auftrag & gaben & gewirkt & adern;
	b & naechsteId & geburt & ueberfallIn & sekunde & truppIn & notruf & notGemeldet & w;

	// Bäume stehen immer am selben Platz; nur ihr Zustand ändert sich
	if (b.Anzahl(welt.baeume.size(), 1000000) != int(welt.baeume.size())) return false;
	for (Baum& t : welt.baeume) b & t.lebt & t.nachwuchs & t.holz;

	const int ns = b.Anzahl(staedte.size(), 100); if (b.liest) { staedte.clear(); staedte.resize(size_t(ns)); }
	for (Stadt& s : staedte) b & s.id & s.stufe & s.name & s.p & s.glaube & s.truppZeit & s.bekehrt;

	const int no = b.Anzahl(orte.size(), 1000); if (b.liest) { orte.clear(); orte.resize(size_t(no)); }
	for (Ort& o : orte) { int st = StadtNr(o.stadt); b & o.id & o.art & o.p & o.team & o.anspruch & o.stufe & o.brocken & st; if (b.liest) o.stadt = StadtZu(st); }

	std::vector<Bau*> haeuser; if (!b.liest) for (Bau* h : bauten) if (h->steht) haeuser.push_back(h);
	const int nb = b.Anzahl(haeuser.size(), 20000); if (b.liest) { bauten.clear(); alleBauten.clear(); for (int i = 0; i < nb; i++) { haeuser.push_back(&alleBauten.emplace_back()); bauten.push_back(haeuser.back()); } }
	std::map<int, Bau*> bauNr;
	for (Bau* h : haeuser)
	{
		std::string art = b.liest ? std::string() : h->art->id; int st = StadtNr(h->stadt); b & h->id & h->team & art & h->p & h->dreh & h->leben & h->fortschritt & h->feuer & h->takt & h->restzeit & st & h->ausbildung & h->werk;
		const int n = b.Anzahl(h->schlange.size(), 50); if (b.liest) { h->art = &Daten::FindeBau(art); h->stadt = StadtZu(st); h->schlange.resize(size_t(n)); } for (Kaempfer& k : h->schlange) b & k; bauNr[h->id] = h;
	}

	std::vector<Mensch*> volk; if (!b.liest) for (Mensch* m : leute) if (m->Lebt()) volk.push_back(m);
	const int nm = b.Anzahl(volk.size(), 20000); if (b.liest) { leute.clear(); alleLeute.clear(); for (int i = 0; i < nm; i++) { volk.push_back(&alleLeute.emplace_back()); leute.push_back(volk.back()); } }
	std::map<int, Mensch*> menschNr; std::vector<Verweis> verweise(volk.size());
	for (size_t i = 0; i < volk.size(); i++)
	{
		Mensch& m = *volk[i]; Verweis& v = verweise[i];
		if (!b.liest) { v.baum = m.baum ? int(m.baum - welt.baeume.data()) : -1; v.bau = m.bau && m.bau->steht ? m.bau->id : -1; v.ort = OrtNr(m.ort); v.feind = m.feind && m.feind->Lebt() ? m.feind->id : -1; v.ziel = m.ziel && m.ziel->steht ? m.ziel->id : -1; v.stadt = StadtNr(m.stadt); v.schule = m.schule && m.schule->steht ? m.schule->id : -1; }
		float lehrzeit = m.drin ? m.zeit : 0; b & m.schulen & m.lehre & m.drin & m.lehrgeld & lehrzeit; bool hatPosten = m.posten.has_value(); V2 posten = hatPosten ? *m.posten : V2{};
		b & m.id & m.team & m.name & m.rolle & m.art & m.leben & m.maxLeben & m.blick & m.tempo & m.aussehen & m.p & m.gefroren & m.wirr & m.irrt & m.mut & m.bann & m.restzeit & m.menge & m.traegt & hatPosten & posten & m.ueberfall & m.wellenId & v;
		menschNr[m.id] = &m; if (!b.liest) continue;
		// Jeder überlegt nach dem Laden kurz neu, was er tun will. Wer gerade in der Luft war, steht wieder am Boden.
		if (hatPosten) m.posten = posten; if (!welt.Begehbar(m.p)) m.p = Nahe(welt.Begehbar(m.letzte) && m.letzte.Laenge() > 0 ? m.letzte : m.p); if (!welt.Begehbar(m.p)) m.p = welt.start;
		m.letzte = m.p; m.hoehe = welt.H(m.p); m.tun = Tun::Denken; m.zeit = m.drin ? lehrzeit : float(m.id % 20) * .05f;
	}
	if (b.liest) for (size_t i = 0; i < volk.size(); i++)
	{
		Mensch& m = *volk[i]; const Verweis& v = verweise[i]; const auto Haus = [&](int n) { const auto f = bauNr.find(n); return f == bauNr.end() ? nullptr : f->second; }; const auto f = menschNr.find(v.feind);
		m.baum = v.baum >= 0 && v.baum < int(welt.baeume.size()) ? &welt.baeume[size_t(v.baum)] : nullptr; m.bau = Haus(v.bau); m.ziel = Haus(v.ziel); m.schule = Haus(v.schule); m.ort = OrtZu(v.ort); m.stadt = StadtZu(v.stadt); m.feind = f == menschNr.end() ? nullptr : f->second;
	}

	Kreatur& k = kreatur; b & k.p & k.blick & k.groesse & k.laune & k.hunger & k.zeit & k.leben & k.takt & k.mut & k.ziel & k.laeuft & k.kaempft & k.tut & k.art & k.kraft;
	const int nk = b.Anzahl(schilde.size(), 1000); if (b.liest) schilde.resize(size_t(nk)); for (Schild& s : schilde) b & s;
	const int nw = b.Anzahl(wirkungen.size(), 1000); if (b.liest) wirkungen.resize(size_t(nw)); for (Wirkung& x : wirkungen) b & x.id & x.p & x.richtung & x.t & x.rest & x.los & x.nummer & x.zahl;
	if (b.liest) { ereignisse.clear(); gewonnen = verloren = false; }
	return b.gut && (!b.liest || b.stelle == b.daten.size());
}
}
