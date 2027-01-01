using System;
using System.Collections.Generic;
using System.Linq;

namespace Goetterhand
{
    public enum Tun { Denken, Gehen, Arbeiten, Abliefern, Beten, Schlafen, Kaempfen, Gehalten, Flug, Tot }
    public enum Vorrat { Holz, Erz, Nahrung }

    public sealed class Mensch
    {
        public int id, team; public string name; public Rolle rolle; public Kaempfer art; public float leben, maxLeben, blick, tempo; public int aussehen;
        public V2 p; public float hoehe; public Tun tun; public float zeit, takt, gefroren, wirr, restzeit = -1; public int menge; public Vorrat traegt;
        public List<V2> weg; public int wegI; public float stau; public V2 letzte;
        public Baum baum; public Bau bau; public Ort ort; public Mensch feind; public Bau ziel; public V2? posten; public bool ueberfall, gewaehlt;
        public Stadt stadt; public float vx, vy, vz; public bool Soldat => art != Kaempfer.Keiner; public bool Lebt => tun != Tun.Tot;
        public bool laeuft; public float gestorben;
    }
    public sealed class Bau
    {
        public int id, team; public BauArt art; public V2 p; public float dreh, leben, fortschritt, feuer, takt; public bool steht = true; public Stadt stadt;
        public readonly List<Kaempfer> schlange = new List<Kaempfer>(); public float ausbildung; public int arbeiter; public bool Fertig => fortschritt >= 1;
    }
    public sealed class Ort { public int id; public OrtArt art; public V2 p; public int team = -1; public float anspruch; public int stufe = 1; public int meine, fremde; public Stadt stadt; }
    public sealed class Stadt { public int id, stufe; public string name; public V2 p; public float glaube, truppZeit; public bool bekehrt; public float Radius => 30 + stufe * 7; }
    public sealed class Kreatur { public V2 p; public float blick, groesse = 1, laune = .8f, hunger, zeit, leben = 900, takt; public V2 ziel; public bool laeuft, kaempft; public string tut = "schaut sich um"; }
    public sealed class Schild { public V2 p; public float rest, r; }
    public enum Was { Meldung, Alarm, Treffer, Pfeil, Fels, Feuerkugel, Tod, Baumfall, Fertig, Zerstoert, Geburt, Wunder, Blitz, Erobert, Ertrag, Auftrag }
    public struct Ereignis { public Was was; public V2 a, b; public float h; public string text, id; }

    /// <summary>Die ganze Spiellogik, ohne Unity. Die Darstellung liest nur mit und reagiert auf Ereignisse.</summary>
    public sealed partial class Simulation
    {
        public readonly Welt welt; public readonly Wege wege; public readonly Wuerfel w;
        public readonly List<Mensch> leute = new List<Mensch>(); public readonly List<Bau> bauten = new List<Bau>(); public readonly List<Ort> orte = new List<Ort>();
        public readonly List<Stadt> staedte = new List<Stadt>(); public readonly List<Schild> schilde = new List<Schild>(); public readonly Kreatur kreatur;
        public readonly Queue<Ereignis> ereignisse = new Queue<Ereignis>();
        public readonly float[] vorrat = { 90, 25, 90 };
        public float glaube = 60, gesinnung, zeit, tag = .32f, tagTempo = 1, jahr; public int tagZahl = 1, welle; public bool sonneHaelt, gewonnen, verloren;
        public Wetter wetter = Wetter.Klar; public float wetterRest = 90, regen, schneefall, wolken, nebel, schnee, naesse; public float schwere = 1;
        public V2 Feuerstelle => welt.start; int naechsteId = 1; float geburt = 40, ueberfallIn = 470, sekunde, truppIn = 620; public int auftrag;
        public const float Tageslaenge = 300, Jahreslaenge = 960;
        public readonly Rolle[] wunsch = { Rolle.Holz, Rolle.Holz, Rolle.Nahrung, Rolle.Holz, Rolle.Nahrung, Rolle.Erz, Rolle.Nahrung, Rolle.Bau, Rolle.Gebet, Rolle.Bau };

