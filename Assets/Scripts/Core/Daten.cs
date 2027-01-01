using System.Collections.Generic;

namespace Goetterhand
{
    public enum Rolle { Holz, Erz, Nahrung, Bau, Gebet, Soldat }
    public enum Kaempfer { Keiner, Hoplit, Bogen, Reiter, Krieger, Jaguar, Priester, Haeuptling, Ahne }
    public enum Jahreszeit { Fruehling, Sommer, Herbst, Winter }
    public enum Wetter { Klar, Wolken, Regen, Gewitter, Schnee, Nebel }
    public enum Gruppe { Wohnen, Wirtschaft, Militaer, Glaube }

    /// <summary>Werte eines Gebäudes. Modellnamen enden in _blue/_red, wenn es beide Farben gibt.</summary>
    public sealed class BauArt
    {
        public string id, name, text, modell; public Gruppe gruppe; public int holz, erz, wohnen, plaetze; public float radius, groesse, leben, reichweite, schaden;
        public (Kaempfer art, int holz, int erz, int nahrung, float dauer)[] ausbildung = System.Array.Empty<(Kaempfer, int, int, int, float)>();
    }
    public sealed class WunderArt
    {
        public string id, name, text; public int kosten; public float radius; public float gesinnung; public char taste;
    }
    public struct KampfWert { public string name; public float leben, schaden, reichweite, takt, tempo; }

    public static class Daten
    {
        static BauArt B(string id, string name, Gruppe g, string m, float gr, float r, int h, int e, float l, string t) =>
            new BauArt { id = id, name = name, gruppe = g, modell = m, groesse = gr, radius = r, holz = h, erz = e, leben = l, text = t };
        public static readonly Dictionary<string, BauArt> Bauten = new Dictionary<string, BauArt>();
        public static readonly List<WunderArt> Wunder = new List<WunderArt>();
        public static readonly Dictionary<Kaempfer, KampfWert> Kampf = new Dictionary<Kaempfer, KampfWert>
        {
            [Kaempfer.Keiner] = new KampfWert { name = "Dorfbewohner", leben = 40, schaden = 4, reichweite = 1.6f, takt = 1.2f, tempo = 3.4f },
            [Kaempfer.Hoplit] = new KampfWert { name = "Hoplit", leben = 130, schaden = 15, reichweite = 2, takt = 1.1f, tempo = 3.5f },
            [Kaempfer.Bogen] = new KampfWert { name = "Bogenschütze", leben = 70, schaden = 13, reichweite = 21, takt = 1.7f, tempo = 3.6f },
            [Kaempfer.Reiter] = new KampfWert { name = "Reiter", leben = 170, schaden = 21, reichweite = 2.6f, takt = 1.1f, tempo = 7.2f },
            [Kaempfer.Krieger] = new KampfWert { name = "Azteke", leben = 75, schaden = 10, reichweite = 2, takt = 1.2f, tempo = 3.5f },
            [Kaempfer.Jaguar] = new KampfWert { name = "Jaguarkrieger", leben = 120, schaden = 17, reichweite = 2, takt = 1, tempo = 4.4f },
            [Kaempfer.Priester] = new KampfWert { name = "Feuerpriester", leben = 80, schaden = 15, reichweite = 18, takt = 2, tempo = 3.2f },
            [Kaempfer.Haeuptling] = new KampfWert { name = "Häuptling", leben = 620, schaden = 34, reichweite = 2.6f, takt = 1.3f, tempo = 3.4f },
            [Kaempfer.Ahne] = new KampfWert { name = "Ahnengeist", leben = 110, schaden = 22, reichweite = 2.2f, takt = .9f, tempo = 5 },
        };

