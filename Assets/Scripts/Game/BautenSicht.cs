using System.Collections.Generic;
using UnityEngine;

namespace Goetterhand
{
    /// <summary>Zeigt Gebäude, Ressourcenorte und das Lagerfeuer.</summary>
    public sealed class BautenSicht : MonoBehaviour
    {
        sealed class Sicht { public Bau b; public GameObject g, geruest; public Transform modell; public float hoehe, grund; public int team; public bool fertig; public Material bau; public Light licht; public readonly Dictionary<string, Transform> teile = new Dictionary<string, Transform>(); }
        sealed class OrtSicht { public Ort o; public GameObject g, fahne, posten; public int team = -9, stufe = 1; public readonly List<(Transform t, Animation a, float w)> tiere = new List<(Transform, Animation, float)>(); public Transform quelle; }
        Spiel sp; readonly Dictionary<Bau, Sicht> da = new Dictionary<Bau, Sicht>(); readonly List<OrtSicht> orte = new List<OrtSicht>(); readonly List<Bau> weg = new List<Bau>(); readonly List<(GameObject g, float t, float h)> truemmer = new List<(GameObject, float, float)>(); Light feuer; Vector3 feuerP; readonly List<(Light l, float d)> nah = new List<(Light, float)>(); float lichtTakt;

        public void Baue(Spiel s)
        {
            sp = s; feuerP = s.Boden(s.sim.welt.start.x, s.sim.welt.start.z); var g = new GameObject("Lagerfeuer"); g.transform.SetParent(transform, false); g.transform.position = feuerP;
            for (int i = 0; i < 9; i++) { float a = i * .698f; Modelle.Koerper(g.transform, PrimitiveType.Sphere, Modelle.Farbe("#8B857B"), new Vector3(Mathf.Cos(a) * 1.15f, .12f, Mathf.Sin(a) * 1.15f), new Vector3(.5f, .36f, .44f), new Vector3(0, i * 40, 0)); } for (int i = 0; i < 5; i++) Modelle.Koerper(g.transform, PrimitiveType.Cylinder, Modelle.Farbe("#4A3322"), new Vector3(0, .32f, 0), new Vector3(.18f, .75f, .18f), new Vector3(62, i * 72, 0));
            for (int i = 0; i < 4; i++) { float a = i * 1.57f + .5f; var q = new V2(s.sim.welt.start.x + Mathf.Cos(a) * 3.6f, s.sim.welt.start.z + Mathf.Sin(a) * 3.6f); var b = Modelle.Koerper(transform, PrimitiveType.Cylinder, Modelle.Farbe("#6B4B30"), s.Boden(q.x, q.z) + Vector3.up * .28f, new Vector3(.5f, 1, .5f), new Vector3(90, -a * 57.3f, 0)); }
            Modelle.Requisite(transform, "crate_A_big", s.Boden(s.sim.welt.start.x - 5, s.sim.welt.start.z + 4), 1.3f, 20); Modelle.Requisite(transform, "barrel", s.Boden(s.sim.welt.start.x - 6.4f, s.sim.welt.start.z + 2.6f), 1.1f); Modelle.Requisite(transform, "sack", s.Boden(s.sim.welt.start.x - 4.4f, s.sim.welt.start.z + 5.6f), 1); Modelle.Requisite(transform, "wheelbarrow", s.Boden(s.sim.welt.start.x + 5.5f, s.sim.welt.start.z - 4), 2, 140);
            feuer = Licht(g.transform, new Vector3(0, 1.6f, 0), 22, 9); foreach (var o in s.sim.orte) BaueOrt(o);
        }
        static Light Licht(Transform e, Vector3 p, float reich, float st) { var g = new GameObject("Licht"); g.transform.SetParent(e, false); g.transform.localPosition = p; var l = g.AddComponent<Light>(); l.type = LightType.Point; l.color = new Color(1, .68f, .36f); l.range = reich; l.intensity = st; l.shadows = LightShadows.None; return l; }

