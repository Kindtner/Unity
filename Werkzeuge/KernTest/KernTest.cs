using System;
using System.Diagnostics;
using System.Linq;
using Goetterhand;

/// <summary>Spielt die Simulation ohne Unity durch: Aufruf mit Schwierigkeit und Minuten; "afk" spielt niemand.</summary>
static class KernTest
{
    static int Main(string[] arg)
    {
        float schwere = arg.Length > 0 ? float.Parse(arg[0], System.Globalization.CultureInfo.InvariantCulture) : 1; int minuten = arg.Length > 1 ? int.Parse(arg[1]) : 20; bool spielt = !(arg.Length > 2 && arg[2] == "afk");
        var uhr = Stopwatch.StartNew(); var welt = new Welt(); var s = new Simulation(welt) { schwere = schwere };
        int land = welt.hoehe.Count(h => h > .3f) * 4; Console.WriteLine($"Welt {uhr.ElapsedMilliseconds} ms, Land {land / 1000000f:0.00} km², Bäume {welt.baeume.Count}, Orte {s.orte.Count}, Gipfel {welt.hoehe.Max():0} m");
        foreach (var t in s.staedte) if (s.wege.Suche(welt.start, t.p) == null) { Console.WriteLine("FEHLER: kein Weg nach " + t.name); return 1; }
        var plan = new[] { "lager", "zelt", "farm", "haus", "schrein", "farm", "haus", "turm", "kaserne", "haus", "saegewerk", "mine", "farm", "schiessplatz", "tempel", "haus", "schmiede", "muehle", "lager", "villa", "grossturm", "villa", "farm", "taverne", "katapult", "markt", "brunnen", "villa", "wassermuehle", "burg", "villa", "villa" }; int pi = 0; uhr.Restart(); int schritte = 0; double laengster = 0; int meldungen = 0;
        for (int sek = 0; sek < minuten * 60 && !s.gewonnen && !s.verloren; sek++)
        {
            for (int i = 0; i < 20; i++) { double v = uhr.Elapsed.TotalMilliseconds; s.Schritt(.05f); schritte++; laengster = Math.Max(laengster, uhr.Elapsed.TotalMilliseconds - v); }
            while (s.ereignisse.Count > 0) { var e = s.ereignisse.Dequeue(); if (e.was == Was.Alarm || e.was == Was.Erobert && e.text != null && !e.text.Contains("gehört jetzt dir")) if (meldungen++ < 60) Console.WriteLine($"   {sek / 60}:{sek % 60:00} {e.text}"); }
            if (s.leute.Any(m => float.IsNaN(m.p.x))) { Console.WriteLine("FEHLER: NaN"); return 1; }
            if (spielt && sek % 3 == 0)
            {
                if (sek == 6) s.Aufschlag(true, welt.start, 5);
                if (pi < plan.Length && !s.bauten.Any(b => b.team == 0 && !b.Fertig)) { var a = Daten.Bauten[plan[pi]]; if (s.vorrat[0] >= a.holz && s.vorrat[1] >= a.erz) { bool ok = false; for (float r = 11; r < 80 && !ok; r += 3) for (float w = 0; w < 6.28f && !ok; w += .3f) ok = s.Baue(a.id, welt.start + new V2(MathF.Cos(w + r) * r, MathF.Sin(w + r) * r), 0) != null; if (!ok) Console.WriteLine("   kein Platz für " + a.name); pi++; } }
                foreach (var b in s.bauten) if (b.team == 0 && b.Fertig && b.stadt == null && b.art.ausbildung.Length > 0 && b.schlange.Count < 1 && s.Arbeiter(Rolle.Soldat) < s.Volk * .5f && s.vorrat[2] > 40) s.Ausbilden(b, sek % b.art.ausbildung.Length);
                if (sek > 80 && sek % 45 == 0) { var o = s.orte.Where(x => x.team != 0 && x.stadt == null).OrderBy(x => V2.Abstand(x.p, welt.start)).FirstOrDefault(); if (o != null && V2.Abstand(o.p, welt.start) < 230) s.Befehl(s.leute.Where(m => m.team == 0 && m.Lebt && m.posten == null && !m.Soldat && m.rolle != Rolle.Bau).Take(3).ToList(), o.p); }
                var f = s.leute.Where(m => m.ueberfall && m.Lebt && V2.Abstand(m.p, welt.start) < 70).ToList(); if (f.Count > 1 && s.glaube > 24) s.Wirke(s.glaube > 48 ? "feuer" : "blitz", f[0].p);
                else if (s.glaube > s.MaxGlaube * .9f) { var t = s.staedte.Where(x => !x.bekehrt).OrderBy(x => V2.Abstand(x.p, welt.start)).FirstOrDefault(); if (t != null) s.Wirke(new[] { "heilung", "regen", "hain", "frost" }[sek % 4], t.p); }
                var heer = s.leute.Where(m => m.team == 0 && m.Lebt && m.Soldat).ToList(); if (heer.Count >= 14 && sek % 60 == 0) { var t = s.staedte.Where(x => !x.bekehrt).OrderBy(x => V2.Abstand(x.p, welt.start)).FirstOrDefault(); if (t != null) { var z = s.bauten.Where(b => b.stadt == t && b.team == 1).OrderBy(b => V2.Abstand(b.p, welt.start)).FirstOrDefault(); if (z != null) s.Befehl(heer, z.p); } }
            }
            if (sek % 120 == 119) Console.WriteLine($"{(sek + 1) / 60,3} min Volk {s.Volk}/{s.Wohnraum} Soldaten {s.Arbeiter(Rolle.Soldat)} Holz {s.vorrat[0]:0} Erz {s.vorrat[1]:0} Nahrung {s.vorrat[2]:0} Glaube {s.glaube:0} Bauten {s.bauten.Count(b => b.team == 0 && b.stadt == null)} Orte {s.orte.Count(o => o.team == 0)} Welle {s.welle} Städte {string.Join("/", s.staedte.Select(x => x.bekehrt ? "ok" : x.glaube.ToString("0")))} {Daten.JahreszeitName[(int)s.Zeit4]}, {Daten.WetterName[(int)s.wetter]} Auftrag {s.auftrag} Baustelle {string.Join(",", s.bauten.Where(b => !b.Fertig).Select(b => b.art.name + b.fortschritt.ToString("0.0") + "@" + V2.Abstand(b.p, welt.start).ToString("0")))} Bauleute {string.Join(",", s.leute.Where(m => m.rolle == Rolle.Bau && m.team == 0).Take(4).Select(m => m.tun + (m.bau?.art.id ?? "") + m.zeit.ToString("0")))}");
        }
        Console.WriteLine($"Ende: gewonnen={s.gewonnen} verloren={s.verloren} | {uhr.Elapsed.TotalMilliseconds / schritte:0.000} ms je Schritt, längster {laengster:0.0} ms"); return 0;
    }
}
