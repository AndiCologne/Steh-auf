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

Sonst nichts: kein Eingriff in den Tisch, keine Kabel zum Tisch.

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

## LED

| Farbe | Bedeutung |
|---|---|
| dunkelgrün | bereit, Tisch verbunden |
| rot blinkend | Warnung: Tisch fährt gleich (Webhook) |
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

- Akustisches Signal vor der Fahrt (Platzhalter `signalEvent()` in der Firmware)
- Home-Assistant-Anbindung per MQTT

## Lizenz

MIT, siehe [LICENSE](LICENSE). Linak, BoHo-Office und Stream Deck sind Marken ihrer jeweiligen Inhaber.
Dieses Projekt steht in keiner Verbindung zu ihnen.