        public Simulation(Welt welt, uint saat = 11)
        {
            this.welt = welt; w = new Wuerfel(saat); wege = new Wege(welt);
            kreatur = new Kreatur { p = welt.start + new V2(9, 6) }; kreatur.ziel = kreatur.p;
            for (int i = 0; i < 10; i++) NeuerMensch(0, welt.start + new V2(MathF.Cos(i * .63f) * 7, MathF.Sin(i * .63f) * 7), wunsch[i], Kaempfer.Keiner, null);
            foreach (var s in welt.staedte) BaueStadt(s.p, s.stufe, s.name);
            LegeOrte();
        }

        // ---------- Aufbau ----------
        public Mensch NeuerMensch(int team, V2 p, Rolle r, Kaempfer a, Stadt s)
        {
            var k = Daten.Kampf[a]; var m = new Mensch { id = naechsteId++, team = team, p = p, hoehe = welt.H(p), rolle = r, art = a, name = w.Aus(Daten.Namen), leben = k.leben, maxLeben = k.leben, tempo = k.tempo * w.Von(.93f, 1.07f), aussehen = w.Ganz(1000), stadt = s, zeit = w.Von(0, 1.5f), blick = w.Von(0, 6.28f), letzte = p };
            leute.Add(m); return m;
        }
        public Bau NeuerBau(string id, V2 p, float dreh, int team, bool fertig, Stadt s = null)
        {
            var a = Daten.Bauten[id]; var b = new Bau { id = naechsteId++, art = a, p = p, dreh = dreh, team = team, leben = a.leben, fortschritt = fertig ? 1 : 0, stadt = s }; bauten.Add(b); return b;
        }
        void BaueStadt(V2 p, int st, string name)
        {
            var s = new Stadt { id = staedte.Count, p = p, stufe = st, name = name }; staedte.Add(s);
            NeuerBau("pyramide", p, w.Von(0, 360), 1, true, s).leben = 900 + st * 500;
            int n = 5 + st * 3;
            for (int i = 0; i < n; i++) { float a = i * 6.283f / n, r = 20 + (i % 2) * 6 + st * 2; var b = NeuerBau(i % 4 == 0 ? (st > 1 ? "turm" : "schrein") : i % 4 == 2 ? "villa" : "haus", p + new V2(MathF.Cos(a) * r, MathF.Sin(a) * r), 90 - a * 57.3f + 180, 1, true, s); b.leben *= .8f + st * .25f; }
            for (int i = 0; i < 6 + st * 5; i++) Nachschub(s);
            if (st > 1) NeuerMensch(1, p + new V2(15, 2), Rolle.Soldat, Kaempfer.Haeuptling, s);
        }
        void Nachschub(Stadt s)
        {
            float q = w.Wert(); var a = s.stufe > 1 && q < .25f ? Kaempfer.Jaguar : q > .84f ? Kaempfer.Priester : Kaempfer.Krieger;
            float t = w.Von(0, 6.28f), r = w.Von(14, 18); NeuerMensch(1, s.p + new V2(MathF.Cos(t) * r, MathF.Sin(t) * r), Rolle.Soldat, a, s);
        }
        void LegeOrte()
        {
            void Neu(OrtArt a, V2 p) { var o = new Ort { id = orte.Count, art = a, p = p }; orte.Add(o); foreach (var s in staedte) if (V2.Abstand(s.p, p) < 85) { o.team = 1; o.anspruch = -1; o.stadt = s; } }
            Neu(OrtArt.Erzader, Nahe(welt.start + new V2(-52, 26))); Neu(OrtArt.Wildgrund, Nahe(welt.start + new V2(56, 38))); Neu(OrtArt.HeiligeQuelle, Nahe(welt.start + new V2(20, -66))); Neu(OrtArt.Erzader, Nahe(welt.start + new V2(76, -28)));
            for (int v = 0; v < 6000 && orte.Count < 36; v++)
            {
                var p = new V2(w.Von(-430, 430), w.Von(-400, 400)); if (!welt.Begehbar(p) || welt.H(p) < 1.8f || welt.H(p) > 26 || welt.Steigung(p.x, p.z) > .3f) continue;
                if (V2.Abstand(p, welt.start) < 100 || orte.Any(o => V2.Abstand(o.p, p) < 72) || staedte.Any(s => V2.Abstand(s.p, p) < s.Radius + 22)) continue;
                if (wege.Suche(welt.start, p) == null) continue;
                Neu((OrtArt)(orte.Count % 4), p);
            }
        }
        V2 Nahe(V2 p) { for (int i = 0; i < 200; i++) { var q = p + new V2(w.Von(-1, 1), w.Von(-1, 1)) * (i * .3f); if (welt.Begehbar(q) && welt.Steigung(q.x, q.z) < .3f) return q; } return p; }

