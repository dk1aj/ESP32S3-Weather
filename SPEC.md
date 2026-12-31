# Spezifikation des ELECROW-Ports

Das CrowPanel zeigt eine Wetterkarte, Radar, Uhrzeit und Vorhersage auf dem TFT und bietet dieselben Grundfunktionen wie die bestehende Waveshare-Anwendung. Das Ziel ist ein eigener, reproduzierbarer Build für das in [STATUS.md](STATUS.md) verifizierte Gerät. Ablauf und Bedienung stehen in [PLAN.md](PLAN.md) und [RUNBOOK.md](RUNBOOK.md).

## Hardware und Grenzen

| Merkmal | Vorgabe |
|---|---|
| Zielgerät | ELECROW CrowPanel DIS08070H V3.0, ESP32-S3, 800×480 RGB565 im Querformat, kapazitiver GT911-Touch |
| Flash und PSRAM | 4 MiB physischer Quad-SPI-Flash. 8 MiB integrierter Octal-PSRAM für LCD-Framebuffer und Karten-Sprites. |
| Windows-Schnittstelle | USB-C über die CH340-UART-Brücke. Am geprüften Rechner ist der Port `COM11`. |
| Versorgung | 5 V DC, 2 A laut Hersteller. |
| USB und Provisionierung | GPIO 19/20 sind für Touch-I²C vorgesehen. Das ELECROW-Profil verwendet UART für Diagnose und den WiFiManager-Einrichtungszugang. Die native USB-Improv-Initialisierung des Waveshare-Profils darf auf diesem Ziel den Touch-Bus nicht belegen. |

### Vergleich der Hardware-Referenzen

