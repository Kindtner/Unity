using System;
using System.Collections.Generic;
using System.Linq;

namespace Goetterhand
{
    public sealed partial class Simulation
    {
        // ---------- Leute ----------
        void Denke(Mensch m, float t) { m.tun = Tun.Denken; m.zeit = t; m.weg = null; m.laeuft = false; }
        bool GeheZu(Mensch m, V2 z, Tun danach = Tun.Gehen)
        {
            m.weg = wege.Suche(m.p, z); m.wegI = 0; m.stau = 0; m.letzte = m.p; if (m.weg == null) { Denke(m, 2); return false; }
            m.tun = danach; return true;
        }
        /// <summary>Ein Stück des Wegs gehen. Liefert true, wenn das Ziel bis auf nah erreicht ist.</summary>
        bool Laufe(Mensch m, float nah, float dt, float f = 1)
        {
            if (m.weg == null || m.wegI >= m.weg.Count) { m.laeuft = false; return true; }
            var z = m.weg[m.wegI]; bool letzter = m.wegI == m.weg.Count - 1; var d = z - m.p; float l = d.Laenge;
            if (l < (letzter ? nah : 1.6f)) { m.wegI++; if (letzter) { m.laeuft = false; return true; } return false; }
            float v = m.tempo * f * (1 - .35f * schnee) * (m.team == 1 && wetter == Wetter.Schnee ? .75f : 1) * (m.menge > 0 ? .85f : 1); var n = d * (1 / l);
            var q = m.p + n * MathF.Min(l, v * dt); if (!welt.Begehbar(q)) { var s = new V2(-n.z, n.x) * ((m.id & 1) * 2 - 1); q = m.p + (n * .3f + s) * (v * dt); if (!welt.Begehbar(q)) q = m.p; }
            m.p = q; m.hoehe = welt.H(q); Drehe(m, MathF.Atan2(n.x, n.z), dt); m.laeuft = true;
            m.stau += dt; if (m.stau > 3) { if (V2.Abstand(m.p, m.letzte) < 1.5f) { m.p += new V2(w.Von(-2, 2), w.Von(-2, 2)); if (!welt.Begehbar(m.p)) m.p = m.letzte; m.weg = null; m.laeuft = false; Denke(m, .5f); } m.stau = 0; m.letzte = m.p; }
            return false;
        }
        static void Drehe(Mensch m, float z, float dt) { float d = (z - m.blick) % 6.28318f; if (d > 3.14159f) d -= 6.28318f; if (d < -3.14159f) d += 6.28318f; m.blick += d * MathF.Min(1, dt * 9); }
        void Abstand()
        {
            // Nachbarn sanft auseinanderschieben
            var g = new Dictionary<int, Mensch>(); foreach (var m in leute) { if (!m.Lebt || m.tun == Tun.Gehalten || m.tun == Tun.Flug) continue; int k = (int)((m.p.x + 600) / 1.1f) * 4096 + (int)((m.p.z + 600) / 1.1f); if (!g.TryGetValue(k, out var o)) { g[k] = m; continue; } var d = m.p - o.p; var n = d.Laenge < .01f ? new V2(.7f, .7f) : d.Norm; var q = m.p + n * .05f; if (welt.Begehbar(q)) { m.p = q; m.hoehe = welt.H(q); } }
        }
        Mensch NaechsterFeind(Mensch m, float r) { Mensch b = null; float bd = r; foreach (var o in leute) { if (o.team == m.team || !o.Lebt || o.tun == Tun.Gehalten || o.tun == Tun.Flug) continue; float d = V2.Abstand(o.p, m.p); if (d < bd) { bd = d; b = o; } } return b; }
        Bau Sammelstelle(V2 p, Vorrat v) { Bau b = null; float bd = V2.Abstand(p, Feuerstelle); foreach (var q in bauten) if (q.team == 0 && q.Fertig && q.steht && (q.art.id == "lager" || q.art.id == "saegewerk" && v == Vorrat.Holz)) { float d = V2.Abstand(q.p, p); if (d < bd) { bd = d; b = q; } } return b; }

