using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;

namespace Goetterhand
{
    /// <summary>Ein Stück Modell, das per Instancing gezeichnet wird.</summary>
    public struct Teil { public Mesh mesh; public int sub; public Material mat; public Matrix4x4 lokal; }

    /// <summary>Lädt Modelle und Texturen aus Resources und gibt ihnen die Materialien des Spiels.</summary>
    public static class Modelle
    {
        static readonly Dictionary<string, Material> mats = new Dictionary<string, Material>();
        static readonly Dictionary<PrimitiveType, Mesh> formen = new Dictionary<PrimitiveType, Mesh>();
        static Dictionary<string, GameObject> bauTeile; static Material vorlage;
        public static Texture2D Tex(string pfad) => Resources.Load<Texture2D>(pfad);
        public static Shader Shader_(string name) { var s = Resources.Load<Shader>("Shader/" + name); if (s == null) s = Shader.Find("Goetterhand/" + name); return s; }
        static Color F(string hex) { ColorUtility.TryParseHtmlString(hex, out var c); return c; }

        public static Material Mat(string key, Texture2D tex, Color farbe, float glatt = .15f, float metall = 0, float ausschnitt = 0, float wind = 0, float laub = 0, bool beidseitig = false, float schnee = 1, Color glut = default)
        {
            if (mats.TryGetValue(key, out var m) && m != null) return m;
            if (vorlage == null) { vorlage = Resources.Load<Material>("Mats/Objekt"); if (vorlage == null) vorlage = new Material(Shader_("Objekt")); }
            m = new Material(vorlage) { name = key, enableInstancing = true };
            if (tex != null) m.SetTexture("_BaseMap", tex);
            m.SetColor("_BaseColor", farbe); m.SetFloat("_Glatt", glatt); m.SetFloat("_Metall", metall); m.SetFloat("_Cutoff", ausschnitt); m.SetFloat("_Wind", wind); m.SetFloat("_Laub", laub);
            m.SetFloat("_Cull", beidseitig ? 0 : 2); m.SetFloat("_Schneehalt", schnee); m.SetColor("_Glut", glut); return mats[key] = m;
        }
        public static Material Farbe(string hex, float glatt = .15f, float metall = 0, float schnee = .6f) => Mat("f" + hex + glatt + metall + schnee, null, F(hex), glatt, metall, schnee: schnee);
        public static Material Leuchtend(string hex, float staerke) => Mat("g" + hex + staerke, null, F(hex), .3f, 0, schnee: 0, glut: F(hex) * staerke);
        public static Material Durchsichtig(string key, Color c, Color glut)
        {
            if (mats.TryGetValue(key, out var m) && m != null) return m; m = Mat(key, null, c, .8f, 0, schnee: 0, beidseitig: true, glut: glut);
            m.SetFloat("_Src", 5); m.SetFloat("_Dst", 10); m.SetFloat("_ZW", 0); m.renderQueue = 3010; m.SetOverrideTag("RenderType", "Transparent"); m.SetShaderPassEnabled("ShadowCaster", false); m.SetShaderPassEnabled("DepthOnly", false); m.SetShaderPassEnabled("DepthNormals", false); return m;
        }
        public static Material Funke(string key, float art, float staerke, bool additiv)
        {
            key = "fu" + key; if (mats.TryGetValue(key, out var m) && m != null) return m;
            var v = Resources.Load<Material>("Mats/Funke"); m = v != null ? new Material(v) : new Material(Shader_("Funke")); m.SetFloat("_Art", art); m.SetFloat("_Staerke", staerke); m.SetFloat("_Dst", additiv ? 1 : 10); return mats[key] = m;
        }

        // ---------- Einfache Formen ----------
        public static Mesh Form(PrimitiveType t)
        {
            if (formen.TryGetValue(t, out var m) && m != null) return m; var g = GameObject.CreatePrimitive(t); m = g.GetComponent<MeshFilter>().sharedMesh; g.SetActive(false); Object.Destroy(g); return formen[t] = m;
        }
        public static GameObject Koerper(Transform eltern, PrimitiveType t, Material m, Vector3 pos, Vector3 groesse, Vector3 dreh = default, bool schatten = true)
        {
            var g = new GameObject(t.ToString()); g.transform.SetParent(eltern, false); g.transform.localPosition = pos; g.transform.localScale = groesse; g.transform.localEulerAngles = dreh;
            g.AddComponent<MeshFilter>().sharedMesh = Form(t); var r = g.AddComponent<MeshRenderer>(); r.sharedMaterial = m; r.shadowCastingMode = schatten ? ShadowCastingMode.On : ShadowCastingMode.Off; return g;
        }

