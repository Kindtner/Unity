#include "Welt.h"
#include <algorithm>
#include <functional>

namespace Goetter
{
Welt::Welt(uint32_t saat_) : saat(saat_)
{
	hoehe.resize(size_t(Breite) * Breite);
	for (int j = 0; j < Breite; j++) for (int i = 0; i < Breite; i++) hoehe[size_t(j * Breite + i)] = Berechne(float(i) * Zelle - Halb, float(j) * Zelle - Halb);
	Pflanze();
	raster.resize(size_t(RN * RN));
	for (const Baum& b : baeume) raster[size_t(RI(b.p))].push_back(b.id);
}
int Welt::RI(V2 p) { return KlemmI(int((p.z + Halb) / RZ), 0, RN - 1) * RN + KlemmI(int((p.x + Halb) / RZ), 0, RN - 1); }

float Welt::Hash(int x, int y) const
{
	uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + saat * 2246822519u;
	h = (h ^ (h >> 13)) * 1274126177u; return float((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f;
}
float Welt::Rauschen(float x, float y) const
{
	const int ix = int(std::floor(x)), iy = int(std::floor(y)); float fx = x - float(ix), fy = y - float(iy);
	fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
	const float a = Hash(ix, iy), b = Hash(ix + 1, iy), c = Hash(ix, iy + 1), d = Hash(ix + 1, iy + 1);
	return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
float Welt::Fbm(float x, float y, int n) const
{
	float s = 0, a = .5f;
	for (int i = 0; i < n; i++) { s += a * Rauschen(x, y); x = x * 2.03f + 17; y = y * 2.03f - 9; a *= .5f; }
	return s;
}
float Welt::Berechne(float x, float z) const
{
	const float w = std::atan2(z, x), r = std::sqrt(x * x + z * z * 1.18f);
	const float kueste = 465 + 75 * (Fbm(std::cos(w) * 1.9f + 5, std::sin(w) * 1.9f + 5) - .5f) * 2 + 26 * (Rauschen(x * .018f, z * .018f) - .5f) * 2;
	const float d = kueste - r;                                    // Meter landeinwärts
	float h = d < 0 ? std::max(-16.f, d * .16f) : 3.2f * Weich(0, 26, d) + 5.5f * Weich(20, 130, d);
	const float land = Weich(5, 60, d);
	h += land * ((Fbm(x * .0085f, z * .0085f) - .48f) * 17 + (Fbm(x * .035f, z * .035f, 3) - .44f) * 3.2f);
	if (d > 0) h = std::max(h, .35f + d * .02f);
	for (const Berg& b : berge)
	{
		const float q = std::sqrt((x - b.x) * (x - b.x) + (z - b.z) * (z - b.z)) / (b.r * (.82f + .45f * Fbm(x * .021f + b.x, z * .021f, 3)));
		if (q >= 1) continue;
		const float f = (1 - q) * (1 - q) * (1 + 1.4f * q);
		const float grat = 1 - std::fabs(Fbm(x * .03f, z * .03f + b.z, 4) * 2 - .94f) * 1.25f;
		h += b.h * f * (.62f + .5f * grat) * land;
	}
	for (const See& s : seen)
	{
		const float q = std::sqrt((x - s.x) * (x - s.x) + (z - s.z) * (z - s.z)) / (s.r * (.85f + .5f * Rauschen(x * .045f, z * .045f)));
		if (q < 1.9f) h = h + ((q < 1 ? -4.5f * (1 - q * q) - .2f : 1.1f * (q - 1) - .2f) - h) * (1 - Weich(.95f, 1.9f, q));
	}
	h = Ebne(h, x, z, start, 62, 7.2f);
	for (const Stadtplatz& s : staedte) h = Ebne(h, x, z, s.p, float(36 + s.stufe * 7), 8);
	return h;
}
float Welt::Ebne(float h, float x, float z, V2 p, float r, float ziel)
{
	const float q = std::sqrt((x - p.x) * (x - p.x) + (z - p.z) * (z - p.z));
	const float t = 1 - Weich(r, r * 1.75f, q); return h + (ziel + (h - ziel) * .07f - h) * t;
}
float Welt::H(float x, float z) const
{
	float u = Klemm((x + Halb) / Zelle, 0, Breite - 1.001f), v = Klemm((z + Halb) / Zelle, 0, Breite - 1.001f);
	const int i = int(u), j = int(v); u -= float(i); v -= float(j); const size_t k = size_t(j * Breite + i);
	const float a = hoehe[k], b = hoehe[k + 1], c = hoehe[k + Breite], d = hoehe[k + Breite + 1];
	return u + v < 1 ? a + (b - a) * u + (c - a) * v : d + (c - d) * (1 - u) + (b - d) * (1 - v);
}
float Welt::Steigung(float x, float z) const { const float a = H(x + 2, z) - H(x - 2, z), b = H(x, z + 2) - H(x, z - 2); return std::sqrt(a * a + b * b) * .25f; }
bool Welt::Begehbar(V2 p) const { return std::fabs(p.x) < Halb - 6 && std::fabs(p.z) < Halb - 6 && H(p) > .25f && Steigung(p.x, p.z) < .85f; }

void Welt::Pflanze()
{
	Wuerfel w(saat * 31 + 5); baeume.reserve(6200);
	for (int v = 0; v < 60000 && baeume.size() < 6200; v++)
	{
		const float x = w.Von(-Halb + 40, Halb - 40), z = w.Von(-Halb + 40, Halb - 40), h = H(x, z);
		if (h < 1.3f || h > 38 || Steigung(x, z) > .7f) continue;
		const float wald = Fbm(x * .012f + 40, z * .012f + 8, 3), ds = Abstand(V2{x, z}, start);
		float dichte = wald < .40f ? .03f : Weich(.40f, .56f, wald);
		if (ds < 30) continue;
		if (ds < 62) dichte *= .3f;
		if (w.Wert() > dichte) continue;
		bool stadt = false; for (const Stadtplatz& s : staedte) if (Abstand(s.p, V2{x, z}) < float(34 + s.stufe * 7)) stadt = true;
		if (stadt) continue;
		const float nadel = Fbm(x * .009f - 20, z * .009f + 60, 2) + h * .006f;
		Baum b; b.art = w.Wert() < .012f ? BaumArt::Tot : w.Wert() < .012f ? BaumArt::Alt : nadel > .50f ? BaumArt::Nadel : BaumArt::Laub;
		b.id = int(baeume.size()); b.p = V2{x, z}; b.h = h; b.dreh = w.Von(0, 360); b.groesse = w.Von(.72f, 1.3f);
		b.form = w.Ganz(b.art == BaumArt::Laub ? 5 : b.art == BaumArt::Nadel ? 4 : 2); baeume.push_back(b);
	}
}
std::vector<Baum*> Welt::BaeumeNahe(V2 p, float r)
{
	std::vector<Baum*> l;
	const int a = KlemmI(int((p.x - r + Halb) / RZ), 0, RN - 1), b = KlemmI(int((p.x + r + Halb) / RZ), 0, RN - 1);
	const int c = KlemmI(int((p.z - r + Halb) / RZ), 0, RN - 1), d = KlemmI(int((p.z + r + Halb) / RZ), 0, RN - 1);
	for (int j = c; j <= d; j++) for (int i = a; i <= b; i++) for (const int k : raster[size_t(j * RN + i)]) { Baum& t = baeume[size_t(k)]; if (t.lebt && Abstand(t.p, p) <= r) l.push_back(&t); }
	return l;
}
Baum* Welt::NaechsterBaum(V2 p, float max)
{
	for (float r = 20;; r = std::min(max, r * 2))
	{
		Baum* best = nullptr; float bd = 1e9f;
		for (Baum* t : BaeumeNahe(p, r)) { const float q = Abstand(t->p, p); if (q < bd) { bd = q; best = t; } }
		if (best || r >= max) return best;
	}
}

Wege::Wege(const Welt& welt) : w(welt), frei(size_t(G * G)), g(size_t(G * G)), von(size_t(G * G)), stempel(size_t(G * G))
{
	for (int k = 0; k < G * G; k++) frei[size_t(k)] = w.Begehbar(P(k)) && w.Begehbar(P(k) + V2{1.5f, 1.5f});
	// Zusammenhängende Flächen nummerieren: ob es überhaupt einen Weg gibt, steht damit sofort fest
	flaeche.assign(size_t(G * G), -1); std::vector<int> stapel; int nr = 0;
	for (int k = 0; k < G * G; k++)
	{
		if (!frei[size_t(k)] || flaeche[size_t(k)] >= 0) continue;
		flaeche[size_t(k)] = nr; stapel.push_back(k);
		while (!stapel.empty())
		{
			const int c = stapel.back(); stapel.pop_back(); const int cx = c % G, cy = c / G;
			const auto dazu = [&](int x, int y) { if (x < 0 || y < 0 || x >= G || y >= G) return; const int q = y * G + x; if (frei[size_t(q)] && flaeche[size_t(q)] < 0) { flaeche[size_t(q)] = nr; stapel.push_back(q); } };
			dazu(cx - 1, cy); dazu(cx + 1, cy); dazu(cx, cy - 1); dazu(cx, cy + 1);
		}
		nr++;
	}
}
bool Wege::Direkt(V2 a, V2 b) const
{
	const float d = Abstand(a, b); const int n = int(d / 2.5f);
	for (int i = 1; i < n; i++) if (!w.Begehbar(a + (b - a) * (float(i) / float(n)))) return false;
	return true;
}
int Wege::Nahe(int k) const
{
	if (frei[size_t(k)]) return k;
	for (int r = 1; r < 9; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { const int x = k % G + i, y = k / G + j; if (x >= 0 && y >= 0 && x < G && y < G && frei[size_t(y * G + x)]) return y * G + x; }
	return -1;
}
bool Wege::Suche(V2 a, V2 b, std::vector<V2>& aus)
{
	aus.clear(); if (Direkt(a, b)) { aus.push_back(b); return true; }
	const int s = Nahe(K(a)), e = Nahe(K(b)); if (s < 0 || e < 0 || flaeche[size_t(s)] != flaeche[size_t(e)]) return false;
	const auto spaeter = std::greater<std::pair<float, int>>(); const auto lege = [&](float f, int k) { offen.emplace_back(f, k); std::push_heap(offen.begin(), offen.end(), spaeter); };
	lauf++; offen.clear(); g[size_t(s)] = 0; von[size_t(s)] = -1; stempel[size_t(s)] = lauf; lege(0.f, s); const V2 pe = P(e); int schritte = 0;
	while (!offen.empty() && schritte++ < 60000)
	{
		const auto [fk, k] = offen.front(); std::pop_heap(offen.begin(), offen.end(), spaeter); offen.pop_back();
		if (fk > g[size_t(k)] + Abstand(P(k), pe) + .01f) continue; // veralteter Eintrag
		if (k == e)
		{
			std::vector<V2> l{b}; for (int q = von[size_t(k)]; q >= 0 && q != s; q = von[size_t(q)]) l.push_back(P(q));
			std::reverse(l.begin(), l.end()); V2 akt = a; int i = 0; const int n = int(l.size());            // glätten
			while (i < n) { int j = std::min(n - 1, i + 14); while (j > i && !Direkt(akt, l[size_t(j)])) j--; aus.push_back(l[size_t(j)]); akt = l[size_t(j)]; i = j + 1; }
			return true;
		}
		const int kx = k % G, ky = k / G;
		for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
		{
			if (dx == 0 && dy == 0) continue;
			const int x = kx + dx, y = ky + dy; if (x < 0 || y < 0 || x >= G || y >= G) continue;
			const int q = y * G + x; const bool schraeg = dx != 0 && dy != 0; if (!frei[size_t(q)]) continue;
			if (schraeg && (!frei[size_t(ky * G + x)] || !frei[size_t(y * G + kx)])) continue;
			const float c = g[size_t(k)] + (schraeg ? 1.4142f : 1) * Z;
			if (stempel[size_t(q)] == lauf && g[size_t(q)] <= c) continue;
			stempel[size_t(q)] = lauf; g[size_t(q)] = c; von[size_t(q)] = k; lege(c + Abstand(P(q), pe), q);
		}
	}
	return false;
}
}
