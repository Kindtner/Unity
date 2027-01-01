using System.Collections.Generic;
using UnityEngine;

namespace Goetterhand
{
    /// <summary>Zeigt Menschen und den Wolf. Liest nur aus der Simulation.</summary>
    public sealed class FigurenSicht : MonoBehaviour
    {
        sealed class Sicht
        {
            public Mensch m; public GameObject g; public Animation a, pferd; public Transform modell, hand, kopf, geraet, schild, schmuck, last, ring, balken; public string modellName, jetzt; public string idle, gehen, laufen, tragen, schlag, sitz, tod, treffer, arbeit, arbeitBau; public float takt, schlagRest, baumel; public Vector3 pos; public float yaw; public bool feind, pos0 = true; public Kaempfer art; public int lastArt = -1;
        }
        Spiel sp; readonly Dictionary<Mensch, Sicht> da = new Dictionary<Mensch, Sicht>(); readonly Dictionary<string, Stack<Sicht>> lager = new Dictionary<string, Stack<Sicht>>(); readonly List<Mensch> weg = new List<Mensch>(); GameObject wolf; Animation wolfA; Vector3 wolfP; Mesh ringMesh; GameObject[] voegel; Animation[] vogelA;
        static readonly string[] buerger = { "Kimono_Male", "Kimono_Female", "Casual_Male", "Casual_Female", "Casual3_Female" };
        public Vector3 WolfPos => wolfP;

        public void Baue(Spiel s)
        {
            sp = s; ringMesh = Ring(); wolf = Modelle.Figur("Tiere", "Wolf", 1.5f, 0, out wolfA, null, 90); wolf.transform.SetParent(transform, false); wolfP = s.Boden(s.sim.kreatur.p.x, s.sim.kreatur.p.z); voegel = new GameObject[5]; vogelA = new Animation[5];
            for (int i = 0; i < voegel.Length; i++) { voegel[i] = Modelle.Figur("Tiere", "Eagle", 1.6f, 0, out vogelA[i]); voegel[i].transform.SetParent(transform, false); var c = Modelle.Clip(vogelA[i], "Flying"); if (c != null) { vogelA[i][c].wrapMode = WrapMode.Loop; vogelA[i][c].time = i * .3f; vogelA[i].Play(c); } }
        }
        static Mesh Ring()
        {
            const int N = 32; var v = new Vector3[N * 2]; var n = new Vector3[N * 2]; var t = new int[N * 6]; for (int i = 0; i < N; i++) { float a = i * 6.28318f / N; var r = new Vector3(Mathf.Cos(a), 0, Mathf.Sin(a)); v[i * 2] = r * .72f; v[i * 2 + 1] = r * .86f; n[i * 2] = n[i * 2 + 1] = Vector3.up; int j = (i + 1) % N, k = i * 6; t[k] = i * 2; t[k + 1] = j * 2; t[k + 2] = i * 2 + 1; t[k + 3] = i * 2 + 1; t[k + 4] = j * 2; t[k + 5] = j * 2 + 1; }
            return new Mesh { name = "Ring", vertices = v, normals = n, triangles = t };
        }
        static string ModellVon(Mensch m) => m.art switch { Kaempfer.Hoplit => "Knight_Male", Kaempfer.Reiter => "Knight_Male", Kaempfer.Bogen => "Ranger", Kaempfer.Krieger => "Viking_Male", Kaempfer.Jaguar => "Knight_Golden_Male", Kaempfer.Priester => "Wizard", Kaempfer.Haeuptling => "VikingHelmet", Kaempfer.Ahne => "Warrior", _ => buerger[m.aussehen % buerger.Length] };

