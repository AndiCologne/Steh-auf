# Steh auf

ESP32-S3 als Bluetooth-Brücke für einen höhenverstellbaren Schreibtisch mit **Linak-DPG-Steuerung** (z. B. BoHo-Office, App „Desk Control“).
Weboberfläche und geheime Webhooks, z. B. für das Stream Deck.

## Funktionen
- Hoch / Runter (gedrückt halten), Stopp
- Bestimmte Höhe in cm anfahren
- Zwei Positionen speichern (aktuelle Höhe oder cm-Wert)
- Webhooks `/hook/<schlüssel>/pos1`, `/pos2`, `/stop`, `/status` (GET oder POST). Vor der Fahrt blinkt die LED 3 s rot; ein zweiter Aufruf während der Fahrt stoppt.
- LED (GPIO48): rot blinkend = Warnung, orange = Fahrt, grün = angekommen, magenta = Abbruch (Hindernis/Endlage), blau = kein Tisch / Kopplung
- Kopplung über die Weboberfläche (Kopplungstaste am Tisch drücken)
- WLAN-Einrichtung über Captive Portal `Steh-auf-Setup` (BOOT beim Einschalten halten = WLAN vergessen)
- OTA-Update (`steh-auf.local`, Passwort in `secrets.h`)

## Linak-Protokoll (kurz)
| Service / Char | Zweck |
|---|---|
| 99fa0002 | Steuerbefehle: `FE 00` Wake, `FF 00` Stopp, `47 00` hoch, `46 00` runter |
| 99fa0011 | DPG: `7F 81 00` Versatz lesen, `7F 86 00` User-ID lesen, `7F 86 80 01 <16 Byte>` User-ID setzen |
| 99fa0021 | Höhe (uint16, 0,1 mm über Tiefstlage) + Geschwindigkeit (int16), Notify |
| 99fa0031 | Zielhöhe (uint16, 0,1 mm), wiederholt alle 200 ms schreiben |

**Wichtig:** Die Steuerung ignoriert Fahrbefehle, bis ein Client eine User-ID gesetzt hat. Die Firmware liest die im Tisch gespeicherte ID und setzt sie erneut.

## Bauen
```
cp Steh-auf/secrets.example.h Steh-auf/secrets.h   # OTA-Passwort setzen
arduino-cli compile -b "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" Steh-auf
```
Bibliotheken: ESP Async WebServer, Async TCP, WiFiManager. ESP32-Core 3.3.x (NimBLE).

`tools/BleProbe` liest die GATT-Struktur eines Tisches aus (nur lesend).
