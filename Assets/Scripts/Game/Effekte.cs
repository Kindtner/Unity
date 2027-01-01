using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;

namespace Goetterhand
{
    /// <summary>Partikel, Geschosse, Blitze, Lichtsäulen und alle Wunder zum Ansehen.</summary>
    public sealed class Effekte : MonoBehaviour
    {
        ParticleSystem glut, rauch, staub; Spiel sp; ParticleSystem.EmitParams e;
        sealed class Geschoss { public GameObject g; public Vector3 a, b; public float t, dauer, bogen; public int art; }
        readonly List<Geschoss> fliegt = new List<Geschoss>(); readonly Stack<GameObject>[] lager = { new Stack<GameObject>(), new Stack<GameObject>(), new Stack<GameObject>() };
        sealed class Strahl { public LineRenderer l; public float rest, dauer; public Color c; public float breite; } readonly List<Strahl> strahlen = new List<Strahl>();
        sealed class Dauer { public string id; public Vector3 p; public float rest, r; } readonly List<Dauer> dauer = new List<Dauer>();
        sealed class Licht { public Light l; public float rest, dauer, staerke; } readonly List<Licht> lichter = new List<Licht>(); readonly Dictionary<Schild, GameObject> kuppeln = new Dictionary<Schild, GameObject>(); readonly List<Schild> weg = new List<Schild>();

        public void Baue(Spiel s) { sp = s; glut = System("Glut", 0, 3.2f, true, 6000); rauch = System("Rauch", 1, 1, false, 3000); staub = System("Staub", 1, .8f, false, 1500); }
        ParticleSystem System(string n, float art, float st, bool add, int max)
        {
            var g = new GameObject(n); g.transform.SetParent(transform, false); var ps = g.AddComponent<ParticleSystem>(); ps.Stop(); var m = ps.main; m.simulationSpace = ParticleSystemSimulationSpace.World; m.maxParticles = max; m.startSpeed = 0; m.playOnAwake = false; var em = ps.emission; em.enabled = false; var sh = ps.shape; sh.enabled = false;
            var c = ps.colorOverLifetime; c.enabled = true; var gr = new Gradient(); gr.SetKeys(new[] { new GradientColorKey(Color.white, 0), new GradientColorKey(Color.white, 1) }, new[] { new GradientAlphaKey(0, 0), new GradientAlphaKey(1, .12f), new GradientAlphaKey(0, 1) }); c.color = gr;
            var z = ps.sizeOverLifetime; z.enabled = true; z.size = new ParticleSystem.MinMaxCurve(1, add ? AnimationCurve.Linear(0, 1, 1, .2f) : AnimationCurve.Linear(0, .45f, 1, 1.5f)); var r = g.GetComponent<ParticleSystemRenderer>(); r.sharedMaterial = Modelle.Funke(n, art, st, add); r.shadowCastingMode = ShadowCastingMode.Off; r.maxParticleSize = 4; ps.Play(); return ps;
        }
        void Wirf(ParticleSystem ps, Vector3 p, Vector3 v, Color c, float gr, float leben) { e = default; e.position = p; e.velocity = v; e.startColor = c; e.startSize = gr; e.startLifetime = leben; e.rotation = Random.value * 360; ps.Emit(e, 1); }
        static Vector3 Zufall(float r) => Random.insideUnitSphere * r;
        public void Glut(Vector3 p, int n, Color c, float streu, float auf, float gr = .35f, float leben = 1) { for (int i = 0; i < n; i++) Wirf(glut, p + Zufall(streu), Zufall(auf * .5f) + Vector3.up * (auf * Random.Range(.3f, 1)), c, gr * Random.Range(.5f, 1.4f), leben * Random.Range(.6f, 1.3f)); }
        public void Rauch(Vector3 p, int n, Color c, float streu, float auf, float gr = 2, float leben = 3) { for (int i = 0; i < n; i++) Wirf(rauch, p + Zufall(streu), Zufall(auf * .35f) + Vector3.up * (auf * Random.Range(.5f, 1)) + Vector3.right * sp.himmel.wind, c, gr * Random.Range(.6f, 1.4f), leben * Random.Range(.7f, 1.3f)); }
        public void Staub(Vector3 p, int n, float streu, float gr = 1.2f) { var c = new Color(.62f, .53f, .4f, .45f); for (int i = 0; i < n; i++) Wirf(staub, p + Zufall(streu), new Vector3(Random.Range(-1f, 1), Random.Range(.3f, 1.2f), Random.Range(-1f, 1)) * 1.5f, c, gr * Random.Range(.6f, 1.5f), Random.Range(.7f, 1.8f)); }
        public void Flamme(Vector3 p, float r, float st) { if (Random.value < st * Time.deltaTime * 34) Wirf(glut, p + new Vector3(Random.Range(-r, r), 0, Random.Range(-r, r)), new Vector3(sp.himmel.wind * .6f, Random.Range(1.6f, 3.2f), 0), new Color(1, Random.Range(.28f, .55f), .08f, .8f), r * Random.Range(.9f, 1.7f), Random.Range(.45f, .95f)); if (Random.value < st * Time.deltaTime * 5) Rauch(p + Vector3.up * r * 2, 1, new Color(.2f, .19f, .18f, .34f), r * .3f, 2, r * 1.8f, 3.5f); }
        public void Blinke(Vector3 p, Color c, float st, float reich, float d) { var g = new GameObject("Licht"); g.transform.SetParent(transform, false); g.transform.position = p; var l = g.AddComponent<Light>(); l.type = LightType.Point; l.color = c; l.range = reich; l.intensity = st; lichter.Add(new Licht { l = l, rest = d, dauer = d, staerke = st }); }

