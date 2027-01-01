using System;
using System.Collections.Generic;

namespace Goetterhand
{
    /// <summary>Punkt auf der Karte (x nach Osten, z nach Norden), in Metern.</summary>
    public struct V2
    {
        public float x, z;
        public V2(float x, float z) { this.x = x; this.z = z; }
        public static V2 operator +(V2 a, V2 b) => new V2(a.x + b.x, a.z + b.z);
        public static V2 operator -(V2 a, V2 b) => new V2(a.x - b.x, a.z - b.z);
        public static V2 operator *(V2 a, float s) => new V2(a.x * s, a.z * s);
        public float Laenge => MathF.Sqrt(x * x + z * z);
        public V2 Norm { get { float l = Laenge; return l < 1e-5f ? new V2(0, 1) : new V2(x / l, z / l); } }
        public static float Abstand(V2 a, V2 b) => (a - b).Laenge;
    }

    /// <summary>Kleiner, wiederholbarer Zufallsgenerator.</summary>
    public sealed class Wuerfel
    {
        uint s;
        public Wuerfel(uint saat) { s = saat == 0 ? 1u : saat; }
        public float Wert() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xFFFFFF) / 16777216f; }
        public float Von(float a, float b) => a + (b - a) * Wert();
        public int Ganz(int n) => Math.Min(n - 1, (int)(Wert() * n));
        public T Aus<T>(IReadOnlyList<T> l) => l[Ganz(l.Count)];
    }

    public enum OrtArt { Erzader, UralterHain, Wildgrund, HeiligeQuelle }
    public enum BaumArt { Laub, Nadel, Alt, Tot }

    public sealed class Baum
    {
        public int id; public V2 p; public float h, dreh, groesse; public BaumArt art; public int form;
        public bool lebt = true; public float nachwuchs, holz = 14;
    }

    /// <summary>Die Insel: Höhenfeld, Seen, Berge, Bäume und Plätze für Städte und Ressourcenorte.</summary>
    public sealed class Welt
    {
        public const int Halb = 600;           // Karte reicht von -600 bis +600
        public const float Zelle = 2f;
        public const int N = 601;
        public const float Wasser = 0f;
        public readonly float[] hoehe = new float[N * N];
        public readonly List<Baum> baeume = new List<Baum>();
        public readonly V2 start = new V2(-290, 40);
        public readonly (V2 p, int stufe, string name)[] staedte =
        {
            (new V2(-95, -150), 1, "Tlacopan"), (new V2(-20, 215), 1, "Texcoco"),
            (new V2(165, -40), 2, "Xochimilco"), (new V2(330, 175), 2, "Teotihuacan"), (new V2(320, -215), 3, "Tenochtitlan")
        };
        public readonly (float x, float z, float r, float h)[] berge =
        {
            (-215, -235, 85, 62), (-180, 205, 70, 48), (60, 95, 62, 44), (105, -255, 95, 78),
            (215, 300, 75, 52), (430, -30, 90, 70), (-400, -60, 50, 30), (245, 60, 42, 26)
        };
        public readonly (float x, float z, float r)[] seen =
        { (-175, 10, 34), (40, -75, 40), (150, 190, 36), (230, -135, 30), (-330, -150, 24) };

        readonly Baum[][] raster; const int RZ = 20, RN = 60;
        readonly uint saat;

        public Welt(uint saat = 7)
        {
            this.saat = saat;
            for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) hoehe[j * N + i] = Berechne(i * Zelle - Halb, j * Zelle - Halb);
            Pflanze();
            var l = new List<Baum>[RN * RN];
            foreach (var b in baeume) { int k = RI(b.p); (l[k] ??= new List<Baum>()).Add(b); }
            raster = new Baum[RN * RN][];
            for (int i = 0; i < l.Length; i++) raster[i] = l[i] == null ? Array.Empty<Baum>() : l[i].ToArray();
        }

        static int RI(V2 p) => Klemm((int)((p.z + Halb) / RZ), 0, RN - 1) * RN + Klemm((int)((p.x + Halb) / RZ), 0, RN - 1);
        public static int Klemm(int v, int a, int b) => v < a ? a : v > b ? b : v;
        public static float Klemm(float v, float a, float b) => v < a ? a : v > b ? b : v;
        public static float Weich(float a, float b, float x) { float t = Klemm((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

        float Hash(int x, int y) { unchecked { uint h = (uint)(x * 374761393 + y * 668265263) + saat * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777216f; } }
        public float Rauschen(float x, float y)
        {
            int ix = (int)MathF.Floor(x), iy = (int)MathF.Floor(y); float fx = x - ix, fy = y - iy;
            fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
            float a = Hash(ix, iy), b = Hash(ix + 1, iy), c = Hash(ix, iy + 1), d = Hash(ix + 1, iy + 1);
            return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
        }
        public float Fbm(float x, float y, int n = 4) { float s = 0, a = .5f; for (int i = 0; i < n; i++) { s += a * Rauschen(x, y); x = x * 2.03f + 17; y = y * 2.03f - 9; a *= .5f; } return s; }

        float Berechne(float x, float z)
        {
            float w = MathF.Atan2(z, x), r = MathF.Sqrt(x * x + z * z * 1.18f);
            float kueste = 465 + 75 * (Fbm(MathF.Cos(w) * 1.9f + 5, MathF.Sin(w) * 1.9f + 5) - .5f) * 2 + 26 * (Rauschen(x * .018f, z * .018f) - .5f) * 2;
            float d = kueste - r;                                     // Meter landeinwärts
            float h = d < 0 ? MathF.Max(-16, d * .16f) : 3.2f * Weich(0, 26, d) + 5.5f * Weich(20, 130, d);
            float land = Weich(5, 60, d);
            h += land * ((Fbm(x * .0085f, z * .0085f) - .48f) * 17 + (Fbm(x * .035f, z * .035f, 3) - .44f) * 3.2f);
            if (d > 0) h = MathF.Max(h, .35f + d * .02f);
            foreach (var b in berge)
            {
                float q = MathF.Sqrt((x - b.x) * (x - b.x) + (z - b.z) * (z - b.z)) / (b.r * (.82f + .45f * Fbm(x * .021f + b.x, z * .021f, 3)));
                if (q >= 1) continue;
                float f = (1 - q) * (1 - q) * (1 + 1.4f * q);
                float grat = 1 - MathF.Abs(Fbm(x * .03f, z * .03f + b.z, 4) * 2 - .94f) * 1.25f;
                h += b.h * f * (.62f + .5f * grat) * land;
            }
            foreach (var s in seen)
            {
                float q = MathF.Sqrt((x - s.x) * (x - s.x) + (z - s.z) * (z - s.z)) / (s.r * (.85f + .5f * Rauschen(x * .045f, z * .045f)));
                if (q < 1.9f) h = h + ((q < 1 ? -4.5f * (1 - q * q) - .2f : 1.1f * (q - 1) - .2f) - h) * (1 - Weich(.95f, 1.9f, q));
            }
            h = Ebne(h, x, z, start, 62, 7.2f);
            foreach (var s in staedte) h = Ebne(h, x, z, s.p, 36 + s.stufe * 7, 8);
            return h;
        }
        static float Ebne(float h, float x, float z, V2 p, float r, float ziel)
        {
            float q = MathF.Sqrt((x - p.x) * (x - p.x) + (z - p.z) * (z - p.z));
            float t = 1 - Weich(r, r * 1.75f, q); return h + (ziel + (h - ziel) * .07f - h) * t;
        }

        /// <summary>Höhe an beliebiger Stelle, passend zum sichtbaren Gelände.</summary>
        public float H(float x, float z)
        {
            float u = Klemm((x + Halb) / Zelle, 0, N - 1.001f), v = Klemm((z + Halb) / Zelle, 0, N - 1.001f);
            int i = (int)u, j = (int)v; u -= i; v -= j; int k = j * N + i;
            float a = hoehe[k], b = hoehe[k + 1], c = hoehe[k + N], d = hoehe[k + N + 1];
            return u + v < 1 ? a + (b - a) * u + (c - a) * v : d + (c - d) * (1 - u) + (b - d) * (1 - v);
        }
        public float H(V2 p) => H(p.x, p.z);
        public float Steigung(float x, float z) { float a = H(x + 2, z) - H(x - 2, z), b = H(x, z + 2) - H(x, z - 2); return MathF.Sqrt(a * a + b * b) * .25f; }
        public bool Begehbar(V2 p) => MathF.Abs(p.x) < Halb - 6 && MathF.Abs(p.z) < Halb - 6 && H(p) > .25f && Steigung(p.x, p.z) < .85f;

        void Pflanze()
        {
            var w = new Wuerfel(saat * 31 + 5);
            for (int v = 0; v < 60000 && baeume.Count < 6200; v++)
            {
                float x = w.Von(-Halb + 40, Halb - 40), z = w.Von(-Halb + 40, Halb - 40), h = H(x, z);
                if (h < 1.3f || h > 38 || Steigung(x, z) > .7f) continue;
                float wald = Fbm(x * .012f + 40, z * .012f + 8, 3);
                float ds = V2.Abstand(new V2(x, z), start);
                float dichte = wald < .40f ? .03f : Weich(.40f, .56f, wald);
                if (ds < 30) continue; if (ds < 62) dichte *= .3f;
                if (w.Wert() > dichte) continue;
                bool stadt = false; foreach (var s in staedte) if (V2.Abstand(s.p, new V2(x, z)) < 34 + s.stufe * 7) stadt = true;
                if (stadt) continue;
                float nadel = Fbm(x * .009f - 20, z * .009f + 60, 2) + h * .006f;
                var art = w.Wert() < .012f ? BaumArt.Tot : w.Wert() < .012f ? BaumArt.Alt : nadel > .50f ? BaumArt.Nadel : BaumArt.Laub;
                baeume.Add(new Baum { id = baeume.Count, p = new V2(x, z), h = h, dreh = w.Von(0, 360), groesse = w.Von(.72f, 1.3f), art = art, form = w.Ganz(art == BaumArt.Laub ? 5 : art == BaumArt.Nadel ? 4 : 2) });
            }
        }

        public IEnumerable<Baum> BaeumeNahe(V2 p, float r)
        {
            int a = Klemm((int)((p.x - r + Halb) / RZ), 0, RN - 1), b = Klemm((int)((p.x + r + Halb) / RZ), 0, RN - 1);
            int c = Klemm((int)((p.z - r + Halb) / RZ), 0, RN - 1), d = Klemm((int)((p.z + r + Halb) / RZ), 0, RN - 1);
            for (int j = c; j <= d; j++) for (int i = a; i <= b; i++) foreach (var t in raster[j * RN + i]) if (t.lebt && V2.Abstand(t.p, p) <= r) yield return t;
        }
        public Baum NaechsterBaum(V2 p, float max)
        {
            for (float r = 20; ; r = MathF.Min(max, r * 2))
            {
                Baum best = null; float bd = 1e9f;
                foreach (var t in BaeumeNahe(p, r)) { float q = V2.Abstand(t.p, p); if (q < bd) { bd = q; best = t; } }
                if (best != null || r >= max) return best;
            }
        }
    }

    /// <summary>Wegsuche auf einem groben Gitter: nur nötig, wenn der direkte Weg versperrt ist.</summary>
    public sealed class Wege
    {
        const float Z = 6; const int N = 200;
        readonly bool[] frei = new bool[N * N]; readonly Welt w;
        readonly float[] g = new float[N * N]; readonly int[] von = new int[N * N], stempel = new int[N * N]; int lauf;
        readonly SortedSet<(float f, int k)> offen = new SortedSet<(float, int)>();
        public Wege(Welt w) { this.w = w; for (int k = 0; k < N * N; k++) frei[k] = w.Begehbar(P(k)) && w.Begehbar(P(k) + new V2(1.5f, 1.5f)); }
        static V2 P(int k) => new V2((k % N + .5f) * Z - Welt.Halb, (k / N + .5f) * Z - Welt.Halb);
        static int K(V2 p) => Welt.Klemm((int)((p.z + Welt.Halb) / Z), 0, N - 1) * N + Welt.Klemm((int)((p.x + Welt.Halb) / Z), 0, N - 1);
        public bool Direkt(V2 a, V2 b)
        {
            float d = V2.Abstand(a, b); int n = (int)(d / 2.5f);
            for (int i = 1; i < n; i++) if (!w.Begehbar(a + (b - a) * (i / (float)n))) return false;
            return true;
        }
        int Nahe(int k) { if (frei[k]) return k; for (int r = 1; r < 9; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { int x = k % N + i, y = k / N + j; if (x >= 0 && y >= 0 && x < N && y < N && frei[y * N + x]) return y * N + x; } return -1; }
        /// <summary>Wegpunkte von a nach b, oder null wenn es keinen Weg gibt.</summary>
        public List<V2> Suche(V2 a, V2 b)
        {
            if (Direkt(a, b)) return new List<V2> { b };
            int s = Nahe(K(a)), e = Nahe(K(b)); if (s < 0 || e < 0) return null;
            lauf++; offen.Clear(); g[s] = 0; von[s] = -1; stempel[s] = lauf; offen.Add((0, s)); V2 pe = P(e); int schritte = 0;
            while (offen.Count > 0 && schritte++ < 30000)
            {
                var m = offen.Min; offen.Remove(m); int k = m.k;
                if (k == e)
                {
                    var l = new List<V2> { b }; for (int q = von[k]; q >= 0 && q != s; q = von[q]) l.Add(P(q)); l.Reverse();
                    var o = new List<V2>(); V2 akt = a; int i = 0;             // glätten
                    while (i < l.Count) { int j = Math.Min(l.Count - 1, i + 14); while (j > i && !Direkt(akt, l[j])) j--; o.Add(l[j]); akt = l[j]; i = j + 1; }
                    return o;
                }
                int kx = k % N, ky = k / N;
                for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
                    {
                        if (dx == 0 && dy == 0) continue; int x = kx + dx, y = ky + dy; if (x < 0 || y < 0 || x >= N || y >= N) continue;
                        int q = y * N + x; if (!frei[q]) continue; if (dx != 0 && dy != 0 && (!frei[ky * N + x] || !frei[y * N + kx])) continue;
                        float c = g[k] + (dx != 0 && dy != 0 ? 1.4142f : 1) * Z;
                        if (stempel[q] == lauf && g[q] <= c) continue;
                        stempel[q] = lauf; g[q] = c; von[q] = k; offen.Add((c + V2.Abstand(P(q), pe), q));
                    }
            }
            return null;
        }
    }
}