Auf dem Zielgerät bestätigt sind Modell und Platinenrevision sowie die in [STATUS.md](STATUS.md#aufträge-001-bis-003) erfassten Werte zu Chip, Flash, PSRAM und UART. RGB, Backlight und Touch sind bisher anhand von Quellcode, Herstellerbeispielen und Schaltplan abgeglichen. Die Funktionsprüfung am Panel steht aus.

| Signal oder Einstellung | Pavleskis Originalsketch | ELECROW V3.0 laut Hersteller | Aktuelle Waveshare-Implementierung |
|---|---|---|---|
| RGB-Daten, GPIO für `D0…D15` | `15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45` | Schaltplan und Arduino-/PlatformIO-Beispiele stützen diese Reihenfolge. Am LCD-Stecker liegen die fünf blauen Bits `B3…B7` auf GPIO `15, 7, 6, 5, 4`. Das ESPHome-Beispiel vertauscht GPIO 7 und 5. | `14, 38, 18, 17, 10, 39, 0, 45, 48, 47, 21, 1, 2, 42, 41, 40` |
| `DE / VSYNC / HSYNC / PCLK` | `41 / 40 / 39 / 0` | Der Schaltplan bestätigt die Leitungen einschließlich GPIO 0 über R38 zum LCD-Takt. | `5 / 3 / 46 / 7` |
| Pixeltakt und Timing | 12 MHz. Horizontal `40/48/40`, vertikal `1/31/13` (Front Porch, Impulsbreite, Back Porch). Negative PCLK-Flanke, Ruhepegel von DE und PCLK Low. H-/V-Polarität bleibt im Sketch beim Bibliotheksstandard. | Gleiche Porch-Werte und Flanke in den Arduino-/PlatformIO-Beispielen. Arduino-Wiki 15 MHz mit H-/V-Polarität `0/0`. Das PlatformIO-Beispiel mit Doppelbuffer verwendet 24 MHz. | 14 MHz. Horizontal `8/4/8`, vertikal `16/4/16`, H-/V-Polarität `0/0`, PCLK-Ruhepegel High. |
| Backlight | `Light_PWM` direkt an GPIO 2, 44,1 kHz, PWM-Kanal 7. | GPIO 2 führt zum Backlight-Enable. PlatformIO schaltet mit High ein, ESPHome nutzt Hardware-PWM mit 1.220 Hz. | CH422G EXIO2. Normalbetrieb mit Ein/Aus, im Nachtmodus optional 100-Hz-Software-PWM. |
| Touch-I²C und Reset | SDA GPIO 19, SCL GPIO 20. `setup()` schreibt `0x3B` in Register `0x01` an Adresse `0x18` und ruft danach das externe `touch_init()` auf. Die Implementierung aus `touch.h` liegt dem Originalsketch im Repository nicht bei. | PCA9557 an `0x18`, IO0 an Touch-Reset und IO1 an INT. Das PlatformIO-Beispiel prüft den GT911 an `0x5D`. | SDA GPIO 8, SCL GPIO 9, INT direkt auf GPIO 4, Reset über CH422G EXIO1. GT911 an `0x5D`. |

[Originalsketch](docs/weather_dashboard_original_code.c#L53-L97) · [Original-Setup](docs/weather_dashboard_original_code.c#L1112-L1124) · [Waveshare-Konfiguration](include/config.h#L100-L139) · [Waveshare-RGB-Treiber](include/waveshare_display.h) · [Waveshare-Reset und Backlight](src/display_hw.cpp)

[ELECROW-V3.0-Schaltplan](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/blob/5091413eb21200264c2b025078154f27944eac24/Eagle_SCH%26PCB/V3.0/CrowPanel%20ESP32%20Display-7.0-inch-V3.0-20240420.sch) · [ELECROW-Arduino-Referenz](https://media-cdn.elecrow.com/wiki/esp32-display-702727-intelligent-touch-screen-wi-fi26ble-800480-hmi-display.html#schematic-diagram) · [V3.0-PlatformIO-RGB](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/blob/5091413eb21200264c2b025078154f27944eac24/example/V3.0/PlatformIO70/src/main.cpp) · [V3.0-ESPHome](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/blob/5091413eb21200264c2b025078154f27944eac24/example/V3.0/ESPHome/basic-hmi-70inch.yaml)

Für den ersten Farbtest dient Pavleskis Kombination aus Belegung und 12-MHz-Timing als Ausgangspunkt. Die 15 und 24 MHz aus den Herstellerbeispielen sind Vergleichswerte. GPIO 2 kann für das Testbild gemäß Herstellerreferenz zunächst mit festem Pegel geschaltet werden. Frequenz und Kanal aus dem Original sind Betriebswerte seines Sketches und werden erst nach dem Helligkeits- und Stabilitätstest festgelegt.

Für V3.0 schaltet die dokumentierte Resetsequenz PCA9557-IO0 und -IO1 zuerst auf Ausgang und zieht beide für 20 ms auf Low. Danach gibt sie IO0 frei, wartet 100 ms und schaltet IO1 auf Eingang. Der GT911 kann anschließend über I²C abgefragt werden. Register `0x01` ist das Ausgangsregister des PCA9557. Die Pinrichtung liegt in `0x03`, und nach dem Einschalten stehen die Pins auf Eingang. Der sichtbare Originalschreibzugriff allein belegt deshalb keine Resetsequenz. Die vorhandene GT911-Produkt-ID-Abfrage, das Polling und die Koordinatentransformation sind für den Port wiederverwendbar. Die Geräteadresse und Ausrichtung sind dabei am Zielgerät zu prüfen. Die im Schaltplan gezeigten optionalen LCD-Pfade an PCA9557-IO2 und -IO3 führen über R59 und R60 mit Kennzeichnung `0R/NC`. Ihre Bestückung ist bei einem Reset- oder Einschaltproblem zu prüfen. [ELECROW-V3.0-Touch-Referenz](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/blob/5091413eb21200264c2b025078154f27944eac24/example/V3.0/PlatformIO70/include/touch.h) · [PCA9557-Datenblatt](https://www.nxp.com/docs/en/data-sheet/PCA9557.pdf#page=8) · [Vorhandener GT911-Treiber](src/touch.cpp)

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
- Der Arduino-Haupttask besitzt LCD-Zugriffe, WebUI und die Veröffentlichung der Layer-Caches. Der Render-Task schreibt den Scratch-Sprite, übergibt fertige Frames atomar und veröffentlicht Wetterdaten über die FreeRTOS-Queue. Diese Aufteilung bleibt beim Port erhalten. Das gilt auch für PNG-Größen- und Zeitgrenzen, Erhalt der letzten gültigen Daten bei Fehlern, Radargrenze, die Vorhersageprüfung einschließlich fehlender letzter Tage und die bestehende Aktualisierungslogik. [Phasenreview](docs/PHASE_2_REVIEW.md#findings-addressed-in-157) · [Upstream-Changelog](CHANGELOG.md#160-dev-unreleased)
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
