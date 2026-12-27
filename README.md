# Build the Eiffel

Ein Incremental Game in Unreal Engine 5.9: Bau den Eiffelturm, Schraube für Schraube. Du fängst mit leeren Händen an, gräbst Erz und Kohle aus, fährst alles mit der Ente zur Baustelle und stellst nach und nach eine ganze Fabrik hin. Jeder nächste Turm ist zehnmal größer.

*An endless first-person incremental game about building the Eiffel Tower. Playable in English and German.*

![Krankabine](Bilder/66_kabine.jpg)

| | |
| --- | --- |
| ![Galerie](Bilder/77_galerie.jpg) | ![Turm auf den Sockeln](Bilder/81_sockel.jpg) |
| ![Vorort mit der Mine](Bilder/61_vorort.jpg) | ![Baustelle](Bilder/13_lager.jpg) |
| ![Eröffnungsfeier](Bilder/89_feier.jpg) | ![Ente mit Anhänger](Bilder/92_ente.jpg) |

## Spielen

Lade `BuildTheEiffel-Setup.exe` unter [Releases](../../releases) herunter und starte sie (Windows 10 oder 11, 64 Bit). Der Installer ist nicht signiert, Windows fragt deshalb eventuell nach.

## Was drin ist

- **Mine:** Mit der Ente in den Vorort fahren, im Garten bis 500 Meter tief graben, Erz und Kohle einladen.
- **Fabrik:** Maschinen frei hinstellen, mit Förderbändern verbinden und endlos ausbauen.
- **Kran:** Mit dem Aufzug auf die Galerie, in die Kabine setzen und die Großteile selbst auf den Turm heben.
- **Paris:** Straßen, Seine und Häuser nach OpenStreetMap.
- **Mehrspieler:** Bis zu acht Leute am selben Turm. Im gleichen Netzwerk automatisch, übers Internet mit freigegebenem UDP-Port 7777.
- **Spätere Türme:** Dampfmaschinen, Edelsteine, ein Luftschiff mit Fallschirmkisten und besondere Tage.
- **Eröffnungsfeier:** Jeder fertige Turm endet mit rotem Band, Gästen und Feuerwerk.
- **Ente:** Motor, Anhänger und acht Farben.
- Deutsch und Englisch, Tutorial nach Wahl, frei belegbare Tasten, Autospeichern, Controller.

## Steuerung

| Taste | Wirkung |
| --- | --- |
| WASD, Umschalt, Leertaste | laufen, rennen, springen |
| E | arbeiten, einsteigen, am Kran greifen (halten: aufstehen) |
| F | ausbauen |
| B | Baumodus, dort X halten zum Abbauen |
| P | nach Bauplan bauen |
| R | Werkstück oder Farbe der Ente wechseln |
| V | Ansicht wechseln |
| Tab, Esc | Tafel, Pause |

## Selbst bauen

Gebraucht werden Unreal Engine 5.9, Visual Studio mit C++, Blender und Python mit NumPy. Die Skripte in `Werkzeug/` erwarten das Projekt unter `D:\BuildTheEiffel`, andere Pfade musst du dort anpassen. `Werkzeug/alles.sh` baut Modelle, Code und Inhalte.

## Hinweise

Kartendaten © [OpenStreetMap](https://www.openstreetmap.org/copyright)-Mitwirkende, verfügbar unter der ODbL. Die abgeleiteten Kartendaten liegen in `Content/Karte` und `Modelle/osm`.

Oberflächen, Himmel und Blätter stammen von [Poly Haven](https://polyhaven.com) und [ambientCG](https://ambientcg.com) (beide CC0). `Modelle/netz_skripte` lädt sie, `Modelle/packen.py` und `Modelle/zweige.py` machen Spieltexturen daraus. Die Schrift ist [Barlow](https://github.com/jpt/barlow) unter der SIL Open Font License, der Lizenztext liegt in `Content/Schrift`.
