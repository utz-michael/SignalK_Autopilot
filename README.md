# SignalK_Autopilot

Kurs-Autopilot für ein Motorboot: Ein **ESP32-C3 Mini** treibt über einen Schrittmotor und ein Reibrad das Lenkrad an. Kurs, Drehrate, Ruderwinkel und Geschwindigkeit liest er aus **Signal K**. Bedient wird er über eine **Weboberfläche direkt auf dem ESP**, die sich zusätzlich über das Plugin **`signalk-local-gui`** in Signal K einbinden lässt.

> **Status: experimentell.** Die Software ersetzt keine Wache und kein Handsteuern. Bitte zuerst am Liegeplatz testen (siehe [Inbetriebnahme](#inbetriebnahme)).

> **Zugriff ohne Anmeldung.** Wer den ESP oder den Signal-K-Proxy erreicht, kann den Autopiloten bedienen und seine Konfiguration ändern. Beide Zugänge vor der Inbetriebnahme auf vertrauenswürdige Geräte im getrennten Bordnetz beschränken. Keine Freigabe für Gäste oder Internet.

## Zusammengeführte Firmware (01.01.2027)

Der Hauptbranch vereint die neuere Messfahrt-/Standby-Firmware (`codex/messfahrt-9-12-standby`) mit der nicht blockierenden WLAN-Suche aus dem bisherigen Hauptbranch. Die 9–12 km/h, Rudergrenzen, mechanische Freigabe und 1024 × 768-Oberfläche bleiben erhalten. Die Pinbelegung wurde nicht verändert. Neu: fünf Minuten Startwartezeit, automatischer WLAN-Wiederverbindungsversuch und ein festes Setup-WLAN-Passwort, siehe [Erster Start](#erster-start).

## OMC Cobra – Messfahrt bei 9–12 km/h

Dieses Profil verwendet **vorläufig ±30°** für den OMC Cobra von 1989 (5,8 l). Das sind 60° Gesamtweg. Die tatsächlichen Anschläge und die angenommenen 62 STEP-Impulse pro Grad müssen am Einbau geprüft werden. Der Winkel ist kein bestätigter Herstellerwert.

| Größe | Je Seite ab Mitte | Rechnerisch bei 62 STEP/° |
|---|---:|---:|
| Angenommener mechanischer Anschlag | 30° | 1.860 Impulse |
| Äußerste Softwaregrenze bei 3° Reserve | 27° | 1.674 Impulse |
| Maximaler Sollwinkel in AUTO | 10° | 620 Impulse |

Die Regelung wertet den Ruderwinkelsensor aus. Die Impulszahlen dienen zur Umrechnung. Die Firmware zählt damit keine absolute Ruderposition. Bei 5°/s ergeben sich rechnerisch 310 Hz, sofern die konfigurierte Motorgrenze das zulässt. Die tatsächliche Abschaltgrenze kann näher an der Mitte liegen, etwa durch eine größere Bremsreserve. Der Rudertest fährt bei der Standardkonfiguration höchstens bis zur Befehlsgrenze von 15° nach außen. Mechanischer Nachlauf ist möglich.

**Nach dem Update** im Standby unter **Einstellungen** die [Mechanik prüfen](#mechanik-eintragen). AUTO und Rudertest bleiben bis zur Bestätigung gesperrt.

## Inhalt

- [Überblick](#überblick)
- [Repository-Struktur](#repository-struktur)
- [Hardware](#hardware)
- [Funktionsweise der ESP-Firmware](#funktionsweise-der-esp-firmware)
- [Installation: ESP-Firmware](#installation-esp-firmware)
- [Installation: Signal-K-Plugin `signalk-local-gui`](#installation-signal-k-plugin-signalk-local-gui)
- [Bedienung](#bedienung)
- [Konfiguration](#konfiguration)
- [Inbetriebnahme](#inbetriebnahme)
- [HTTP-Schnittstelle des ESP](#http-schnittstelle-des-esp)
- [Fehlersuche](#fehlersuche)
- [Sicherheitshinweise](#sicherheitshinweise)

## Überblick

```mermaid
flowchart LR
  GPS[Garmin 24xd<br/>NMEA 2000] --> SK[(Signal K)]
  KOMP[Maretron SSC300<br/>NMEA 2000] --> SK
  RUD[Ruderwinkel] --> SK
  SK -- "WebSocket (Delta-Stream)<br/>Kurs, ROT, Ruder, SOG" --> ESP[ESP32-C3 Mini<br/>Regler + Webseite]
  ESP -- "STEP / DIR / ENABLE" --> TR[TB6600-Treiber<br/>+ NEMA17]
  TR --> LR[Reibrad am Lenkrad]
  User((Bediener)) -- "Browser / Handy" --> ESP
  User -. "optional: Webapp in Signal K<br/>(signalk-local-gui)" .-> SK
  SK -. "HTTP-Proxy" .-> ESP
```

- Der ESP ist **nur lesender Signal-K-Client**. Er sendet nichts an Signal K zurück.
- Der Autopilot wird **ausschließlich über die Webseite des ESP** bedient. Es gibt keine Steuerung über die Autopilot-API von Signal K.
- Das Plugin `signalk-local-gui` ist ein **HTTP-Reverse-Proxy**: Signal K leitet die Anfragen der Webapp an den ESP weiter. Die Seite erscheint so in der Signal-K-Oberfläche (Webapps, App Dock) unter demselben Origin.

## Repository-Struktur

```
SignalK_Autopilot/
├── esp32_autopilot_c3/        ESP32-C3-Firmware (Arduino-Sketch, PlatformIO)
│   ├── esp32_autopilot_c3.ino
│   ├── Panel.h                Weboberfläche und Messfahrtauswertung
│   └── platformio.ini
└── signalk-local-gui/         Signal-K-Plugin (Webapp + HTTP-Proxy) für die ESP-Webseite
    ├── index.js               Plugin: Proxy unter /plugins/signalk-local-gui/site/
    ├── package.json           Webapp-Metadaten (Name, Icon)
    ├── README.md              Plugin-Beschreibung
    └── public/
        ├── index.html         Webapp: iframe mit der Proxy-URL
        └── icon.svg
```

## Hardware

| Komponente | Beschreibung |
|---|---|
| Mikrocontroller | ESP32-C3 Mini (WLAN) |
| Treiber | ARCELI TB6600 (optogekoppelte Eingänge) |
| Motor | NEMA 17 Schrittmotor |
| Mechanik | Reibrad, das am Außendurchmesser des Lenkrads angreift (ausrückbar!) |
| Antrieb | Motorboot als Vollgleiter mit Z-Antrieb, Autopilot nur in Verdrängerfahrt bei 9–12 km/h |
| GPS | Garmin 24xd (NMEA 2000) |
| Kompass | Maretron SSC300 (NMEA 2000): Magnetkurs, Nick, Roll, ROT |
| Ruderwinkel | vorläufig −30° bis +30°, als `steering.rudderAngle` in Signal K |

**Pinbelegung (anpassbar über die Defines am Anfang des Sketches):**

| Signal | GPIO | TB6600-Klemmen |
|---|---|---|
| STEP | 2 | PUL+ |
| DIR | 1 | DIR+ |
| ENABLE | 3 | ENA+ |

Die jeweiligen Minus-Klemmen (`PUL−`, `DIR−`, `ENA−`) kommen an **GND** des ESP („gemeinsame Kathode“). Dann gilt: GPIO high = Optokoppler an.

### Hinweise zum TB6600

- **ENABLE ist beim TB6600 invertiert gedacht:** Ein aktives ENA-Signal (Optokoppler an) **schaltet den Treiber ab**. Mit der obigen Verdrahtung bedeutet GPIO high „Treiber aus“ und GPIO low „Treiber an“. Das entspricht dem `active low`-Verhalten, das die Firmware annimmt. Ohne ENA-Verbindung ist der Treiber immer aktiv (Motor auch im Standby bestromt).
- **3,3-V-Pegel:** Der TB6600 ist für 5 V Steuersignale ausgelegt. Am ESP mit 3,3 V und „gemeinsamer Kathode“ läuft er oft zuverlässig, der Optokoppler-Strom ist aber knapp. Bei Aussetzern einen Transistor- oder Pufferbaustein (z. B. ULN2003 oder ein 74HCT-Gatter mit 5 V) zwischenschalten. Bei Pegelwandlung mit invertierendem Baustein die Logik beachten.
- **GPIO2 (STEP) ist ein Strapping-Pin** des ESP32-C3. Hängt dort die Optokoppler-Diode nach GND, kann der ESP beim Booten nicht mehr starten. Besser STEP auf einen freien Pin legen, z. B. GPIO4, und `STEP_PIN` im Sketch anpassen.
- **DIP-Schalter am Treiber:** Mikroschritte (S1–S3) und Strom (S4–S6) einstellen. Strom mindestens in Höhe des Nennstroms des Motors, nicht höher als nötig. `kv`, `max. Hz` und Beschleunigung in der Konfiguration hängen direkt von der Mikroschrittzahl ab (bei 1/16 sind es 3200 Schritte pro Umdrehung).
- **Richtungswechsel:** Der Treiber braucht etwas Vorlaufzeit zwischen DIR und STEP. Gehen beim Umkehren Schritte verloren, in `setDirectionPin(...)` eine Richtungs-Verzögerung setzen (falls deine FastAccelStepper-Version den dritten Parameter kennt).

## Funktionsweise der ESP-Firmware

### Datenquellen (Signal K)

Die Firmware verbindet sich per WebSocket mit `ws://<signalk-host>:<port>/signalk/v1/stream?subscribe=none` und abonniert:

| Pfad | Verwendung |
|---|---|
| `navigation.headingMagnetic` | Ist-Kurs (rad → Grad) |
| `navigation.rateOfTurn` | Drehrate für den D-Anteil (fehlt sie, wird sie aus der Kursänderung geschätzt) |
| `steering.rudderAngle` | Ruder-Ist-Wert für die innere Regelschleife |
| `navigation.speedOverGround` | Geschwindigkeitsgrenze (m/s → km/h) |

Vorzeichen-Konvention: Kurs steigt = Drehung nach Steuerbord, Ruderwinkel positiv = Steuerbord.

### Inbetriebnahme und Datenempfang

Unter **Einstellungen** zeigt die Empfangszeile je Sensor die Anzahl gültiger Werte seit dem WebSocket-Verbindungsaufbau und das Alter seit Empfang am ESP. Das Alter ist keine Messung der Laufzeit vom Sensor zum Server. Ein einmaliger Startwert kann aus dem Server-Cache stammen. Bei Problemen zwei Anzeigen im Abstand von zehn Sekunden vergleichen und die vier Pfade im Signal-K-Datenbrowser prüfen.

- Rot bedeutet getrennt. Gelb bedeutet, dass das Senden des Abos fehlgeschlagen ist oder Kurs, SOG oder Ruder fehlen bzw. zu alt sind. Grün bedeutet, dass alle drei Pflichtwerte aktuell sind. Die AUTO-Freigabe hat zusätzliche Bedingungen.
- Alle vier Pfade werden mit `instant` ohne `minPeriod` abonniert. Kurs und Ruder verfallen standardmäßig nach 1 s, SOG nach 3 s. Es werden keine Ersatzwerte erzeugt.
- Bei unbekanntem Umkehrspiel oder unbekannter Verzögerung (−1) bleibt die Bestätigung gesperrt. Teilwerte können ohne Bestätigung gespeichert werden. Beide Werte am Antrieb messen. Keine Platzhalter zur Freigabe verwenden. Bei älteren Profilen ggf. auch die AUTO-Obergrenze unter **Grenzen** prüfen (9 bis 12 km/h).

### Regelkonzept (Kaskade, 20 Hz)

1. **Äußere Schleife (Kurs):** `Soll-Ruder = Kp · Kursfehler − Kd · ROT`
   Der Kursfehler wird auf ±180° normiert, durch einen Tiefpass geglättet und mit einem Totband versehen, damit das Ruder nicht jedem Schlingern folgt. Der Soll-Ruderwinkel wird begrenzt.
2. **Innere Schleife (Ruder):** Aus `Soll-Ruder − Ist-Ruder` ergibt sich die Motor-Drehzahl `Hz = kv · Ruderfehler` (mit Mindest- und Höchstdrehzahl, Totband und Beschleunigungsrampe).

Der Rudersensor misst die tatsächliche Stellung. Schlupf, Spiel und Verzögerungen beeinflussen trotzdem die Regelung. Vor AUTO und Jog ist die [Mechanik einzutragen](#mechanik-eintragen).

Ein Druck auf **AUTO** hält den **aktuellen Kurs**. Der Zielkurs lässt sich danach in 1°- und 10°-Schritten verstellen.

### Sicherheitsfunktionen

Der Autopilot geht mit Alarmmeldung in **Standby** bei:

| Ursache | Standard |
|---|---|
| Kurs- oder Ruderdaten älter als Timeout | 1000 ms |
| SOG außerhalb des Fensters oder älter als 3 s | 9–12 km/h |
| Ruder erreicht die berechnete Grenze in AUTO | je Seite gemessener Anschlag abzüglich Reserve |
| Ruder bewegt sich bei gleichbleibendem Stellbefehl in Gegenrichtung | ab 0,5° gegenüber der Bewegungsreferenz |
| Kursabweichung dauerhaft zu groß | > 60° länger als 10 s |
| Motor läuft, Ruder bewegt sich nicht (Reibrad rutscht oder Blockade) | 3 s |

AUTO erfordert aktuelle Kurs-, Ruder- und SOG-Daten sowie eine aktive Signal-K-Verbindung. Eine Unterbrechung der Regelschleife über 250 ms führt beim nächsten Durchlauf zu Standby. Der Motor kann während einer blockierten Schleife weiterlaufen und nach einem Stoppbefehl nachlaufen. Ein mechanisch ausrückbarer Antrieb und ein unabhängiger Hardware-Not-Aus bleiben erforderlich.

## Installation: ESP-Firmware

### Variante A: PlatformIO

```bash
cd esp32_autopilot_c3
pio run
```

`platformio.ini` ist für das Board `lolin_c3_mini` vorbereitet und nutzt die Partitionstabelle `huge_app.csv` (ohne OTA, rund 3 MB für die App). Benötigte Bibliotheken werden automatisch geladen:

- `links2004/WebSockets`
- `bblanchon/ArduinoJson` (Version 7)
- `gin66/FastAccelStepper`

### Variante B: Arduino IDE

1. ESP32-Board-Paket (Arduino-ESP32) installieren, Board **ESP32C3 Dev Module** bzw. das passende C3-Mini-Board wählen.
2. Bibliotheken über den Bibliotheksverwalter installieren: **WebSockets** (Markus Sattler), **ArduinoJson** (Version 7), **FastAccelStepper**.
3. Einstellungen: *Partition Scheme* = **Huge APP**, *USB CDC On Boot* = **Enabled**.
4. `Panel.h` im selben Ordner wie `esp32_autopilot_c3.ino` belassen. Sketch öffnen und zuerst nur kompilieren.

### Erster Start

1. Im Sketch können `DEFAULT_SSID` und `DEFAULT_PASS` gesetzt werden. Alternativ konfigurierst du das WLAN später über die Webseite.
2. Beim Einschalten sucht der ESP bis zu **5 Minuten** nach dem konfigurierten Boots-WLAN. Steuer- und Webschleife laufen dabei weiter, die Regelung bleibt ohne frische Signal-K-Daten gesperrt. Ist noch keine SSID eingetragen oder kommt keine Verbindung zustande, öffnet er das geschützte WLAN **`Autopilot-Setup`**. Verbinde dich direkt damit und öffne **http://192.168.4.1/**.

   | Setup-WLAN | Wert |
   |---|---|
   | Name (SSID) | `Autopilot-Setup` |
   | Festes Standardpasswort | `Autopilot2027` |
   | Wartezeit ab Einschalten | 300 s |
   | Adresse der Konfiguration | http://192.168.4.1/ |

   Das Passwort ersetzt den früheren zufällig erzeugten Geräteschlüssel; es muss nicht mehr per USB ausgelesen werden. Es ist unabhängig vom Passwort des Boots-WLANs. Bei konfigurierter SSID versucht der ESP zusätzlich zur automatischen Wiederverbindung alle 30 Sekunden, das Boots-WLAN zu erreichen; auch während der Setup-Hotspot aktiv ist. Nach erfolgreicher Verbindung schaltet er den Hotspot ab. Fällt das Boots-WLAN später aus, schaltet AUTO/Rudertest auf Standby, alte Sensordaten werden ungültig und der ESP versucht weiter, sich zu verbinden. Ein erneuter Setup-Hotspot wird erst nach Neustart und erneuter Wartezeit angeboten. AUTO wird nicht automatisch wieder aktiviert.

   **Sicherheit:** Das Standardpasswort ist öffentlich in diesem Repository dokumentiert und schützt nicht vor Personen, die es kennen. Setup nur am vertrauenswürdigen, isolierten Ort mit ausgerücktem, stromlosem Antrieb durchführen. Die Weboberfläche selbst hat keine Anmeldung. Für einen privaten Einbau kann `WIFI_SETUP_PASSWORD` im Sketch auf ein eigenes WPA2-Passwort (8–63 Zeichen) geändert werden.
3. Im WLAN des Bootes ermittelst du die IP des ESP über die serielle Ausgabe (115200 Baud) oder die Geräteliste deines Routers und rufst `http://<ESP-IP>/` auf.
4. Unter **Einstellungen → Netzwerk** den **Signal-K-Host** eintragen (Standard `10.10.1.42`, Port `3000`), speichern, **Neustart**.

> Änderungen an WLAN, Hostname und Signal-K-Verbindung wirken erst nach einem Neustart. Reglerparameter wirken sofort.

## Installation: Signal-K-Plugin `signalk-local-gui`

Das Plugin ist eine eigenständige Signal-K-Webapp mit **HTTP-Reverse-Proxy**. Es zeigt die Weboberfläche des ESP innerhalb von Signal K an (**Webapps** bzw. App Dock). Es ist bewusst generisch gehalten und funktioniert für jedes lokale HTTP-Gerät, nach dem Prinzip von [`signalk-victron-gui`](https://github.com/utz-michael/SignalK_Victron_GUI).

### Wie es funktioniert

- `index.js` registriert unter `/plugins/signalk-local-gui/site/` einen Proxy, der Anfragen an `http://<Host>:<Port><Startpfad>` weiterleitet.
- HTML-Antworten werden umgeschrieben, sodass absolute Pfade der ESP-Seite (z. B. `/api/status`) wieder über den Proxy laufen. Frame-Sicherheitsheader des Ziels werden entfernt, Cookies und Authorization-Header nicht weitergegeben.
- `public/index.html` ruft `/plugins/signalk-local-gui/info` ab und lädt die Proxy-URL in einem iframe. Ist das Plugin nicht aktiv, lädt die Seite als Fallback direkt `http://192.168.192.66/`.

### Voraussetzungen

- Laufender Signal-K-Server mit Zugriff auf das Verzeichnis `~/.signalk`
- Der Signal-K-Rechner erreicht den ESP per HTTP (Port 80)

### Installation

```bash
cd ~
git clone https://github.com/utz-michael/SignalK_Autopilot.git

cd ~/.signalk
npm install ~/SignalK_Autopilot/signalk-local-gui

sudo systemctl restart signalk
```

### Konfiguration

1. In der Signal-K-Admin-Oberfläche unter **Server → Plugin Config → Lokale GUI (Proxy)** eintragen und speichern:

   | Feld | Standard | Bedeutung |
   |---|---|---|
   | Ziel-Host / IP | `192.168.192.66` | IP-Adresse des ESP |
   | HTTP-Port | `80` | Port der ESP-Webseite |
   | Startpfad | `/` | Startpfad der Webseite |

2. Das Plugin ist standardmäßig aktiviert. Die Webapp erscheint unter **Webapps** als **Lokale GUI 192.168.192.66**. Direktaufruf: `http://<SIGNALK-IP>:3000/signalk-local-gui/`. Im App Dock ggf. **Discover Installed Webapps** ausführen.
3. **Andere ESP-Adresse:** Neben der Plugin-Konfiguration auch den Fallback `fallback` in `public/index.html` und den Anzeigenamen (`displayName`) in `package.json` anpassen.

> Gib dem ESP im Router eine **feste IP** (DHCP-Reservierung). Die Firmware nutzt DHCP, und eine wechselnde Adresse bricht den Proxy.

### Grenzen

- Der Proxy arbeitet nur mit **HTTP, nicht mit WebSockets**. Die Autopilot-Oberfläche kommt damit zurecht, weil sie nur HTTP-Aufrufe nutzt (Statusabfrage alle 400 ms, Befehle per POST).
- Teste am Liegeplatz, ob **Speichern der Konfiguration** und der **Jog-Knopf** über den Proxy funktionieren. Falls nicht, rufe die Seite des ESP direkt auf (`http://<ESP-IP>/`).
- Die Webseite und die HTTP-Schnittstelle des ESP benötigen keine Anmeldung. Eine bestehende Anmeldung am Signal-K-Server bleibt davon unabhängig. Der Proxy entfernt Frame-Sicherheitsheader.

## Bedienung

Auf dem **9-Zoll-Display mit 1024 × 768 Pixeln** nutzt das Panel das Querformat. Maßgeblich ist der Platz im Signal-K-Fenster. Ab 740 × 520 CSS-Pixeln stehen die Anzeigen nebeneinander, bei geringerer Höhe oder Breite untereinander. Nach dem Firmware-Update die Webapp neu laden. Das Plugin kann unverändert bleiben.

- Links zeigt die Kompassrose den Magnetkurs, darunter stehen Sollkurs und Abweichung (Soll minus Ist). Der orange Zeiger markiert den Bug, die blaue Marke den Sollkurs.
- Rechts stehen Geschwindigkeit über Grund, Drehrate und Ruderwinkel. Weiß zeigt die aktuelle Ruderstellung, Hellblau die Sollstellung. Darunter liegt die Messfahrt mit CSV-Export.
- Unten liegen **−10°, −1°, AUTO/STANDBY, +1°, +10°**. Die Winkel ändern in AUTO den Zielkurs. **STANDBY** stoppt die Regelung. Ein roter Hinweis zeigt den Alarmgrund.
- Das **Reglersymbol oben rechts** öffnet im Standby die Einstellungen. Die Bereiche heißen **Mechanik**, **Regelung**, **Motor**, **Grenzen**, **Netzwerk** und **Rudertest**. Beim Wechsel der Bereiche bleiben Eingaben erhalten. **Speichern** übernimmt die Werte aller Bereiche. **Zurück** verwirft ungespeicherte Eingaben.
- Für den Rudertest die Taste der gewünschten Seite gedrückt halten. Der letzte Befehl gilt bis zu 400 ms, danach kann der Antrieb noch nachlaufen. **STOP / Alarm quittieren** sendet Standby.

## Messfahrt und Reglervergleich

**Versuchsstand ohne Freigabe für den Betrieb an Bord.** Vor dem ersten Test den Antrieb ausrücken. In der Simulation zuerst die Sensorvorzeichen prüfen, dann Ausfall der Sensordaten, Grenzwerte und Stopp testen. Bei alten Einstellungen über 12 km/h begrenzt die Firmware das Maximum auf 12. Ungültige gespeicherte Einstellungen sperren den Antrieb bis zur Korrektur und zum Neustart.

1. Im Standby die Mechanik und die angezeigten Grenzen überprüfen. Sicherstellen, dass nur die vorgesehenen Geräte Zugriff auf den ESP und den Signal-K-Proxy haben.
2. Bei stabiler Fahrt im Geschwindigkeitsfenster und gültigem ROT-Sensor in AUTO auf **Start** tippen. Eine zweite Person sollte die Anzeige bedienen. Kurs und Browserfenster für 120 s beibehalten. Die Messung selbst sendet keine Stellbefehle.
3. **Abbrechen** beendet nur die Messung. **STANDBY** stoppt die Regelung. Eine unterbrochene Browser-Verbindung beendet die Aufzeichnung, der ESP kann weiter in AUTO bleiben. Beim Verlassen des Geschwindigkeitsbereichs schaltet der ESP auf Standby. Wiederaufnahme nur manuell.
4. **CSV** vor dem Schließen sichern. Die Daten bleiben nur im Browser. Zeit ab Start und ESP-Zeit in ms, Winkel in Grad, ROT in °/s, SOG in km/h. Der Browser fragt etwa alle 400 ms ab. Lücken über einer Sekunde, Kurswechsel und fehlende Sensordaten brechen die Messung ab.
5. Die Anzeige nennt den quadratischen Mittelwert des Kursfehlers (RMS). Ein vereinfachtes Giermodell schätzt die Wirkung des Ruders und die Dämpfung aus den ersten 65 % der Daten. Der Rest dient zur Gegenprobe. Bei zu wenig Bewegung oder schlechter Vorhersage entfällt der Vorschlag.
6. Die Simulation prüft ±5° Kursabweichung bei zwei angenommenen Stellzeitkonstanten (0,5 und 1,5 s). Sie begrenzt die Stellrate mit der berechneten Impulsfrequenz, verzögert den Befehl in 50-ms-Schritten und berücksichtigt bei Richtungswechseln den eingetragenen Leerweg. Bei Erreichen einer Sollgrenze durch Messwert oder Sollwert entfällt der Vorschlag. Die Suche variiert Kp und Kd jeweils um maximal 10 %. Die gewichtete Summe aus quadriertem Kursfehler, Drehrate und Rudergeschwindigkeit muss für beide Stellzeiten um über 2 % sinken. Reibung, Spiel, Wellen und reale Antriebsverzögerungen können wesentlich abweichen. Ein Vorschlag ist keine Aussage über die Stabilität des realen Bootes. Keine automatische Übernahme, keine Änderung der bisherigen Kp/Kd-Startwerte.

### Tests ohne Boot

Im Projektordner `python3 tests/check.py` mit g++ und Node.js ab Version 18 ausführen. `python3 tests/wifi.py` prüft die WLAN-Start-/Ausfalllogik mit einer simulierten Uhr, einem simulierten WLAN und Signal-K-Client. `node tests/proxy.js` prüft das Plugin mit einem lokalen HTTP-Testserver. Die Tests verwenden Ausschnitte der tatsächlichen Regellogik und der Webauswertung mit simulierten Sensoren und Motor. Für den vollständigen Build im Ordner `esp32_autopilot_c3` den Befehl `pio run` verwenden.

**Prüfstatus der Zusammenführung (01.01.2027):** Alle drei Tests erfolgreich; vollständiger PlatformIO-Build für `c3mini` erfolgreich (Flash 41,4 %, RAM 12,6 %). Noch kein Test auf einem realen ESP32-C3 oder am Boot, keine Freigabe zur Fahrt. Vor Inbetriebnahme den neuen WLAN-Ablauf und die Abschaltung bei Datenverlust mit stromlosem, mechanisch ausgerücktem Antrieb am Prüfstand verifizieren.

## Konfiguration

Alle Werte lassen sich auf der Webseite unter **Einstellungen** ändern und werden im Flash des ESP gespeichert.

| Parameter | Standard | Bedeutung |
|---|---|---|
| Kp | 1.0 | Grad Ruder pro Grad Kursfehler |
| Kd | 1.0 | Grad Ruder pro (Grad/s) Drehrate |
| Totband Kurs | 1.0° | Kursfehler darunter wird ignoriert |
| Tiefpass Kursfehler | 0.5 s | Glättung des Kursfehlers |
| Max. Soll-Ruder | 10° | Begrenzung in AUTO je Richtung, nur kleiner einstellbar |
| Totband Ruder | 1.0° | Motor steht, wenn Ruderfehler darunter liegt |
| Motor-Hz pro Grad Ruderfehler (`kv`) | 100 | Verstärkung der inneren Schleife |
| Motor min. / max. Hz | 80 / 4000 | Drehzahlgrenzen |
| Motor Beschleunigung | 6000 Hz/s | Rampe |
| Jog-Geschwindigkeit | 800 Hz | für den Ruder-Test |
| Obergrenze AUTO | 12 km/h | einstellbar 9–12, Untergrenze fest 9 km/h |
| Sensor-Timeout | 1000 ms | ältere Daten lösen Standby aus |
| Max. Kursabweichung / Dauer | 60° / 10 s | dauerhaft größer → Standby |
| Motor-/Ruder-/ROT-Vorzeichen invertieren | aus | Anpassung an Einbaulage |
| WLAN, Hostname, Signal-K-Host/Port/Token | – | Neustart nötig |

### Mechanik eintragen

**Nach dem Update bleiben AUTO und Jog gesperrt**, bis alle Messwerte vorliegen und **Mechanik am Antrieb geprüft** aktiviert ist. Beim Laden deckelt die Firmware ältere Sollgrenzen auf 10° und Anschläge auf 30° pro Seite. Kleinere Werte und eingetragene Schrittzahlen bleiben erhalten. Bei einem früheren Profil ohne Bestätigung, einem gekürzten Anschlag oder einer unterbrochenen Speicherung ist eine erneute Prüfung erforderlich. Im Standby unter **Einstellungen** die Werte eintragen, speichern und die angezeigten Grenzen kontrollieren. Die Firmware fährt zur Kalibrierung keine Anschläge an. Messwerte extern am Prüfstand ermitteln. Die Zahlen in `Berechnung.xlsx` sind keine bestätigte Kalibrierung für den montierten Antrieb.

| Eingabe und API-Schlüssel | Einheit | Erstwert und Bedeutung |
|---|---|---|
| STEP-Impulse pro Grad Ruder `stepsdeg` | Impulse/° | Vorgabe 62, 0 = unbekannt. Tatsächliche Impulszahl inklusive TB6600-Mikroschritten durch den gemessenen Winkelweg teilen. Nach Änderungen an Übersetzung oder Treiber erneut messen. |
| Max. Rudergeschwindigkeit `rudrate` | °/s | 5 als Vorgabe. Zulässig sind Werte über 0 bis 40. |
| Anschläge `portend`, `stbdend` | ° | Vorgabe je 30, 0 = unbekannt. Beide Abstände von der kalibrierten Mitte **positiv** eintragen, höchstens 30° pro Seite. |
| Umkehrspiel `lashdeg` | ° am Ruder | −1 = unbekannt. Leerweg bei Richtungswechsel in STEP-Impulsen geteilt durch `stepsdeg`. Nur im Modell, keine zusätzlichen Motorimpulse. |
| Gemessene Verzögerung `delayms` | ms | −1 = unbekannt. Zeit vom Stellbefehl bis zur erkennbaren Winkeländerung im Signal-K-Empfang ohne Richtungswechsel, ganzzahlig bis 3000 ms. |

**Mechanik am Antrieb geprüft** (`omccheck`) erst nach Abgleich der Werte mit dem Antrieb aktivieren und speichern. Die Oberfläche entfernt das Häkchen bei Änderungen an Schrittzahl, Anschlägen, Spiel oder Verzögerung.

Null für Spiel oder Verzögerung bedeutet ausdrücklich ein Messergebnis. Bei unterschiedlichen Werten in beiden Richtungen für die Frequenzbegrenzung die kleinere Impulszahl pro Grad und für die Verzögerung die längere Zeit berücksichtigen. Werte nach dem Neustart kontrollieren. Ein unterbrochener Speichervorgang sperrt bei unvollständigem Profil die Bewegung.

**Berechnete Grenzen**

- AUTO und Jog verwenden höchstens `floor(min(maxhz, stepsdeg × rudrate))` Hz. Liegt diese Grenze unter `minhz`, wird die vollständige Konfiguration abgewiesen. Die reale Stellrate unter Last am Prüfstand nachmessen.
- Pro Seite zieht die Firmware vom Anschlag eine geschätzte Reserve ab. Es gilt der größere Wert aus 3° Mindestreserve und der dynamischen Reserve. Letztere umfasst 1° Zuschlag, den Weg während Messverzögerung, Sensor-Timeout und 250 ms Schleifenverzögerung sowie den rechnerischen Bremsweg bei maximaler Schrittfrequenz. Der verbleibende Weg muss größer als das Ruder-Totband sein. Zusätzlich begrenzt `rudlim` die Sollwerte und `rudlim + 5°` den Jog nach außen.
- AUTO geht an der berechneten Sicherheitsgrenze auf Standby. Der Status zeigt die Abschaltwinkel je Seite als `safePort` und `safeStbd`. Jog darf dort nur zurück zur Mitte fahren. Außerhalb der angegebenen mechanischen Anschläge bleibt Jog gesperrt. Vor einem erneuten Rudertest die Ursache eines Alarms klären und ihn im Standby quittieren.
- Bei ununterbrochenem Stellbefehl prüft die Firmware den Fortschritt in der angeforderten Richtung. Nach jeweils 0,5° Fortschritt setzt sie die Referenz neu. Gegenbewegung ab 0,5° oder fehlender Fortschritt über 3 s löst Standby aus. Nachlauf beim Richtungswechsel und Sensorauschen können Fehlalarme auslösen.
- `/api/status` und Messfahrt-CSV enthalten die Mechanikwerte, `limitHz`, die rechnerische Rate `rate`, die Reserve `reserve` und die positiven Sollgrenzen `portLim` und `stbdLim`.

**Prüfstand zuerst.** Die Reserve ist eine Schätzung. Verdrahtung, Bewegungsrichtung, tatsächlichen Nachlauf, mechanische Ausrückung und unabhängigen Not-Aus bei ausgerücktem Antrieb prüfen. Bei blockiertem ESP oder falschen Sensorwerten kann die Software die Grenzen nicht garantieren.

## Inbetriebnahme

Bitte in dieser Reihenfolge und zuerst am Liegeplatz:

1. **Mechanik:** Profil wie oben beschrieben ausfüllen und prüfen. Reibrad ausrückbar montieren. Du musst jederzeit von Hand lenken können.
2. **Vorzeichen Motor/Ruder:** Im Standby mit dem Jog-Knopf **Steuerbord** muss der angezeigte Ruderwinkel **steigen**. Läuft das Ruder in die falsche Richtung, die Motor-Drehrichtung invertieren. Stimmt die Richtung, aber der Wert hat das falsche Vorzeichen, den Ruderwinkel invertieren.
3. **Vorzeichen Kompass/ROT:** Boot nach Steuerbord drehen. Kurs und ROT müssen steigen bzw. positiv sein. Sonst die ROT invertieren.
4. **Innere Schleife:** `kv`, `max. Hz` und Beschleunigung vorsichtig einstellen, z. B. `kv` 50 und `max. Hz` 1500. Pendelt das Ruder um den Sollwert, `kv` verkleinern. Die Verzögerung über WLAN und Signal K macht diese Schleife träge.
5. **Kursregelung:** zuerst `Kd` etwas höher und `Kp` klein, dann `Kp` erhöhen. Ein nicht kursstabiles Boot im Verdrängerbetrieb braucht meist mehr Dämpfung (`Kd`), als man erwartet.
6. **Sicherheitsabschaltungen** (Datenverlust, Geschwindigkeit, Ruder-Blockade) am Liegeplatz durchspielen.

## HTTP-Schnittstelle des ESP

Die Webseite nutzt diese Endpunkte. Sie können auch für eigene Tests verwendet werden (`curl`).

| Methode | Pfad | Beschreibung |
|---|---|---|
| GET | `/` | Weboberfläche |
| GET | `/api/status` | Status als JSON (`state`, `target`, `heading`, `rudder`, `rudderCmd`, `rot`, `sog`, `sk`, `alarm`, `lim`) |
| POST | `/api/cmd?c=engage` | Autopilot einschalten (aktuellen Kurs halten) |
| POST | `/api/cmd?c=standby` | Standby |
| POST | `/api/cmd?c=adj&v=-10` | Zielkurs ändern (nur in AUTO, max. ±30°) |
| POST | `/api/cmd?c=jog&v=1` | Ruder-Test, 400 ms, nur mit vollständigem Profil im Standby ohne Alarm (`v` = ±1) |
| GET/POST | `/api/config` | Konfiguration lesen/schreiben |
| POST | `/api/reboot` | Neustart |

Alle Endpunkte sind ohne Passwort, Sitzung oder speziellen API-Schlüssel erreichbar. Steuerbefehle und Konfigurationsänderungen sind POST-Anfragen. Bei erkennbar fremden Browseranfragen prüft der ESP die mitgesendeten Herkunftsangaben. Diese Prüfung bietet keine Zugriffskontrolle, da die Angaben fehlen können, insbesondere beim Proxy. STANDBY bleibt jederzeit aufrufbar. Die bestehenden Prüfungen für Betriebszustand, Sensoren und Mechanik gelten weiterhin.

**Netzwerkdaten** werden per HTTP übertragen. Die Konfigurationsabfrage liefert für WLAN-Passwort und Signal-K-Token leere Felder. Bei unverändertem Ziel behalten leere Eingaben den gespeicherten Wert. Bei Wechsel der SSID das WLAN-Passwort neu eintragen, bei Änderung von Signal-K-Host oder Port das Token. Sonst löscht der ESP den zugehörigen alten Wert beim Speichern, damit er ihn nicht an ein neues Ziel sendet. Der optionale Token wird in der unverschlüsselten WebSocket-URL übertragen.

## Fehlersuche

| Symptom | Mögliche Ursache |
|---|---|
| Setup-WLAN erscheint nicht | Beim Start volle 5 Minuten abwarten; nach einer zwischenzeitlich erfolgreichen Verbindung wird der Hotspot erst nach einem Neustart wieder angeboten |
| Setup-WLAN Passwort wird abgelehnt | Standard `Autopilot2027`; bei alten Firmware-Versionen gilt ggf. noch der damalige Schlüssel |
| Overlay "ESP nicht erreichbar" | ESP nicht im WLAN, falsche IP, Browser im anderen Netz |
| Signal-K-Anzeige rot | Host/Port falsch, Signal-K-Security aktiv (Token eintragen) |
| AUTO lässt sich nicht einschalten | Signal K, Kurs, Ruder, SOG, Antrieb und Geschwindigkeitsfenster prüfen |
| Standby mit "Signal K / Kurs / Ruder fehlen" | Pfade liefern keine Updates (im Signal-K-Data-Browser prüfen) |
| Standby mit "Ruder reagiert nicht" | Reibrad rutscht, Motor zu schwach, Endanschlag, Ruderwinkel-Vorzeichen falsch |
| Ruder pendelt | `kv` zu groß, Latenz, `Kd` zu klein |
| ESP bootet nicht mit angeschlossenem Treiber | GPIO2 (STEP) ist Strapping-Pin: anderen Pin wählen (z. B. GPIO4) |
| Plugin: "Lokale GUI nicht erreichbar" | Falsche ESP-Adresse in der Plugin-Konfiguration, ESP nicht im Netz, ESP hat eine neue DHCP-Adresse |
| Plugin zeigt die Seite, Bedienung geht nicht | Proxy-Problem bei POST-Anfragen: ESP-Seite direkt aufrufen und Plugin-Log prüfen |

## Sicherheitshinweise

- Der Autopilot ist ein **Hilfsmittel**. Die Verantwortung für das Boot liegt immer beim Schiffsführer. Ständige Aufmerksamkeit ist Pflicht.
- Das Reibrad muss sich **mechanisch ausrücken** lassen, und der Motor muss sich von Hand überstimmen lassen.
- Die Software-Abschaltungen decken nicht alle Fehler ab, zum Beispiel einen falsch gemeldeten, aber plausiblen Kompasswert.
- Nutzung auf eigene Gefahr, ohne Gewähr.

## Lizenz

Das Plugin `signalk-local-gui` steht unter der **MIT-Lizenz** (siehe `package.json`). Für die ESP-Firmware ist noch keine Lizenz festgelegt. Bitte eine Lizenzdatei (`LICENSE`) ergänzen.
