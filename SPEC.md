# Spezifikation des ELECROW-Ports

Das CrowPanel zeigt eine Wetterkarte, Radar, Uhrzeit und Vorhersage auf dem TFT und bietet dieselben Grundfunktionen wie die bestehende Waveshare-Anwendung. Das Ziel ist ein eigener, reproduzierbarer Build für das in [STATUS.md](STATUS.md) verifizierte Gerät. Ablauf und Bedienung stehen in [PLAN.md](PLAN.md) und [RUNBOOK.md](RUNBOOK.md).

## Hardware und Grenzen

| Merkmal | Vorgabe |
|---|---|
| Zielgerät | ELECROW CrowPanel DIS08070H V3.0, ESP32-S3, 800×480 RGB565 im Querformat, kapazitiver GT911-Touch |
| Flash und PSRAM | 4 MiB physischer Quad-SPI-Flash. 8 MiB integrierter Octal-PSRAM für LCD-Framebuffer und Karten-Sprites. |
| Windows-Schnittstelle | USB-C über die CH340-UART-Brücke. Am geprüften Rechner ist der Port `COM11`. |
| Versorgung | 5 V DC, 2 A laut Hersteller. |
| Touch und Backlight | Laut V3.0-Referenz SDA GPIO 19, SCL GPIO 20, PCA9557 an `0x18` mit Touch-RST auf IO0 und INT auf IO1. Backlight direkt an GPIO 2. Sequenz, Pegel, GT911-Adresse und Koordinaten auf dem Zielgerät bestätigen. |
| USB und Provisionierung | GPIO 19/20 sind für Touch-I²C vorgesehen. Das ELECROW-Profil verwendet UART für Diagnose und den WiFiManager-Einrichtungszugang. Die native USB-Improv-Initialisierung des Waveshare-Profils darf auf diesem Ziel den Touch-Bus nicht belegen. |