        // ---------- Auskünfte ----------
        public bool Habe(string id) => bauten.Any(b => b.team == 0 && b.steht && b.Fertig && b.art.id == id);
        public int Zahl(string id) => bauten.Count(b => b.team == 0 && b.steht && b.Fertig && b.art.id == id);
        public int Lagerplatz => 200 + 250 * Zahl("lager");
        public int Wohnraum => 10 + bauten.Where(b => b.team == 0 && b.steht && b.Fertig).Sum(b => b.art.wohnen);
        public int Volk => leute.Count(m => m.team == 0 && m.Lebt && m.art != Kaempfer.Ahne);
        public int MaxGlaube => 100 + (Habe("tempel") ? 100 : 0) + 15 * Math.Min(6, Zahl("schrein"));
        public float Einfluss => 66 + (Habe("tempel") ? 32 : 0) + 12 * Math.Min(5, Zahl("schrein")) + Math.Min(40, tagZahl * 2);
        public Jahreszeit Zeit4 => (Jahreszeit)((int)(jahr * 4) % 4);
        public float Nacht => 1 - Welt.Weich(.21f, .29f, tag) * (1 - Welt.Weich(.73f, .81f, tag));
        public bool ImEinfluss(V2 p) => V2.Abstand(p, welt.start) < Einfluss || orte.Any(o => o.team == 0 && V2.Abstand(o.p, p) < 26) || staedte.Any(s => s.bekehrt && V2.Abstand(s.p, p) < s.Radius + 24);
        public int Arbeiter(Rolle r) => leute.Count(m => m.team == 0 && m.Lebt && m.rolle == r && !(r == Rolle.Soldat && m.art == Kaempfer.Ahne));
        public float ErnteFaktor { get { float f = Zeit4 switch { Jahreszeit.Fruehling => 1, Jahreszeit.Sommer => 1.2f, Jahreszeit.Herbst => 1.35f, _ => .18f }; if (Habe("muehle")) f *= 1.3f; if (Habe("wassermuehle")) f = f * 1.2f + .12f; return f * (1 + .3f * naesse); } }
        void Melde(Was x, V2 a, string t = null, string id = null, V2 b = default, float h = 0) { if (ereignisse.Count < 400) ereignisse.Enqueue(new Ereignis { was = x, a = a, b = b, text = t, id = id, h = h }); }

