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
		{ BauArt& a = B("katapult", "Katapultturm", Gruppe::Militaer, "building_tower_catapult", 9, 4.6f, 90, 90, 560, "Schleudert Felsen auf Gruppen."); a.reichweite = 60; a.schaden = 48; }
		{ BauArt& a = B("kaserne", "Kaserne", Gruppe::Militaer, "building_barracks", 9.5f, 8, 80, 50, 520, "Bildet Hopliten aus."); a.ausbildung = {{Kaempfer::Hoplit, 10, 20, 15, 14.f}}; }
		{ BauArt& a = B("schiessplatz", "Schießplatz", Gruppe::Militaer, "building_archeryrange", 9, 8, 75, 25, 380, "Bildet Bogenschützen aus."); a.ausbildung = {{Kaempfer::Bogen, 25, 5, 15, 13.f}}; }
		{ BauArt& a = B("burg", "Zitadelle", Gruppe::Militaer, "building_castle", 12, 12.5f, 220, 260, 1900, "Festung: schießt, bildet Reiter und Hopliten aus, Platz für 10."); a.reichweite = 46; a.schaden = 36; a.wohnen = 10; a.ausbildung = {{Kaempfer::Reiter, 20, 30, 35, 18.f}, {Kaempfer::Hoplit, 10, 20, 15, 9.f}}; }
		B("mauer", "Mauer", Gruppe::Militaer, "wall_straight", 7.4f, 5.5f, 8, 18, 500, "Hält Angreifer auf. Mit R drehen.");
		B("tor", "Tor", Gruppe::Militaer, "wall_straight_gate", 7.4f, 5.5f, 20, 24, 520, "Lässt deine Leute durch.");
		{ BauArt& a = B("tempel", "Tempel", Gruppe::Glaube, "building_church", 12, 7.5f, 110, 90, 700, "Gebete bringen doppelt so viel Glauben, Speicher +100, größerer Einfluss."); a.plaetze = 12; }
		{ BauArt& a = B("schrein", "Schrein", Gruppe::Glaube, "schrein", 6, 2.6f, 25, 25, 180, "Bringt langsam Glauben und erweitert den Einfluss."); a.plaetze = 4; }
		{ BauArt& a = B("pyramide", "Festung", Gruppe::Militaer, "building_castle", 12, 12.5f, 0, 0, 1500, ""); a.reichweite = 34; a.schaden = 18; }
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
	};
	return werte[int(k)];
}
const std::vector<const char*> Daten::Namen{"Kleon", "Lysandra", "Theo", "Daphne", "Nikos", "Ismene", "Alexis", "Phoebe", "Damon", "Kalliope", "Leander", "Myrto", "Orion", "Xenia", "Timon", "Ariadne", "Jason", "Thalia", "Milo", "Selene", "Petros", "Ione", "Zenon", "Rhea", "Kastor", "Melina", "Argos", "Chloe", "Linos", "Dione"};
const char* const Daten::JahreszeitName[4] = {"Frühling", "Sommer", "Herbst", "Winter"};
const char* const Daten::WetterName[6] = {"Klar", "Wolkig", "Regen", "Gewitter", "Schneefall", "Nebel"};
const char* const Daten::RolleName[6] = {"Holz", "Erz", "Nahrung", "Bau", "Gebet", "Soldat"};
const char* const Daten::OrtName[4] = {"Erzader", "Uralter Hain", "Wildgrund", "Heilige Quelle"};
}