        // ---------- Gebäude ----------
        public static Material BauMat() => Mat("bau", Tex("Gebaeude/hexagons_medieval"), Color.white, .12f, schnee: .9f);
        static void LadeBauten() { if (bauTeile != null) return; bauTeile = new Dictionary<string, GameObject>(); foreach (var g in Resources.LoadAll<GameObject>("Gebaeude")) bauTeile[g.name] = g; }
        public static string BauName(string modell, bool rot) { LadeBauten(); string n = modell + (rot ? "_red" : "_blue"); return bauTeile.ContainsKey(n) ? n : modell; }
        /// <summary>Setzt ein Modell samt beweglicher Teile unter einen Halter; Ursprung unten in der Mitte, Maßstab 1.</summary>
        public static GameObject BauModell(Transform eltern, string name, Material m, Dictionary<string, Transform> teile = null)
        {
            LadeBauten(); var h = new GameObject(name); h.transform.SetParent(eltern, false);
            if (!bauTeile.ContainsKey(name)) { Koerper(h.transform, PrimitiveType.Cube, m, new Vector3(0, .4f, 0), Vector3.one * .8f); return h; }
            foreach (var kv in bauTeile)
            {
                if (kv.Key != name && !kv.Key.StartsWith(name + "__")) continue; var g = Object.Instantiate(kv.Value, h.transform, false); g.name = kv.Key;
                foreach (var r in g.GetComponentsInChildren<MeshRenderer>()) { var a = new Material[Mathf.Max(1, r.sharedMaterials.Length)]; for (int i = 0; i < a.Length; i++) a[i] = m; r.sharedMaterials = a; }
                if (kv.Key == name || teile == null) continue;
                // bewegliche Teile drehen sich um ihre Mitte
                var b = Grenzen(g); var achse = new GameObject(kv.Key.Substring(name.Length + 2)).transform; achse.SetParent(h.transform, false); achse.position = b.center; g.transform.SetParent(achse, true); teile[achse.name] = achse;
            }
            return h;
        }
        public static Bounds Grenzen(GameObject g)
        {
            var rs = g.GetComponentsInChildren<Renderer>(); if (rs.Length == 0) return new Bounds(g.transform.position, Vector3.one); var b = rs[0].bounds; for (int i = 1; i < rs.Length; i++) b.Encapsulate(rs[i].bounds); return b;
        }
        /// <summary>Skaliert den Halter so, dass die Grundfläche passt.</summary>
        public static float Einpassen(GameObject g, float breite, float maxHoehe = 99)
        {
            var b = Grenzen(g); float s = breite / Mathf.Max(.001f, Mathf.Max(b.size.x, b.size.z)); if (b.size.y * s > maxHoehe) s = maxHoehe / b.size.y; g.transform.localScale = Vector3.one * s; return b.size.y * s;
        }
        public static GameObject Requisite(Transform eltern, string name, Vector3 pos, float groesse, float dreh = 0)
        {
            var g = BauModell(eltern, name, BauMat()); Einpassen(g, groesse); g.transform.localPosition = pos; g.transform.localEulerAngles = new Vector3(0, dreh, 0); return g;
        }

