# Götterhand

Ein Aufbauspiel, in dem du als Gott über eine Insel wachst. Du beginnst mit zehn Menschen und einem Lagerfeuer und gewinnst fünf Aztekenstädte, mit Güte oder mit Furcht.

## Öffnen

1. [Unity Hub](https://unity.com/download) installieren und anmelden. Die kostenlose Personal-Lizenz reicht.
2. Im Hub die Version **6000.3.31f1** (Unity 6.3 LTS) installieren. Eine neuere 6000.3-Version geht ebenfalls.
3. Dieses Projekt herunterladen, im Hub **Add project from disk** wählen und den Ordner öffnen.
4. Beim ersten Öffnen importiert Unity alle Modelle, das dauert einige Minuten. Danach richtet sich das Projekt selbst ein. Falls Unity um einen Neustart bittet, bestätigen.
5. Auf **Play** drücken.

Fertige Programme baust du über das Menü **Götterhand**. Dort lässt sich das Projekt auch neu einrichten.

## Steuerung

| Taste | Wirkung |
| --- | --- |
| Linke Maustaste | Menschen, Bäume und Steine greifen und werfen; auf freiem Boden einen Rahmen ziehen |
| Rechte Maustaste | Befehl an die Ausgewählten |
| WASD, Bildrand, Mausrad | Kamera bewegen und zoomen |
| Q und E, mittlere Maustaste | Kamera drehen |
| B, R | Bauen, Gebäude drehen |
| 1 bis 0 | Wunder |
| F, P, F1 | Soldaten auswählen, Pause, Hilfe |

## Aufbau

- `Assets/Scripts/Core`: Welt und Spielregeln, ohne Unity lauffähig
- `Assets/Scripts/Game`: Darstellung, Hand, Kamera, Ton und Oberfläche
- `Assets/Resources/Shader`: Boden, Gras, Wasser, Himmel, Objekte und Partikel
- `Assets/Editor`: Import und Einrichtung
- `Werkzeuge/KernTest`: spielt die Regeln in der Konsole durch

## Herkunft der Modelle

Alle Modelle und Texturen stehen unter CC0: Natur, Tiere und Figuren von Quaternius, Gebäude aus dem „Medieval Hexagon Pack“ von KayKit (Kay Lousberg), Bodentexturen von Poly Haven. Die Schriften Marcellus und Alegreya Sans stehen unter der SIL Open Font License, die Lizenztexte liegen bei den Schriften.