        public void Saeule(Vector3 p, Color c, float breite, float d, float hoehe = 120) { var s = Linie(c, breite, d); s.l.positionCount = 2; s.l.SetPosition(0, p); s.l.SetPosition(1, p + Vector3.up * hoehe); }
        Strahl Linie(Color c, float breite, float d)
        {
            var g = new GameObject("Strahl"); g.transform.SetParent(transform, false); var l = g.AddComponent<LineRenderer>(); l.sharedMaterial = Modelle.Funke("Strahl", 3, 2.6f, true); l.startWidth = l.endWidth = breite; l.startColor = l.endColor = c; l.shadowCastingMode = ShadowCastingMode.Off; l.numCapVertices = 0; l.textureMode = LineTextureMode.Stretch; var s = new Strahl { l = l, rest = d, dauer = d, c = c, breite = breite }; strahlen.Add(s); return s;
        }
        public void Blitz(Vector3 p)
        {
            for (int k = 0; k < 3; k++) { var s = Linie(new Color(.72f, .82f, 1, 1), k == 0 ? 1.5f : .7f, .32f); int n = k == 0 ? 15 : 8; s.l.positionCount = n; var von = k == 0 ? p + new Vector3(Random.Range(-14, 14), 105, Random.Range(-14, 14)) : p + new Vector3(Random.Range(-5, 5), Random.Range(25, 50), Random.Range(-5, 5)); var bis = k == 0 ? p : p + new Vector3(Random.Range(-16, 16), 4, Random.Range(-16, 16)); for (int i = 0; i < n; i++) { float t = i / (n - 1f); s.l.SetPosition(i, Vector3.Lerp(von, bis, t) + Zufall(3.4f) * Mathf.Sin(t * 3.14f)); } }
            Glut(p, 36, new Color(.7f, .85f, 1, 1), .8f, 9, .5f, .8f); Staub(p, 8, 1.5f); Blinke(p + Vector3.up * 5, new Color(.7f, .82f, 1), 90, 55, .35f); sp.himmel.Blitze(); sp.boden.Fleck(new V2(p.x, p.z), 2.8f, 2, .9f); sp.kamera.Ruettle(.6f, p); sp.ton.Spiele("donner", p, 1);
        }
        public void Explosion(Vector3 p, float r)
        {
            Glut(p, (int)(r * 9), new Color(1, .5f, .12f, 1), r * .35f, r * 1.3f, r * .22f, 1.1f); Glut(p, (int)(r * 4), new Color(1, .8f, .4f, 1), .5f, r * 2.3f, .35f, 1.5f); Rauch(p, (int)(r * 2), new Color(.18f, .16f, .15f, .6f), r * .5f, 4, r * .6f, 4); Staub(p, 12, r * .6f, r * .3f); Blinke(p + Vector3.up * 3, new Color(1, .6f, .25f), 20 * r, r * 6, .7f); sp.boden.Fleck(new V2(p.x, p.z), r * .8f, 2, .95f); sp.kamera.Ruettle(r * .12f, p); sp.ton.Spiele("knall", p, Mathf.Clamp01(r / 12));
        }
        GameObject Neu(int art)
        {
            if (lager[art].Count > 0) { var x = lager[art].Pop(); x.SetActive(true); return x; } var g = new GameObject("Geschoss"); g.transform.SetParent(transform, false);
            if (art == 0) { Modelle.Koerper(g.transform, PrimitiveType.Cylinder, Modelle.Farbe("#7A5A38"), Vector3.zero, new Vector3(.05f, .55f, .05f), new Vector3(90, 0, 0), false); Modelle.Koerper(g.transform, PrimitiveType.Cube, Modelle.Farbe("#E8E2D4"), new Vector3(0, 0, -.5f), new Vector3(.16f, .02f, .2f), default, false); }
            else if (art == 1) Modelle.Koerper(g.transform, PrimitiveType.Sphere, Modelle.Farbe("#8A8278"), Vector3.zero, Vector3.one * 1.1f); else Modelle.Koerper(g.transform, PrimitiveType.Sphere, Modelle.Leuchtend("#FF8A30", 3), Vector3.zero, Vector3.one * .55f, default, false); return g;
        }
        public void Schiesse(int art, Vector3 a, Vector3 b) { if (fliegt.Count > 220) return; float d = Vector3.Distance(a, b); var g = new Geschoss { g = Neu(art), a = a, b = b, art = art, dauer = Mathf.Max(.12f, d / (art == 0 ? 42 : art == 1 ? 30 : 24)), bogen = art == 0 ? d * .09f : art == 1 ? d * .32f : d * .05f }; g.g.transform.position = a; fliegt.Add(g); }