        void SchrittMensch(Mensch m, float dt)
        {
            if (m.tun == Tun.Tot || m.tun == Tun.Gehalten) return;
            if (m.restzeit > 0) { m.restzeit -= dt; if (m.restzeit <= 0) { Stirb(m, false); return; } }
            if (m.tun == Tun.Flug) { Fliege(m, dt); return; }
            if (m.gefroren > 0) { m.gefroren -= dt; m.laeuft = false; return; }
            m.takt -= dt; m.zeit -= dt;
            if (m.Soldat || m.ort != null && m.team == 0) { if (Kaempfe(m, dt)) return; }
            else if (m.tun != Tun.Schlafen && m.takt < -1.5f) { m.takt = 0; var f = NaechsterFeind(m, 4); if (f != null) { m.takt = 1.2f; Treffe(m, f); } }
            switch (m.tun)
            {
                case Tun.Denken: m.laeuft = false; if (m.zeit <= 0) Entscheide(m); break;
                case Tun.Gehen: if (Laufe(m, .8f, dt)) { m.zeit = w.Von(1.5f, 4); m.tun = Tun.Denken; } break;
                case Tun.Abliefern: if (Laufe(m, 4.2f, dt)) { Liefere(m); Denke(m, .3f); } break;
                case Tun.Schlafen: if (Laufe(m, 3, dt) && Nacht < .5f) Denke(m, w.Von(0, 4)); break;
                case Tun.Beten: if (Laufe(m, 1, dt)) { Drehe(m, Blick(m.p, m.bau?.p ?? Feuerstelle), dt); glaube = MathF.Min(MaxGlaube, glaube + dt * (Habe("tempel") ? .15f : .075f) * (m.bau != null ? 1.2f : 1)); if (m.zeit <= 0 || m.rolle != Rolle.Gebet) Denke(m, .2f); } break;
                case Tun.Arbeiten: Arbeite(m, dt); break;
            }
        }
        static float Blick(V2 a, V2 b) => MathF.Atan2(b.x - a.x, b.z - a.z);
        void Entscheide(Mensch m)
        {
            if (m.team == 1)
            {
                if (m.ueberfall) { var z = m.ort != null ? m.ort.p : m.ziel?.p ?? Feuerstelle; if (m.ort == null && (m.ziel == null || !m.ziel.steht)) { m.ziel = ZielFuer(m); z = m.ziel?.p ?? Feuerstelle; } if (V2.Abstand(m.p, z) > 5) GeheZu(m, z); else Denke(m, 1); return; }
                var s = m.stadt; var mitte = m.ort != null ? m.ort.p : s?.p ?? m.p; float a = w.Von(0, 6.28f), r = m.ort != null ? w.Von(3, 9) : w.Von(13, s?.Radius ?? 20); GeheZu(m, mitte + new V2(MathF.Cos(a) * r, MathF.Sin(a) * r)); return;
            }
            if (m.menge > 0) { Trage(m); return; }
            if (m.posten is V2 po) { if (V2.Abstand(m.p, po) > 2.5f) { if (!GeheZu(m, po)) m.posten = null; } else if (m.ort != null && m.ort.team == 0 && !m.Soldat) { if (m.ort.art == OrtArt.Erzader || m.ort.art == OrtArt.Wildgrund || m.ort.art == OrtArt.UralterHain) { m.tun = Tun.Arbeiten; m.zeit = 7; } else Denke(m, 3); } else { if (m.ort == null && !m.Soldat) m.posten = null; Denke(m, 2); } return; }
            if (m.Soldat) { m.posten = Feuerstelle + new V2(MathF.Cos(m.id), MathF.Sin(m.id)) * 16; return; }
            if (Nacht > .8f && m.id % 3 != 0 && m.rolle != Rolle.Gebet) { var h = bauten.Where(b => b.team == 0 && b.Fertig && b.art.wohnen > 0).OrderBy(b => V2.Abstand(b.p, m.p)).FirstOrDefault(); GeheZu(m, h != null ? h.p + new V2(MathF.Cos(m.id), MathF.Sin(m.id)) * (h.art.radius + 1) : Feuerstelle + new V2(MathF.Cos(m.id), MathF.Sin(m.id)) * 5, Tun.Schlafen); return; }
            if (m.rolle == Rolle.Bau || m.rolle != Rolle.Gebet && !leute.Any(o => o.team == 0 && o.rolle == Rolle.Bau && o.Lebt))
            {
                var b = bauten.Where(x => x.team == 0 && x.steht && (!x.Fertig || x.leben < x.art.leben * .9f && x.feuer <= 0)).OrderBy(x => V2.Abstand(x.p, m.p) + (x.Fertig ? 60 : 0)).FirstOrDefault();
                if (b != null) { m.bau = b; if (GeheZu(m, Rand(b, m), Tun.Arbeiten)) m.zeit = 30; return; }
            }
            var r2 = m.rolle == Rolle.Bau ? Rolle.Holz : m.rolle;
            switch (r2)
            {
                case Rolle.Gebet:
                    if (m.bau == null || !m.bau.steht || m.bau.art.gruppe != Gruppe.Glaube) m.bau = bauten.Where(b => b.team == 0 && b.Fertig && b.art.gruppe == Gruppe.Glaube && leute.Count(o => o.bau == b) < b.art.plaetze).OrderByDescending(b => b.art.plaetze).FirstOrDefault();
                    { float a = m.id * .9f, r = m.bau != null ? m.bau.art.radius + 2.5f : 4.5f + m.id % 3; GeheZu(m, (m.bau?.p ?? Feuerstelle) + new V2(MathF.Cos(a) * r, MathF.Sin(a) * r), Tun.Beten); m.zeit = 25; }
                    break;
                case Rolle.Holz: if (m.baum == null || !m.baum.lebt) m.baum = welt.NaechsterBaum(m.p, 260); if (m.baum != null && GeheZu(m, m.baum.p, Tun.Arbeiten)) m.zeit = 6.5f; else Denke(m, 3); break;
                case Rolle.Erz:
                    { var b = m.bau != null && m.bau.steht && m.bau.art.id == "mine" ? m.bau : FreierPlatz("mine", m); m.bau = b; if (b != null) { if (GeheZu(m, Rand(b, m), Tun.Arbeiten)) m.zeit = 6; return; } var o = orte.Where(x => x.art == OrtArt.Erzader && x.team != 1 && V2.Abstand(x.p, Feuerstelle) < 130).OrderBy(x => V2.Abstand(x.p, m.p)).FirstOrDefault(); if (o != null) { if (GeheZu(m, o.p + new V2(MathF.Cos(m.id), MathF.Sin(m.id)) * 4, Tun.Arbeiten)) m.zeit = 9; } else Denke(m, 4); }
                    break;
                case Rolle.Nahrung:
                    { var b = m.bau != null && m.bau.steht && m.bau.art.id == "farm" ? m.bau : FreierPlatz("farm", m); m.bau = b; if (b != null && ErnteFaktor > .3f) { float a = w.Von(0, 6.28f); if (GeheZu(m, b.p + new V2(MathF.Cos(a), MathF.Sin(a)) * w.Von(1, 5), Tun.Arbeiten)) m.zeit = 7; return; } m.bau = null; var o = orte.Where(x => x.art == OrtArt.Wildgrund && x.team != 1).OrderBy(x => V2.Abstand(x.p, m.p)).FirstOrDefault(); if (o != null && V2.Abstand(o.p, m.p) < 170) { if (GeheZu(m, o.p + new V2(MathF.Cos(m.id), MathF.Sin(m.id)) * 4, Tun.Arbeiten)) m.zeit = 8; } else Denke(m, 4); }
                    break;
            }
        }
        Bau FreierPlatz(string id, Mensch m) => bauten.Where(b => b.team == 0 && b.Fertig && b.steht && b.art.id == id && leute.Count(o => o != m && o.bau == b && o.Lebt) < b.art.plaetze).OrderBy(b => V2.Abstand(b.p, m.p)).FirstOrDefault();
        V2 Rand(Bau b, Mensch m) { float a = MathF.Atan2(m.p.z - b.p.z, m.p.x - b.p.x) + (m.id % 7 - 3) * .22f; return b.p + new V2(MathF.Cos(a), MathF.Sin(a)) * (b.art.radius + .8f); }
        void Arbeite(Mensch m, float dt)
        {
            if (m.weg != null && m.wegI < m.weg.Count) { m.zeit += dt; Laufe(m, 1.4f, dt); return; }
            if (m.ort != null && m.ort.team == 0 && m.posten != null) { if (m.zeit <= 0) { m.traegt = m.ort.art == OrtArt.Erzader ? Vorrat.Erz : m.ort.art == OrtArt.Wildgrund ? Vorrat.Nahrung : Vorrat.Holz; m.menge = 9; Trage(m); } return; }
            if (m.bau != null && (!m.bau.Fertig || m.rolle == Rolle.Bau) && m.bau.team == 0)
            {
                var b = m.bau; if (!b.steht) { m.bau = null; Denke(m, .2f); return; } Drehe(m, Blick(m.p, b.p), dt);
                float aufwand = 14 + (b.art.holz + b.art.erz) * .22f; if (!b.Fertig) { b.fortschritt += dt / aufwand; if (b.fortschritt >= 1) { b.fortschritt = 1; Melde(Was.Fertig, b.p, b.art.name + " ist fertig"); } } else b.leben = MathF.Min(b.art.leben, b.leben + dt * 9);
                if (b.Fertig && b.leben >= b.art.leben || m.zeit <= 0) { m.bau = null; Denke(m, .2f); } return;
            }
            if (m.rolle == Rolle.Holz || m.rolle == Rolle.Bau)
            {
                if (m.baum == null || !m.baum.lebt) { Denke(m, .2f); return; } Drehe(m, Blick(m.p, m.baum.p), dt);
                if (m.zeit <= 0) { m.menge = Habe("saegewerk") ? 9 : 6; m.traegt = Vorrat.Holz; m.baum.holz -= m.menge; if (m.baum.holz <= 0) { Faelle(m.baum); m.baum = null; } Trage(m); } return;
            }
            if (m.zeit > 0) return;
            if (m.rolle == Rolle.Erz) { m.traegt = Vorrat.Erz; m.menge = m.bau != null ? 7 : 4; Trage(m); }
            else if (m.rolle == Rolle.Nahrung) { m.traegt = Vorrat.Nahrung; m.menge = Math.Max(1, (int)MathF.Round(m.bau != null ? 7 * ErnteFaktor : 5)); Trage(m); }
            else Denke(m, .2f);
        }
        public void Faelle(Baum t) { t.lebt = false; t.nachwuchs = w.Von(260, 420); Melde(Was.Baumfall, t.p, id: t.id.ToString()); }
        void Trage(Mensch m) { var b = Sammelstelle(m.p, m.traegt); GeheZu(m, b?.p ?? Feuerstelle, Tun.Abliefern); if (b != null && m.weg != null && m.weg.Count > 0) m.weg[m.weg.Count - 1] = b.p + (m.p - b.p).Norm * (b.art.radius * .4f); }
        void Liefere(Mensch m) { vorrat[(int)m.traegt] += m.menge; m.menge = 0; }

