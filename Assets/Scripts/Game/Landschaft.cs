using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;

namespace Goetterhand
{
    /// <summary>Gelände, Wasser, Gras, Wald und Kleinpflanzen.</summary>
    public sealed class Landschaft : MonoBehaviour
    {
        Welt w; Simulation sim; Camera kam;
        Texture2D maske; Color32[] maskePix; const int MN = 1024; bool maskeNeu; Material boden, gras, wasser;
        public static int Guete = 2; // 0 niedrig, 1 mittel, 2 hoch

        public void Baue(Simulation s, Camera k)
        {
            sim = s; w = s.welt; kam = k; BaueMaske(); BaueBoden(); BaueWasser(); BaueWald(); BaueKleines();
        }

        // ---------- Maske: R Weg, G Erde, B verbrannt ----------
        void BaueMaske()
        {
            maske = new Texture2D(MN, MN, TextureFormat.RGBA32, true, true) { wrapMode = TextureWrapMode.Clamp, name = "Maske" }; maskePix = new Color32[MN * MN];
            Fleck(w.start, 9, 0, .9f); Fleck(w.start, 5, 1, .8f);
            foreach (var t in sim.staedte) { Fleck(t.p, t.Radius * .8f, 1, .75f); for (int i = 0; i < 6; i++) { float a = i * 1.047f; Weg(t.p, t.p + new V2(Mathf.Cos(a), Mathf.Sin(a)) * t.Radius); } }
            foreach (var o in sim.orte) Fleck(o.p, o.art == OrtArt.Erzader ? 7 : 4, 1, .8f);
            maske.SetPixels32(maskePix); maske.Apply(true); maskeNeu = false;
        }
        public void Fleck(V2 p, float r, int kanal, float staerke)
        {
            float f = MN / 1200f; int cx = (int)((p.x + 600) * f), cy = (int)((p.z + 600) * f), q = Mathf.CeilToInt(r * 1.3f * f);
            for (int y = Mathf.Max(0, cy - q); y <= Mathf.Min(MN - 1, cy + q); y++) for (int x = Mathf.Max(0, cx - q); x <= Mathf.Min(MN - 1, cx + q); x++)
            {
                float d = Mathf.Sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) / f; d += (Mathf.PerlinNoise(x * .21f, y * .21f) - .5f) * r * .5f; float v = Mathf.Clamp01((r - d) / (r * .45f)) * staerke; if (v <= 0) continue;
                int i = y * MN + x; var c = maskePix[i]; byte b = (byte)(v * 255); if (kanal == 0) c.r = (byte)Mathf.Max(c.r, b); else if (kanal == 1) c.g = (byte)Mathf.Max(c.g, b); else c.b = (byte)Mathf.Max(c.b, b); maskePix[i] = c;
            }
            maskeNeu = true;
        }
        public void Weg(V2 a, V2 b) { var l = sim.wege.Direkt(a, b) ? null : sim.wege.Suche(a, b); var v = a; if (l == null) Strecke(v, b); else foreach (var p in l) { Strecke(v, p); v = p; } }
        void Strecke(V2 a, V2 b) { float d = V2.Abstand(a, b); for (float t = 0; t <= d; t += 1.6f) Fleck(a + (b - a) * (t / Mathf.Max(d, .01f)), 1.9f, 0, .8f); }

