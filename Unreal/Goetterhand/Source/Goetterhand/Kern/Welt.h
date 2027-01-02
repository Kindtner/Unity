#pragma once
// Die Insel ohne Unreal: Höhenfeld, Seen, Berge, Bäume, Plätze und Wegsuche.
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace Goetter
{
/** Punkt auf der Karte (x nach Osten, z nach Norden), in Metern. */
struct V2
{
	float x = 0, z = 0;
	V2 operator+(V2 b) const { return V2{x + b.x, z + b.z}; }
	V2 operator-(V2 b) const { return V2{x - b.x, z - b.z}; }
	V2 operator*(float s) const { return V2{x * s, z * s}; }
	V2& operator+=(V2 b) { x += b.x; z += b.z; return *this; }
	float Laenge() const { return std::sqrt(x * x + z * z); }
	V2 Norm() const { const float l = Laenge(); return l < 1e-5f ? V2{0, 1} : V2{x / l, z / l}; }
};
inline float Abstand(V2 a, V2 b) { return (a - b).Laenge(); }
inline V2 Richtung(float w) { return V2{std::cos(w), std::sin(w)}; }
inline float Klemm(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline int KlemmI(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
inline float Weich(float a, float b, float x) { const float t = Klemm((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

/** Kleiner, wiederholbarer Zufallsgenerator. */
class Wuerfel
{
	uint32_t s;
public:
	explicit Wuerfel(uint32_t saat) : s(saat == 0 ? 1u : saat) {}
	float Wert() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s & 0xFFFFFF) / 16777216.f; }
	float Von(float a, float b) { return a + (b - a) * Wert(); }
	int Ganz(int n) { const int v = int(Wert() * float(n)); return v < n - 1 ? v : n - 1; }
	template <class T> const T& Aus(const std::vector<T>& l) { return l[size_t(Ganz(int(l.size())))]; }
};

enum class OrtArt { Erzader, UralterHain, Wildgrund, HeiligeQuelle };
enum class BaumArt { Laub, Nadel, Alt, Tot };

struct Baum
{
	int id = 0; V2 p; float h = 0, dreh = 0, groesse = 1; BaumArt art = BaumArt::Laub; int form = 0;
	bool lebt = true; float nachwuchs = 0, holz = 14;
};
struct Stadtplatz { V2 p; int stufe; const char* name; };
struct Berg { float x, z, r, h; };
struct See { float x, z, r; };

class Welt
{
public:
	static constexpr int Halb = 600;      // Karte reicht von -600 bis +600
	static constexpr float Zelle = 2.f;
	static constexpr int Breite = 601;
	std::vector<float> hoehe;
	std::vector<Baum> baeume;             // nach dem Aufbau bleibt die Größe gleich, Zeiger sind stabil
	const V2 start{-290, 40};
	const std::vector<Stadtplatz> staedte{{{-95, -150}, 1, "Tlacopan"}, {{-20, 215}, 1, "Texcoco"}, {{165, -40}, 2, "Xochimilco"}, {{330, 175}, 2, "Teotihuacan"}, {{320, -215}, 3, "Tenochtitlan"}};
	const std::vector<Berg> berge{{-215, -235, 85, 62}, {-180, 205, 70, 48}, {60, 95, 62, 44}, {105, -255, 95, 78}, {215, 300, 75, 52}, {430, -30, 90, 70}, {-400, -60, 50, 30}, {245, 60, 42, 26}};
	const std::vector<See> seen{{-175, 10, 34}, {40, -75, 40}, {150, 190, 36}, {230, -135, 30}, {-330, -150, 24}};

	explicit Welt(uint32_t saat = 7);
	float Rauschen(float x, float y) const;
	float Fbm(float x, float y, int n = 4) const;
	/** Höhe an beliebiger Stelle, passend zum sichtbaren Gelände. */
	float H(float x, float z) const;
	float H(V2 p) const { return H(p.x, p.z); }
	float Steigung(float x, float z) const;
	bool Begehbar(V2 p) const;
	std::vector<Baum*> BaeumeNahe(V2 p, float r);
	Baum* NaechsterBaum(V2 p, float max);

private:
	static constexpr int RZ = 20, RN = 60;
	std::vector<std::vector<int>> raster;
	uint32_t saat;
	static int RI(V2 p);
	float Hash(int x, int y) const;
	float Berechne(float x, float z) const;
	static float Ebne(float h, float x, float z, V2 p, float r, float ziel);
	void Pflanze();
};

/** Wegsuche auf einem groben Gitter: nur nötig, wenn der direkte Weg versperrt ist. */
class Wege
{
public:
	explicit Wege(const Welt& welt);
	bool Direkt(V2 a, V2 b) const;
	/** Wegpunkte von a nach b. Liefert false, wenn es keinen Weg gibt. */
	bool Suche(V2 a, V2 b, std::vector<V2>& aus);

private:
	static constexpr float Z = 6; static constexpr int G = 200;
	const Welt& w; std::vector<uint8_t> frei; std::vector<float> g; std::vector<int> von, stempel, flaeche; int lauf = 0;
	std::vector<std::pair<float, int>> offen;
	static V2 P(int k) { return V2{(float(k % G) + .5f) * Z - float(Welt::Halb), (float(k / G) + .5f) * Z - float(Welt::Halb)}; }
	static int K(V2 p) { return KlemmI(int((p.z + Welt::Halb) / Z), 0, G - 1) * G + KlemmI(int((p.x + Welt::Halb) / Z), 0, G - 1); }
	int Nahe(int k) const;
};
}
