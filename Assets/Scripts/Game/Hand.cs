using System.Collections.Generic;
using System.Linq;
using UnityEngine;

namespace Goetterhand
{
    /// <summary>Die Götterhand: greifen, werfen, auswählen, bauen und Wunder wirken.</summary>
    public sealed class Hand : MonoBehaviour
    {
        Spiel sp; Transform hand; readonly List<Transform[]> finger = new List<Transform[]>(); float griff, zauber; bool zauberBoese; Vector3 pos, tempo, letzte; public Vector3 boden; public bool trifft;
        Mensch gehalten; GameObject ding; bool dingBaum; public BauArt plan; GameObject vorschau; Material vorMat; float planDreh; public WunderArt wunder; public string hinweis;
        bool rahmen, gedrueckt; public Vector2 rahmenA, rahmenB; public bool RahmenAn => rahmen; readonly Vector4[] kreis = new Vector4[8], kreisF = new Vector4[8]; public Bau wahlBau; public Ort wahlOrt; Vector3 befehlP; float befehlT;
        sealed class Wurf { public GameObject g; public Vector3 p, v, dreh; public bool baum; public float t; } readonly List<Wurf> wuerfe = new List<Wurf>();
        public IEnumerable<Mensch> Auswahl => sp.sim.leute.Where(m => m.gewaehlt && m.Lebt && m.team == 0);

        public void Baue(Spiel s)
        {
            sp = s; hand = new GameObject("Götterhand").transform; hand.SetParent(transform, false); var haut = Modelle.Mat("hand", null, new Color(.86f, .62f, .46f), .42f, schnee: 0, glut: new Color(.05f, .025f, .01f)); var gold = Modelle.Farbe("#E2B04A", .75f, .9f, 0);
            void T(Transform e, PrimitiveType f, Material m, Vector3 p, Vector3 g, Vector3 d = default) => Modelle.Koerper(e, f, m, p, g, d);
            T(hand, PrimitiveType.Sphere, haut, new Vector3(0, 0, 0), new Vector3(1.5f, .56f, 1.6f)); T(hand, PrimitiveType.Sphere, haut, new Vector3(.1f, .02f, .5f), new Vector3(1.45f, .5f, .8f)); T(hand, PrimitiveType.Sphere, haut, new Vector3(-.52f, -.04f, -.15f), new Vector3(.75f, .55f, 1));
            T(hand, PrimitiveType.Capsule, haut, new Vector3(0, .05f, -1.25f), new Vector3(.86f, .8f, .68f), new Vector3(90, 0, 0)); T(hand, PrimitiveType.Cylinder, gold, new Vector3(0, .05f, -1.25f), new Vector3(1, .16f, .84f), new Vector3(90, 0, 0)); T(hand, PrimitiveType.Cylinder, Modelle.Farbe("#F0E9DA"), new Vector3(0, .05f, -1.75f), new Vector3(1.15f, .34f, 1), new Vector3(90, 0, 0));
            float[] x = { -.5f, -.17f, .17f, .5f }, l = { .5f, .58f, .54f, .42f }; for (int i = 0; i < 5; i++)
            {
                bool daumen = i == 4; var g = new Transform[3]; var e = hand; for (int k = 0; k < 3; k++) { g[k] = new GameObject("Glied").transform; g[k].SetParent(e, false); float la = (daumen ? .42f : l[i]) * (k == 0 ? 1 : k == 1 ? .8f : .65f), d = (daumen ? .36f : .31f) * (1 - k * .1f); g[k].localPosition = k == 0 ? daumen ? new Vector3(-.72f, -.05f, .05f) : new Vector3(x[i], 0, .72f - Mathf.Abs(x[i]) * .18f) : new Vector3(0, 0, (daumen ? .42f : l[i]) * (k == 1 ? 1 : .8f)); T(g[k], PrimitiveType.Capsule, haut, new Vector3(0, 0, la / 2), new Vector3(d, la / 2 + d * .36f, d), new Vector3(90, 0, 0)); if (k == 2) T(g[k], PrimitiveType.Sphere, Modelle.Farbe("#F3D3BE", .6f, 0, 0), new Vector3(0, d * .36f, la * .75f), new Vector3(d * .62f, d * .3f, d * .75f)); e = g[k]; } finger.Add(g);
            }
            vorMat = Modelle.Durchsichtig("vorschau", new Color(.4f, 1, .5f, .55f), new Color(.1f, .5f, .15f));
        }
        public void Zauber(bool boese) { zauber = 1; zauberBoese = boese; }
        public void Abbrechen() { plan = null; wunder = null; if (vorschau != null) Destroy(vorschau); vorschau = null; hinweis = null; }
        public void WaehlePlan(BauArt a) { Abbrechen(); plan = a; vorschau = BautenSicht.Modell(a, false, vorMat, out _); vorschau.transform.SetParent(transform, false); wahlBau = null; wahlOrt = null; }
        public void WaehleWunder(WunderArt w)
        {
            Abbrechen(); if (sp.sim.glaube < w.kosten) { sp.anzeige.Melde("Nicht genug Glaube für " + w.name, true); return; }
            if (w.radius <= 0) { var z = sp.Boden(sp.kamera.ziel.x, sp.kamera.ziel.z); var f = sp.sim.Wirke(w.id, new V2(z.x, z.z)); if (f != null) sp.anzeige.Melde(f, true); } else wunder = w;
        }
        public void KeineAuswahl() { foreach (var m in sp.sim.leute) m.gewaehlt = false; wahlBau = null; wahlOrt = null; }
        public void WaehleSoldaten() { KeineAuswahl(); int n = 0; foreach (var m in sp.sim.leute) if (m.team == 0 && m.Lebt && m.Soldat) { m.gewaehlt = true; n++; } sp.anzeige.Melde(n == 0 ? "Noch keine Soldaten" : n + " Soldaten ausgewählt", n == 0); }