        /// <summary>Nennt den Grund, warum hier nicht gebaut werden kann, oder null.</summary>
        public string BauHindernis(BauArt a, V2 p, bool kosten = true)
        {
            if (kosten && vorrat[0] < a.holz) return "Es fehlt Holz"; if (kosten && vorrat[1] < a.erz) return "Es fehlt Erz";
            if (!ImEinfluss(p)) return "Außerhalb deines Einflusses"; if (!welt.Begehbar(p)) return "Hier kann niemand bauen";
            float hmin = 99, hmax = -99; for (int i = 0; i < 8; i++) { float h = welt.H(p + new V2(MathF.Cos(i * .785f), MathF.Sin(i * .785f)) * (a.radius * .8f)); hmin = MathF.Min(hmin, h); hmax = MathF.Max(hmax, h); }
            if (hmin < .3f) return "Zu nah am Wasser"; if (hmax - hmin > a.radius * .62f) return "Zu steil";
            bool m = a.id == "mauer" || a.id == "tor";
            foreach (var b in bauten) if (b.steht && V2.Abstand(b.p, p) < (m && (b.art.id == "mauer" || b.art.id == "tor") ? 6.6f : b.art.radius + a.radius)) return "Zu dicht an " + b.art.name;
            foreach (var o in orte) if (V2.Abstand(o.p, p) < a.radius + 6) return "Zu dicht an einem Ressourcenort";
            if (V2.Abstand(p, welt.start) < a.radius + 4.5f) return "Zu dicht am Lagerfeuer";
            return null;
        }
        public Bau Baue(string id, V2 p, float dreh)
        {
            var a = Daten.Bauten[id]; if (BauHindernis(a, p) != null) return null; vorrat[0] -= a.holz; vorrat[1] -= a.erz;
            foreach (var t in welt.BaeumeNahe(p, a.radius + 1.5f).ToList()) { t.lebt = false; t.nachwuchs = float.MaxValue; Melde(Was.Baumfall, t.p); }
            return NeuerBau(id, p, dreh, 0, false);
        }
        public string Ausbilden(Bau b, int i)
        {
            var x = b.art.ausbildung[i]; if (b.schlange.Count >= 5) return "Die Schlange ist voll"; if (Volk >= Wohnraum) return "Es fehlt Wohnraum";
            if (vorrat[0] < x.holz || vorrat[1] < x.erz || vorrat[2] < x.nahrung) return "Nicht genug Vorräte";
            vorrat[0] -= x.holz; vorrat[1] -= x.erz; vorrat[2] -= x.nahrung; b.schlange.Add(x.art); if (b.schlange.Count == 1) b.ausbildung = x.dauer; return null;
        }
        static Rolle OrtRolle(OrtArt a) => a == OrtArt.Erzader ? Rolle.Erz : a == OrtArt.UralterHain ? Rolle.Holz : a == OrtArt.Wildgrund ? Rolle.Nahrung : Rolle.Gebet;
        public void SetzeRolle(Rolle r, int richtung)
        {
            var l = leute.Where(m => m.team == 0 && m.Lebt && !m.Soldat);
            Mensch m2 = null;
            if (richtung > 0) { var von = new[] { Rolle.Holz, Rolle.Erz, Rolle.Nahrung, Rolle.Bau, Rolle.Gebet }.Where(x => x != r).OrderByDescending(Arbeiter).First(); m2 = l.FirstOrDefault(m => m.rolle == von); if (m2 != null) GibRolle(m2, r); }
            else { m2 = l.FirstOrDefault(m => m.rolle == r); if (m2 != null) GibRolle(m2, new[] { Rolle.Holz, Rolle.Erz, Rolle.Nahrung, Rolle.Bau, Rolle.Gebet }.Where(x => x != r).OrderBy(Arbeiter).First()); }
        }
        public void GibRolle(Mensch m, Rolle r) { if (m.Soldat) return; m.rolle = r; m.bau = null; m.baum = null; m.ort = null; m.posten = null; Denke(m, .1f); }
        /// <summary>Befehl an ausgewählte Leute: angreifen, Ort besetzen, arbeiten oder hingehen.</summary>
        public string Befehl(IEnumerable<Mensch> wer, V2 p)
        {
            var feind = leute.Where(m => m.team == 1 && m.Lebt && V2.Abstand(m.p, p) < 4).OrderBy(m => V2.Abstand(m.p, p)).FirstOrDefault(); var haus = bauten.Where(b => b.steht && V2.Abstand(b.p, p) < b.art.radius + 1.5f).FirstOrDefault(); var ort = orte.FirstOrDefault(o => V2.Abstand(o.p, p) < 8);
            string t = null; int i = 0;
            foreach (var m in wer)
            {
                if (m.team != 0 || !m.Lebt || m.tun == Tun.Gehalten || m.tun == Tun.Flug) continue; float a = i * 2.4f, r = MathF.Sqrt(i++) * 1.7f; var q = p + new V2(MathF.Cos(a) * r, MathF.Sin(a) * r);
                m.feind = null; m.ziel = null; m.ort = null; m.posten = q;
                if (feind != null || haus != null && haus.team == 1) { m.feind = feind; m.ziel = feind == null ? haus : null; m.posten = p; t = "Angriff!"; }
                else if (ort != null) { if (!m.Soldat) GibRolle(m, OrtRolle(ort.art)); m.ort = ort; m.posten = ort.p + new V2(MathF.Cos(a), MathF.Sin(a)) * (3 + r); t = ort.team == 0 ? Daten.OrtName[(int)ort.art] + " bewachen" : Daten.OrtName[(int)ort.art] + " beanspruchen"; }
                else if (haus != null && !m.Soldat) { m.posten = null; if (!haus.Fertig) GibRolle(m, Rolle.Bau); else if (haus.art.id == "farm") { GibRolle(m, Rolle.Nahrung); m.bau = haus; } else if (haus.art.id == "mine") { GibRolle(m, Rolle.Erz); m.bau = haus; } else if (haus.art.gruppe == Gruppe.Glaube) { GibRolle(m, Rolle.Gebet); m.bau = haus; } t = Daten.RolleName[(int)m.rolle]; }
                else if (!m.Soldat && welt.BaeumeNahe(p, 4).Any()) { m.posten = null; GibRolle(m, Rolle.Holz); m.baum = welt.BaeumeNahe(p, 6).First(); t = "Holz fällen"; }
                else t = "Hierher";
                Denke(m, 0);
            }
            return t;
        }