        Sicht Neu(Mensch m)
        {
            string n = ModellVon(m), key = n + (int)m.art + "_" + m.aussehen % 12; if (lager.TryGetValue(key, out var st) && st.Count > 0) { var x = st.Pop(); x.m = m; x.feind = m.team == 1; x.pos0 = true; x.jetzt = null; x.g.SetActive(true); x.modell.localRotation = Quaternion.identity; return x; }
            float h = m.art == Kaempfer.Haeuptling ? 2.9f : m.art == Kaempfer.Keiner ? 1.9f + (m.aussehen % 7) * .03f : 2.1f; var geist = m.art == Kaempfer.Ahne ? Modelle.Durchsichtig("geist", new Color(.45f, .75f, 1, .55f), new Color(.35f, .7f, 1.3f)) : null;
            var s = new Sicht { m = m, modellName = key, art = m.art, feind = m.team == 1 }; var f = Modelle.Figur("Figuren", n, h, m.aussehen % 12, out s.a, geist); s.g = new GameObject(m.name); s.g.transform.SetParent(transform, false); s.modell = f.transform; s.modell.SetParent(s.g.transform, false);
            s.idle = Modelle.Clip(s.a, m.art == Kaempfer.Keiner ? "Idle" : "Idle_Weapon", "Idle"); s.gehen = Modelle.Clip(s.a, "Walk"); s.laufen = Modelle.Clip(s.a, "Run", "Run_Weapon", "Walk"); s.tragen = Modelle.Clip(s.a, "Walk_Carry", "Walk"); s.schlag = Modelle.Clip(s.a, m.art == Kaempfer.Bogen ? "Bow_Attack_Shoot" : m.art == Kaempfer.Priester ? "Staff_Attack" : "Sword_Attack", "Punch"); s.sitz = Modelle.Clip(s.a, "SitDown"); s.tod = Modelle.Clip(s.a, "Death"); s.treffer = Modelle.Clip(s.a, "RecieveHit", "Idle"); s.arbeit = Modelle.Clip(s.a, "PickUp", "Punch"); s.arbeitBau = Modelle.Clip(s.a, "Punch", "PickUp");
            s.hand = Modelle.Knochen(s.modell, "Fist.R"); s.kopf = Modelle.Knochen(s.modell, "Head"); if (m.art != Kaempfer.Bogen && m.art != Kaempfer.Priester && m.art != Kaempfer.Ahne) Ausruesten(s);
            if (m.art == Kaempfer.Reiter) { var p = Modelle.Figur("Tiere", "Horse", 2.7f, 0, out s.pferd); p.transform.SetParent(s.g.transform, false); s.modell.localPosition = new Vector3(0, .95f, -.1f); foreach (var c in new[] { "Walk", "Run", "Idle" }) { var k = Modelle.Clip(s.pferd, c); if (k != null) s.pferd[k].wrapMode = WrapMode.Loop; } }
            var rg = new GameObject("Ring"); rg.transform.SetParent(s.g.transform, false); rg.AddComponent<MeshFilter>().sharedMesh = ringMesh; var rr = rg.AddComponent<MeshRenderer>(); rr.sharedMaterial = Modelle.Leuchtend("#FFD36A", 1.6f); rr.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off; rg.transform.localPosition = Vector3.up * .12f; s.ring = rg.transform; if (m.art == Kaempfer.Reiter) rg.transform.localScale = Vector3.one * 1.8f;
            s.balken = Modelle.Koerper(s.g.transform, PrimitiveType.Cube, Modelle.Leuchtend("#6CDA6A", .6f), new Vector3(0, h + (m.art == Kaempfer.Reiter ? 1.5f : .5f), 0), new Vector3(1, .1f, .06f), default, false).transform; return s;
        }
        void Ausruesten(Sicht s)
        {
            var g = s.geraet = new GameObject("Gerät").transform; g.SetParent(s.g.transform, false); var holz = Modelle.Farbe("#6B4A2C"); var eisen = Modelle.Farbe("#C9CDD2", .65f, .8f, .1f); var bronze = Modelle.Farbe("#C8964A", .6f, .8f, .1f); void T(PrimitiveType f, Material m, Vector3 p, Vector3 q, Vector3 d = default) => Modelle.Koerper(g, f, m, p, q, d);
            switch (s.art)
            {
                case Kaempfer.Hoplit: case Kaempfer.Reiter:
                    T(PrimitiveType.Cylinder, holz, new Vector3(0, .35f, 0), new Vector3(.06f, 1.35f, .06f)); T(PrimitiveType.Cube, eisen, new Vector3(0, 1.8f, 0), new Vector3(.13f, .3f, .03f), new Vector3(0, 0, 0));
                    s.schild = new GameObject("Schild").transform; s.schild.SetParent(s.g.transform, false); Modelle.Koerper(s.schild, PrimitiveType.Cylinder, bronze, Vector3.zero, new Vector3(1.05f, .04f, 1.05f), new Vector3(90, 0, 0)); Modelle.Koerper(s.schild, PrimitiveType.Cylinder, Modelle.Farbe("#2F5F9A", .3f), new Vector3(0, 0, .03f), new Vector3(.82f, .03f, .82f), new Vector3(90, 0, 0)); Modelle.Koerper(s.schild, PrimitiveType.Sphere, bronze, new Vector3(0, 0, .06f), new Vector3(.24f, .24f, .12f)); break;
                case Kaempfer.Krieger: case Kaempfer.Jaguar: case Kaempfer.Haeuptling:
                    float k = s.art == Kaempfer.Haeuptling ? 1.5f : 1; T(PrimitiveType.Cylinder, holz, new Vector3(0, .1f, 0) * k, new Vector3(.07f, .28f, .07f) * k); T(PrimitiveType.Cube, holz, new Vector3(0, .72f, 0) * k, new Vector3(.2f, .75f, .06f) * k); for (int i = 0; i < 5; i++) foreach (int q in new[] { -1, 1 }) T(PrimitiveType.Cube, Modelle.Farbe("#18181C", .8f), new Vector3(.12f * q, .42f + i * .15f, 0) * k, new Vector3(.08f, .1f, .03f) * k, new Vector3(0, 0, 45));
                    if (s.art != Kaempfer.Krieger) { s.schmuck = new GameObject("Federn").transform; s.schmuck.SetParent(s.g.transform, false); string[] f = { "#1F9E6E", "#D23B2E", "#E8B23A", "#2A7FB8" }; int n = s.art == Kaempfer.Haeuptling ? 11 : 5; for (int i = 0; i < n; i++) { float a = (i - (n - 1) / 2f) * (s.art == Kaempfer.Haeuptling ? 15 : 17); var d = Quaternion.Euler(0, 0, -a); Modelle.Koerper(s.schmuck, PrimitiveType.Sphere, Modelle.Farbe(f[i % 4], .3f), d * new Vector3(0, .62f * k, -.12f), new Vector3(.13f, .62f, .03f) * k, new Vector3(0, 0, -a)); } } break;
                default: T(PrimitiveType.Cylinder, holz, new Vector3(0, .25f, 0), new Vector3(.05f, .42f, .05f)); T(PrimitiveType.Cube, eisen, new Vector3(0, .62f, .1f), new Vector3(.06f, .14f, .3f)); break;
            }
        }
        static void Spiel_(Sicht s, string c, float tempo, bool schleife, float blende = .18f)
        {
            if (s.a == null || c == null) return; var z = s.a[c]; z.speed = tempo; if (s.jetzt == c) return; z.wrapMode = schleife ? WrapMode.Loop : WrapMode.ClampForever; if (!schleife) z.time = 0; if (s.jetzt == null) s.a.Play(c); else s.a.CrossFade(c, blende); s.jetzt = c;
        }
        void Last(Sicht s, Mensch m)
        {
            int art = m.menge > 0 && m.Lebt ? (int)m.traegt : -1; if (art == s.lastArt) return; s.lastArt = art; if (s.last != null) Destroy(s.last.gameObject); s.last = null; if (art < 0) return;
            s.last = Modelle.Requisite(s.g.transform, art == 0 ? "resource_lumber" : art == 1 ? "resource_stone" : "sack", new Vector3(0, 1.25f, -.35f), art == 0 ? 1.15f : .6f, 0).transform;
        }

