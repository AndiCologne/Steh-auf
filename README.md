# Steh auf

**Schreibtisch mit Linak-Steuerung per WLAN, Weboberfläche und Stream Deck steuern.**

Ein ESP32-S3 verbindet sich per Bluetooth mit der Linak-DPG-Steuerung eines höhenverstellbaren Schreibtischs
(z. B. BoHo-Office, bedienbar mit der App „Desk Control“) und macht ihn im Heimnetz erreichbar:
mit einer Weboberfläche im iOS-Stil und mit Webhooks, die man z. B. auf Stream-Deck-Tasten legen kann.

<p>
<img src="docs/screenshots/hell.png" width="200" alt="Startansicht hell">
<img src="docs/screenshots/dunkel.png" width="200" alt="Startansicht dunkel">
<img src="docs/screenshots/warnung.png" width="200" alt="Warnung vor einer Webhook-Fahrt">
<img src="docs/screenshots/fahrt.png" width="200" alt="Tisch fährt auf Position 2">
</p>

## Funktionen

- **Hoch / Runter**: fährt, solange die Taste gedrückt ist, mit sanftem Anfahren und Abbremsen der Steuerung
- **Bestimmte Höhe** in cm anfahren
- **Zwei Positionen** speichern (aktuelle Höhe übernehmen oder Wert eintippen)
- **Webhooks** mit geheimem Schlüssel in der URL, z. B. für das Stream Deck
- **Warnsignal** vor Webhook-Fahrten: die RGB-LED blinkt 3 s rot (einstellbar), dann orange während der Fahrt
- **Warnton** (optional): ein kleiner Piezo-Summer piept im Takt der roten LED, abschaltbar und mit Test-Knopf in der Oberfläche
- **Sicherheit**: Die Kollisionserkennung der Linak-Steuerung bleibt aktiv. Hält der Tisch unterwegs an, bricht der ESP die Fahrt ab und versucht es nicht erneut.
- **Kopplung** mit dem Tisch direkt in der Weboberfläche
- Höhe in cm wie am Bedienteil (der Versatz wird von der Steuerung gelesen, optional manuell kalibrierbar)
- Hell- und Dunkelmodus, als Web-App auf dem iPhone-Home-Bildschirm nutzbar
- WLAN-Einrichtung per Captive Portal, Firmware-Updates per WLAN (OTA)

<details>
<summary>Komplette Oberfläche (hell / dunkel)</summary>
<p>
<img src="docs/screenshots/komplett-hell.png" width="300" alt="Komplette Oberfläche hell">
<img src="docs/screenshots/komplett-dunkel.png" width="300" alt="Komplette Oberfläche dunkel">
</p>
</details>

## Hardware

- ESP32-S3-DevKit (getestet: N16R8 mit WS2812-RGB-LED an GPIO48)
- Schreibtisch mit Linak-DPG-Bluetooth-Steuerung (Gerät meldet sich als „DPG“, Hersteller „LINAK A/S“)
- optional: **passiver Piezo-Summer** für den Warnton (z. B. KEPO, unter 1 €) und 2 Steckkabel (Dupont, Buchse auf Buchse)

Kein Eingriff in den Tisch, keine Kabel zum Tisch.

## Warnton anschließen (Schritt für Schritt)

Für den Warnton braucht man nur **zwei Kabel**, kein Löten, keine weiteren Bauteile.

**1. Den richtigen Summer erkennen.** Es gibt zwei Sorten Piezo-Summer, die gleich aussehen:

| | aktiver Summer | passiver Summer (wird hier gebraucht) |
|---|---|---|
| Unterseite | meist geschlossen, oft mit Aufkleber | oft offen, man sieht eine kleine Platine |
| Test: Beine kurz an 3 V (z. B. 2 AA-Batterien) halten | piept | **bleibt still** oder knackt nur |

Ein aktiver Summer funktioniert zur Not auch, piept dann aber immer in seiner festen Tonhöhe.

**2. Die Pins am ESP32 finden.** Die Zahlen neben den Pins sind die GPIO-Nummern. Benötigt werden:

- **4** = GPIO4, gibt das Tonsignal aus
- **G** oder **GND** = Masse (gibt es mehrfach, jeder davon geht)