        Mensch MenschBei(Ray r, float max) { Mensch b = null; foreach (var m in sp.sim.leute) { if (!m.Lebt || m.tun == Tun.Gehalten) continue; var p = new Vector3(m.p.x, (m.tun == Tun.Flug ? m.hoehe : sp.sim.welt.H(m.p)) + 1, m.p.z); float t = Vector3.Dot(p - r.origin, r.direction); if (t < 0) continue; float d = (r.GetPoint(t) - p).magnitude, g = 1.1f + t * .012f; if (d < g && t < max + 6) { max = t; b = m; } } return b; }
        Baum BaumBei(Ray r, float max) { Baum b = null; float bt = max + 8; foreach (var t in sp.sim.welt.baeume) { if (!t.lebt) continue; var fuss = new Vector3(t.p.x, t.h, t.p.z); float s = Vector3.Dot(fuss + Vector3.up * 3.5f - r.origin, r.direction); if (s < 0 || s > bt) continue; var p = r.GetPoint(s); float dh = p.y - t.h, dw = new Vector2(p.x - t.p.x, p.z - t.p.z).magnitude; if (dh > -.5f && dh < 9 * t.groesse && dw < (dh < 2.5f ? 1.1f : 2.1f) * t.groesse) { bt = s; b = t; } } return b; }