        // ---------- Kampf ----------
        float Staerke(Mensch m) { float s = Daten.Kampf[m.art].schaden; if (m.team == 0 && Habe("schmiede")) s *= 1.35f; if (m.team == 1) s *= schwere; return s; }
        bool Kaempfe(Mensch m, float dt)
        {
            var k = Daten.Kampf[m.art];
            if (m.feind == null || !m.feind.Lebt || m.feind.team == m.team && m.wirr <= 0 || V2.Abstand(m.feind.p, m.p) > 34) { m.feind = null; if (m.zeit <= 0 || m.tun == Tun.Kaempfen || (m.id + (int)(zeit * 20)) % 10 == 0) m.feind = NaechsterFeind(m, m.Soldat ? 17 : 6); }
            if (m.wirr > 0) m.wirr -= dt;
            V2 zp; float nah;
            if (m.feind != null) { zp = m.feind.p; nah = k.reichweite; }
            else if (m.ziel != null && m.ziel.steht && m.ziel.team != m.team) { zp = m.ziel.p; nah = m.ziel.art.radius + MathF.Max(1, k.reichweite * .8f); }
            else { m.ziel = null; if (m.tun == Tun.Kaempfen) Denke(m, .3f); return false; }
            float d = V2.Abstand(zp, m.p);
            if (d > nah)
            {
                if (m.tun != Tun.Kaempfen || m.weg == null || m.wegI >= m.weg.Count || V2.Abstand(m.weg[m.weg.Count - 1], zp) > 4) { m.weg = wege.Suche(m.p, zp); m.wegI = 0; m.stau = 0; m.letzte = m.p; if (m.weg == null) { m.feind = null; m.ziel = null; Denke(m, 1); return false; } if (m.tun != Tun.Kaempfen) m.zeit = 40; m.tun = Tun.Kaempfen; }
                if (m.zeit < 0) { m.feind = null; m.ziel = null; if (!m.ueberfall) m.posten = m.Soldat ? m.posten : null; Denke(m, 3); return true; }
                Laufe(m, .5f, dt, 1.25f); return true;
            }
            m.tun = Tun.Kaempfen; m.zeit = 40; m.weg = null; m.laeuft = false; Drehe(m, Blick(m.p, zp), dt);
            if (m.takt <= 0) { m.takt = k.takt * w.Von(.9f, 1.15f); if (m.feind != null) Treffe(m, m.feind); else { Melde(k.reichweite > 5 ? m.art == Kaempfer.Priester ? Was.Feuerkugel : Was.Pfeil : Was.Treffer, m.p, null, null, zp, m.hoehe + 1.5f); SchadeBau(m.ziel, Staerke(m) * .8f); if (m.art == Kaempfer.Priester && w.Wert() < .2f) m.ziel.feuer = MathF.Max(m.ziel.feuer, 10); } }
            return true;
        }
        void Treffe(Mensch a, Mensch z) { var k = Daten.Kampf[a.art]; Melde(k.reichweite > 5 ? a.art == Kaempfer.Priester ? Was.Feuerkugel : Was.Pfeil : Was.Treffer, a.p, null, null, z.p, a.hoehe + 1.5f); Verletze(z, Staerke(a) * w.Von(.8f, 1.2f), a); if (z.Lebt && z.Soldat && z.feind == null) z.feind = a; }
        bool Geschuetzt(V2 p, int team) => team == 0 && schilde.Any(s => V2.Abstand(s.p, p) < s.r);
        public void Verletze(Mensch m, float s, Mensch von) { if (!m.Lebt || Geschuetzt(m.p, m.team)) return; m.leben -= s; if (m.leben <= 0) Stirb(m, true); }
        void Stirb(Mensch m, bool kampf) { m.tun = Tun.Tot; m.gestorben = zeit; m.laeuft = false; Melde(Was.Tod, m.p, m.team == 0 && m.art != Kaempfer.Ahne ? m.name + " ist gestorben" : null, h: m.hoehe); if (kampf && m.team == 1) { if (m.stadt != null && !m.stadt.bekehrt) m.stadt.glaube = MathF.Min(100, m.stadt.glaube + (m.art == Kaempfer.Haeuptling ? 22 : 1.1f / m.stadt.stufe)); } }
        void SchadeBau(Bau b, float s) { if (!b.steht || Geschuetzt(b.p, b.team)) return; b.leben -= s; if (b.leben <= 0) { b.steht = false; Melde(Was.Zerstoert, b.p, b.team == 0 ? b.art.name + " wurde zerstört" : null, h: welt.H(b.p)); if (b.stadt != null && !b.stadt.bekehrt) b.stadt.glaube = MathF.Min(100, b.stadt.glaube + (b.art.id == "pyramide" ? 60 : 9f / b.stadt.stufe)); } }
        /// <summary>Flächenschaden; team 0 = Schaden durch den Gott (trifft auch eigene Leute, aber schwächer).</summary>
        public void Schaden(V2 p, float r, float s, float bauFaktor) { foreach (var m in leute) { float d = V2.Abstand(m.p, p); if (d < r && m.Lebt) Verletze(m, s * (1 - .6f * d / r) * (m.team == 0 ? .5f : 1), null); } if (bauFaktor > 0) foreach (var b in bauten) { float d = V2.Abstand(b.p, p) - b.art.radius; if (d < r) SchadeBau(b, s * bauFaktor * (1 - .5f * MathF.Max(0, d) / r) * (b.team == 0 ? .4f : 1)); } }

