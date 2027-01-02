#pragma once
// Ein Band, das Werte in fester Reihenfolge schreibt oder liest. Derselbe Ablauf dient beiden Richtungen.
#include <cstring>
#include <string>
#include <type_traits>

namespace Goetter
{
class Band
{
public:
	std::string daten; size_t stelle = 0; bool liest = false, gut = true;
	void Roh(void* p, size_t n)
	{
		if (!liest) { daten.append(static_cast<const char*>(p), n); return; }
		if (!gut || n > daten.size() - stelle) { gut = false; std::memset(p, 0, n); return; }
		std::memcpy(p, daten.data() + stelle, n); stelle += n;
	}
	template <class T> Band& operator&(T& v) { static_assert(std::is_trivially_copyable<T>::value, "nur einfache Werte"); Roh(&v, sizeof(T)); return *this; }
	Band& operator&(std::string& s) { const int n = Anzahl(s.size(), 4096); if (liest) s.assign(size_t(n), ' '); if (n) Roh(&s[0], size_t(n)); return *this; }
	/** Länge einer Liste. Beim Lesen wird eine unsinnige Länge abgelehnt. */
	int Anzahl(size_t ist, int hoechstens) { int n = int(ist); *this & n; if (n < 0 || n > hoechstens) { gut = false; n = 0; } return n; }
};
}
