# Projektstatus

Entwicklungsbranch `dk1aj-elecrow`. Der untersuchte Quellstand begann bei `78bb646` und entsprach dem lokal bekannten `upstream/dev` von [Anthony Clarke](https://github.com/anthonyjclarke/ESP32S3-Weather). Die Firmwareversion dort ist `1.6.0-dev`. Die vorhandenen Profile, die Partitionstabelle und der Web-Installer beziehen sich auf Waveshare. Die ELECROW-Implementierung beginnt mit [Phase 1](PLAN.md#1-hardwarekonfiguration-und-4-mib-partitionen).

## Aufträge 001 bis 003

| Auftrag | Ergebnis |
|---|---|
| 001 · Repository-Analyse | Struktur, Build, Hardwarepfade und Upstream-Herkunft geprüft. Die Wetter-, Karten- und WebUI-Logik kann als Basis dienen. Das 16-MiB-Layout, die Waveshare-RGB-Belegung, die CH422G-Steuerung und die native USB-Provisionierung benötigen ein eigenes ELECROW-Profil. Der Checkout hatte keinen CodeGraph-Index. Die Analyse lief mit RTK und Git. |
| 002 · Hardware-Identifikation | Windows meldete CH340 auf `COM11` (VID:PID `1A86:7523`). esptool bestätigte ESP32-S3 QFN56, Siliziumrevision v0.2 und 40-MHz-Quarz. JEDEC-ID `46 40 16` und SFDP ergaben einen XMC-Flash mit 4 MiB. Ausgelesene eFuses meldeten vier Flash-Datenleitungen, 3,3 V und 8 MiB PSRAM mit `AP_3v3`. Beim normalen Boot meldete die vorhandene Firmware wiederholt 16 MiB im Image-Header gegenüber 4 MiB erkanntem Flash und startete neu. |
| 003 · Flash-Sicherung | Zwei unabhängige ROM-Auslesungen von `0x000000` über `0x400000` Byte ergaben je 4.194.304 Byte und dieselbe SHA-256-Prüfsumme. Die dauerhaft gespeicherte lokale Kopie wurde erneut geprüft. Ablageort, Prüfsummen und individuelle Gerätekennung stehen im privaten Prüfvermerk außerhalb des Repositorys. Am Ende antwortete der ROM-Bootloader auf eine Kontrollabfrage ohne Reset. |

Der Nutzer bestätigte **ELECROW CrowPanel DIS08070H, PCB V3.0, 800×480-Touchscreen**. Die Backup-Prüfung belegt die Kopierintegrität. Aufgrund des beobachteten Startfehlers bleibt die vorhandene Firmware als Wiederherstellungsbasis ungeprüft. Ein startfähiges ELECROW-Build und seine Hardwareabnahme stehen aus.

## Offene Technik

- 4-MiB-Environment, Partitionstabelle, Slotgröße und Start aus dem neuen Build prüfen.
- Das RGB-Signal an der tatsächlichen V3.0-Platine abgleichen. Die [Spezifikation](SPEC.md#hardware-und-grenzen) vermerkt die Abweichung zwischen Herstellerbeispielen. Pixeltakt und Farben sind noch nicht am Zielgerät abgenommen.
- PCA9557 und GT911-Reset, Touch-Adresse, Ausrichtung, PWM und Nachtmodus am Gerät bestätigen. Der PSRAM wurde per eFuse identifiziert. Laufzeitinitialisierung und Pufferallokation stehen aus.
- WLAN-Einrichtung, Wetterabruf, Kartendarstellung, WebUI und OTA auf dem CrowPanel wie im [Plan](PLAN.md) abnehmen. Das Waveshare-Public-Profil und der auf 16 MiB ausgelegte Installer-Prüfer bleiben bis zu einem eigenen Freigabeschritt Upstream-Referenz.
- Die offenen Upstream-Punkte zu TLS-Zertifikatsprüfung, synchroner TFT-Spiegelung, Zugriff auf das lokale HTTP-WebUI und Kachelverkehr vor einer Veröffentlichung bewerten. [Upstream-Review](docs/PHASE_2_REVIEW.md#deferred-findings-and-recommendations) · [Installer-Abnahme](docs/WEB_INSTALLER.md#hardware-acceptance)

## Lizenz und Attribution

- Das [Hackster-Original von Mirko Pavleski](https://www.hackster.io/mircemk/esp32-weather-dashboard-with-satellite-maps-and-16-day-forec-7ee044) ist mit GPL-3.0-or-later gekennzeichnet. Die [Upstream-README](README.md) nennt Pavleski, die Firmware nennt ihn und Anthony Clarke. Für die Hauptfirmware fehlt im untersuchten Checkout ein Lizenztext. Vor Weitergabe der Firmware die Lizenzhinweise der bearbeiteten Fassung vervollständigen und den zum jeweiligen Binärbuild gehörenden Quellcode samt nötigen Build-Skripten gemäß den GPL-Bedingungen verfügbar machen. [GPLv3, Abschnitte 4–6](https://opensource.org/license/gpl-3.0)
- [ImprovWiFi](lib/ImprovWiFi/LICENSE) und übernommene [Installer-Werkzeuge](tools/LICENSE.cyd-web-installer) haben eigene MIT-Hinweise. Die generierte Zeitzonentabelle nennt ihre Quelle im [Generator](tools/gen_tz_zones.py). Der vollständige MIT-Hinweis der Zeitzonenquelle fehlt im Checkout. Für eine Veröffentlichung auch die Lizenzhinweise der tatsächlich aufgelösten Abhängigkeiten einschließlich enthaltener Fonts erfassen. Bei einer Codeübernahme aus ELECROW-Beispielen vorab deren Lizenz prüfen.
- Datenquellen sind ein eigener Prüfpunkt. Auf TFT und WebUI die sichtbaren Anbieterhinweise und die Nutzungsbedingungen der verwendeten Wetter- und Kachelendpunkte klären. OpenStreetMap hat zusätzlich Vorgaben zu Caching und Client-Identifikation. [OSM Tile Usage Policy](https://operations.osmfoundation.org/policies/tiles/) · [RainViewer API](https://www.rainviewer.com/api.html)