        void SchrittBau(Bau b, float dt)
        {
            if (!b.steht) return;
            if (b.feuer > 0) { b.feuer -= dt * (1 + 4 * regen); SchadeBau(b, dt * 7); if (Habe("brunnen") && b.team == 0) b.feuer -= dt; }
            if (!b.Fertig) return; b.takt -= dt;
            if (b.art.schaden > 0 && b.takt <= 0)
            {
                b.takt = .3f; Mensch z = null; float bd = b.art.reichweite; foreach (var m in leute) if (m.team != b.team && m.Lebt && m.tun != Tun.Flug) { float d = V2.Abstand(m.p, b.p); if (d < bd) { bd = d; z = m; } }
                if (z != null) { bool kat = b.art.id == "katapult"; b.takt = kat ? 4 : 1.5f; Melde(kat ? Was.Fels : Was.Pfeil, b.p, null, null, z.p, welt.H(b.p) + b.art.groesse * 1.1f); float s = b.art.schaden * (b.team == 1 ? schwere * .7f : 1); if (kat) { foreach (var m in leute) if (m.team != b.team && m.Lebt && V2.Abstand(m.p, z.p) < 5) Verletze(m, s, null); } else Verletze(z, s, null); }
            }
            if (b.art.id == "brunnen") foreach (var m in leute) if (m.team == 0 && m.Lebt && m.leben < m.maxLeben && V2.Abstand(m.p, b.p) < 22) m.leben = MathF.Min(m.maxLeben, m.leben + dt * 2.5f);
            if (b.schlange.Count > 0 && b.team == 0) { b.ausbildung -= dt; if (b.ausbildung <= 0) { var a = b.schlange[0]; b.schlange.RemoveAt(0); var m = NeuerMensch(0, b.p + new V2(0, -b.art.radius - 2), Rolle.Soldat, a, null); m.posten = b.p + new V2(w.Von(-7, 7), -b.art.radius - w.Von(4, 9)); Melde(Was.Meldung, b.p, Daten.Kampf[a].name + " " + m.name + " ist bereit"); if (b.schlange.Count > 0) foreach (var x in b.art.ausbildung) if (x.art == b.schlange[0]) b.ausbildung = x.dauer; } }
        }