        // ---------- Boden ----------
        void BaueBoden()
        {
            boden = new Material(Modelle.Shader_("Boden")); foreach (var (sn, t) in new[] { ("_Gras", "gras"), ("_Fels", "fels"), ("_Sand", "sand"), ("_Erde", "erde"), ("_SchneeTex", "schnee") }) boden.SetTexture(sn, Modelle.Tex("Boden/" + t)); boden.SetTexture("_Maske", maske);
            const int K = 50; int n2 = (Welt.N - 1) / K; var idx = new ushort[K * K * 6]; int q = 0; for (int j = 0; j < K; j++) for (int i = 0; i < K; i++) { int a = j * (K + 1) + i; idx[q++] = (ushort)a; idx[q++] = (ushort)(a + K + 1); idx[q++] = (ushort)(a + 1); idx[q++] = (ushort)(a + 1); idx[q++] = (ushort)(a + K + 1); idx[q++] = (ushort)(a + K + 2); }
            var v = new Vector3[(K + 1) * (K + 1)]; var n = new Vector3[v.Length]; float H(int i, int j) => w.hoehe[Mathf.Clamp(j, 0, Welt.N - 1) * Welt.N + Mathf.Clamp(i, 0, Welt.N - 1)];
            for (int cj = 0; cj < n2; cj++) for (int ci = 0; ci < n2; ci++)
            {
                float hoch = -99; for (int j = 0; j <= K; j++) for (int i = 0; i <= K; i++) { int gi = ci * K + i, gj = cj * K + j; float h = H(gi, gj); hoch = Mathf.Max(hoch, h); int a = j * (K + 1) + i; v[a] = new Vector3(gi * 2f - 600, h, gj * 2f - 600); n[a] = new Vector3(H(gi - 1, gj) - H(gi + 1, gj), 4, H(gi, gj - 1) - H(gi, gj + 1)).normalized; }
                if (hoch < -12) continue; var m = new Mesh { name = "Boden" }; m.SetVertices(v); m.SetNormals(n); m.SetIndices(idx, MeshTopology.Triangles, 0); m.RecalculateBounds(); m.UploadMeshData(true);
                var g = new GameObject("Boden " + ci + "," + cj); g.transform.SetParent(transform, false); g.AddComponent<MeshFilter>().sharedMesh = m; var r = g.AddComponent<MeshRenderer>(); r.sharedMaterial = boden; r.shadowCastingMode = ShadowCastingMode.On;
            }
        }
        void BaueWasser()
        {
            var t = new Texture2D(Welt.N, Welt.N, TextureFormat.RFloat, false, true) { wrapMode = TextureWrapMode.Clamp, filterMode = FilterMode.Bilinear, name = "Hoehe" }; t.SetPixelData(w.hoehe, 0); t.Apply(false, true);
            wasser = new Material(Modelle.Shader_("Wasser")); wasser.SetTexture("_Hoehe", t); var seen = new Vector4[8]; for (int i = 0; i < w.seen.Length && i < 8; i++) seen[i] = new Vector4(w.seen[i].x, w.seen[i].z, w.seen[i].r, 0); Shader.SetGlobalVectorArray("_GHSeen", seen);
            // feines Gitter über der Karte, grober Rand bis zum Horizont
            var ach = new List<float>(); for (float x = -600; x <= 600; x += 5) ach.Add(x); float e = 20, p = 600; while (p < 4500) { p += e; e *= 1.5f; ach.Add(p); ach.Insert(0, -p); }
            int N = ach.Count; var v = new Vector3[N * N]; var idx = new int[(N - 1) * (N - 1) * 6]; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) v[j * N + i] = new Vector3(ach[i], 0, ach[j]); int q = 0; for (int j = 0; j < N - 1; j++) for (int i = 0; i < N - 1; i++) { int a = j * N + i; idx[q++] = a; idx[q++] = a + N; idx[q++] = a + 1; idx[q++] = a + 1; idx[q++] = a + N; idx[q++] = a + N + 1; }
            var m = new Mesh { name = "Wasser", indexFormat = IndexFormat.UInt32 }; m.SetVertices(v); m.SetIndices(idx, MeshTopology.Triangles, 0); m.RecalculateBounds(); var g = new GameObject("Wasser"); g.transform.SetParent(transform, false); g.AddComponent<MeshFilter>().sharedMesh = m; var r = g.AddComponent<MeshRenderer>(); r.sharedMaterial = wasser; r.shadowCastingMode = ShadowCastingMode.Off;
        }

        // ---------- Gras ----------
        const float GZ = 24; readonly Dictionary<Vector2Int, Mesh> grasZellen = new Dictionary<Vector2Int, Mesh>(); readonly List<Vector3> gv = new List<Vector3>(), gn = new List<Vector3>(); readonly List<Vector4> gu = new List<Vector4>(); readonly List<int> gt = new List<int>(); readonly List<Vector2Int> weg = new List<Vector2Int>();
        void ZeichneGras()
        {
            if (gras == null) { gras = new Material(Modelle.Shader_("Gras")); gras.SetTexture("_Maske", maske); }
            float weite = Guete == 0 ? 50 : Guete == 1 ? 75 : 100; gras.SetFloat("_Weite", weite); var c = kam.transform.position; if (c.y - w.H(c.x, c.z) > weite) return;
            int R = Mathf.CeilToInt(weite / GZ), cx = Mathf.FloorToInt(c.x / GZ), cz = Mathf.FloorToInt(c.z / GZ); int neu = 2; var rp = new RenderParams(gras) { shadowCastingMode = ShadowCastingMode.Off, receiveShadows = true };
            for (int ring = 0; ring <= R; ring++) for (int j = -ring; j <= ring; j++) for (int i = -ring; i <= ring; i++)
            {
                if (Mathf.Max(Mathf.Abs(i), Mathf.Abs(j)) != ring) continue; var k = new Vector2Int(cx + i, cz + j); if (!grasZellen.TryGetValue(k, out var m)) { if (neu-- <= 0) continue; grasZellen[k] = m = GrasZelle(k); }
                if (m == null) continue; rp.worldBounds = m.bounds; Graphics.RenderMesh(rp, m, 0, Matrix4x4.identity);
            }
            weg.Clear(); foreach (var k in grasZellen.Keys) if (Mathf.Abs(k.x - cx) > R + 2 || Mathf.Abs(k.y - cz) > R + 2) weg.Add(k); foreach (var k in weg) { if (grasZellen[k] != null) Destroy(grasZellen[k]); grasZellen.Remove(k); }
        }
        Mesh GrasZelle(Vector2Int k)
        {
            gv.Clear(); gn.Clear(); gu.Clear(); gt.Clear(); var z = new Wuerfel((uint)(k.x * 73856093 ^ k.y * 19349663 ^ 77)); int anz = Guete == 0 ? 450 : Guete == 1 ? 900 : 1500;
            for (int i = 0; i < anz; i++)
            {
                float x = (k.x + z.Wert()) * GZ, y = (k.y + z.Wert()) * GZ; if (Mathf.Abs(x) > 590 || Mathf.Abs(y) > 590) continue; float h = w.H(x, y); if (h < 2.1f || h > 31) continue; if (w.Steigung(x, y) > .42f) continue; float dichte = w.Rauschen(x * .07f, y * .07f); if (dichte < .22f && z.Wert() < .7f) continue;
                int halme = 3; for (int b = 0; b < halme; b++)
                {
                    float a = z.Von(0, 6.28f), r = z.Von(0, .22f), fx = x + Mathf.Cos(a) * r, fz = y + Mathf.Sin(a) * r, hh = z.Von(.32f, .72f) * (.65f + dichte * .7f), br = z.Von(.03f, .055f), d = z.Von(0, 6.28f), cs = Mathf.Cos(d), sn = Mathf.Sin(d), nx = z.Von(.1f, .4f) * hh, zu = z.Wert(); int o = gv.Count;
                    void P(float s, float t, float biege) { float py = hh * t; gv.Add(new Vector3(fx + cs * s * br - sn * biege * nx, h + py, fz + sn * s * br + cs * biege * nx)); gn.Add(new Vector3(-sn * .35f, py, cs * .35f)); gu.Add(new Vector4(zu, t, fx, fz)); }
                    P(-1, 0, 0); P(1, 0, 0); P(-.7f, .55f, .35f); P(.7f, .55f, .35f); P(0, 1, 1); gt.Add(o); gt.Add(o + 2); gt.Add(o + 1); gt.Add(o + 1); gt.Add(o + 2); gt.Add(o + 3); gt.Add(o + 2); gt.Add(o + 4); gt.Add(o + 3);
                }
            }
            if (gv.Count == 0) return null; var m = new Mesh { name = "Gras" }; if (gv.Count > 65000) m.indexFormat = IndexFormat.UInt32; m.SetVertices(gv); m.SetNormals(gn); m.SetUVs(0, gu); m.SetTriangles(gt, 0); m.RecalculateBounds(); var bb = m.bounds; bb.Expand(1.5f); m.bounds = bb; m.UploadMeshData(true); return m;
        }

        // ---------- Wald ----------
        sealed class Sorte { public List<Teil>[] stufen; public List<Matrix4x4>[] sicht; public float weite = 9999, nah = 85, mittel = 240; public bool schatten = true; }
        struct Pflanze { public Sorte s; public Matrix4x4 m; public V2 p; public Baum baum; public int stein; }
        readonly List<Sorte> sorten = new List<Sorte>(); List<Pflanze>[] felder; const int FN = 24; const float FG = 50; Vector3 letzteP; Quaternion letzteR; float letzteZeit; readonly Plane[] ebenen = new Plane[6]; readonly Matrix4x4[] stapel = new Matrix4x4[500]; Sorte[][] baumSorten;
        Sorte NeueSorte(string name, float h, float weite = 9999, bool fern = true)
        {
            var s = new Sorte { weite = weite, schatten = h > .8f }; var voll = Modelle.Natur(name, h); s.stufen = fern ? new[] { voll, Modelle.Fern(voll, .4f, .28f), Modelle.Fern(voll, .13f, .75f) } : new[] { voll }; s.sicht = new List<Matrix4x4>[s.stufen.Length]; for (int i = 0; i < s.sicht.Length; i++) s.sicht[i] = new List<Matrix4x4>(); sorten.Add(s); return s;
        }
        void Setze(Sorte s, V2 p, float h, float dreh, float gr, Baum b = null, int stein = -1)
        {
            int i = Mathf.Clamp((int)((p.x + 600) / FG), 0, FN - 1), j = Mathf.Clamp((int)((p.z + 600) / FG), 0, FN - 1); felder[j * FN + i].Add(new Pflanze { s = s, p = p, baum = b, stein = stein, m = Matrix4x4.TRS(new Vector3(p.x, h, p.z), Quaternion.Euler(0, dreh, 0), Vector3.one * gr) });
        }
        static readonly string[][] baumNamen = { new[] { "CommonTree_1", "CommonTree_2", "CommonTree_3", "CommonTree_4", "CommonTree_5" }, new[] { "Pine_1", "Pine_2", "Pine_3", "Pine_4" }, new[] { "TwistedTree_1", "TwistedTree_2" }, new[] { "DeadTree_1", "DeadTree_2" } };
        static readonly float[] baumHoehe = { 9.5f, 12, 12, 7.5f };
        void BaueWald()
        {
            felder = new List<Pflanze>[FN * FN]; for (int i = 0; i < felder.Length; i++) felder[i] = new List<Pflanze>(); baumSorten = new Sorte[4][];
            for (int a = 0; a < 4; a++) { baumSorten[a] = new Sorte[baumNamen[a].Length]; for (int f = 0; f < baumSorten[a].Length; f++) baumSorten[a][f] = NeueSorte(baumNamen[a][f], baumHoehe[a]); }
            foreach (var b in w.baeume) { var l = baumSorten[(int)b.art]; Setze(l[b.form % l.Length], b.p, b.h - .1f, b.dreh, b.groesse, b); }
        }
        public GameObject BaumObjekt(Baum b) { var n = baumNamen[(int)b.art]; var g = Modelle.NaturObjekt(null, n[b.form % n.Length], baumHoehe[(int)b.art] * b.groesse); g.transform.rotation = Quaternion.Euler(0, b.dreh, 0); return g; }
        public struct Stein { public V2 p; public float groesse; public int form; public bool weg; } public readonly List<Stein> steine = new List<Stein>();
        void BaueKleines()
        {
            var z = new Wuerfel(4711); var fels = new[] { NeueSorte("Rock_Medium_1", 1.5f, 420, false), NeueSorte("Rock_Medium_2", 1.5f, 420, false), NeueSorte("Rock_Medium_3", 1.5f, 420, false) }; foreach (var f in fels) { f.nah = 9999; }
            bool Frei(V2 p) { if (V2.Abstand(p, w.start) < 16) return false; foreach (var s in w.staedte) if (V2.Abstand(s.p, p) < 30 + s.stufe * 7) return false; foreach (var o in sim.orte) if (V2.Abstand(o.p, p) < 9) return false; return true; }
            for (int i = 0; i < 1500; i++) { var p = new V2(z.Von(-500, 500), z.Von(-500, 500)); float h = w.H(p); if (h < -1.5f) continue; float st = w.Steigung(p.x, p.z); if (z.Wert() > .2f + st * 1.3f + (h < 1.5f ? .3f : 0) || !Frei(p)) continue; float g = z.Von(.4f, 1.6f); steine.Add(new Stein { p = p, groesse = g, form = z.Ganz(3) }); Setze(fels[steine[steine.Count - 1].form], p, h - .15f * g, z.Von(0, 360), g, null, steine.Count - 1); }
            void Streu(string n, float h, float weite, int anzahl, float hmin, float hmax, float maxSteig, float wald)
            {
                var s = NeueSorte(n, h, weite, false); s.nah = 9999; for (int i = 0; i < anzahl; i++)
                {
                    var p = new V2(z.Von(-480, 480), z.Von(-480, 480)); float y = w.H(p); if (y < hmin || y > hmax || w.Steigung(p.x, p.z) > maxSteig || !Frei(p)) continue; if (w.Rauschen(p.x * .03f + 50, p.z * .03f) < wald) continue;
                    int k = z.Ganz(4); for (int q = 0; q <= k; q++) { var r = p + new V2(z.Von(-3, 3), z.Von(-3, 3)); Setze(s, r, w.H(r), z.Von(0, 360), z.Von(.65f, 1.3f)); }
                }
            }
            Streu("Bush_Common", 1.5f, 230, 1100, 2, 26, .5f, .35f); Streu("Bush_Common_Flowers", 1.3f, 230, 420, 2.4f, 18, .35f, .5f); Streu("Fern_1", .7f, 110, 1300, 2.2f, 28, .6f, .45f); Streu("Flower_3_Group", .7f, 100, 1100, 2.3f, 20, .35f, .5f); Streu("Flower_4_Group", .75f, 100, 800, 2.3f, 20, .35f, .55f);
            Streu("Clover_1", .35f, 70, 900, 2.2f, 20, .35f, .4f); Streu("Mushroom_Common", .3f, 60, 500, 2.5f, 26, .45f, .5f); Streu("Plant_1", .55f, 90, 1000, 1.4f, 24, .5f, .4f); Streu("Grass_Wispy_Tall", .95f, 100, 1100, 1.5f, 26, .45f, .3f);
        }
        public int SteinBei(V2 p, float r) { int b = -1; for (int i = 0; i < steine.Count; i++) { if (steine[i].weg) continue; float d = V2.Abstand(steine[i].p, p); if (d < r) { r = d; b = i; } } return b; }
        public void NimmStein(int i) { var s = steine[i]; s.weg = true; steine[i] = s; letzteZeit = -9; }
        public void WaldGeaendert() { letzteZeit = -9; }

        void Sammle()
        {
            foreach (var s in sorten) foreach (var l in s.sicht) l.Clear(); GeometryUtility.CalculateFrustumPlanes(kam, ebenen); var c = kam.transform.position; float g = Guete == 0 ? .55f : Guete == 1 ? .8f : 1;
            for (int j = 0; j < FN; j++) for (int i = 0; i < FN; i++)
            {
                var f = felder[j * FN + i]; if (f.Count == 0) continue; var m = new Vector3((i + .5f) * FG - 600, 25, (j + .5f) * FG - 600); var b = new Bounds(m, new Vector3(FG + 14, 90, FG + 14)); float fd = Mathf.Sqrt(b.SqrDistance(c)); if (fd > 75 && !GeometryUtility.TestPlanesAABB(ebenen, b)) continue;
                foreach (var p in f)
                {
                    if (p.baum != null && !p.baum.lebt) continue; if (p.stein >= 0 && steine[p.stein].weg) continue; float dx = p.p.x - c.x, dz = p.p.z - c.z, dy = p.m.m13 - c.y, d = Mathf.Sqrt(dx * dx + dy * dy + dz * dz) / g; if (d > p.s.weite) continue; int s = d < p.s.nah || p.s.sicht.Length == 1 ? 0 : d < p.s.mittel ? 1 : 2; p.s.sicht[s].Add(p.m);
                }
            }
        }
        void ZeichneWald()
        {
            var t = kam.transform; if (Time.unscaledTime - letzteZeit > .6f || (t.position - letzteP).sqrMagnitude > 1.5f || Quaternion.Angle(t.rotation, letzteR) > 1.2f) { Sammle(); letzteP = t.position; letzteR = t.rotation; letzteZeit = Time.unscaledTime; }
            var welt = new Bounds(Vector3.zero, Vector3.one * 2600);
            foreach (var s in sorten) for (int k = 0; k < s.sicht.Length; k++)
            {
                var l = s.sicht[k]; if (l.Count == 0) continue;
                foreach (var teil in s.stufen[k])
                {
                    var rp = new RenderParams(teil.mat) { worldBounds = welt, shadowCastingMode = s.schatten && k < 2 ? ShadowCastingMode.On : ShadowCastingMode.Off, receiveShadows = true };
                    for (int a = 0; a < l.Count; a += stapel.Length) { int n = Mathf.Min(stapel.Length, l.Count - a); for (int i = 0; i < n; i++) stapel[i] = l[a + i] * teil.lokal; Graphics.RenderMeshInstanced(rp, teil.mesh, teil.sub, stapel, n); }
                }
            }
        }
        void LateUpdate()
        {
            if (w == null) return; if (maskeNeu) { maskeNeu = false; maske.SetPixels32(maskePix); maske.Apply(true); }
            ZeichneWald(); ZeichneGras();
        }

        // ---------- Strahl gegen das Gelände ----------
        public bool Strahl(Ray r, out Vector3 treffer, float max = 2500)
        {
            float t = 0, vt = 0; treffer = default; if (r.origin.y > 95 && r.direction.y < 0) t = vt = (95 - r.origin.y) / r.direction.y;
            for (int i = 0; i < 700 && t < max; i++)
            {
                var p = r.GetPoint(t); float h = Mathf.Abs(p.x) < 599 && Mathf.Abs(p.z) < 599 ? Mathf.Max(0, w.H(p.x, p.z)) : 0;
                if (p.y < h) { for (int k = 0; k < 14; k++) { float m = (vt + t) / 2; p = r.GetPoint(m); h = Mathf.Abs(p.x) < 599 && Mathf.Abs(p.z) < 599 ? Mathf.Max(0, w.H(p.x, p.z)) : 0; if (p.y < h) t = m; else vt = m; } treffer = r.GetPoint(t); return true; }
                vt = t; t += Mathf.Clamp((p.y - h) * .45f, .4f, 30);
            }
            return false;
        }
    }
}