        // ---------- Natur ----------
        static Material NaturMat(string name)
        {
            switch (name)
            {
                case "Bark_NormalTree": return Mat(name, Tex("NaturTex/Bark_NormalTree"), F("#D8CCBE"), .1f, wind: .25f, schnee: .5f);
                case "Bark_TwistedTree": return Mat(name, Tex("NaturTex/Bark_TwistedTree"), F("#DDD2C4"), .1f, wind: .2f, schnee: .5f);
                case "Bark_DeadTree": return Mat(name, Tex("NaturTex/Bark_DeadTree"), F("#D0C8BE"), .1f, wind: .1f, schnee: .6f);
                case "Leaves_NormalTree": return Mat(name, Tex("NaturTex/Leaves_NormalTree_C"), F("#DDEBC0"), .18f, 0, .42f, .55f, 1, true, .8f);
                case "Leaves_TwistedTree": return Mat(name, Tex("NaturTex/Leaves_TwistedTree_C"), F("#D5E8B4"), .18f, 0, .42f, .5f, 1, true, .8f);
                case "Leaves_Pine": return Mat(name, Tex("NaturTex/Leaf_Pine_C"), F("#C4DDBC"), .15f, 0, .4f, .35f, 2, true);
                case "Leaves": return Mat(name, Tex("NaturTex/Leaves"), F("#D0E0A8"), .18f, 0, .4f, .6f, 3, true, .8f);
                case "Flowers": return Mat(name, Tex("NaturTex/Flowers"), Color.white, .15f, 0, .4f, .6f, 0, true, .5f);
                case "Mushrooms": return Mat(name, Tex("NaturTex/Mushrooms"), Color.white, .3f);
                case "Rocks": return Mat(name, Tex("NaturTex/Rocks_Diffuse"), new Color(2.6f, 2.5f, 2.35f), .15f);
                case "Grass": return Mat(name, Tex("NaturTex/Grass"), F("#D0E0A8"), .15f, 0, 0, .7f, 3, true);
                default: return Mat("nx" + name, null, F("#6E5B45"));
            }
        }
        static string MatName(Material m) => m == null ? "" : m.name.Replace(" (Instance)", "").Trim();
        /// <summary>Zerlegt ein Naturmodell in Teile und skaliert es auf die gewünschte Höhe.</summary>
        public static List<Teil> Natur(string name, float hoehe)
        {
            var l = new List<Teil>(); var g = Resources.Load<GameObject>("Natur/" + name); if (g == null) { Debug.LogWarning("Modell fehlt: " + name); return l; }
            float lo = float.MaxValue, hi = float.MinValue;
            foreach (var f in g.GetComponentsInChildren<MeshFilter>(true))
            {
                var mesh = f.sharedMesh; if (mesh == null) continue; var mx = f.transform.localToWorldMatrix; var b = mesh.bounds;
                for (int i = 0; i < 8; i++) { var p = mx.MultiplyPoint3x4(b.center + Vector3.Scale(b.extents, new Vector3((i & 1) * 2 - 1, (i >> 1 & 1) * 2 - 1, (i >> 2 & 1) * 2 - 1))); lo = Mathf.Min(lo, p.y); hi = Mathf.Max(hi, p.y); }
                var r = f.GetComponent<MeshRenderer>(); var ms = r != null ? r.sharedMaterials : new Material[0];
                for (int s = 0; s < mesh.subMeshCount; s++) { string mn = s < ms.Length ? MatName(ms[s]) : ""; if (name.StartsWith("Bush") && mn == "Leaves_TwistedTree") mn = "Leaves_NormalTree"; l.Add(new Teil { mesh = mesh, sub = s, mat = NaturMat(mn), lokal = mx }); }
            }
            float k = hoehe / Mathf.Max(.0001f, hi - Mathf.Max(lo, -.3f * (hi - lo))); var sk = Matrix4x4.Scale(Vector3.one * k); for (int i = 0; i < l.Count; i++) { var t = l[i]; t.lokal = sk * t.lokal; l[i] = t; }
            return l;
        }
        /// <summary>Vereinfachte Fassung für die Ferne: Blattkarten ausdünnen und vergrößern, Stämme vergröbern.</summary>
        public static List<Teil> Fern(List<Teil> voll, float anteil, float raster)
        {
            var l = new List<Teil>();
            foreach (var t in voll)
            {
                if (!t.mesh.isReadable) { l.Add(t); continue; }
                bool blatt = t.mat.GetFloat("_Cutoff") > 0; var v = t.mesh.vertices; var n = t.mesh.normals; var uv = t.mesh.uv; var tr = t.mesh.GetTriangles(t.sub); var nv = new List<Vector3>(); var nn = new List<Vector3>(); var nu = new List<Vector2>(); var nt = new List<int>();
                bool hatN = n.Length == v.Length, hatU = uv.Length == v.Length;
                if (blatt)
                {
                    var eltern = new int[v.Length]; for (int i = 0; i < eltern.Length; i++) eltern[i] = i; int W(int a) { while (eltern[a] != a) a = eltern[a] = eltern[eltern[a]]; return a; }
                    for (int i = 0; i < tr.Length; i += 3) { eltern[W(tr[i])] = W(tr[i + 1]); eltern[W(tr[i + 1])] = W(tr[i + 2]); }
                    var karten = new Dictionary<int, List<int>>(); for (int i = 0; i < tr.Length; i += 3) { int w = W(tr[i]); if (!karten.TryGetValue(w, out var k)) karten[w] = k = new List<int>(); k.Add(i); }
                    float gr = 1 / Mathf.Sqrt(anteil) * .92f; float zaehler = 1;
                    foreach (var k in karten.Values)
                    {
                        zaehler += anteil; if (zaehler < 1) continue; zaehler -= 1; var mitte = Vector3.zero; foreach (int i in k) mitte += v[tr[i]] + v[tr[i + 1]] + v[tr[i + 2]]; mitte /= k.Count * 3; var alt = new Dictionary<int, int>();
                        foreach (int i in k) for (int j = 0; j < 3; j++) { int a = tr[i + j]; if (!alt.TryGetValue(a, out int z)) { alt[a] = z = nv.Count; nv.Add(mitte + (v[a] - mitte) * gr); nn.Add(hatN ? n[a] : Vector3.up); nu.Add(hatU ? uv[a] : Vector2.zero); } nt.Add(z); }
                    }
                }
                else
                {
                    float z = raster / Mathf.Max(1e-6f, t.lokal.lossyScale.magnitude / 1.732f); var zelle = new Dictionary<Vector3Int, int>();
                    int Z(int a) { var q = v[a] / z; var c = new Vector3Int(Mathf.RoundToInt(q.x), Mathf.RoundToInt(q.y), Mathf.RoundToInt(q.z)); if (!zelle.TryGetValue(c, out int i)) { zelle[c] = i = nv.Count; nv.Add(v[a]); nn.Add(hatN ? n[a] : Vector3.up); nu.Add(hatU ? uv[a] : Vector2.zero); } return i; }
                    for (int i = 0; i < tr.Length; i += 3) { int a = Z(tr[i]), b = Z(tr[i + 1]), c = Z(tr[i + 2]); if (a != b && b != c && a != c) { nt.Add(a); nt.Add(b); nt.Add(c); } }
                }
                if (nt.Count == 0) continue; var m = new Mesh { name = t.mesh.name + "_fern" }; if (nv.Count > 65000) m.indexFormat = IndexFormat.UInt32; m.SetVertices(nv); m.SetNormals(nn); m.SetUVs(0, nu); m.SetTriangles(nt, 0); m.RecalculateBounds(); m.UploadMeshData(true);
                l.Add(new Teil { mesh = m, sub = 0, mat = t.mat, lokal = t.lokal });
            }
            return l;
        }
        /// <summary>Ein einzelnes Naturmodell als GameObject.</summary>
        public static GameObject NaturObjekt(Transform eltern, string name, float hoehe)
        {
            var h = new GameObject(name); h.transform.SetParent(eltern, false);
            var l = Natur(name, hoehe);
            foreach (var t in l)
            {
                if (t.sub > 0) continue; var ms = new List<Material>(); foreach (var u in l) if (u.mesh == t.mesh) ms.Add(u.mat);
                var g = new GameObject("Teil"); g.transform.SetParent(h.transform, false); g.transform.localPosition = t.lokal.GetColumn(3); g.transform.localRotation = t.lokal.rotation; g.transform.localScale = t.lokal.lossyScale;
                g.AddComponent<MeshFilter>().sharedMesh = t.mesh; g.AddComponent<MeshRenderer>().sharedMaterials = ms.ToArray();
            }
            return h;
        }