Die Herstellerreferenz für Arduino nennt `D0…D15 = 15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45` und `DE / VSYNC / HSYNC / PCLK = 41 / 40 / 39 / 0`. Ihr Startwert ist 15 MHz mit horizontalem Timing `40/48/40`, vertikalem Timing `1/31/13` (Front Porch, Impulsbreite, Back Porch), negativer PCLK-Flanke und PCLK-Ruhepegel Low. Das V3.0-ESPHome-Beispiel vertauscht in der blauen Pinliste GPIO 7 und GPIO 5. Die Arduino-Belegung ist ein Referenzwert. Schaltplan und Farbtest entscheiden über ihre Freigabe. [ELECROW-Hardware-Wiki](https://media-cdn.elecrow.com/wiki/esp32-display-702727-intelligent-touch-screen-wi-fi26ble-800480-hmi-display.html) · [V3.0-ESPHome-Beispiel](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/blob/master/example/V3.0/ESPHome/basic-hmi-70inch.yaml)

### Flash-Layout

Die eigene Partitionstabelle muss vollständig unter `0x400000` bleiben. Sie braucht NVS für Geräteeinstellungen und zwei gleich große OTA-Slots. Der folgende Entwurf enthält keinen Dateisystembereich, da die WebUI eingebettet ist. Die erzeugte Partitionstabelle und die tatsächliche Image-Größe entscheiden in Phase 1 über die Freigabe.

| Partition | Start | Größe |
|---|---:|---:|
| NVS | `0x9000` | `0x5000` |
| OTA-Auswahl (`otadata`) | `0xE000` | `0x2000` |
| App 0 (`ota_0`) | `0x10000` | `0x1F0000` |
| App 1 (`ota_1`) | `0x200000` | `0x1F0000` |
| Coredump | `0x3F0000` | `0x10000` |

Die bisherigen NVS- und `otadata`-Offsets bleiben im Entwurf erhalten. Ob das vorhandene Geräte-NVS tatsächlich kompatibel ist und ein bestimmter Upload es erhält, muss anhand der erzeugten Images und Upload-Schritte geprüft werden. [Espressif-Partitionsregeln](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/partition-tables.html)

## Software und Funktion

- Ausgangspunkt ist Upstream `1.6.0-dev` mit PlatformIO, pioarduino `55.03.37`, Arduino-ESP32 `3.3.7` auf ESP-IDF `5.5.2`, C++17 und LovyanGFX `d504ab7` mit dem RGB-Treiberfix. Die vorhandenen Abhängigkeiten und [Testverfahren](tests/README.md) bleiben die Basis. Das ELECROW-Environment `esp32s3-elecrow-7inch` ist für Phase 1 vorgesehen. Die bestehende [Build-Konfiguration](platformio.ini) führt derzeit Waveshare-Profile.
- Das Gerät lässt sich per WLAN-Einrichtungszugang verbinden. Standort, Zeitzone, Ebenenoptionen und Nachtmodus sind einstellbar. Einstellungen überstehen einen Neustart. Wetterdaten und Karten bauen auf den vorhandenen Render- und Cache-Pfaden auf. Fehlende oder alte Daten sind am Gerät erkennbar.
- Auf dem TFT sind Karte, aktuelle Wetterwerte, Uhrzeit und Vorhersage sichtbar. Touch bedient Kartenstil, Zoom, Ebenen und Vorhersagegrafiken. Der Nachtmodus dimmt das Backlight und unterstützt Aufwecken per Touch.
- Die lokale WebUI zeigt TFT-Spiegel, Datenalter und Firmwareversion. Sie erlaubt Bedienung und Konfiguration im vertrauenswürdigen LAN. OTA bleibt bis zur Einrichtung eines Passworts inaktiv und verwendet die beiden App-Slots. Die bestehende Geräteidentität und WebUI-Schnittstelle bleiben kompatibel.

### Datenquellen

| Dienst | Funktion |
|---|---|
| Open-Meteo | Aktuelles Wetter, Vorhersage bis zu 16 Tagen und Standortsuche im Browser. Fehlende Werte und unvollständige letzte Tage bleiben als solche erkennbar. |
| RainViewer | Radar-Metadaten und PNG-Kacheln. Radar ist bis Zoom 7 vorgesehen. Darüber bleibt die Basiskarte bedienbar. |
| OpenWeatherMap | Optionale Wolken- und Niederschlagsebenen mit lokal hinterlegtem, gültigem API-Schlüssel. Ohne Schlüssel bleibt Radar nutzbar. |
| CARTO, OpenTopoMap, OpenStreetMap | Dunkle, topografische und Straßen-Basiskarten. |
| NTP | Uhrzeit, ergänzt um die konfigurierte Zeitzone und Sommerzeitregeln. |

Die bestehenden Schnittstellen sind in der [Upstream-README](README.md#api) beschrieben. Nutzungsbedingungen und sichtbare Quellenattribution sind vor einer Veröffentlichung zu klären. Der offene Stand steht in [STATUS.md](STATUS.md#lizenz-und-attribution).

## Abnahmekriterien

| Bereich | Nachweis auf dem Zielgerät |
|---|---|
| Build und Start | Das ELECROW-Profil baut mit 4 MiB Flash und aktiver PSRAM-Unterstützung. Die App passt in beide Slots. Kaltstart und Neustart führen aus dem Bootloader in die Anwendung. Die Diagnose bestätigt PSRAM-Erkennung und erfolgreiche Pufferallokation. |
| RGB, Backlight und Touch | Vollflächiges Schwarz, Weiß, Rot, Grün, Blau und ein abgestufter Verlauf erscheinen korrekt. Unter WLAN-Last gibt es kein sichtbares Flackern oder Verrutschen. Helligkeit und Nachtmodus funktionieren. Alle vier Ecken, Mitte, Bedienflächen und Touch-Aufwecken stimmen in Querformat und Orientierung. |
| WLAN und Wetter | Ein frisches Setup, ein Neustart mit gespeicherten Werten und Wiederverbinden nach WLAN-Ausfall funktionieren. Uhr und Wetter sind plausibel. Datenalter und Fehler werden angezeigt. Eine Wiederverbindung führt zu einer erfolgreichen Aktualisierung. |
| Dashboard und Radar | Basiskarten, Radar und Vorhersagegrafiken lassen sich bedienen. Zoom oberhalb 7 und ein fehlender oder ungültiger OpenWeatherMap-Schlüssel führen zu einem verständlichen Zustand. Bestehende gültige Karten bleiben bei Kachelfehlern sichtbar. |
| WebUI und OTA | TFT-Spiegel und Bedienung stimmen überein. Konfiguration bleibt nach Neustart erhalten. Ein freigegebenes OTA-Update bootet den anderen Slot und behält die Einstellungen. Ein unterbrochener Transfer lässt den bisherigen startfähigen Slot verwendbar. |
| Stabilität | Ein Nachtzyklus mit anschließendem Touch-Aufwecken, Netzunterbrechung und wiederholten Karten- und Grafikwechseln ist protokolliert. Der Test zeigt keine Neustartschleife, keinen fortlaufenden Heap-/PSRAM-Verlust und eine bedienbare Anzeige während der WebUI-Spiegelung. |
