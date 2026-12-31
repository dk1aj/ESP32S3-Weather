# Projektstatus

Entwicklungsbranch `dk1aj-elecrow`. Der untersuchte Quellstand begann bei `78bb646` und entsprach dem lokal bekannten `upstream/dev` von [Anthony Clarke](https://github.com/anthonyjclarke/ESP32S3-Weather). Die Firmwareversion dort ist `1.6.0-dev`. Die vorhandenen Profile, die Partitionstabelle und der Web-Installer beziehen sich auf Waveshare. Die ELECROW-Implementierung beginnt mit [Phase 1](PLAN.md#1-hardwarekonfiguration-und-4-mib-partitionen).

## Aufträge 001 bis 003

| Auftrag | Ergebnis |
|---|---|
| 001 · Repository-Analyse | Struktur, Build, Hardwarepfade und Upstream-Herkunft geprüft. Die Wetter-, Karten- und WebUI-Logik kann als Basis dienen. Das 16-MiB-Layout, die Waveshare-RGB-Belegung, die CH422G-Steuerung und die native USB-Provisionierung benötigen ein eigenes ELECROW-Profil. Der Checkout hatte keinen CodeGraph-Index. Die Analyse lief mit RTK und Git. |
| 002 · Hardware-Identifikation | Windows meldete CH340 auf `COM11` (VID:PID `1A86:7523`). esptool bestätigte ESP32-S3 QFN56, Siliziumrevision v0.2 und 40-MHz-Quarz. JEDEC-ID `46 40 16` und SFDP ergaben einen XMC-Flash mit 4 MiB. Ausgelesene eFuses meldeten vier Flash-Datenleitungen, 3,3 V und 8 MiB PSRAM mit `AP_3v3`. Beim normalen Boot meldete die vorhandene Firmware wiederholt 16 MiB im Image-Header gegenüber 4 MiB erkanntem Flash und startete neu. |
| 003 · Flash-Sicherung | Zwei unabhängige ROM-Auslesungen von `0x000000` über `0x400000` Byte ergaben je 4.194.304 Byte und dieselbe SHA-256-Prüfsumme. Die dauerhaft gespeicherte lokale Kopie wurde erneut geprüft. Ablageort, Prüfsummen und individuelle Gerätekennung stehen im privaten Prüfvermerk außerhalb des Repositorys. Am Ende antwortete der ROM-Bootloader auf eine Kontrollabfrage ohne Reset. |

Der Nutzer bestätigte **ELECROW CrowPanel DIS08070H, PCB V3.0, 800×480-Touchscreen**. Die Backup-Prüfung belegt die Kopierintegrität. Aufgrund des beobachteten Startfehlers bleibt die vorhandene Firmware als Wiederherstellungsbasis ungeprüft. Ein startfähiges ELECROW-Build und seine Hardwareabnahme stehen aus.

## Auftrag 005 · Referenzabgleich

Pavleskis Originalsketch dient als erste ELECROW-Hardwarereferenz. Der V3.0-Schaltplan stützt seine RGB-Pinbelegung, einschließlich GPIO 7 für das zweite und GPIO 5 für das vierte blaue Datenbit. Angaben zu Pixeltakt, Backlight-PWM und GT911-Initialisierung sind nach Quelle und Prüfstand in [SPEC.md](SPEC.md#vergleich-der-hardware-referenzen) erfasst. Der Abgleich erfolgte am Quelltext und an Herstellerunterlagen. Auf dem Zielgerät stehen die Display-, Backlight- und Touch-Tests aus. Der CodeGraph-Index wurde lokal initialisiert und für die Analyse der Hardware-, Render- und WebUI-Pfade verwendet.

Der Anfang von [CODE_REVIEW_AND_PHASED_PLAN.md](CODE_REVIEW_AND_PHASED_PLAN.md#scope-and-project-mismatch) behandelt ein eigenständiges Waveshare-Display-Demo. Für die aktuelle Wetteranwendung gelten die späteren Ausführungsabschnitte. Sie belegen unter anderem den LCD_CAM-Fix und die bereits umgesetzten Render-, Wetter- und Installer-Korrekturen. Der Port übernimmt diese Grundlage einschließlich der späteren Zeitzonenauswahl und der Prüfung fehlender letzter Prognosetage. [Phase 0](CODE_REVIEW_AND_PHASED_PLAN.md#phase-0-execution-record--completed-12-october-2026) · [RGB-Fix](CODE_REVIEW_AND_PHASED_PLAN.md#display-recovery--12-october-2026) · [Changelog](CHANGELOG.md#160-dev-unreleased)

### Abgleich von CLAUDE.md

| Angabe in `CLAUDE.md` | Gültigkeit für den heutigen Checkout |
|---|---|
| Einleitung mit Version `1.5.8` und Waveshare-Hardware | `include/config.h` meldet `1.6.0-dev`. Pinbelegung, CH422G und USB/CAN-Umschaltung beschreiben weiterhin Waveshare. Für ELECROW gilt die V3.0-Referenz in [SPEC.md](SPEC.md#vergleich-der-hardware-referenzen). |
| `--no-stub` als generelle Plattformpflicht und Kaltstart als Pflicht für GT911 | `--no-stub` ist im vorhandenen seriellen Waveshare-Environment eingetragen. Der Kaltstart-Hinweis stammt aus dem Waveshare-Betrieb. Für ELECROW sind die Herstellersequenz und Tests von Kalt- und Warmstart maßgeblich. |
| Zeitzone aus `cfg::kNtpTimezone` | Dieser Wert ist die Build-Vorgabe. Beim Start und bei WLAN-Wiederverbindung nutzt `configTzTime()` die effektive Gerätezeitzone aus `deviceSettings.timezone`. |
| `SLEEP_DARK` bedeutet ausgeschaltetes Backlight | Bei aktivierter Software-PWM wird der gespeicherte Dimmwert gesetzt. Mit Dimmwert 0 oder einem Build ohne PWM geht das Backlight aus. |
| WebUI-Endpunktliste und NVS-Speicherung der Einstellungen | Inzwischen gibt es auch `GET/POST /api/device`, `GET /tz.json` und `GET /api/touch`. `/api/config` speichert Overlay- und Nachtwerte. Zoom ist Laufzeitstatus. Die Gerätewerte unter `/api/device` gelten nach Neustart. Die Tabelle zu Touch-Zonen endet nach der angefangenen Layer-Zeile. Die tatsächlichen Zonen stehen in `handleUiTouch()`. |
| Installer-Stand aus Phase 3 | Upstream hat `v1.5.10` veröffentlicht und die Waveshare-Improv-Erkennung über natives USB belegt. Weitere Installations-, Update- und Provisionierungstests sind offen. |

Die Aussagen zur Render-Task-Aufteilung, zur NVS-Ablage der Gerätewerte und zu den gepinnten Abhängigkeiten sind als Architekturhinweise weiter relevant. [Waveshare-Build](platformio.ini) · [Firmware-Konfiguration](include/config.h) · [WebUI-Routen](src/main.cpp#L1679-L1708) · [Touch-Zonen](src/main.cpp#L3088-L3153) · [Nachtmodus](src/main.cpp#L3242-L3305) · [Installer-Abnahme](docs/WEB_INSTALLER.md#hardware-acceptance)

## Offene Technik

- 4-MiB-Environment, Partitionstabelle, Slotgröße und Start aus dem neuen Build prüfen.
- Die durch den V3.0-Schaltplan gestützte RGB-Belegung, das 12-MHz-Anfangstiming und die Farbabstufungen am Zielgerät prüfen.
- PCA9557 und GT911-Reset, Touch-Adresse, Ausrichtung, PWM und Nachtmodus am Gerät bestätigen. Der PSRAM wurde per eFuse identifiziert. Laufzeitinitialisierung und Pufferallokation stehen aus.
- WLAN-Einrichtung, Wetterabruf, Kartendarstellung, WebUI und OTA auf dem CrowPanel wie im [Plan](PLAN.md) abnehmen. Das Waveshare-Public-Profil und der auf 16 MiB ausgelegte Installer-Prüfer bleiben bis zu einem eigenen Freigabeschritt Upstream-Referenz.
- Die offenen Upstream-Punkte zu TLS-Zertifikatsprüfung, synchroner TFT-Spiegelung, Zugriff auf das lokale HTTP-WebUI und Kachelverkehr vor einer Veröffentlichung bewerten. [Upstream-Review](docs/PHASE_2_REVIEW.md#deferred-findings-and-recommendations) · [Installer-Abnahme](docs/WEB_INSTALLER.md#hardware-acceptance)

## Offene Erweiterungen

- Die WebUI-Überarbeitung aus `1.5.9` ist implementiert. Offen sind die manuelle Abnahme am realen Board auf Desktop und Mobilgerät, Reaktionszeit beim TFT-Spiegel sowie ein echter Screenshot für die Projekt-README. [WebUI-Erweiterung](ENHANCEMENTS.md#webui-format-refresh--health-app-template) · [Upstream-WebUI-Ausführung](CODE_REVIEW_AND_PHASED_PLAN.md#phase-6-webui-execution--12-october-2026)
- Ein separater Basiskarten-Cache ist ein offener Vorschlag. Vor einem Umbau Kachelanfragen, Renderzeit und freien PSRAM auf der stabilen Port-Basis messen. Die zusätzlichen Ideen zu getrennten Aktualisierungsintervallen, Verbindungswiederverwendung und Hintergrund-Vorladen bleiben Folgearbeiten. [Basiskarten-Cache](ENHANCEMENTS.md#base-map-cache-separation)
- Zum Upstream-Rückstand gehören außerdem Datumszuordnung aus API-Zeitstempeln bei Mitternacht und Sommerzeit, begrenzte JSON-Antworten über verifiziertes TLS, Fehlerbehandlung bei PWM-Ressourcen sowie die noch offenen Installer- und LAN-Zugriffsprüfungen. Diese Punkte sind für die spätere Freigabe zu bewerten. [Offene Upstream-Befunde](docs/PHASE_2_REVIEW.md#deferred-findings-and-recommendations) · [Installer-Rückstand](CODE_REVIEW_AND_PHASED_PLAN.md#phase-5--remaining-web-installer-work)

## Lizenz und Attribution

- Das [Hackster-Original von Mirko Pavleski](https://www.hackster.io/mircemk/esp32-weather-dashboard-with-satellite-maps-and-16-day-forec-7ee044) ist mit GPL-3.0-or-later gekennzeichnet. Die [Upstream-README](README.md) nennt Pavleski, die Firmware nennt ihn und Anthony Clarke. Für die Hauptfirmware fehlt im untersuchten Checkout ein Lizenztext. Vor Weitergabe der Firmware die Lizenzhinweise der bearbeiteten Fassung vervollständigen und den zum jeweiligen Binärbuild gehörenden Quellcode samt nötigen Build-Skripten gemäß den GPL-Bedingungen verfügbar machen. [GPLv3, Abschnitte 4–6](https://opensource.org/license/gpl-3.0)
- [ImprovWiFi](lib/ImprovWiFi/LICENSE) und übernommene [Installer-Werkzeuge](tools/LICENSE.cyd-web-installer) haben eigene MIT-Hinweise. Die generierte Zeitzonentabelle nennt ihre Quelle im [Generator](tools/gen_tz_zones.py). Der vollständige MIT-Hinweis der Zeitzonenquelle fehlt im Checkout. Für eine Veröffentlichung auch die Lizenzhinweise der tatsächlich aufgelösten Abhängigkeiten einschließlich enthaltener Fonts erfassen. Bei einer Codeübernahme aus ELECROW-Beispielen vorab deren Lizenz prüfen.
- Datenquellen sind ein eigener Prüfpunkt. Auf TFT und WebUI die sichtbaren Anbieterhinweise und die Nutzungsbedingungen der verwendeten Wetter- und Kachelendpunkte klären. OpenStreetMap hat zusätzlich Vorgaben zu Caching und Client-Identifikation. [OSM Tile Usage Policy](https://operations.osmfoundation.org/policies/tiles/) · [RainViewer API](https://www.rainviewer.com/api.html)