        public void Steuere(float dt)
        {
            var sim = sp.sim; var ray = sp.kam.ScreenPointToRay(Input.mousePosition); trifft = sp.boden.Strahl(ray, out var t); if (trifft) boden = t; var bp = new V2(boden.x, boden.z); bool ui = sp.anzeige.MausDrauf; float ent = Vector3.Distance(sp.kam.transform.position, boden); hinweis = null;
            bool links = Input.GetMouseButtonDown(0) && !ui, hoch = Input.GetMouseButtonUp(0), rechts = Input.GetMouseButtonDown(1) && !ui; if (Input.GetKeyDown(KeyCode.Escape) || rechts && (plan != null || wunder != null)) { if (plan != null || wunder != null) { Abbrechen(); rechts = false; } else KeineAuswahl(); }
            if (plan != null) Plane(bp, links, ui, dt);
            else if (wunder != null) { hinweis = wunder.name + ": Ziel anklicken, Rechtsklick bricht ab"; if (links && trifft) { var f = sim.Wirke(wunder.id, bp); if (f != null) sp.anzeige.Melde(f, true); else if (!Input.GetKey(KeyCode.LeftShift) || sim.glaube < wunder.kosten) Abbrechen(); } }
            else
            {
                if (links) Druecke(ray, ent, bp);
                if (gedrueckt && !rahmen && ((Vector2)Input.mousePosition - rahmenA).magnitude > 9) rahmen = true; if (gedrueckt) rahmenB = Input.mousePosition;
                if (hoch) { if (gehalten != null || ding != null) Loslassen(); else if (rahmen) NimmRahmen(); else if (gedrueckt) Klick(ray, ent, bp); gedrueckt = rahmen = false; }
                if (rechts) { var a = Auswahl.ToList(); if (a.Count > 0) { var s = sim.Befehl(a, bp); befehlP = boden; befehlT = 1; if (s != null) sp.anzeige.Schwebe(boden + Vector3.up * 2, s, Color.white); sp.ton.Oberflaeche("klick"); } else sp.anzeige.Melde("Erst Leute auswählen: Rahmen mit links ziehen", false); }
                if (!ui && gehalten == null && ding == null && !gedrueckt) { var m = MenschBei(ray, ent); if (m != null) hinweis = m.name + ", " + (m.Soldat ? Daten.Kampf[m.art].name : Daten.RolleName[(int)m.rolle]) + (m.team == 0 ? "" : " (Feind)"); }
            }
            BewegeHand(dt, ray, ent, ui); Wuerfe(dt); Kreise(bp, dt);
        }
        void Druecke(Ray ray, float ent, V2 bp)
        {
            var m = MenschBei(ray, ent); if (m != null && !(m.gewaehlt && Input.GetKey(KeyCode.LeftShift)) && ent < 260) { gehalten = m; sp.sim.Greife(m); sp.ton.Oberflaeche("greif"); return; }
            if (Vector3.Distance(boden, sp.figuren.WolfPos) < 1.5f + sp.sim.kreatur.groesse) { sp.sim.Streichle(); sp.ton.Spiele("wolf", boden, .8f); sp.effekte.Glut(boden + Vector3.up * 2.5f, 12, new Color(1, .5f, .6f, 1), 1, 2, .35f, 1.2f); return; }
            if (ent < 200)
            {
                if (BauBei(bp) == null) { var b = BaumBei(ray, ent); if (b != null) { b.lebt = false; b.nachwuchs = 300; ding = sp.boden.BaumObjekt(b); ding.transform.SetParent(transform, true); dingBaum = true; sp.boden.WaldGeaendert(); sp.ton.Oberflaeche("greif"); sp.effekte.Staub(new Vector3(b.p.x, b.h, b.p.z), 12, .8f); return; } }
                int s = sp.boden.SteinBei(bp, 2.2f); if (s >= 0) { var st = sp.boden.steine[s]; sp.boden.NimmStein(s); ding = Modelle.NaturObjekt(transform, "Rock_Medium_" + (st.form + 1), 1.5f * st.groesse); dingBaum = false; sp.ton.Oberflaeche("greif"); return; }
            }
            gedrueckt = true; rahmenA = rahmenB = Input.mousePosition;
        }
        Bau BauBei(V2 p) => sp.sim.bauten.FirstOrDefault(b => b.steht && V2.Abstand(b.p, p) < b.art.radius);
        void Klick(Ray ray, float ent, V2 bp)
        {
            var b = BauBei(bp); var o = sp.sim.orte.FirstOrDefault(q => V2.Abstand(q.p, bp) < 7); KeineAuswahl(); if (b != null) wahlBau = b; else if (o != null) wahlOrt = o; if (b != null || o != null) sp.ton.Oberflaeche("klick");
        }
        void NimmRahmen()
        {
            var r = Rect.MinMaxRect(Mathf.Min(rahmenA.x, rahmenB.x), Mathf.Min(rahmenA.y, rahmenB.y), Mathf.Max(rahmenA.x, rahmenB.x), Mathf.Max(rahmenA.y, rahmenB.y)); if (!Input.GetKey(KeyCode.LeftShift)) KeineAuswahl(); int n = 0;
            foreach (var m in sp.sim.leute) { if (m.team != 0 || !m.Lebt) continue; var s = sp.kam.WorldToScreenPoint(sp.Boden(m.p.x, m.p.z) + Vector3.up); if (s.z > 0 && r.Contains(new Vector2(s.x, s.y))) { m.gewaehlt = true; n++; } } if (n > 0) { sp.ton.Oberflaeche("klick"); sp.anzeige.Melde(n + " ausgewählt. Rechtsklick gibt den Befehl.", false); }
        }
        void Loslassen()
        {
            var v = Vector3.ClampMagnitude(tempo, 42); if (v.magnitude < 5) v = Vector3.zero; var p = pos - Vector3.up * 1.6f;
            if (gehalten != null) { if (gehalten.Lebt) sp.sim.Lasse(gehalten, new V2(p.x, p.z), Mathf.Max(p.y, sp.Boden(p.x, p.z).y + .3f), v.x, v.y + (v == Vector3.zero ? 0 : 4), v.z); gehalten = null; } else { wuerfe.Add(new Wurf { g = ding, p = p, v = v + (v == Vector3.zero ? Vector3.zero : Vector3.up * 5), dreh = Random.onUnitSphere * (v.magnitude * 9), baum = dingBaum }); ding = null; }
        }
        void Wuerfe(float dt)
        {
            for (int i = wuerfe.Count - 1; i >= 0; i--)
            {
                var w = wuerfe[i]; w.t += dt; w.v += Vector3.down * 19 * dt; w.p += w.v * dt; w.g.transform.position = w.p; w.g.transform.Rotate(w.dreh * dt, Space.World); var b = sp.Boden(w.p.x, w.p.z); if (w.p.y > b.y && w.t < 9) continue;
                float wucht = w.v.magnitude; bool nass = b.y < .2f; if (Mathf.Abs(w.p.x) < 595 && Mathf.Abs(w.p.z) < 595) sp.sim.Aufschlag(w.baum, new V2(w.p.x, w.p.z), wucht); sp.ton.Spiele("dumpf", b, Mathf.Clamp01(wucht / 20)); if (nass) sp.effekte.Glut(b, 30, new Color(.6f, .8f, .9f, .8f), 1, 6, .4f, .9f); else sp.effekte.Staub(b, 14, 1.4f, 1.6f); if (wucht > 14) sp.kamera.Ruettle(wucht * .018f, b); Destroy(w.g); wuerfe.RemoveAt(i);
            }
        }
        void Plane(V2 bp, bool links, bool ui, float dt)
        {
            if (Input.GetKey(KeyCode.R)) planDreh += 110 * dt; if (Input.GetKeyDown(KeyCode.T)) planDreh = Mathf.Round(planDreh / 45) * 45 + 45; string f = trifft ? sp.sim.BauHindernis(plan, bp) : "Kein Boden"; vorschau.SetActive(trifft && !ui); vorschau.transform.SetPositionAndRotation(boden + Vector3.up * .05f, Quaternion.Euler(0, planDreh, 0));
            vorMat.SetColor("_BaseColor", f == null ? new Color(.45f, 1, .55f, .6f) : new Color(1, .35f, .28f, .6f)); vorMat.SetColor("_Glut", f == null ? new Color(.08f, .4f, .12f) : new Color(.6f, .08f, .04f)); hinweis = f ?? plan.name + ": klicken zum Bauen, R dreht";
            if (!links) return; if (f != null) { sp.anzeige.Melde(f, true); sp.ton.Oberflaeche("nein"); return; } sp.sim.Baue(plan.id, bp, planDreh); sp.ton.Spiele("dumpf", boden, .7f); sp.boden.WaldGeaendert(); if (!Input.GetKey(KeyCode.LeftShift) && plan.id != "mauer" && plan.id != "tor") Abbrechen();
        }
        void BewegeHand(float dt, Ray ray, float ent, bool ui)
        {
            bool hat = gehalten != null || ding != null; float gr = Mathf.Clamp(ent * .021f, .5f, 4.2f); var ziel = boden + Vector3.up * (hat ? 4.5f + gr : 1.1f * gr + .6f); if (!trifft) ziel = ray.GetPoint(Mathf.Min(ent, 80)); pos = Vector3.Lerp(pos, ziel, 1 - Mathf.Exp(-20 * dt)); tempo = Vector3.Lerp(tempo, (pos - letzte) / Mathf.Max(dt, .001f), 1 - Mathf.Exp(-14 * dt)); letzte = pos;
            hand.gameObject.SetActive(!ui && plan == null); Cursor.visible = ui || sp.menue || plan != null || !Application.isFocused; zauber = Mathf.Max(0, zauber - dt * .8f); griff = Mathf.MoveTowards(griff, hat ? 1 : gedrueckt ? .45f : wunder != null || zauber > 0 ? -.25f : .16f, dt * 6);
            float yaw = sp.kam.transform.eulerAngles.y; var neig = Quaternion.Euler(Mathf.Clamp(tempo.z * .6f, -18, 18), yaw, Mathf.Clamp(-tempo.x * .6f, -18, 18)); hand.SetPositionAndRotation(pos, neig * Quaternion.Euler(wunder != null || zauber > 0 ? -28 : 14, 0, 0)); hand.localScale = Vector3.one * gr;
            for (int i = 0; i < 5; i++) for (int k = 0; k < 3; k++) { float w = griff * (i == 4 ? 30 : 66) + Mathf.Sin(Time.time * 1.7f + i * .8f + k) * 2.5f; finger[i][k].localRotation = Quaternion.Euler(Mathf.Clamp(w, -14, 75), i == 4 && k == 0 ? -42 + griff * 25 : i < 4 && k == 0 ? (i - 1.5f) * 6 * (1 - griff) : 0, 0); }
            if (gehalten != null) { if (!gehalten.Lebt) gehalten = null; else { gehalten.p = new V2(Mathf.Clamp(pos.x, -598, 598), Mathf.Clamp(pos.z, -598, 598)); gehalten.hoehe = pos.y - 1.9f - gr * .5f; } } if (ding != null) { ding.transform.position = pos - Vector3.up * (1.4f + gr * .3f); ding.transform.rotation = Quaternion.Slerp(ding.transform.rotation, Quaternion.Euler(Mathf.Clamp(-tempo.z * 1.3f, -35, 35), yaw, Mathf.Clamp(tempo.x * 1.3f, -35, 35)), dt * 6); }
            if ((wunder != null || zauber > 0) && Random.value < dt * 40) sp.effekte.Glut(pos, 1, (wunder != null ? wunder.gesinnung < 0 : zauberBoese) ? new Color(1, .35f, .15f, 1) : new Color(1, .85f, .45f, 1), gr * .8f, 1.2f, .22f * gr, .9f);
        }
        void Kreise(V2 bp, float dt)
        {
            for (int i = 0; i < 8; i++) { kreis[i] = Vector4.zero; kreisF[i] = Vector4.zero; } void K(int i, V2 p, float r, float br, Color c, float innen) { kreis[i] = new Vector4(p.x, p.z, r, br); kreisF[i] = new Vector4(c.r, c.g, c.b, innen); }
            if (wunder != null) K(0, bp, wunder.radius, .7f, wunder.gesinnung < 0 ? new Color(1.2f, .25f, .08f) : new Color(1, .75f, .25f), .09f); if (plan != null) { K(0, bp, plan.radius, .25f, new Color(.5f, .9f, .6f), 0); K(1, sp.sim.welt.start, sp.sim.Einfluss, 1.1f, new Color(.85f, .6f, .2f), 0); if (plan.reichweite > 0) K(2, bp, plan.reichweite, .4f, new Color(.9f, .35f, .2f), 0); }
            befehlT -= dt * 1.4f; if (befehlT > 0) K(3, new V2(befehlP.x, befehlP.z), befehlT * 2.5f, .3f, new Color(1, .85f, .4f), 0); if (wahlBau != null && wahlBau.steht) { K(4, wahlBau.p, wahlBau.art.radius, .35f, new Color(1, .8f, .35f), 0); if (wahlBau.art.reichweite > 0) K(5, wahlBau.p, wahlBau.art.reichweite, .4f, new Color(.7f, .35f, .2f), 0); } if (wahlOrt != null) K(4, wahlOrt.p, 8, .4f, new Color(1, .8f, .35f), .03f);
            Ort na = null; float nd = 60; foreach (var o in sp.sim.orte) { float d = V2.Abstand(o.p, new V2(sp.kamera.ziel.x, sp.kamera.ziel.z)); if (d < nd) { nd = d; na = o; } } if (na != null && na != wahlOrt) K(6, na.p, 8, .25f, na.team == 0 ? new Color(.15f, .45f, 1) : na.team == 1 ? new Color(1, .15f, .08f) : new Color(.6f, .6f, .55f), 0);
            Shader.SetGlobalVectorArray("_GHKreis", kreis); Shader.SetGlobalVectorArray("_GHKreisFarbe", kreisF);
        }
    }
}