        /// <summary>Baut das Modell eines Gebäudes, auch für die Vorschau beim Platzieren.</summary>
        public static GameObject Modell(BauArt a, bool rot, Material m, out float hoehe, Dictionary<string, Transform> teile = null)
        {
            var h = new GameObject(a.name); GameObject g;
            if (a.modell == "lager" || a.modell == "schrein")
            {
                g = new GameObject("Modell"); g.transform.SetParent(h.transform, false); void T(string n, float x, float z, float s, float d = 0, float y = 0) { var t = Modelle.BauModell(g.transform, n, m); t.transform.localPosition = new Vector3(x, y, z); t.transform.localScale = Vector3.one * s; t.transform.localEulerAngles = new Vector3(0, d, 0); }
                if (a.modell == "lager") { T("tent", 0, 0, 2); T("crate_A_big", -.25f, .1f, 1); T("barrel", .1f, .3f, 1); T("barrel", .3f, .15f, 1); T("sack", .1f, -.2f, 1.5f); T("resource_lumber", -.75f, .1f, 1, 90); T("resource_stone", .8f, 0, .9f); }
                else { T("wall_straight", 0, 0, .35f); string f = rot ? "flag_red" : "flag_blue"; T(f, -.28f, 0, 2); T(f, .28f, 0, 2); T("resource_stone", 0, 0, .8f, 0, .36f); T("barrel", -.2f, .3f, .7f); T("barrel", .2f, .3f, .7f); }
            }
            else g = Modelle.BauModell(h.transform, Modelle.BauName(a.modell, rot), m, teile);
            hoehe = Modelle.Einpassen(g, a.groesse, a.groesse * 1.9f); return h;
        }
        Sicht Neu(Bau b)
        {
            bool rot = b.team == 1; var s = new Sicht { b = b, team = b.team, fertig = b.Fertig }; var m = Modelle.BauMat(); if (!b.Fertig) { m = s.bau = new Material(m); m.SetFloat("_Bau", 0); } s.g = Modell(b.art, rot, m, out s.hoehe, s.teile); if (s.bau != null) s.bau.SetFloat("_BauHoehe", s.hoehe); s.modell = s.g.transform.GetChild(0);
            float tief = 99; for (int i = 0; i < 8; i++) tief = Mathf.Min(tief, sp.sim.welt.H(b.p + new V2(Mathf.Cos(i * .785f), Mathf.Sin(i * .785f)) * (b.art.radius * .6f))); float mitte = sp.sim.welt.H(b.p); s.grund = Mathf.Lerp(mitte, tief, .55f);
            s.g.transform.SetParent(transform, false); s.g.transform.SetPositionAndRotation(new Vector3(b.p.x, s.grund, b.p.z), Quaternion.Euler(0, b.dreh, 0));
            if (b.art.id != "farm" && b.art.id != "mauer" && b.art.id != "tor") { float r = b.art.groesse * .36f; var so = Modelle.Koerper(s.g.transform, PrimitiveType.Cylinder, Modelle.Farbe("#8C8375"), new Vector3(0, -.95f, 0), new Vector3(r * 2.5f, 1, r * 2.5f)); so.name = "Sockel"; }
            if (!b.Fertig) { s.geruest = Modelle.BauModell(s.g.transform, "building_scaffolding", Modelle.BauMat()); Modelle.Einpassen(s.geruest, b.art.groesse * 1.08f, s.hoehe * 1.1f + 1); }
            if (b.art.wohnen > 0 || b.art.id == "tempel" || b.art.id == "schmiede" || b.art.id == "pyramide" || b.art.id == "kaserne") { s.licht = Licht(s.g.transform, new Vector3(0, 2.2f, b.art.groesse * .55f), 15, 5); s.licht.enabled = false; }
            sp.boden.Fleck(b.p, b.art.radius * (b.art.id == "farm" ? 1.05f : .95f), 1, .85f); if (b.team == 0 && b.stadt == null && b.art.id != "mauer" && b.art.id != "tor") sp.boden.Weg(sp.sim.welt.start, b.p); sp.boden.WaldGeaendert(); return s;
        }
        void BaueOrt(Ort o)
        {
            var s = new OrtSicht { o = o, g = new GameObject(Daten.OrtName[(int)o.art]) }; s.g.transform.SetParent(transform, false); s.g.transform.position = sp.Boden(o.p.x, o.p.z); var z = new Wuerfel((uint)(o.id * 977 + 5)); Vector3 Auf(float a, float r, float y = 0) { float x = o.p.x + Mathf.Cos(a) * r, q = o.p.z + Mathf.Sin(a) * r; return new Vector3(x, sp.sim.welt.H(x, q) + y, q); }
            switch (o.art)
            {
                case OrtArt.Erzader: for (int i = 0; i < 6; i++) { var f = Modelle.NaturObjekt(s.g.transform, "Rock_Medium_" + (1 + i % 3), z.Von(1.6f, 3.2f)); f.transform.SetPositionAndRotation(Auf(i * 1.05f, z.Von(2.2f, 4.5f), -.2f), Quaternion.Euler(0, z.Von(0, 360), 0)); for (int k = 0; k < 3; k++) Modelle.Koerper(s.g.transform, PrimitiveType.Cube, Modelle.Farbe(k == 0 ? "#E0A040" : "#C46A3A", .7f, .9f, .1f), s.g.transform.InverseTransformPoint(f.transform.position + new Vector3(z.Von(-.8f, .8f), z.Von(.5f, 1.5f), z.Von(-.8f, .8f))), Vector3.one * z.Von(.25f, .5f), new Vector3(z.Von(0, 90), z.Von(0, 90), 0)); } break;
                case OrtArt.UralterHain: for (int i = 0; i < 4; i++) { var t = Modelle.NaturObjekt(s.g.transform, "TwistedTree_" + (1 + i % 2), z.Von(15, 21)); t.transform.SetPositionAndRotation(Auf(i * 1.57f + .4f, 6.5f, -.2f), Quaternion.Euler(0, z.Von(0, 360), 0)); } break;
                case OrtArt.Wildgrund:
                    string[] tn = { "Sheep", "Cow", "Pig" }; float[] th = { 1.15f, 1.7f, 1.05f }; for (int i = 0; i < 5; i++) { int k = (o.id + i) % 3; var t = Modelle.Figur("Tiere", tn[k], th[k], 0, out var an); t.transform.SetParent(s.g.transform, false); t.transform.SetPositionAndRotation(Auf(i * 1.25f, 3.5f + i % 2 * 1.5f), Quaternion.Euler(0, z.Von(0, 360), 0)); var c = Modelle.Clip(an, "Idle"); if (c != null) { an[c].wrapMode = WrapMode.Loop; an[c].time = z.Wert(); an.Play(c); } s.tiere.Add((t.transform, an, i * 1.25f)); }
                    for (int i = 0; i < 12; i++) { float a = i * .5236f; if (i == 3 || i == 4) continue; var f = Modelle.BauModell(s.g.transform, "fence_wood_straight", Modelle.BauMat()); var b = Modelle.Grenzen(f); foreach (Transform t in f.transform) t.localPosition -= new Vector3(b.center.x - f.transform.position.x, 0, b.center.z - f.transform.position.z); f.transform.localScale = Vector3.one * 3.4f; f.transform.SetPositionAndRotation(Auf(a, 7.6f), Quaternion.Euler(0, -a * 57.3f, 0)); } break;
                default: for (int i = 0; i < 9; i++) { var f = Modelle.NaturObjekt(s.g.transform, "Rock_Medium_" + (1 + i % 3), z.Von(.9f, 1.6f)); f.transform.SetPositionAndRotation(Auf(i * .698f, 3, -.2f), Quaternion.Euler(0, z.Von(0, 360), 0)); } s.quelle = Modelle.Koerper(s.g.transform, PrimitiveType.Cylinder, Modelle.Mat("quelle", null, new Color(.25f, .65f, .8f), .92f, schnee: 0, glut: new Color(.1f, .5f, .7f)), new Vector3(0, .15f, 0), new Vector3(5.4f, .08f, 5.4f), default, false).transform; break;
            }
            orte.Add(s);
        }