        // ---------- Ressourcenorte ----------
        void SchrittOrte(float dt)
        {
            foreach (var o in orte)
            {
                o.meine = o.fremde = 0; foreach (var m in leute) if (m.Lebt && m.tun != Tun.Flug && m.tun != Tun.Gehalten && V2.Abstand(m.p, o.p) < 12) { if (m.team == 0) o.meine++; else o.fremde++; }
                float v = o.anspruch; if (o.meine > 0 && o.fremde == 0) v += dt * .045f * Math.Min(5, o.meine); else if (o.fremde > 0 && o.meine == 0) v -= dt * .05f * Math.Min(5, o.fremde); else if (o.meine == 0) { float z = o.team == 0 ? 1 : o.team == 1 ? -1 : 0; v += Welt.Klemm(z - v, -dt * .02f, dt * .02f); }
                v = Welt.Klemm(v, -1, 1);
                if (v >= 1 && o.team != 0) { o.team = 0; o.stadt = null; Melde(Was.Erobert, o.p, Daten.OrtName[(int)o.art] + " gehört jetzt dir"); glaube = MathF.Min(MaxGlaube, glaube + 8); }
                if (v <= -1 && o.team != 1) { if (o.team == 0) Melde(Was.Alarm, o.p, Daten.OrtName[(int)o.art] + " verloren!"); o.team = 1; o.stufe = 1; }
                if (o.team == 0 && v < 0) { o.team = -1; o.stufe = 1; Melde(Was.Alarm, o.p, Daten.OrtName[(int)o.art] + " verloren!"); }
                if (o.team == 1 && v > 0) { o.team = -1; o.stadt = null; }
                o.anspruch = v;
                if (o.team == 0) { float e = dt * .22f * o.stufe; if (o.art == OrtArt.Erzader) vorrat[1] += e; else if (o.art == OrtArt.UralterHain) vorrat[0] += e; else if (o.art == OrtArt.Wildgrund) vorrat[2] += e; else glaube = MathF.Min(MaxGlaube, glaube + e * .8f); }
            }
        }
        public string BaueAussenposten(Ort o) { if (o.team != 0) return "Der Ort gehört dir nicht"; if (o.stufe > 1) return "Der Außenposten steht schon"; if (vorrat[0] < 40 || vorrat[1] < 20) return "Kostet 40 Holz und 20 Erz"; vorrat[0] -= 40; vorrat[1] -= 20; o.stufe = 2; Melde(Was.Fertig, o.p, "Außenposten errichtet: doppelter Ertrag"); return null; }

