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
		// Felsbänke: schräg geschichtet, dazu scharfe Grate
		const float schicht = h * .42f + w.Fbm(x * .05f, z * .05f, 3) * 3, stufe = schicht - std::floor(schicht), grat = 1 - std::fabs(w.Fbm(x * .16f + 9, z * .16f - 4, 4) * 2 - .94f);
		fein += steil * ((Weich(.15f, .6f, stufe) - stufe) * 1.5f + (grat - .8f) * 2.2f + (w.Fbm(x * .9f, z * .9f, 2) - .37f) * .35f);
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