        public void Wunder(string id, Vector3 p)
        {
            var w = Daten.FindeWunder(id); float r = Mathf.Max(6, w.radius); var gold = new Color(1, .82f, .4f, 1); sp.ton.Spiele(w.gesinnung < 0 ? "horn" : "glocke", p, .9f); sp.hand.Zauber(w.gesinnung < 0);
            switch (id)
            {
                case "regen": dauer.Add(new Dauer { id = id, p = p, rest = 14, r = r }); break;
                case "heilung": Saeule(p, new Color(.5f, 1, .55f, .5f), 9, 2.4f); Glut(p + Vector3.up, 130, new Color(.45f, 1, .5f, 1), r * .8f, 3.5f, .45f, 2); break;
                case "hain": Saeule(p, new Color(.6f, 1, .35f, .4f), 7, 2); Glut(p, 120, new Color(.6f, 1, .3f, 1), r, 4, .4f, 2.2f); sp.boden.WaldGeaendert(); break;
                case "manna": dauer.Add(new Dauer { id = id, p = p, rest = 3.5f, r = r }); Saeule(p, new Color(1, .9f, .6f, .5f), 10, 3); break;
                case "segen": case "ahnen": case "sonne": case "jahr": Saeule(p, id == "ahnen" ? new Color(.55f, .8f, 1, .5f) : new Color(1, .85f, .45f, .55f), 9, 2.5f); Glut(p + Vector3.up, 140, id == "ahnen" ? new Color(.6f, .85f, 1, 1) : gold, r * .7f, 5, .45f, 2); break;
                case "schild": Glut(p, 90, new Color(.4f, .75f, 1, 1), r * .7f, 4, .4f, 1.6f); break;
                case "frost": Glut(p + Vector3.up, 170, new Color(.65f, .9f, 1, 1), r * .8f, 2, .4f, 2.2f); Rauch(p, 26, new Color(.8f, .9f, 1, .4f), r * .7f, 1, 5, 3); break;
                case "feuer": Falle(p, 1, 2.2f); break; case "meteor": Falle(p, 2.6f, 9); break;
                case "erdbeben": dauer.Add(new Dauer { id = id, p = p, rest = 5, r = r }); sp.ton.Spiele("beben", p, 1); break;
                case "gewitter": case "schneefall": Saeule(p, new Color(.6f, .7f, 1, .45f), 12, 2.5f); break;
            }
        }
        void Falle(Vector3 p, float t, float gr) { var g = Neu(2); g.transform.localScale = Vector3.one * gr; fliegt.Add(new Geschoss { g = g, a = p + new Vector3(-60, 120, 45) * (t > 2 ? 1.5f : .75f), b = p, art = t > 2 ? 4 : 3, dauer = t }); }