        public void Zeige(float dt)
        {
            var sim = sp.sim; var cam = sp.kam.transform.position;
            foreach (var b in sim.bauten)
            {
                if (!da.TryGetValue(b, out var s)) da[b] = s = Neu(b); if (s.team != b.team || s.fertig != b.Fertig) { if (b.Fertig && !s.fertig) { sp.effekte.Staub(sp.Boden(b.p.x, b.p.z), 16, b.art.radius * .7f, 2); sp.effekte.Glut(sp.Boden(b.p.x, b.p.z) + Vector3.up * 2, 30, new Color(1, .85f, .45f, 1), b.art.radius * .6f, 4, .35f, 1.3f); } Destroy(s.g); if (s.bau != null) Destroy(s.bau); da[b] = s = Neu(b); }
                if (!b.Fertig) s.bau.SetFloat("_Bau", Mathf.Max(.03f, b.fortschritt)); float d2 = (s.g.transform.position - cam).sqrMagnitude; if (d2 > 420 * 420) continue;
                if (s.teile.TryGetValue("fan", out var f)) f.Rotate(0, 0, (18 + 55 * sp.himmel.wind) * dt, Space.Self); if (s.teile.TryGetValue("wheel", out f)) f.Rotate(0, 0, -28 * dt, Space.Self); if (s.teile.TryGetValue("saw", out f) && b.Fertig) f.Rotate(140 * dt, 0, 0, Space.Self);
                if (b.art.id == "farm" && b.Fertig) { float j = sim.jahr * 4; float w = j < 1 ? .25f + .5f * j : j < 2 ? .75f + .35f * (j - 1) : j < 3 ? 1.1f - .6f * (j - 2) : .15f; var k = s.modell.localScale; s.modell.localScale = new Vector3(k.x, k.x * w * 1.5f, k.z); }
                if (b.feuer > 0) { sp.effekte.Flamme(s.g.transform.position + new Vector3(Mathf.Sin(b.id) * b.art.radius * .3f, s.hoehe * .55f, 0), b.art.radius * .3f, 1); sp.effekte.Flamme(s.g.transform.position + new Vector3(0, s.hoehe * .35f, Mathf.Cos(b.id) * b.art.radius * .3f), b.art.radius * .25f, 1); }
                else if (b.Fertig && d2 < 200 * 200 && (b.art.wohnen > 0 || b.art.id == "schmiede" || b.art.id == "taverne") && b.art.id != "zelt" && Random.value < dt * 1.1f) sp.effekte.Rauch(s.g.transform.position + new Vector3(b.art.radius * .15f, s.hoehe * .92f, 0), 1, new Color(.55f, .55f, .56f, .28f), .15f, 1.4f, .9f, 4);
            }
            weg.Clear(); foreach (var kv in da) if (!kv.Key.steht || !sim.bauten.Contains(kv.Key)) weg.Add(kv.Key);
            foreach (var b in weg) { var s = da[b]; da.Remove(b); var p = s.g.transform.position; sp.effekte.Staub(p, 40, b.art.radius, 3.5f); sp.effekte.Rauch(p, 10, new Color(.3f, .27f, .24f, .5f), b.art.radius, 3, 4, 4); sp.ton.Spiele("knall", p, .7f); sp.kamera.Ruettle(.5f, p); truemmer.Add((s.g, 0, s.hoehe)); if (b.art.groesse > 6.5f) { var r = Modelle.Requisite(transform, "building_destroyed", new Vector3(p.x, sim.welt.H(b.p) - .1f, p.z), b.art.groesse * .8f, b.dreh); truemmer.Add((r, -26, 3)); } }
            for (int i = truemmer.Count - 1; i >= 0; i--) { var (g, t, h) = truemmer[i]; t += dt; if (t > 0) { g.transform.position += Vector3.down * (h * dt * .7f); g.transform.Rotate(5 * dt, 0, 4 * dt); } if (t > 1.7f) { Destroy(g); truemmer.RemoveAt(i); } else truemmer[i] = (g, t, h); }
            Lichter(cam, dt); ZeigeOrte(dt, cam);
        }
        void Lichter(Vector3 cam, float dt)
        {
            var sim = sp.sim; float n = sim.Nacht; sp.effekte.Flamme(feuerP + Vector3.up * .5f, .55f, 1.1f); feuer.intensity = (4 + 26 * n) * (.85f + .15f * Mathf.PerlinNoise(Time.time * 7, 0)); lichtTakt -= dt; if (lichtTakt > 0) return; lichtTakt = .4f;
            nah.Clear(); foreach (var s in da.Values) if (s.licht != null) { s.licht.enabled = false; if (n > .35f && s.b.Fertig) nah.Add((s.licht, (s.g.transform.position - cam).sqrMagnitude)); } nah.Sort((a, b) => a.d.CompareTo(b.d)); int max = Landschaft.Guete == 0 ? 5 : 16; for (int i = 0; i < nah.Count && i < max; i++) { nah[i].l.enabled = nah[i].d < 190 * 190; nah[i].l.intensity = 14 * n; }
        }
        void ZeigeOrte(float dt, Vector3 cam)
        {
            foreach (var s in orte)
            {
                var o = s.o; bool an = (s.g.transform.position - cam).sqrMagnitude < 420 * 420; if (s.g.activeSelf != an) s.g.SetActive(an); if (!an) continue;
                if (s.team != o.team) { s.team = o.team; if (s.fahne != null) Destroy(s.fahne); s.fahne = null; if (o.team >= 0) { s.fahne = new GameObject("Fahne"); s.fahne.transform.SetParent(s.g.transform, false); Modelle.Koerper(s.fahne.transform, PrimitiveType.Cylinder, Modelle.Farbe("#5A4028"), new Vector3(0, 3, 0), new Vector3(.16f, 3, .16f)); var b = Modelle.Requisite(s.fahne.transform, o.team == 0 ? "flag_blue" : "flag_red", new Vector3(0, 2.6f, 0), 3); } }
                if (s.stufe != o.stufe) { s.stufe = o.stufe; if (s.posten != null) Destroy(s.posten); if (o.stufe > 1) { s.posten = Modell(Daten.Bauten["turm"], false, Modelle.BauMat(), out _); s.posten.transform.SetParent(s.g.transform, false); s.posten.transform.position = sp.Boden(o.p.x + 9, o.p.z); s.posten.transform.localScale = Vector3.one * .6f; } }
                if (o.art == OrtArt.HeiligeQuelle && Random.value < dt * 7) sp.effekte.Glut(s.g.transform.position + new Vector3(Random.Range(-2f, 2), .3f, Random.Range(-2f, 2)), 1, new Color(.4f, .85f, 1, 1), .1f, 1, .25f, 2.5f);
                for (int i = 0; i < s.tiere.Count; i++) { var (t, a, w) = s.tiere[i]; float ph = Mathf.Repeat(Time.time * .06f + w, 1); bool geht = ph < .35f && Modelle.Clip(a, "Walk") != null; var c = Modelle.Clip(a, geht ? "Walk" : "Idle"); if (c != null && !a.IsPlaying(c)) { a[c].wrapMode = WrapMode.Loop; a.CrossFade(c, .3f); } if (geht) { var m = s.g.transform.position; var v = t.position - m; v.y = 0; var d = Vector3.Cross(Vector3.up, v).normalized * .9f; if (v.magnitude > 5) d -= v.normalized * .2f; var p = t.position + d * dt; p.y = sp.sim.welt.H(p.x, p.z); t.SetPositionAndRotation(p, Quaternion.Slerp(t.rotation, Quaternion.LookRotation(d), dt * 3)); } }
            }
        }
    }
}