        // ---------- Takt ----------
        public void Schritt(float dt)
        {
            if (gewonnen || verloren) return; zeit += dt; Himmel(dt);
            for (int i = 0; i < leute.Count; i++) SchrittMensch(leute[i], dt);
            for (int i = leute.Count - 1; i >= 0; i--) if (leute[i].tun == Tun.Tot && zeit - leute[i].gestorben > 6) leute.RemoveAt(i);
            Abstand(); foreach (var b in bauten) SchrittBau(b, dt); bauten.RemoveAll(b => !b.steht); SchrittOrte(dt); SchrittKreatur(dt); SchrittWunder(dt); SchrittFeinde(dt);
            sekunde -= dt; if (sekunde <= 0) { sekunde = 1; JedeSekunde(); }
        }
        void Himmel(float dt)
        {
            if (!sonneHaelt) { float t = tag; tag += dt / Tageslaenge * tagTempo * (Nacht > .6f ? 1.6f : 1); if (tag >= 1) { tag -= 1; tagZahl++; } }
            var vorher = Zeit4; jahr = (jahr + dt / Jahreslaenge) % 1; if (Zeit4 != vorher) { Melde(Was.Meldung, default, Zeit4 switch { Jahreszeit.Sommer => "Der Sommer beginnt", Jahreszeit.Herbst => "Herbst: Zeit für die große Ernte", Jahreszeit.Winter => "Der Winter kommt. Die Felder ruhen", _ => "Frühling: Alles blüht" }); wetterRest = MathF.Min(wetterRest, 8); }
            wetterRest -= dt; if (wetterRest <= 0) NeuesWetter();
            void Zu(ref float v, float z, float r) { v += Welt.Klemm(z - v, -r * dt, r * dt); }
            bool re = wetter == Wetter.Regen || wetter == Wetter.Gewitter;
            Zu(ref regen, wetter == Wetter.Regen ? .7f : wetter == Wetter.Gewitter ? 1 : 0, .12f); Zu(ref schneefall, wetter == Wetter.Schnee ? 1 : 0, .1f); Zu(ref nebel, wetter == Wetter.Nebel ? 1 : 0, .08f);
            Zu(ref wolken, wetter == Wetter.Klar ? .1f : wetter == Wetter.Wolken ? .55f : wetter == Wetter.Nebel ? .5f : 1, .1f); Zu(ref naesse, re ? 1 : 0, re ? .05f : .012f);
            Zu(ref schnee, wetter == Wetter.Schnee ? 1 : Zeit4 == Jahreszeit.Winter ? .55f : 0, wetter == Wetter.Schnee ? .04f : .012f);
            if (wetter == Wetter.Gewitter && w.Wert() < dt * .16f)
            {
                var z = leute.Where(m => m.team == 1 && m.Lebt && m.ueberfall).ToList(); var p = z.Count > 0 && w.Wert() < .7f ? w.Aus(z).p : new V2(w.Von(-420, 420), w.Von(-420, 420));
                Melde(Was.Blitz, p, h: welt.H(p)); Schaden(p, 5, 45, 0);
            }
        }
        void NeuesWetter()
        {
            float q = w.Wert(); var z = Zeit4;
            SetzeWetter(z == Jahreszeit.Winter ? q < .42f ? Wetter.Schnee : q < .65f ? Wetter.Wolken : q < .75f ? Wetter.Nebel : Wetter.Klar
                : z == Jahreszeit.Herbst ? q < .3f ? Wetter.Regen : q < .4f ? Wetter.Gewitter : q < .58f ? Wetter.Nebel : q < .78f ? Wetter.Wolken : Wetter.Klar
                : q < .2f ? Wetter.Regen : q < (z == Jahreszeit.Sommer ? .32f : .25f) ? Wetter.Gewitter : q < .5f ? Wetter.Wolken : Wetter.Klar, w.Von(55, 120));
        }
        public void SetzeWetter(Wetter n, float dauer) { wetter = n; wetterRest = dauer; }