Beim ESP32-S3-DevKitC-1 und den meisten Nachbauten sieht das so aus (USB-Buchsen unten):

```
                ┌────────────┐
          3V3 ──┤ ●        ● ├── G    ← GND
          3V3 ──┤ ●        ● ├── TX
          RST ──┤ ●        ● ├── RX
GPIO4 →     4 ──┤ ●        ● ├── 1
            5 ──┤ ●        ● ├── 2
            6 ──┤ ●        ● ├── 42
           …    │    …       │   …
           5V ──┤ ●        ● ├── G
GND   →     G ──┤ ●        ● ├── G
                └──┬─────┬───┘
                  USB   USB
```

Bei anderen Boards kann die Reihenfolge abweichen. Entscheidend ist die **Beschriftung** auf der Platine, nicht die Position.

**3. Verbinden.**

```
   ESP32-S3                    Piezo-Summer
  ┌─────────┐                    ┌─────┐
  │   4  ●──┼──── Kabel 1 ───────┤  +  │
  │         │                    │     │
  │   G  ●──┼──── Kabel 2 ───────┤  –  │
  └─────────┘                    └─────┘
```

- Hat der Summer ein **+** oder ein längeres Bein, kommt das an **4**. Sind beide Beine gleich lang und unbeschriftet, ist die Richtung egal.
- **Nicht** an **3V3** oder **5V** anschließen: Dann piept nichts. Beschädigt wird dabei aber nichts.
- Ein normaler **Lautsprecher** (z. B. 8 Ω) darf **nicht** direkt an den Pin. Er zieht zu viel Strom und kann den ESP beschädigen. Dafür braucht man einen Verstärker (z. B. MAX98357A).

**4. Testen.** In der Weboberfläche unter *Einstellungen → Warnton testen* tippen. Alternativ im Browser
`http://steh-auf.local/api/beep` aufrufen.

**5. Tonhöhe anpassen (optional).** Jeder Piezo ist bei einer bestimmten Frequenz am lautesten (oft 2–4 kHz). Probehören:
`http://steh-auf.local/api/beep?hz=3000&ms=600`, dann mit anderen Werten wiederholen. Den lautesten Wert dauerhaft speichern:
`http://steh-auf.local/api/settings?beephz=3500` (Standard: 3500 Hz).

## Einrichtung

1. **Firmware bauen und flashen** (Arduino-CLI, ESP32-Core 3.3.x):
   ```bash
   cp Steh-auf/secrets.example.h Steh-auf/secrets.h   # eigenes OTA-Passwort eintragen
   FQBN="esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
   arduino-cli compile -b "$FQBN" Steh-auf
   arduino-cli upload  -b "$FQBN" -p /dev/ttyACM0 Steh-auf
   ```
   Bibliotheken: *ESP Async WebServer*, *Async TCP*, *WiFiManager*.
2. **WLAN**: Mit dem WLAN `Steh-auf-Setup` verbinden und im Portal das Heim-WLAN eintragen.
   (BOOT-Taste beim Einschalten gedrückt halten = WLAN vergessen.)
3. **Weboberfläche** öffnen: `http://steh-auf.local` oder die IP-Adresse des ESP.
4. **Tisch koppeln**: *Tisch → Tische suchen*, den Tisch antippen und dabei die **Bluetooth-Taste am Bedienteil** gedrückt halten,
   bis die Kopplung bestätigt wird. Danach verbindet sich der ESP nach jedem Neustart von selbst.

Die Linak-Steuerung erlaubt nur **eine** Bluetooth-Verbindung gleichzeitig. Solange der ESP verbunden ist,
kann die App „Desk Control“ den Tisch nicht steuern.

## Webhooks / Stream Deck

```
http://<ESP-IP>/hook/<schlüssel>/pos1     Position 1 anfahren
http://<ESP-IP>/hook/<schlüssel>/pos2     Position 2 anfahren
http://<ESP-IP>/hook/<schlüssel>/stop     Stopp
http://<ESP-IP>/hook/<schlüssel>/status   Status als JSON
```

- GET oder POST, keine weitere Authentifizierung. Der Schlüssel wird beim ersten Start zufällig erzeugt
  und kann in der Oberfläche neu erzeugt werden. Die fertigen URLs stehen dort zum Kopieren.