        // ---------- Gegner ----------
        Bau ZielFuer(Mensch m) => bauten.Where(b => b.team == 0 && b.steht && b.stadt == null && b.art.id != "mauer" && b.art.id != "tor").OrderBy(b => V2.Abstand(b.p, m.p)).FirstOrDefault();
        void SchrittFeinde(float dt)
        {
            ueberfallIn -= dt; truppIn -= dt;
            if (ueberfallIn <= 0)
            {
                welle++; ueberfallIn = w.Von(190, 250) / schwere; int n = (int)((2 + welle * 1.5f) * schwere); var s = staedte.Where(x => !x.bekehrt).OrderBy(x => V2.Abstand(x.p, Feuerstelle) + w.Von(0, 260)).FirstOrDefault(); if (s == null) return;
                Sende(s, Math.Min(n, 30), null); Melde(Was.Alarm, s.p, "Überfall aus " + s.name + "!");
            }
            if (truppIn <= 0)
            {
                truppIn = w.Von(150, 220) / schwere; var l = orte.Where(o => o.team == 0 && V2.Abstand(o.p, Feuerstelle) > 70).ToList(); if (l.Count == 0) return; var o2 = w.Aus(l); var s = staedte.Where(x => !x.bekehrt).OrderBy(x => V2.Abstand(x.p, o2.p)).FirstOrDefault(); if (s == null) return;
                Sende(s, 2 + Math.Min(5, welle / 2), o2); Melde(Was.Alarm, o2.p, Daten.OrtName[(int)o2.art] + " in Gefahr: Krieger aus " + s.name);
            }
            foreach (var s in staedte) { if (s.bekehrt) continue; s.truppZeit -= dt; if (s.truppZeit <= 0) { s.truppZeit = 26 / schwere; if (leute.Count(m => m.stadt == s && m.Lebt) < 7 + s.stufe * 6) Nachschub(s); } }
        }
        void Sende(Stadt s, int n, Ort o) { var l = leute.Where(m => m.stadt == s && m.Lebt && !m.ueberfall && m.art != Kaempfer.Haeuptling).Take(n).ToList(); while (l.Count < n) { Nachschub(s); l.Add(leute[leute.Count - 1]); } foreach (var m in l) { m.ueberfall = true; m.ort = o; m.ziel = null; Denke(m, w.Von(0, 2)); } }

