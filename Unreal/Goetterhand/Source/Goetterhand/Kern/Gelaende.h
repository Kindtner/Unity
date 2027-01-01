#pragma once
// Feines, sichtbares Gelände über dem groben Höhenfeld der Regeln, dazu Masken für die Bodenarten.
#include "Welt.h"

namespace Goetter
{
struct Boden { float wald = 0, fels = 0, ufer = 0, acker = 0; };
class Gelaende
{
public:
	explicit Gelaende(const Welt& welt) : w(welt) {}
	/** Sichtbare Höhe: weich zwischen den Gitterpunkten, mit Felsstruktur an Hängen und kleinen Unebenheiten. */
	float H(float x, float z) const;
	Boden Art(float x, float z) const;
private:
	const Welt& w;
	float Gitter(int i, int j) const;
};
}