        void JedeSekunde()
        {
            int lp = Lagerplatz; for (int i = 0; i < 3; i++) vorrat[i] = Welt.Klemm(vorrat[i], 0, lp);
            int volk = Volk; vorrat[2] = MathF.Max(0, vorrat[2] - volk * .012f);
            if (vorrat[2] <= 0 && w.Wert() < .05f) { var m = leute.FirstOrDefault(x => x.team == 0 && x.Lebt && !x.Soldat); if (m != null) { Verletze(m, 12, null); Melde(Was.Alarm, m.p, "Dein Volk hungert!"); } }
            geburt -= Habe("taverne") ? 1.5f : 1;
            if (geburt <= 0) { geburt = 24; if (volk < Wohnraum && vorrat[2] > 25 && volk > 0) { vorrat[2] -= 10; var h = bauten.Where(b => b.team == 0 && b.Fertig && b.art.wohnen > 0).ToList(); var p = h.Count > 0 ? w.Aus(h).p + new V2(0, -5) : Feuerstelle + new V2(4, 0); var r = new[] { (Rolle.Holz, .26f), (Rolle.Nahrung, .32f), (Rolle.Erz, .16f), (Rolle.Bau, .12f), (Rolle.Gebet, .14f) }.OrderBy(x => Arbeiter(x.Item1) / x.Item2).First().Item1; var m = NeuerMensch(0, p, r, Kaempfer.Keiner, null); Melde(Was.Geburt, p, m.name + " gehört jetzt zu deinem Volk"); } }
            glaube = Welt.Klemm(glaube + .10f + .09f * Zahl("schrein"), 0, MaxGlaube);
            if (Habe("markt")) { int a = 0, b = 0; for (int i = 1; i < 3; i++) { if (vorrat[i] > vorrat[a]) a = i; if (vorrat[i] < vorrat[b]) b = i; } if (vorrat[a] > 80 && vorrat[a] > vorrat[b] * 2) { vorrat[a] -= 1.6f; vorrat[b] += 1; } }
            foreach (var t in welt.baeume) if (!t.lebt && t.nachwuchs < 1e6f) { t.nachwuchs -= 1 + naesse; if (t.nachwuchs <= 0) { t.lebt = true; t.holz = 14; } }
            foreach (var s in staedte) if (!s.bekehrt && s.glaube >= 100) Bekehre(s);
            if (volk == 0) { verloren = true; Melde(Was.Alarm, default, "Dein Volk ist ausgelöscht"); }
            if (staedte.All(s => s.bekehrt) && !gewonnen) { gewonnen = true; Melde(Was.Erobert, default, "Die ganze Insel glaubt an dich!"); }
            PruefeAuftrag();
        }
        public void Beeindrucke(V2 p, float punkte) { foreach (var s in staedte) if (!s.bekehrt) { float d = V2.Abstand(s.p, p) - s.Radius; if (d < 45) s.glaube = Welt.Klemm(s.glaube + punkte * (1 - Welt.Klemm(d / 45, 0, 1)) / (.6f + s.stufe * .4f), 0, 100); } }
        void Bekehre(Stadt s)
        {
            s.bekehrt = true; s.glaube = 100;
            foreach (var b in bauten) if (b.stadt == s) { b.team = 0; b.feuer = 0; }
            int i = 0; foreach (var m in leute.Where(m => m.stadt == s && m.Lebt).ToList()) { m.team = 0; m.ueberfall = false; m.stadt = null; m.ort = null; m.feind = null; m.ziel = null; if (m.art == Kaempfer.Krieger && i++ % 2 == 0) { m.art = Kaempfer.Keiner; m.rolle = (Rolle)(i % 5); m.maxLeben = 40; m.leben = 40; } else m.posten = m.p; }
            foreach (var o in orte) if (o.stadt == s) { o.stadt = null; o.team = 0; o.anspruch = 1; }
            Melde(Was.Erobert, s.p, s.name + " gehört jetzt zu dir!");
        }