        // ---------- Hand ----------
        public void Greife(Mensch m) { m.tun = Tun.Gehalten; m.weg = null; m.laeuft = false; }
        /// <summary>Loslassen mit Schwung (Meter je Sekunde).</summary>
        public void Lasse(Mensch m, V2 p, float h, float vx, float vy, float vz) { m.p = p; m.hoehe = h; m.vx = vx; m.vy = vy; m.vz = vz; m.tun = Tun.Flug; }
        void Fliege(Mensch m, float dt)
        {
            m.vy -= 18 * dt; m.p += new V2(m.vx, m.vz) * dt; m.hoehe += m.vy * dt; float b = welt.H(m.p); if (m.hoehe > MathF.Max(b, -1)) return;
            float wucht = MathF.Sqrt(m.vx * m.vx + m.vy * m.vy + m.vz * m.vz); m.hoehe = b; m.vx = m.vy = m.vz = 0;
            if (b < -.4f) { Verletze(m, 999, null); return; }
            if (!welt.Begehbar(m.p)) m.p = Nahe(m.p); Denke(m, .8f); if (wucht > 13) { Verletze(m, (wucht - 13) * 5, null); if (m.team == 0) gesinnung = MathF.Max(-100, gesinnung - 1); return; }
            if (m.team == 0 && !m.Soldat) Zuweisen(m);
            else if (m.team == 0) m.posten = m.p;
            else if (ImEinfluss(m.p) && m.leben < m.maxLeben * .5f) { m.team = 0; m.art = Kaempfer.Keiner; m.rolle = Rolle.Gebet; m.ueberfall = false; if (m.stadt != null) m.stadt.glaube = MathF.Min(100, m.stadt.glaube + 4); m.stadt = null; m.leben = m.maxLeben = 40; gesinnung += 1; Melde(Was.Meldung, m.p, m.name + " schließt sich dir an"); }
        }
        void Zuweisen(Mensch m)
        {
            Rolle? r = null; var b = bauten.Where(x => x.team == 0 && x.steht && V2.Abstand(x.p, m.p) < x.art.radius + 3).FirstOrDefault(); var o = orte.FirstOrDefault(x => V2.Abstand(x.p, m.p) < 10);
            if (b != null) { if (!b.Fertig) r = Rolle.Bau; else if (b.art.id == "farm") r = Rolle.Nahrung; else if (b.art.id == "mine") r = Rolle.Erz; else if (b.art.gruppe == Gruppe.Glaube) r = Rolle.Gebet; else if (b.art.id == "saegewerk") r = Rolle.Holz; }
            else if (o != null) { GibRolle(m, OrtRolle(o.art)); m.ort = o; m.posten = o.p + (m.p - o.p).Norm * 4; Melde(Was.Meldung, m.p, m.name + " beansprucht: " + Daten.OrtName[(int)o.art]); return; }
            else if (V2.Abstand(m.p, Feuerstelle) < 6) r = Rolle.Gebet; else if (welt.BaeumeNahe(m.p, 5).Any()) r = Rolle.Holz;
            if (r is Rolle q) { GibRolle(m, q); if (b != null && b.Fertig) m.bau = b; Melde(Was.Meldung, m.p, m.name + ": " + Daten.RolleName[(int)q]); }
        }
        /// <summary>Ein Baum oder Fels ist aufgeschlagen: liefert am Lager Rohstoff, sonst Schaden.</summary>
        public void Aufschlag(bool baum, V2 p, float wucht)
        {
            bool lager = V2.Abstand(p, Feuerstelle) < 9 || bauten.Any(b => b.team == 0 && b.Fertig && (b.art.id == "lager" || b.art.id == "saegewerk") && V2.Abstand(b.p, p) < b.art.radius + 4);
            if (lager) { int i = baum ? 0 : 1; vorrat[i] = MathF.Min(Lagerplatz, vorrat[i] + 14); gaben++; Melde(Was.Ertrag, p, "+14 " + (baum ? "Holz" : "Erz"), h: welt.H(p)); return; }
            if (wucht > 9) { Schaden(p, 4, wucht * (baum ? 2.2f : 4), 1.2f); foreach (var s in staedte) if (!s.bekehrt && V2.Abstand(s.p, p) < s.Radius) Beeindrucke(p, 1.5f); }
        }

        // ---------- Kreatur ----------
        void SchrittKreatur(float dt)
        {
            var k = kreatur; k.zeit -= dt; k.takt -= dt; k.hunger = MathF.Min(1, k.hunger + dt * .0022f); k.groesse = MathF.Min(3.2f, k.groesse + dt * .00055f * (k.hunger < .7f ? 1 : 0)); k.leben = MathF.Min(900 * k.groesse, k.leben + dt * 4);
            Mensch f = null; float bd = 46; foreach (var m in leute) if (m.team == 1 && m.Lebt && m.tun != Tun.Gehalten && (m.ueberfall || V2.Abstand(m.p, k.p) < 12)) { float d = V2.Abstand(m.p, k.p); if (d < bd) { bd = d; f = m; } }
            k.kaempft = false;
            if (f != null) { k.ziel = f.p; k.tut = "kämpft"; if (bd < 2.6f + k.groesse) { k.kaempft = true; if (k.takt <= 0) { k.takt = 1.3f; Melde(Was.Treffer, k.p, null, null, f.p, f.hoehe); Verletze(f, 24 * k.groesse, null); } } }
            else if (k.zeit <= 0)
            {
                k.zeit = w.Von(6, 14); float q = w.Wert();
                if (k.hunger > .6f && vorrat[2] > 30) { vorrat[2] -= 8; k.hunger = 0; k.ziel = Feuerstelle + new V2(5, 3); k.tut = "frisst aus dem Vorrat"; }
                else if (k.laune > .5f && q < .3f) { foreach (var b in bauten) if (b.team == 0 && !b.Fertig) { b.fortschritt = MathF.Min(.99f, b.fortschritt + .12f); k.ziel = b.p + new V2(b.art.radius + 2, 0); k.tut = "hilft beim Bauen"; break; } }
                else { k.ziel = Nahe(Feuerstelle + new V2(w.Von(-42, 42), w.Von(-42, 42))); k.tut = q < .6f ? "streunt umher" : "spielt"; }
            }
            var v = k.ziel - k.p; float l = v.Laenge; k.laeuft = l > 2.2f + k.groesse; if (k.laeuft && !k.kaempft) { var n = v * (1 / l); var p = k.p + n * (dt * (f != null ? 8.5f : 4)); if (!welt.Begehbar(p)) { k.ziel = k.p; k.laeuft = false; } else k.p = p; float d = (MathF.Atan2(n.x, n.z) - k.blick) % 6.28318f; if (d > 3.14159f) d -= 6.28318f; if (d < -3.14159f) d += 6.28318f; k.blick += d * MathF.Min(1, dt * 5); }
        }
        public void Streichle() { kreatur.laune = MathF.Min(1, kreatur.laune + .15f); kreatur.tut = "freut sich"; gesinnung = MathF.Min(100, gesinnung + .5f); }