        static Daten()
        {
            void Neu(BauArt b) => Bauten[b.id] = b;
            BauArt a;
            a = B("zelt", "Unterstand", Gruppe.Wohnen, "tent", 8, 3, 18, 0, 90, "Schnell gebaut. Platz für 3."); a.wohnen = 3; Neu(a);
            a = B("haus", "Wohnhaus", Gruppe.Wohnen, "building_home_A", 8, 4.4f, 40, 8, 200, "Platz für 5. Familien bekommen Kinder."); a.wohnen = 5; Neu(a);
            a = B("villa", "Stadthaus", Gruppe.Wohnen, "building_home_B", 8.5f, 5.4f, 75, 40, 320, "Platz für 10."); a.wohnen = 10; Neu(a);
            a = B("brunnen", "Brunnen", Gruppe.Wohnen, "building_well", 6, 2.8f, 15, 20, 160, "Heilt Verletzte in der Nähe und löscht Brände."); Neu(a);
            a = B("taverne", "Taverne", Gruppe.Wohnen, "building_tavern", 8.5f, 6, 70, 30, 260, "Gute Laune: Familien wachsen um die Hälfte schneller."); Neu(a);

            a = B("lager", "Lagerhaus", Gruppe.Wirtschaft, "lager", 7, 4.5f, 35, 0, 220, "Sammelstelle. Erhöht das Lager um 250."); Neu(a);
            a = B("farm", "Kornfeld", Gruppe.Wirtschaft, "building_grain", 7.5f, 7, 25, 0, 120, "Bis zu 4 Leute ernten hier Korn. Im Winter ruht das Feld."); a.plaetze = 4; Neu(a);
            a = B("muehle", "Windmühle", Gruppe.Wirtschaft, "building_windmill", 9, 5, 60, 25, 240, "Alle Felder bringen 30 % mehr."); Neu(a);
            a = B("wassermuehle", "Wassermühle", Gruppe.Wirtschaft, "building_watermill", 8.5f, 5, 65, 30, 260, "Alle Felder bringen 20 % mehr, auch im Winter etwas."); Neu(a);
            a = B("saegewerk", "Sägewerk", Gruppe.Wirtschaft, "building_lumbermill", 9, 6, 50, 15, 240, "Holzfäller tragen 50 % mehr. Ist auch Sammelstelle für Holz."); Neu(a);
            a = B("mine", "Mine", Gruppe.Wirtschaft, "building_mine", 9, 8, 60, 0, 300, "Bis zu 6 Leute schürfen hier Erz."); a.plaetze = 6; Neu(a);
            a = B("schmiede", "Schmiede", Gruppe.Wirtschaft, "building_blacksmith", 9, 6, 60, 50, 280, "Truppen machen 35 % mehr Schaden."); Neu(a);
            a = B("markt", "Markt", Gruppe.Wirtschaft, "building_market", 8.5f, 7, 70, 20, 240, "Tauscht Überschüsse gegen das, was gerade fehlt."); Neu(a);

            a = B("turm", "Wachturm", Gruppe.Militaer, "building_tower_A", 8, 4, 45, 35, 380, "Schießt Pfeile auf Feinde."); a.reichweite = 36; a.schaden = 15; Neu(a);
            a = B("grossturm", "Wehrturm", Gruppe.Militaer, "building_tower_B", 9, 4.6f, 70, 70, 560, "Große Reichweite, doppelter Schaden."); a.reichweite = 44; a.schaden = 30; Neu(a);
            a = B("katapult", "Katapultturm", Gruppe.Militaer, "building_tower_catapult", 9, 4.6f, 90, 90, 560, "Schleudert Felsen auf Gruppen."); a.reichweite = 60; a.schaden = 48; Neu(a);
            a = B("kaserne", "Kaserne", Gruppe.Militaer, "building_barracks", 9.5f, 8, 80, 50, 520, "Bildet Hopliten aus.");
            a.ausbildung = new[] { (Kaempfer.Hoplit, 10, 20, 15, 14f) }; Neu(a);
            a = B("schiessplatz", "Schießplatz", Gruppe.Militaer, "building_archeryrange", 9, 8, 75, 25, 380, "Bildet Bogenschützen aus.");
            a.ausbildung = new[] { (Kaempfer.Bogen, 25, 5, 15, 13f) }; Neu(a);
            a = B("burg", "Zitadelle", Gruppe.Militaer, "building_castle", 12, 12.5f, 220, 260, 1900, "Festung: schießt, bildet Reiter und Hopliten aus, Platz für 10.");
            a.reichweite = 46; a.schaden = 36; a.wohnen = 10; a.ausbildung = new[] { (Kaempfer.Reiter, 20, 30, 35, 18f), (Kaempfer.Hoplit, 10, 20, 15, 9f) }; Neu(a);
            a = B("mauer", "Mauer", Gruppe.Militaer, "wall_straight", 7.4f, 5.5f, 8, 18, 500, "Hält Angreifer auf. Mit R drehen."); Neu(a);
            a = B("tor", "Tor", Gruppe.Militaer, "wall_straight_gate", 7.4f, 5.5f, 20, 24, 520, "Lässt deine Leute durch."); Neu(a);

            a = B("tempel", "Tempel", Gruppe.Glaube, "building_church", 12, 7.5f, 110, 90, 700, "Gebete bringen doppelt so viel Glauben, Speicher +100, größerer Einfluss."); a.plaetze = 12; Neu(a);
            a = B("schrein", "Schrein", Gruppe.Glaube, "schrein", 6, 2.6f, 25, 25, 180, "Bringt langsam Glauben und erweitert den Einfluss."); a.plaetze = 4; Neu(a);

            // nur für die Aztekenstädte
            a = B("pyramide", "Festung", Gruppe.Militaer, "building_castle", 12, 12.5f, 0, 0, 1500, ""); a.reichweite = 34; a.schaden = 18; Neu(a);

            void W(string id, string n, int k, float r, float g, char t, string x) => Wunder.Add(new WunderArt { id = id, name = n, kosten = k, radius = r, gesinnung = g, taste = t, text = x });
            W("regen", "Regen", 18, 20, 2, '1', "Lässt Felder und Wald wachsen und löscht Feuer.");
            W("heilung", "Heilung", 20, 16, 4, '2', "Heilt alle deine Leute im Kreis.");
            W("hain", "Hain", 22, 14, 2, '3', "Lässt Bäume aus dem Boden schießen.");
            W("manna", "Manna", 30, 12, 4, '4', "Brot fällt vom Himmel: +70 Nahrung.");
            W("segen", "Bausegen", 35, 18, 3, '5', "Vollendet Baustellen und repariert Gebäude.");
            W("schild", "Schild", 40, 24, 2, '6', "Hält 25 Sekunden lang Angriffe ab.");
            W("blitz", "Blitz", 24, 7, -3, '7', "Trifft sofort und hart.");
            W("feuer", "Feuerball", 32, 10, -4, '8', "Explodiert und setzt Gebäude in Brand.");
            W("frost", "Frost", 28, 18, -1, '9', "Friert Feinde 9 Sekunden ein.");
            W("ahnen", "Ahnenheer", 55, 8, 0, '0', "Vier Geister kämpfen 45 Sekunden für dich.");
            W("sonne", "Sonnenschein", 15, 0, 1, ' ', "Vertreibt Wolken, Regen und Nebel.");
            W("gewitter", "Gewitter", 48, 0, -2, ' ', "Unwetter: Blitze schlagen in Feinde ein.");
            W("schneefall", "Schneefall", 30, 0, -1, ' ', "Schnee bremst alle Angreifer.");
            W("jahr", "Jahreszeit", 60, 0, 0, ' ', "Lässt die nächste Jahreszeit beginnen.");
            W("erdbeben", "Erdbeben", 75, 30, -7, ' ', "Erschüttert Gebäude in weitem Umkreis.");
            W("meteor", "Meteor", 110, 24, -10, ' ', "Ein Stern stürzt vom Himmel.");
        }
        public static WunderArt FindeWunder(string id) => Wunder.Find(w => w.id == id);

        public static readonly string[] Namen = { "Kleon", "Lysandra", "Theo", "Daphne", "Nikos", "Ismene", "Alexis", "Phoebe", "Damon", "Kalliope", "Leander", "Myrto", "Orion", "Xenia", "Timon", "Ariadne", "Jason", "Thalia", "Milo", "Selene", "Petros", "Ione", "Zenon", "Rhea", "Kastor", "Melina", "Argos", "Chloe", "Linos", "Dione" };
        public static readonly string[] JahreszeitName = { "Frühling", "Sommer", "Herbst", "Winter" };
        public static readonly string[] WetterName = { "Klar", "Wolkig", "Regen", "Gewitter", "Schneefall", "Nebel" };
        public static readonly string[] RolleName = { "Holz", "Erz", "Nahrung", "Bau", "Gebet", "Soldat" };
        public static readonly string[] OrtName = { "Erzader", "Uralter Hain", "Wildgrund", "Heilige Quelle" };
    }
}