        public void Zeige(float dt)
        {
            var sim = sp.sim; var cam = sp.kam.transform.position; float weite = Landschaft.Guete == 0 ? 170 : 300;
            foreach (var m in sim.leute)
            {
                float y = m.tun == Tun.Flug || m.tun == Tun.Gehalten ? m.hoehe : Mathf.Max(-.3f, sim.welt.H(m.p)); var ziel = new Vector3(m.p.x, y, m.p.z); bool nah = (ziel - cam).sqrMagnitude < weite * weite || m.tun == Tun.Gehalten; bool imHaus = m.tun == Tun.Schlafen && m.team == 0 && sim.Wohnraum > 10 && m.posten == null; nah &= !imHaus;
                if (!da.TryGetValue(m, out var s)) { if (!nah) continue; da[m] = s = Neu(m); }
                if (!nah || s.art != m.art) { Zurueck(s); da.Remove(m); continue; }
                float blick = m.blick * Mathf.Rad2Deg; if (s.pos0 || (ziel - s.pos).sqrMagnitude > 36) { s.pos = ziel; s.yaw = blick; s.pos0 = false; } float k = m.tun == Tun.Gehalten ? 1 : 1 - Mathf.Exp(-15 * dt); s.pos = Vector3.Lerp(s.pos, ziel, k); s.yaw = Mathf.LerpAngle(s.yaw, blick, 1 - Mathf.Exp(-9 * dt)); s.g.transform.SetPositionAndRotation(s.pos, Quaternion.Euler(0, s.yaw, 0));
                if (m.takt > s.takt + .2f && m.Lebt) { s.schlagRest = .7f; if (m.tun == Tun.Arbeiten) { if (m.rolle == Rolle.Holz) sp.ton.Spiele("hack", s.pos, .5f); else if (m.rolle == Rolle.Bau) { sp.ton.Spiele("hammer", s.pos, .5f); sp.effekte.Staub(s.pos + s.g.transform.forward, 1, .3f, .6f); } else if (m.rolle == Rolle.Erz) sp.ton.Spiele("klirr", s.pos, .35f); } } s.takt = m.takt; s.schlagRest -= dt;
                bool reiter = s.pferd != null; var lage = Quaternion.identity; var ml = reiter ? new Vector3(0, .95f, -.1f) : Vector3.zero;
                if (m.gefroren > 0) { if (s.a != null && s.jetzt != null) s.a[s.jetzt].speed = 0; }
                else if (m.tun == Tun.Tot) { float t = Mathf.Clamp01((sim.zeit - m.gestorben) * 2.2f); if (s.tod != null && !reiter) Spiel_(s, s.tod, 1, false); else { Spiel_(s, s.treffer, 1, false); lage = Quaternion.Euler(-88 * t * t, 0, 0); ml.y = .18f * t; } float sink = Mathf.Clamp01((sim.zeit - m.gestorben - 4) / 2); ml.y -= sink * 1.2f; }
                else if (m.tun == Tun.Gehalten || m.tun == Tun.Flug) { Spiel_(s, s.treffer, .8f, true); s.baumel += dt * 5; lage = Quaternion.Euler(Mathf.Sin(s.baumel) * 14, 0, Mathf.Cos(s.baumel * .8f) * 12); if (m.tun == Tun.Flug) lage = Quaternion.Euler(s.baumel * 70, 0, 0); }
                else if (m.tun == Tun.Schlafen) { Spiel_(s, s.idle, .2f, true); lage = Quaternion.Euler(-88, 0, 0); ml.y = .22f; }
                else if (m.laeuft) { float v = m.tempo; if (reiter) Spiel_(s, s.sitz ?? s.idle, 1, false); else if (m.menge > 0) Spiel_(s, s.tragen, v / 3.1f, true); else if (v > 4.2f || m.tun == Tun.Kaempfen) Spiel_(s, s.laufen, v / (s.laufen == s.gehen ? 2.9f : 4.6f), true); else Spiel_(s, s.gehen, v / 2.9f, true); }
                else if (m.tun == Tun.Kaempfen && s.schlagRest > 0) { if (s.jetzt == s.schlag && s.a != null && s.a[s.schlag].time >= s.a[s.schlag].length) s.a[s.schlag].time = 0; Spiel_(s, s.schlag, 1.5f, false, .08f); }
                else if (m.tun == Tun.Arbeiten) Spiel_(s, m.rolle == Rolle.Nahrung ? s.arbeit : s.arbeitBau, 1, true);
                else if (m.tun == Tun.Beten && s.sitz != null) Spiel_(s, s.sitz, 1, false); else if (reiter && s.sitz != null) Spiel_(s, s.sitz, 1, false); else Spiel_(s, s.idle, 1, true);
                if (reiter) { var c = Modelle.Clip(s.pferd, !m.laeuft ? "Idle" : "Run"); if (c != null && !s.pferd.IsPlaying(c)) s.pferd.CrossFade(c, .2f); if (m.tun == Tun.Tot) s.pferd.Stop(); }
                s.modell.localRotation = Quaternion.Slerp(s.modell.localRotation, lage, 1 - Mathf.Exp(-12 * dt)); s.modell.localPosition = ml; Last(s, m);
                bool ring = m.gewaehlt && m.Lebt; if (s.ring.gameObject.activeSelf != ring) s.ring.gameObject.SetActive(ring); bool bal = m.Lebt && m.leben < m.maxLeben * .98f && (m.Soldat || m.gewaehlt); if (s.balken.gameObject.activeSelf != bal) s.balken.gameObject.SetActive(bal); if (bal) { s.balken.rotation = sp.kam.transform.rotation; s.balken.localScale = new Vector3(Mathf.Max(.03f, 1.1f * m.leben / m.maxLeben), .1f, .06f); s.balken.GetComponent<MeshRenderer>().sharedMaterial = Modelle.Leuchtend(m.team == 0 ? "#6CDA6A" : "#E8503A", .6f); }
            }
            weg.Clear(); foreach (var kv in da) if (!sim.leute.Contains(kv.Key)) weg.Add(kv.Key); foreach (var m in weg) { Zurueck(da[m]); da.Remove(m); }
            Wolf(dt); Voegel(dt);
        }
        void Zurueck(Sicht s) { s.g.SetActive(false); s.m = null; if (!lager.TryGetValue(s.modellName, out var l)) lager[s.modellName] = l = new Stack<Sicht>(); l.Push(s); }
        // Waffen und Schmuck folgen den Knochen erst nach der Animation
        void LateUpdate()
        {
            foreach (var s in da.Values)
            {
                var f = s.g.transform; bool arbeitet = s.m.Soldat || s.m.tun == Tun.Arbeiten && s.m.rolle != Rolle.Gebet; bool liegt = s.m.tun == Tun.Tot || s.m.tun == Tun.Schlafen;
                if (s.geraet != null) { bool an = arbeitet && !liegt && s.hand != null; if (s.geraet.gameObject.activeSelf != an) s.geraet.gameObject.SetActive(an); if (an) { float h = Mathf.Clamp01(s.schlagRest / .7f); float kipp = s.m.Soldat ? s.art == Kaempfer.Hoplit || s.art == Kaempfer.Reiter ? h > 0 ? 82 : 6 : h > 0 ? Mathf.Lerp(105, -35, h) : 22 : Mathf.PingPong(Time.time * 220 + s.m.id * 40, 110) - 20; s.geraet.SetPositionAndRotation(s.hand.position, f.rotation * Quaternion.Euler(kipp, 0, 0)); } }
                if (s.schild != null) { s.schild.gameObject.SetActive(!liegt); s.schild.localPosition = new Vector3(-.5f, s.art == Kaempfer.Reiter ? 2.15f : 1.15f, .38f); s.schild.localRotation = Quaternion.Euler(0, -18, 0); }
                if (s.schmuck != null && s.kopf != null) { s.schmuck.gameObject.SetActive(!liegt); s.schmuck.position = s.kopf.position; }
            }
        }
        void Wolf(float dt)
        {
            var k = sp.sim.kreatur; var z = sp.Boden(k.p.x, k.p.z); wolfP = Vector3.Lerp(wolfP, z, 1 - Mathf.Exp(-10 * dt)); wolf.transform.localScale = Vector3.one * (1 + k.groesse * 1.05f); wolf.transform.SetPositionAndRotation(wolfP, Quaternion.Slerp(wolf.transform.rotation, Quaternion.Euler(0, k.blick * Mathf.Rad2Deg, 0), 1 - Mathf.Exp(-8 * dt)));
            var c = Modelle.Clip(wolfA, k.laeuft || k.kaempft ? "Walking" : "Idle", "Idle"); if (c == null) return; wolfA[c].wrapMode = WrapMode.Loop; wolfA[c].speed = k.kaempft ? 2.4f : k.laeuft ? 1.5f / Mathf.Sqrt(k.groesse) * 1.3f : 1; if (!wolfA.IsPlaying(c)) wolfA.CrossFade(c, .25f);
        }
        void Voegel(float dt)
        {
            bool sturm = sp.sim.wetter == Wetter.Gewitter || sp.sim.Nacht > .7f; for (int i = 0; i < voegel.Length; i++) { float t = Time.time * (.10f + i * .012f) + i * 2.1f, r = 55 + i * 22; var m = new Vector3(-250 + i * 120, 0, -40 + i * 45 % 160); var p = m + new Vector3(Mathf.Cos(t) * r, 62 + i * 6 + Mathf.Sin(t * 2.3f) * 5, Mathf.Sin(t) * r); voegel[i].SetActive(!sturm); voegel[i].transform.SetPositionAndRotation(p, Quaternion.LookRotation(new Vector3(-Mathf.Sin(t), 0, Mathf.Cos(t))) * Quaternion.Euler(0, 0, -16)); }
        }
    }
}