- Ein zweiter Aufruf während der Warnung oder der Fahrt **stoppt** den Tisch. Eine Stream-Deck-Taste ist damit Start und Stopp zugleich.
- Stream Deck: ein Plugin verwenden, das die URL im Hintergrund aufruft (z. B. „API Ninja“ oder „Web Requests“) mit einer GET-Anfrage.
  Die eingebaute Aktion „Website“ öffnet nur den Browser.
- Tipp: Dem ESP im Router eine feste IP geben und diese statt `steh-auf.local` verwenden.

## LED und Warnton

| Farbe | Bedeutung |
|---|---|
| dunkelgrün | bereit, Tisch verbunden |
| rot blinkend | Warnung: Tisch fährt gleich (Webhook); der Summer piept im selben Takt |
| orange | Tisch fährt |
| grün | angekommen |
| magenta blinkend | Fahrt abgebrochen (Hindernis, Endlage, Verbindung verloren) |
| blau langsam | kein Tisch verbunden |
| blau schnell | Suche / Kopplung läuft |

## HTTP-API

| Pfad | Zweck |
|---|---|
| `/api/status` | Status als JSON (Höhe in mm, Zustand, Positionen, …) |
| `/api/goto?cm=112` / `?pos=1` | Höhe bzw. Position anfahren (ohne Warnung) |
| `/api/jog?dir=up\|down` | ein Stück fahren; alle 250 ms wiederholen, sonst stoppt der Tisch nach 600 ms |
| `/api/stop` | Stopp |
| `/api/save?pos=1[&cm=112]` | Position speichern (ohne `cm`: aktuelle Höhe) |
| `/api/settings?warn=3000` / `?cal=73.3` / `?newsecret=1` | Warnzeit (ms), Kalibrierung, neuer Webhook-Schlüssel |
| `/api/settings?beep=1\|0` / `?beephz=3500` | Warnton an/aus, Tonhöhe (Hz) |
| `/api/beep[?hz=3000&ms=600]` | Testton (Standard: eingestellte Tonhöhe, 400 ms) |
| `/api/scan`, `/api/scanresult`, `/api/pair?addr=…`, `/api/forget` | Kopplung |
| `/api/log`, `/api/raw?ch=control\|target\|dpg&hex=…` | Diagnose |

Die Oberfläche und die API haben keine Anmeldung. Der ESP gehört also nur in ein vertrauenswürdiges Heimnetz.

## Linak-DPG-Protokoll (kurz)

| Characteristic | Zweck |
|---|---|
| `99fa0002` | Steuerbefehle: `FE 00` Wake, `FF 00` Stopp, `47 00` hoch, `46 00` runter |
| `99fa0011` | DPG-Befehle: `7F 81 00` Versatz lesen, `7F 86 00` User-ID lesen, `7F 86 80 01 <16 Byte>` User-ID setzen |
| `99fa0021` | Höhe (uint16 LE, 0,1 mm über der Tiefstlage) + Geschwindigkeit (int16), Notify |
| `99fa0031` | Zielhöhe (uint16 LE, 0,1 mm); während der Fahrt etwa alle 200 ms erneut schreiben |

UUID-Schema: `99fa00xx-338a-1024-8a49-009c0215f78a`.

**Wichtig:** Die Steuerung ignoriert Fahrbefehle, bis ein Client eine User-ID gesetzt hat, wie es die App „Desk Control“ tut.
Die Firmware liest die im Tisch gespeicherte ID und setzt sie bei jeder Verbindung erneut.
Neue Geräte nimmt die Steuerung nur an, solange ihre Bluetooth-Taste aktiv ist.

`tools/BleProbe` ist ein kleiner Sketch, der die GATT-Struktur eines Tisches ausliest und Höhenmeldungen mitschreibt (nur lesend).

## Geplant

- Home-Assistant-Anbindung per MQTT

## Lizenz

MIT, siehe [LICENSE](LICENSE). Linak, BoHo-Office und Stream Deck sind Marken ihrer jeweiligen Inhaber.
Dieses Projekt steht in keiner Verbindung zu ihnen.