        // ---------- Wunder ----------
        sealed class Wirkung { public string id; public V2 p; public float t, rest; public bool los; }
        readonly List<Wirkung> wirkungen = new List<Wirkung>();
        /// <summary>Wunder wirken; liefert den Grund, falls es nicht geht.</summary>
        public string Wirke(string id, V2 p)
        {
            var a = Daten.FindeWunder(id); if (glaube < a.kosten) return "Nicht genug Glaube"; 
            if (a.radius > 0 && id != "ahnen" && a.gesinnung > 0 && !ImEinfluss(p) && !staedte.Any(s => V2.Abstand(s.p, p) < s.Radius + 45)) return "Zu weit weg: nur in deinem Einfluss oder bei einer Stadt";
            glaube -= a.kosten; gesinnung = Welt.Klemm(gesinnung + a.gesinnung, -100, 100); gewirkt++; Beeindrucke(p, 1.4f + a.kosten * .075f); Melde(Was.Wunder, p, null, id, h: welt.H(p)); var wi = new Wirkung { id = id, p = p };
            switch (id)
            {
                case "regen": wi.rest = 14; naesse = MathF.Min(1, naesse + .3f); break;
                case "heilung": foreach (var m in leute) if (m.team == 0 && m.Lebt && V2.Abstand(m.p, p) < a.radius) m.leben = m.maxLeben; kreatur.leben = V2.Abstand(kreatur.p, p) < a.radius ? 900 * kreatur.groesse : kreatur.leben; break;
                case "hain": foreach (var t in welt.baeume) if (!t.lebt && t.nachwuchs < 1e6f && V2.Abstand(t.p, p) < a.radius * 1.6f) { t.lebt = true; t.holz = 14; } vorrat[0] = MathF.Min(Lagerplatz, vorrat[0] + 25); break;
                case "manna": vorrat[2] = MathF.Min(Lagerplatz, vorrat[2] + 70); break;
                case "segen": foreach (var b in bauten) if (b.team == 0 && V2.Abstand(b.p, p) < a.radius) { if (!b.Fertig) { b.fortschritt = 1; Melde(Was.Fertig, b.p, b.art.name + " ist fertig"); } b.leben = b.art.leben; b.feuer = 0; } break;
                case "schild": schilde.Add(new Schild { p = p, r = a.radius, rest = 25 }); break;
                case "blitz": Melde(Was.Blitz, p, h: welt.H(p)); Schaden(p, a.radius, 95, 1.2f); break;
                case "feuer": wi.rest = 1; break;
                case "frost": foreach (var m in leute) if (m.team == 1 && V2.Abstand(m.p, p) < a.radius) m.gefroren = 9; break;
                case "ahnen": for (int i = 0; i < 4; i++) { var m = NeuerMensch(0, Nahe(p + new V2(MathF.Cos(i * 1.57f), MathF.Sin(i * 1.57f)) * 3), Rolle.Soldat, Kaempfer.Ahne, null); m.restzeit = 45; m.posten = p; } break;
                case "sonne": SetzeWetter(Wetter.Klar, 100); break; case "gewitter": SetzeWetter(Wetter.Gewitter, 50); break; case "schneefall": SetzeWetter(Wetter.Schnee, 60); break;
                case "jahr": jahr = (MathF.Floor(jahr * 4) + 1.002f) / 4 % 1; wetterRest = 5; Melde(Was.Meldung, p, Daten.JahreszeitName[(int)Zeit4]); break;
                case "erdbeben": wi.rest = 5; break; case "meteor": wi.rest = 2.6f; break;
            }
            if (wi.rest > 0) wirkungen.Add(wi); return null;
        }
        void SchrittWunder(float dt)
        {
            foreach (var s in schilde) s.rest -= dt; schilde.RemoveAll(s => s.rest <= 0);
            foreach (var x in wirkungen)
            {
                x.rest -= dt; x.t += dt; var a = Daten.FindeWunder(x.id);
                if (x.id == "regen") { foreach (var b in bauten) if (V2.Abstand(b.p, x.p) < a.radius) { b.feuer = 0; if (b.team == 0 && b.art.id == "farm" && b.Fertig) vorrat[2] += dt * 1.6f; } }
                else if (x.id == "erdbeben") Schaden(x.p, a.radius, 16 * dt, 7);
                else if (x.rest <= 0 && !x.los) { x.los = true; Melde(Was.Fels, x.p, "einschlag", x.id, x.p, welt.H(x.p)); Schaden(x.p, a.radius, x.id == "meteor" ? 400 : 85, x.id == "meteor" ? 1.5f : 1); foreach (var b in bauten) if (V2.Abstand(b.p, x.p) < a.radius + b.art.radius) b.feuer = 12; foreach (var t in welt.BaeumeNahe(x.p, a.radius * .6f).ToList()) Faelle(t); }
            }
            wirkungen.RemoveAll(x => x.rest <= 0);
        }
    }
}