        public static readonly (string titel, string text)[] Auftraege =
        {
            ("Die erste Gabe", "Greif einen Baum mit der linken Maustaste und lass ihn am Lagerfeuer fallen."), ("Ein Dach", "Baue ein Lagerhaus und ein Wohnhaus (Taste B)."),
            ("Brot", "Baue ein Kornfeld."), ("Das ist meins", "Schicke Leute zu einem Ressourcenort: Rahmen ziehen, dann Rechtsklick."), ("Himmlische Macht", "Wirke ein Wunder."),
            ("Zu den Waffen", "Baue eine Kaserne oder einen Schießplatz und bilde 4 Soldaten aus."), ("Glaube", "Errichte einen Tempel."), ("Die erste Stadt", "Gewinne eine Aztekenstadt: durch Wunder in ihrer Nähe oder mit Soldaten."), ("Herr der Insel", "Gewinne alle fünf Städte.")
        };
        public int gaben, gewirkt;
        void PruefeAuftrag()
        {
            bool ok = auftrag switch { 0 => gaben > 0, 1 => Habe("lager") && Habe("haus"), 2 => Habe("farm"), 3 => orte.Any(o => o.team == 0), 4 => gewirkt > 0, 5 => Arbeiter(Rolle.Soldat) >= 4, 6 => Habe("tempel"), 7 => staedte.Any(s => s.bekehrt), _ => false };
            if (!ok) return; Melde(Was.Auftrag, default, Auftraege[auftrag].titel + " erfüllt"); auftrag++; glaube = MathF.Min(MaxGlaube, glaube + 25);
        }
    }
}