        void Update()
        {
            float dt = Time.deltaTime; if (sp == null) return;
            for (int i = fliegt.Count - 1; i >= 0; i--)
            {
                var g = fliegt[i]; g.t += dt / g.dauer; var p = Vector3.Lerp(g.a, g.b, g.t) + Vector3.up * (Mathf.Sin(Mathf.Min(1, g.t) * Mathf.PI) * g.bogen); var v = p - g.g.transform.position; if (v.sqrMagnitude > 1e-5f) g.g.transform.rotation = Quaternion.LookRotation(v); g.g.transform.position = p;
                if (g.art == 2) Glut(p, 1, new Color(1, .5f, .15f, .8f), .1f, .3f, .5f, .4f); else if (g.art >= 3) { Glut(p, 4, new Color(1, .48f, .14f, .9f), g.art == 4 ? 3 : .8f, 1, g.art == 4 ? 4.5f : 1.3f, .7f); Rauch(p, 1, new Color(.2f, .17f, .15f, .45f), 1, .5f, g.art == 4 ? 7 : 2, 2.4f); }
                if (g.t < 1) continue; if (g.art == 1) { Staub(g.b, 12, 1.5f); sp.kamera.Ruettle(.25f, g.b); sp.ton.Spiele("dumpf", g.b, .6f); } else if (g.art == 2) Glut(g.b, 14, new Color(1, .5f, .15f, 1), .3f, 3, .4f, .6f); g.g.SetActive(false); g.g.transform.localScale = Vector3.one; lager[Mathf.Min(2, g.art)].Push(g.g); fliegt.RemoveAt(i);
            }
            for (int i = strahlen.Count - 1; i >= 0; i--) { var s = strahlen[i]; s.rest -= dt; if (s.rest <= 0) { Destroy(s.l.gameObject); strahlen.RemoveAt(i); continue; } float f = s.rest / s.dauer; var c = s.c; c.a *= Mathf.Min(1, f * 2); s.l.startColor = s.l.endColor = c; s.l.startWidth = s.l.endWidth = s.breite * (.5f + .5f * f); }
            for (int i = lichter.Count - 1; i >= 0; i--) { var l = lichter[i]; l.rest -= dt; if (l.rest <= 0) { Destroy(l.l.gameObject); lichter.RemoveAt(i); } else l.l.intensity = l.staerke * l.rest / l.dauer; }
            for (int i = dauer.Count - 1; i >= 0; i--)
            {
                var d = dauer[i]; d.rest -= dt; if (d.rest <= 0) { dauer.RemoveAt(i); continue; }
                if (d.id == "regen") { Rauch(d.p + Vector3.up * 24, Random.value < dt * 26 ? 1 : 0, new Color(.5f, .54f, .6f, .55f), d.r * .75f, .2f, 11, 3); for (int k = 0; k < 7; k++) { var q = Random.insideUnitCircle * d.r; Wirf(glut, d.p + new Vector3(q.x, 22, q.y), Vector3.down * 26, new Color(.35f, .5f, .7f, .5f), .22f, .85f); } }
                else if (d.id == "manna") for (int k = 0; k < 3; k++) { var q = Random.insideUnitCircle * d.r; Wirf(glut, d.p + new Vector3(q.x, 20, q.y), Vector3.down * 11, new Color(1, .78f, .4f, 1), .5f, 1.7f); }
                else { sp.kamera.Ruettle(.35f, d.p); var q = Random.insideUnitCircle * d.r; Staub(sp.Boden(d.p.x + q.x, d.p.z + q.y), 2, 1, 2); }
            }
            foreach (var s in sp.sim.schilde) { if (!kuppeln.TryGetValue(s, out var g)) { g = Modelle.Koerper(transform, PrimitiveType.Sphere, Modelle.Durchsichtig("kuppel", new Color(.25f, .55f, 1, .22f), new Color(.3f, .65f, 1.2f)), sp.Boden(s.p.x, s.p.z), Vector3.one * s.r * 2, default, false); kuppeln[s] = g; } g.transform.localScale = Vector3.one * (s.r * 2 * Mathf.Min(1, (25 - s.rest) * 2) * Mathf.Min(1, s.rest * 2) + .01f); }
            weg.Clear(); foreach (var kv in kuppeln) if (!sp.sim.schilde.Contains(kv.Key)) { Destroy(kv.Value); weg.Add(kv.Key); } foreach (var s in weg) kuppeln.Remove(s);
        }
    }
}
