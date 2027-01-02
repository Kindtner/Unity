#include "Daten.h"

namespace Goetter
{
const std::vector<BauArt>& Daten::Bauten()
{
	static const std::vector<BauArt> liste = []
	{
		std::vector<BauArt> l; l.reserve(64);
		auto B = [&l](const char* id, const char* name, Gruppe g, const char* m, float gr, float r, int h, int e, float leben, const char* t) -> BauArt&
		{ BauArt a; a.id = id; a.name = name; a.gruppe = g; a.modell = m; a.groesse = gr; a.radius = r; a.holz = h; a.erz = e; a.leben = leben; a.text = t; l.push_back(a); return l.back(); };
		{ BauArt& a = B("zelt", "Unterstand", Gruppe::Wohnen, "tent", 8, 3, 18, 0, 90, "Schnell gebaut. Platz für 3."); a.wohnen = 3; }
		{ BauArt& a = B("haus", "Wohnhaus", Gruppe::Wohnen, "building_home_A", 8, 4.4f, 40, 8, 200, "Platz für 5. Familien bekommen Kinder."); a.wohnen = 5; }
		{ BauArt& a = B("villa", "Stadthaus", Gruppe::Wohnen, "building_home_B", 8.5f, 5.4f, 75, 40, 320, "Platz für 10."); a.wohnen = 10; }
		B("brunnen", "Brunnen", Gruppe::Wohnen, "building_well", 6, 2.8f, 15, 20, 160, "Heilt Verletzte in der Nähe und löscht Brände.");
		B("taverne", "Taverne", Gruppe::Wohnen, "building_tavern", 8.5f, 6, 70, 30, 260, "Gute Laune: Familien wachsen um die Hälfte schneller.");
		B("lager", "Lagerhaus", Gruppe::Wirtschaft, "lager", 7, 4.5f, 35, 0, 220, "Sammelstelle. Erhöht das Lager um 250.");
		{ BauArt& a = B("farm", "Kornfeld", Gruppe::Wirtschaft, "building_grain", 7.5f, 7, 25, 0, 120, "Bis zu 4 Leute ernten hier Korn. Im Winter ruht das Feld."); a.plaetze = 4; }
		B("muehle", "Windmühle", Gruppe::Wirtschaft, "building_windmill", 9, 5, 60, 25, 240, "Alle Felder bringen 30 % mehr.");
		B("wassermuehle", "Wassermühle", Gruppe::Wirtschaft, "building_watermill", 8.5f, 5, 65, 30, 260, "Alle Felder bringen 20 % mehr, auch im Winter etwas.");
		B("saegewerk", "Sägewerk", Gruppe::Wirtschaft, "building_lumbermill", 9, 6, 50, 15, 240, "Holzfäller tragen 50 % mehr. Ist auch Sammelstelle für Holz.");
		{ BauArt& a = B("mine", "Mine", Gruppe::Wirtschaft, "building_mine", 9, 8, 60, 0, 300, "Bis zu 6 Leute schürfen hier Erz."); a.plaetze = 6; }
		B("schmiede", "Schmiede", Gruppe::Wirtschaft, "building_blacksmith", 9, 6, 60, 50, 280, "Truppen machen 35 % mehr Schaden.");
		B("markt", "Markt", Gruppe::Wirtschaft, "building_market", 8.5f, 7, 70, 20, 240, "Tauscht Überschüsse gegen das, was gerade fehlt.");
		{ BauArt& a = B("turm", "Wachturm", Gruppe::Militaer, "building_tower_A", 8, 4, 45, 35, 380, "Schießt Pfeile auf Feinde."); a.reichweite = 36; a.schaden = 15; }
		{ BauArt& a = B("grossturm", "Wehrturm", Gruppe::Militaer, "building_tower_B", 9, 4.6f, 70, 70, 560, "Große Reichweite, doppelter Schaden."); a.reichweite = 44; a.schaden = 30; }
		{ BauArt& a = B("katapult", "Katapultturm", Gruppe::Militaer, "building_tower_catapult", 9, 4.6f, 90, 90, 560, "Schleudert Felsen auf Gruppen."); a.reichweite = 60; a.schaden = 48; a.takt = 4; }
		{ BauArt& a = B("kaserne", "Kaserne", Gruppe::Militaer, "building_barracks", 9.5f, 8, 80, 50, 520, "Schule des Nahkampfs. Dorfbewohner werden hier Soldaten, Soldaten lernen dazu."); a.ausbildung = {{Kaempfer::Hoplit, 10, 20, 15, 14.f}}; }
		{ BauArt& a = B("schiessplatz", "Schießplatz", Gruppe::Militaer, "building_archeryrange", 9, 8, 75, 25, 380, "Schule des Bogens. Wer schon in der Kaserne war, wird hier zum Ritter."); a.ausbildung = {{Kaempfer::Bogen, 25, 5, 15, 13.f}}; }
		{ BauArt& a = B("burg", "Zitadelle", Gruppe::Militaer, "building_castle", 12, 12.5f, 220, 260, 1900, "Festung: schießt, lehrt den Nahkampf fast doppelt so schnell wie die Kaserne, Platz für 10."); a.reichweite = 46; a.schaden = 36; a.wohnen = 10; a.ausbildung = {{Kaempfer::Reiter, 20, 30, 35, 18.f}, {Kaempfer::Hoplit, 10, 20, 15, 9.f}}; }
		B("mauer", "Mauer", Gruppe::Militaer, "wall_straight", 7.4f, 5.5f, 8, 18, 500, "Hält Angreifer auf. Mit R drehen.");
		B("tor", "Tor", Gruppe::Militaer, "wall_straight_gate", 7.4f, 5.5f, 20, 24, 520, "Lässt deine Leute durch.");
		{ BauArt& a = B("tempel", "Tempel", Gruppe::Glaube, "building_church", 12, 7.5f, 110, 90, 700, "Gebete bringen doppelt so viel Glauben, Speicher +100, größerer Einfluss. Die Weihe macht aus guten Soldaten Meister."); a.plaetze = 12; }
		{ BauArt& a = B("schrein", "Schrein", Gruppe::Glaube, "schrein", 6, 2.6f, 25, 25, 180, "Bringt langsam Glauben und erweitert den Einfluss."); a.plaetze = 4; }
		{ BauArt& a = B("insula", "Mietshaus", Gruppe::Wohnen, "insula", 11, 6.4f, 110, 55, 420, "Drei Stockwerke, Platz für 18."); a.wohnen = 18; }
		B("heilhaus", "Heilhaus", Gruppe::Wohnen, "heilhaus", 8, 4.8f, 40, 30, 240, "Verletzte im ganzen Reich erholen sich von selbst.");
		{ BauArt& a = B("fischer", "Fischerhütte", Gruppe::Wirtschaft, "fischer", 8, 4.5f, 30, 0, 180, "Bis zu 3 Leute fischen hier, auch im Winter. Muss am Ufer stehen."); a.plaetze = 3; }
		B("weinberg", "Weinberg", Gruppe::Wirtschaft, "weinberg", 9, 6, 35, 5, 140, "Bringt ganz ohne Arbeiter etwas Nahrung.");
		B("speicher", "Kornspeicher", Gruppe::Wirtschaft, "speicher", 8, 4.6f, 55, 15, 260, "Erhöht das Lager um 200. Das Volk verbraucht ein Fünftel weniger Nahrung, und Frisches verdirbt langsamer.");
		B("baeckerei", "Bäckerei", Gruppe::Wirtschaft, "baeckerei", 8, 4.5f, 35, 10, 200, "Backt aus frischer Nahrung Brot. Brot verdirbt nie und macht satter.");
		{ BauArt& a = B("ausguck", "Ausguck", Gruppe::Militaer, "ausguck", 7, 2.6f, 30, 0, 200, "Günstiger Holzturm mit Bogenschütze."); a.reichweite = 30; a.schaden = 10; }
		{ BauArt& a = B("balliste", "Ballistenturm", Gruppe::Militaer, "balliste", 8, 4.2f, 45, 55, 440, "Riesige Bolzen mit großer Reichweite. Gut gegen Häuptlinge und die Bestie."); a.reichweite = 54; a.schaden = 95; a.takt = 3.4f; }
		{ BauArt& a = B("stall", "Reitstall", Gruppe::Militaer, "stall", 10, 7.2f, 75, 30, 340, "Schule des Reitens. Jeder Soldat kann hier aufsitzen und wird viel schneller."); a.ausbildung = {{Kaempfer::Reiter, 20, 30, 35, 15.f}}; }
		{ BauArt& a = B("belagerung", "Belagerungswerk", Gruppe::Militaer, "belagerung", 10, 7.4f, 90, 70, 380, "Baut Katapulte, die Festungen aus der Ferne zertrümmern."); a.ausbildung = {{Kaempfer::Katapult, 60, 40, 0, 20.f}}; }
		B("arena", "Arena", Gruppe::Militaer, "arena", 15, 9.5f, 80, 60, 480, "Alle Truppen treffen 25 % härter und erholen sich von selbst.");
		B("statue", "Götterstatue", Gruppe::Glaube, "statue", 6, 2.6f, 10, 25, 180, "Jede Statue stärkt Gebete um 8 %, bis zu fünf.");
		B("garten", "Garten", Gruppe::Glaube, "garten", 7, 4, 15, 10, 120, "Blumen und Schatten: Familien wachsen etwas schneller, du wirst gütiger.");
		B("theater", "Theater", Gruppe::Glaube, "theater", 13, 8, 70, 45, 360, "Stücke über dich bringen stetig Glauben, auch ohne Betende.");
		B("orakel", "Orakel", Gruppe::Glaube, "orakel", 8, 4.8f, 60, 70, 260, "Alle Wunder kosten 15 % weniger.");
		{ BauArt& a = B("obelisk", "Zornobelisk", Gruppe::Glaube, "obelisk", 10, 3, 30, 90, 380, "Schleudert Blitze auf Angreifer in der Nähe."); a.reichweite = 32; a.schaden = 42; a.takt = 2.6f; }
		B("koloss", "Koloss", Gruppe::Glaube, "koloss", 26, 6.6f, 260, 320, 1400, "Das Weltwunder: 100 mehr Glauben im Speicher und gewaltiger Einfluss.");
		B("gehege", "Kreaturengehege", Gruppe::Glaube, "gehege", 13, 8.3f, 50, 20, 260, "Deine Kreatur erholt sich doppelt so schnell und wächst schneller.");
		{ BauArt& a = B("steinbruch", "Steinbruch", Gruppe::Wirtschaft, "steinbruch", 9, 7, 50, 0, 300, "Bis zu 5 Leute brechen hier Stein für Häuser und Mauern."); a.plaetze = 5; }
		B("raeucherhaus", "Räucherhaus", Gruppe::Wirtschaft, "raeucherhaus", 8, 4.5f, 0, 0, 220, "Macht aus frischer Nahrung Räucherware. Sie verdirbt nie und macht satter: der beste Vorrat für den Winter.");
		B("schmelze", "Schmelzofen", Gruppe::Wirtschaft, "schmelze", 8, 5, 0, 0, 300, "Macht aus Erz und etwas Holz Metall. Starke Gebäude und hohe Ausbildungen brauchen es.");
		B("akademie", "Akademie", Gruppe::Glaube, "akademie", 11, 6.5f, 0, 0, 320, "Gelehrte forschen hier doppelt so schnell. Jede weitere Akademie hilft mit. Öffne den Forschungsbaum mit F.");

		// Preise: Holz, Erz, Stein, Metall und die Forschung, die das Gebäude freischaltet
		auto K = [&l](const char* id, int h, int e, int s, int m = 0, const char* f = "") { for (BauArt& a : l) if (a.id == id) { a.holz = h; a.erz = e; a.stein = s; a.metall = m; a.forschung = f; } };
		K("haus", 40, 0, 6); K("villa", 75, 10, 35); K("brunnen", 15, 0, 20); K("taverne", 70, 10, 20); K("insula", 110, 10, 50, 0, "steinmetz"); K("heilhaus", 40, 0, 30);
		K("muehle", 60, 5, 20); K("wassermuehle", 65, 5, 25); K("saegewerk", 50, 15, 0); K("schmiede", 60, 40, 15); K("markt", 70, 0, 20); K("speicher", 55, 0, 15); K("baeckerei", 35, 0, 20, 0, "backen"); K("raeucherhaus", 50, 0, 20, 0, "raeuchern"); K("schmelze", 50, 20, 40, 0, "metallguss");
		K("turm", 45, 5, 30); K("grossturm", 70, 10, 70, 10, "festung"); K("katapult", 90, 40, 50, 10, "belagerung"); K("balliste", 45, 30, 20, 15, "festung"); K("burg", 220, 60, 220, 50, "festung"); K("belagerung", 90, 50, 20, 0, "belagerung");
		K("kaserne", 80, 20, 30); K("schiessplatz", 75, 15, 10); K("stall", 75, 10, 20); K("mauer", 4, 0, 18); K("tor", 20, 4, 20); K("arena", 80, 10, 60, 0, "schauspiel");
		K("tempel", 110, 10, 80); K("schrein", 25, 0, 25); K("statue", 10, 0, 25); K("garten", 15, 0, 10); K("theater", 70, 0, 50, 0, "schauspiel"); K("orakel", 60, 10, 60, 0, "sternkunde"); K("obelisk", 30, 10, 70, 15, "sternkunde"); K("koloss", 260, 40, 300, 80, "weltwunder"); K("gehege", 50, 5, 15); K("akademie", 70, 5, 30);
		auto S = [&l](const char* id, int s) { for (BauArt& a : l) if (a.id == id) { a.schule = s; a.ausbildung.clear(); } };
		S("kaserne", SchuleNah); S("burg", SchuleNah); S("schiessplatz", SchuleFern); S("stall", SchuleReiten); S("tempel", SchuleWeihe);

		// nicht baubar: entstehen von selbst oder durch Wunder
		{ BauArt& a = B("felswall", "Felswall", Gruppe::Militaer, "felswall", 7, 3.6f, 0, 0, 700, ""); a.baubar = false; }
		{ BauArt& a = B("pyramide", "Festung", Gruppe::Militaer, "building_castle", 12, 12.5f, 0, 0, 1500, ""); a.reichweite = 34; a.schaden = 18; a.baubar = false; }
		return l;
	}();
	return liste;
}
const BauArt& Daten::FindeBau(const std::string& id) { for (const BauArt& a : Bauten()) if (a.id == id) return a; return Bauten().front(); }
const std::vector<WunderArt>& Daten::Wunder()
{
	static const std::vector<WunderArt> liste = []
	{
		std::vector<WunderArt> l;
		auto W = [&l](const char* id, const char* n, int k, float r, float g, char t, const char* x) { WunderArt a; a.id = id; a.name = n; a.kosten = k; a.radius = r; a.gesinnung = g; a.taste = t; a.text = x; l.push_back(a); };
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
		W("ernte", "Erntesegen", 30, 20, 3, ' ', "Alle Felder im Kreis reifen sofort: 22 Nahrung je Feld.");
		W("mut", "Götterzorn", 35, 16, -1, ' ', "Deine Truppen im Kreis werden geheilt und treffen 45 Sekunden doppelt so hart.");
		W("tornado", "Tornado", 42, 9, -4, ' ', "Ein Sturm jagt Feinde und reißt sie in die Luft.");
		W("plage", "Plage", 28, 15, -5, ' ', "Ein Heuschreckenschwarm zermürbt Krieger und breitet Furcht aus.");
		W("landregen", "Landregen", 28, 0, 2, ' ', "Regen über der ganzen Insel: Felder wachsen schneller, Brände erlöschen.");
		W("nebel", "Nebel", 24, 34, -1, ' ', "Angreifer im Kreis verlieren 12 Sekunden lang die Richtung.");
		W("felswall", "Felswall", 30, 16, 1, ' ', "Reißt quer zur Blickrichtung eine Felsmauer aus dem Boden. Sie hält 75 Sekunden.");
		W("erzader", "Erzader", 70, 9, 2, ' ', "Lässt eine neue Erzader wachsen, die dir sofort gehört. Höchstens fünf.");
		W("wahnsinn", "Wahnsinn", 38, 16, -4, ' ', "Krieger im Kreis schlagen 14 Sekunden lang aufeinander ein.");
		W("sirene", "Sirene", 75, 24, 3, ' ', "Lichtwellen bannen Krieger und bekehren sie nach 12 Sekunden.");
		W("vulkan", "Vulkan", 90, 17, -9, ' ', "Die Erde reißt auf und speit 25 Sekunden lang Lava und Glut.");
		W("sternenfall", "Sternenfall", 95, 25, -9, ' ', "Vierzehn Meteore prasseln auf das Zielgebiet.");
		W("flutwelle", "Flutwelle", 85, 30, -8, ' ', "Eine haushohe Welle rollt in Blickrichtung über das Land.");
		W("lichtstrahl", "Lichtstrahl", 80, 6, -4, ' ', "Gebündeltes Sonnenlicht, das zehn Sekunden deiner Hand folgt.");
		W("waechter", "Wächter", 100, 6, 0, ' ', "Ein Riese aus Fels kämpft 110 Sekunden lang für dich.");
		return l;
	}();
	return liste;
}
const WunderArt& Daten::FindeWunder(const std::string& id) { for (const WunderArt& a : Wunder()) if (a.id == id) return a; return Wunder().front(); }
const KampfWert& Daten::Kampf(Kaempfer k)
{
	static const KampfWert werte[] = {
		{"Dorfbewohner", 40, 4, 1.6f, 1.2f, 3.4f},
		{"Hoplit", 130, 15, 2, 1.1f, 3.5f},
		{"Bogenschütze", 70, 13, 21, 1.7f, 3.6f},
		{"Reiter", 170, 21, 2.6f, 1.1f, 7.2f},
		{"Azteke", 75, 10, 2, 1.2f, 3.5f},
		{"Jaguarkrieger", 120, 17, 2, 1, 4.4f},
		{"Feuerpriester", 80, 15, 18, 2, 3.2f},
		{"Häuptling", 620, 34, 2.6f, 1.3f, 3.4f},
		{"Ahnengeist", 110, 22, 2.2f, .9f, 5},
		{"Langbogner", 80, 20, 30, 1.9f, 3.6f},
		{"Katapult", 220, 85, 40, 4.5f, 1.9f},
		{"Wächter", 2200, 80, 4, 1.5f, 3.2f},
		{"Aztekenschütze", 55, 9, 18, 1.8f, 3.6f},
		{"Bestie", 1700, 62, 4.5f, 1.6f, 4.2f},
		{"Heiler", 80, 9, 14, 2, 3.5f},
	};
	return werte[int(k)];
}
const std::vector<const char*> Daten::Namen{"Kleon", "Lysandra", "Theo", "Daphne", "Nikos", "Ismene", "Alexis", "Phoebe", "Damon", "Kalliope", "Leander", "Myrto", "Orion", "Xenia", "Timon", "Ariadne", "Jason", "Thalia", "Milo", "Selene", "Petros", "Ione", "Zenon", "Rhea", "Kastor", "Melina", "Argos", "Chloe", "Linos", "Dione"};
const char* const Daten::JahreszeitName[4] = {"Frühling", "Sommer", "Herbst", "Winter"};
const char* const Daten::WetterName[6] = {"Klar", "Wolkig", "Regen", "Gewitter", "Schneefall", "Nebel"};
const char* const Daten::RolleName[6] = {"Holz", "Bergbau", "Nahrung", "Bau", "Gebet", "Soldat"};
const char* const Daten::OrtName[4] = {"Erzader", "Uralter Hain", "Wildgrund", "Heilige Quelle"};
}