        // ---------- Figuren und Tiere ----------
        static readonly string[] haut = { "#E0AC86", "#C98F68", "#A87048", "#8A5636" }, haar = { "#2A1C14", "#4A2F1C", "#7A5230", "#1A1614", "#8F8478" }, stoff = { "#EDE6D6", "#D9CDB0", "#8FB3C9", "#C98A4B", "#B7C29A", "#E3D3C0", "#A9604A" }, hose = { "#8A7355", "#6B5B48", "#A08C68", "#77806A" };
        static Material FigurMat(string slot, string modell, int a)
        {
            bool feind = modell.StartsWith("Viking") || modell == "Knight_Golden_Male"; string T(string[] l, int teiler) => l[a / teiler % l.Length];
            switch (slot)
            {
                case "Skin": return Farbe(feind ? haut[2 + a % 2] : T(haut, 1), .3f, schnee: 0);
                case "Face": return Farbe("#1E1612", .5f, schnee: 0);
                case "Hair": return Farbe(feind ? "#1A1412" : T(haar, 3), .25f, schnee: .3f);
                case "Clothes": case "Shirt": return Farbe(T(stoff, 5), .1f, schnee: .3f);
                case "Band": case "Belt": return Farbe("#7A4A2C", .25f, schnee: .2f);
                case "Pants": return Farbe(feind ? "#7A3B22" : T(hose, 7), .1f, schnee: .2f);
                case "Main": return Farbe(a % 2 == 0 ? "#2E7D6B" : "#A8392B", .15f, schnee: .3f);
                case "Light": return Farbe("#E2B04A", .4f, .5f, .2f);
                case "Helmet": return Farbe("#D9A33A", .6f, .8f, .2f);
                case "Horns": return Farbe("#3FA37C", .3f, schnee: .2f);
                case "Armor": return modell == "Knight_Golden_Male" ? Farbe("#C98A34", .45f, .35f, .2f) : Farbe("#B98D4E", .62f, .85f, .2f);
                case "Armor_Dark": return modell == "Knight_Golden_Male" ? Farbe("#4A2A18", .3f, .1f, .2f) : Farbe("#2F5F9A", .25f, schnee: .2f);
                case "Detail": return Farbe(modell == "Knight_Golden_Male" ? "#2A1A12" : "#E6C77A", .5f, .6f, .2f);
                case "Red": return Farbe(modell == "Knight_Golden_Male" ? "#2E9C78" : "#B3262E", .15f, schnee: .2f);
                case "White": return Farbe("#ECE7DC"); case "Black": return Farbe("#2B2725"); case "Pink": return Farbe("#D99088");
                case "Wings": return Farbe("#5A4130", schnee: 0); case "Head": return Farbe("#EEEAE0", schnee: 0); case "Beak": return Farbe("#E0A030", schnee: 0); case "Claws": return Farbe("#D8A838", schnee: 0);
                case "Wolf": return Farbe("#8C8F96", .2f, schnee: .5f);
                case "Material.003": return modell == "Pig" ? Farbe("#D98F88") : Farbe("#6B4226", .3f); case "Material.006": return Farbe("#2A1A12", .3f); case "Material": return Farbe("#4A3A34");
            }
            if (slot.EndsWith("_Texture")) return Mat("t" + slot, Tex("Figuren/" + (slot == "Bow_Texture" ? "Ranger_Bow_Texture" : slot)), Color.white, .25f, .1f, schnee: .3f);
            return Farbe("#9A8468");
        }
        /// <summary>Erzeugt eine Figur mit Skelett. Der Halter steht auf dem Boden, Blick nach +Z, Höhe wie angegeben.</summary>
        public static GameObject Figur(string ordner, string name, float hoehe, int aussehen, out Animation anim, Material alles = null, float drehung = 0)
        {
            var h = new GameObject(name); var v = Resources.Load<GameObject>(ordner + "/" + name); anim = null;
            if (v == null) { Debug.LogWarning("Figur fehlt: " + name); Koerper(h.transform, PrimitiveType.Capsule, Farbe("#C9A27E"), new Vector3(0, hoehe / 2, 0), new Vector3(hoehe * .35f, hoehe * .5f, hoehe * .35f)); return h; }
            var mitte = new GameObject("Modell").transform; mitte.SetParent(h.transform, false); var g = Object.Instantiate(v, mitte, false); g.name = name; anim = g.GetComponentInChildren<Animation>();
            foreach (var r in g.GetComponentsInChildren<Renderer>())
            {
                var ms = r.sharedMaterials; for (int i = 0; i < ms.Length; i++) ms[i] = alles != null ? alles : FigurMat(MatName(ms[i]), name, aussehen); r.sharedMaterials = ms; r.shadowCastingMode = ShadowCastingMode.On;
                if (r is SkinnedMeshRenderer s) { s.updateWhenOffscreen = false; s.skinnedMotionVectors = false; s.quality = SkinQuality.Bone2; }
            }
            var b = Grenzen(g); float k = hoehe / Mathf.Max(.0001f, b.size.y); mitte.localScale = Vector3.one * k; mitte.localPosition = new Vector3(0, -Mathf.Min(0, b.min.y) * k, 0); mitte.localEulerAngles = new Vector3(0, drehung, 0);
            if (anim != null) { anim.playAutomatically = false; anim.cullingType = AnimationCullingType.BasedOnRenderers; anim.Stop(); }
            return h;
        }
        /// <summary>Sucht eine Bewegung, deren Name auf einen der Wünsche endet (in dieser Reihenfolge).</summary>
        public static string Clip(Animation a, params string[] wuensche)
        {
            if (a == null) return null; foreach (var w in wuensche) foreach (AnimationState s in a) { string n = s.name; int i = n.LastIndexOf('|'); if (i >= 0) n = n.Substring(i + 1); if (n == w) return s.name; }
            return null;
        }
        public static Transform Knochen(Transform t, string name) { foreach (var k in t.GetComponentsInChildren<Transform>()) if (k.name == name) return k; return null; }
    }
}
