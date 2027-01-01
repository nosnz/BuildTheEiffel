# Online-Mehrspieler (EOS, 1.9)

## Einmalige Einrichtung

Im [Epic Developer Portal](https://dev.epicgames.com/portal/) muss ein eigenes EOS-Produkt eingerichtet sein. Es braucht einen Client mit einer **Peer2Peer-Spieler-Client-Policy** (oder einer entsprechend eingeschränkten benutzerdefinierten Policy) für Connect/Device ID, Lobbies und Peer-to-Peer. Keine Trusted-Server-Policy, keine Admin-Zugangsdaten, keine Epic-Account-Passwörter. Die Spieler melden sich über Device ID an; der Epic-Account-Login wird im Spiel nicht benötigt.

Fünf Werte in die lokale Datei Online.txt im Projektordner oder Saved/Online/online.txt eintragen. Platzhalter bitte vollständig ersetzen:

    ProductId=...
    SandboxId=...
    DeploymentId=...
    ClientId=...
    ClientSecret=...

Alle fünf werden benötigt; die Datei wird nicht in Git übernommen. Für eine ausgelieferte Spielversion liegt die Spieler-Client-Konfiguration als Content/Online/online.txt im Paket. Werkzeug/fertig19.sh übernimmt diesen Schritt nach dem Einrichten. Nur eine ausdrücklich für öffentliche Spielclients bestimmte Credential verwenden, nie Trusted-Server-Credentials. Eine separat installierte, lokale Override-Datei Saved/Online/online.txt hat Vorrang.

## Spieltest

1. Zwei PCs oder getrennte Windows-Benutzerprofile mit demselben Spielbuild und EOS-Deployment vorbereiten; möglichst unterschiedliche Internetanschlüsse (z. B. Mobilfunk-Hotspot und Festnetz), nicht nur Loopback.
2. Gastgeber öffnet einen **Test-Spielstand** über Mehrspieler. Bei erfolgreicher EOS-Anmeldung erscheint ein sechsstelliger Code; er ist auch im Pausenmenü sichtbar.
3. Der Gast wählt *Mit Code beitreten*, gibt den Code ein und baut mit. Vergleichen: Spielerzahl, Bewegungen, gemeinsamer Geld- und Lagerstand, Maschine/Werkzeug/Anbaufortschritt.
4. Gast verlässt die Baustelle und tritt erneut bei. Der Gastgeber schließt die Baustelle; der alte Code muss anschließend fehlschlagen. Neue Baustelle öffnen und erneut verbinden.
5. Ohne Konfigurationsdatei oder wenn EOS nicht erreichbar ist, bleibt der direkte IP-Modus erhalten. Externes IP-Spiel braucht einen erreichbaren UDP-Port 7777 oder ein gemeinsames VPN. Kein automatischer Router-Eingriff.

Automatisierter Entwicklungstest (Git Bash auf beiden PCs, Projekt und Engine-Pfade laut README):

    # PC 1
    bash Werkzeug/online_test.sh host

    # PC 2 — vom Gastgeber ausgegebenen Code verwenden
    bash Werkzeug/online_test.sh gast ABC234

Die Tests laufen mit einem separaten Prüfspielstand und schreiben Logdateien unter Saved/Lauf sowie Saved/o1.txt / Saved/o2.txt. Zwei Instanzen mit derselben lokalen EOS-Geräte-ID sind kein gültiger Zwei-Spieler-EOS-Test; die ID wird nicht gelöscht. Erfolgsmarker: KZONLINE angemeldet 1, KZNETZ offen 1 Modus ... online 1, KZONLINE Suche ... gefunden 1, KZNETZ verbunden, Teilnehmerzahl mindestens 2 und konsistenter Baufortschritt. Ein lokaler LAN-/IP-Test alleine beweist nicht, dass die EOS-Verbindung übers Internet funktioniert.

## Epic-Dokumentation

- [Client Policies](https://dev.epicgames.com/docs/epic-online-services/eos-fundamentals/client-and-client-policy/client-policy-guide)
- [Device ID und Connect](https://dev.epicgames.com/docs/epic-online-services/eos-fundamentals/connect-interface/connect-reference)
- [P2P Guide](https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/p2p-intro)
- [Lobby Reference](https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobby-interface-reference)
