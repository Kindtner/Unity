#include "Gelaende.h"
#include <algorithm>

namespace Goetter
{
float Gelaende::Gitter(int i, int j) const { return w.hoehe[size_t(KlemmI(j, 0, Welt::Breite - 1) * Welt::Breite + KlemmI(i, 0, Welt::Breite - 1))]; }
static float Kubisch(float a, float b, float c, float d, float t) { return b + .5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a))); }
float Gelaende::H(float x, float z) const
{
	const float u = Klemm((x + Welt::Halb) / Welt::Zelle, 0, Welt::Breite - 1.001f), v = Klemm((z + Welt::Halb) / Welt::Zelle, 0, Welt::Breite - 1.001f);
	const int i = int(u), j = int(v); const float s = u - float(i), t = v - float(j);
	float r[4]; for (int k = 0; k < 4; k++) r[k] = Kubisch(Gitter(i - 1, j + k - 1), Gitter(i, j + k - 1), Gitter(i + 1, j + k - 1), Gitter(i + 2, j + k - 1), s);
	const float h = Kubisch(r[0], r[1], r[2], r[3], t), steil = Weich(.45f, 1.1f, w.Steigung(x, z));
	float fein = (w.Fbm(x * .55f, z * .55f, 3) - .44f) * .10f * Weich(-1, 1.5f, h);
	if (steil > 0)
	{
		// Felswände: Rippen und Rinnen laufen den Hang hinab, quer dazu grobe Blöcke und scharfe Grate. Bänke nur an wenigen Stellen.
		const float gx = w.H(x + 7, z) - w.H(x - 7, z), gz = w.H(x, z + 7) - w.H(x, z - 7), gl = std::max(.01f, std::sqrt(gx * gx + gz * gz)), rx = gx / gl, rz = gz / gl;
		const auto Kamm = [](float n) { return 1 - std::fabs(n * 2 - .94f); };
		const float bieg = (w.Fbm(x * .03f + 20, z * .03f + 60, 3) - .44f) * .9f;
		const float rippe = Kamm(w.Fbm(rx * 3.4f + x * .012f + bieg + 50, rz * 3.4f + z * .012f + bieg + 50, 3)), fels = Kamm(w.Fbm(x * .050f + 3, z * .050f + 8, 4)), grat = Kamm(w.Fbm(x * .15f + 9, z * .15f - 4, 4));
		const float wand = Weich(.55f, 1.2f, w.Steigung(x, z)), schicht = h * .16f + w.Fbm(x * .025f, z * .025f, 3) * 11, stufe = schicht - std::floor(schicht), bank = Weich(.50f, .68f, w.Fbm(x * .03f + 70, z * .03f + 20, 2));
		fein += steil * ((rippe - .78f) * (4 + 4 * wand) + (fels - .78f) * 7 + (grat - .78f) * 2.4f + (Weich(.2f, .8f, stufe) - stufe) * 1.3f * bank + (w.Fbm(x * .8f, z * .8f, 2) - .37f) * .5f);
	}
	return h + fein;
}
Boden Gelaende::Art(float x, float z) const
{
	Boden b; const float h = w.H(x, z), st = w.Steigung(x, z); b.fels = Weich(.5f, .85f, st + Weich(24, 46, h) * .45f);
	b.ufer = 1 - Weich(1.1f, 2.6f, h + (w.Fbm(x * .06f, z * .06f, 3) - .44f) * 1.6f);
	b.wald = Weich(.40f, .54f, w.Fbm(x * .012f + 40, z * .012f + 8, 3)) * (1 - b.ufer) * (1 - b.fels);
	for (const Stadtplatz& s : w.staedte) b.acker = std::max(b.acker, 1 - Weich(float(26 + s.stufe * 7), float(40 + s.stufe * 7), Abstand(s.p, V2{x, z}) + (w.Fbm(x * .09f, z * .09f, 3) - .44f) * 14));
	b.acker = std::max(b.acker, .8f * (1 - Weich(3, 11, Abstand(w.start, V2{x, z}) + (w.Fbm(x * .2f, z * .2f, 3) - .44f) * 7))); b.wald *= 1 - b.acker;
	return b;
}
}
