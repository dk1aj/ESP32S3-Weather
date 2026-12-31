# Projektstatus

Entwicklungsbranch `dk1aj-elecrow`. Der untersuchte Quellstand begann bei `78bb646` und entsprach dem lokal bekannten `upstream/dev` von [Anthony Clarke](https://github.com/anthonyjclarke/ESP32S3-Weather). Die Firmwareversion ist `1.6.0-dev`. Das einzige aktive Buildprofil ist `elecrow-7inch` für das DIS08070H V3.0. Angaben zu Waveshare und zum Web-Installer in den früheren Aufträgen dokumentieren den damaligen Stand.

## Aufträge 001 bis 003

| Auftrag | Ergebnis |
|---|---|
| 001 · Repository-Analyse | Struktur, Build, Hardwarepfade und Upstream-Herkunft geprüft. Die Wetter-, Karten- und WebUI-Logik kann als Basis dienen. Das 16-MiB-Layout, die Waveshare-RGB-Belegung, die CH422G-Steuerung und die native USB-Provisionierung benötigen ein eigenes ELECROW-Profil. Der Checkout hatte keinen CodeGraph-Index. Die Analyse lief mit RTK und Git. |
| 002 · Hardware-Identifikation | Windows meldete CH340 auf `COM11` (VID:PID `1A86:7523`). esptool bestätigte ESP32-S3 QFN56, Siliziumrevision v0.2 und 40-MHz-Quarz. JEDEC-ID `46 40 16` und SFDP ergaben einen XMC-Flash mit 4 MiB. Ausgelesene eFuses meldeten vier Flash-Datenleitungen, 3,3 V und 8 MiB PSRAM mit `AP_3v3`. Beim normalen Boot meldete die vorhandene Firmware wiederholt 16 MiB im Image-Header gegenüber 4 MiB erkanntem Flash und startete neu. |
| 003 · Flash-Sicherung | Zwei unabhängige ROM-Auslesungen von `0x000000` über `0x400000` Byte ergaben je 4.194.304 Byte und dieselbe SHA-256-Prüfsumme. Die dauerhaft gespeicherte lokale Kopie wurde erneut geprüft. Ablageort, Prüfsummen und individuelle Gerätekennung stehen im privaten Prüfvermerk außerhalb des Repositorys. Am Ende antwortete der ROM-Bootloader auf eine Kontrollabfrage ohne Reset. |

Der Nutzer bestätigte **ELECROW CrowPanel DIS08070H, PCB V3.0, 800×480-Touchscreen**. Die Backup-Prüfung belegt die Kopierintegrität. Aufgrund des beobachteten Startfehlers bleibt die gesicherte Firmware als Wiederherstellungsbasis ungeprüft. Das RGB-Testimage wurde in Phase 2 erfolgreich gestartet. Der erste Start der Wetter-Firmware auf ELECROW steht aus.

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

Die Aussagen zur Render-Task-Aufteilung, zur NVS-Ablage der Gerätewerte und zu den gepinnten Abhängigkeiten sind als Architekturhinweise weiter relevant. [Historische Waveshare-Konfiguration](https://github.com/dk1aj/ESP32S3-Weather/blob/acbbfa0002b8ca10ee8d2cf82a1d36b13c8a80cb/platformio.ini) · [Firmware-Konfiguration](include/config.h) · [WebUI-Routen](src/main.cpp#L1679-L1708) · [Touch-Zonen](src/main.cpp#L3088-L3153) · [Nachtmodus](src/main.cpp#L3242-L3305) · [Installer-Abnahme](docs/WEB_INSTALLER.md#hardware-acceptance)

## Auftrag 006 · Phase 1

`elecrow-7inch` verwendet `COM11`, 115200 Baud für den Monitor, 4 MiB Flash und `qio_opi` mit aktiver PSRAM-Unterstützung. Die [Partitionstabelle](partitions_elecrow_4mb.csv) hat zwei gleich große OTA-Slots. Die Buildflags deaktivieren nativen USB-CDC beim Start und Improv für dieses Profil. WiFiManager bleibt der Einrichtungsweg. Die bestehenden Framework- und Bibliotheksvorgaben werden vom Waveshare-Profil geerbt. [PlatformIO-Konfiguration](platformio.ini)

Der Phase-1-Build dient der Buildprüfung. Für einen Upload auf das CrowPanel fehlen noch das ELECROW-Displayprofil und die zugehörige Hardwareinitialisierung. Für diesen Auftrag wurde das Gerät nicht angesprochen.

### Build- und Flashprüfung

Beide PlatformIO-Builds wurden mit Arduino-ESP32 `3.3.7` und dem LovyanGFX-Pin `d504ab7` erfolgreich kompiliert. Der App-Image-Umfang einschließlich Header und Padding ist für die freie Kapazität pro Slot maßgeblich.

| Environment | Flash laut PlatformIO | App-Image | Slotgröße | Frei je Slot |
|---|---:|---:|---:|---:|
| `elecrow-7inch` | 1.439.811 Byte | 1.440.208 Byte | 2.031.616 Byte | 591.408 Byte |
| `esp32s3-7inch` | 1.452.159 Byte | 1.452.560 Byte | 5.242.880 Byte | 3.790.320 Byte |

- `esptool image-info` bestätigte für Bootloader und App jeweils ESP32-S3 (Chip-ID 9), Flash-Modus DIO mit 80 MHz und gültige Prüfsummen und Validierungshashes. Die Flash-Header melden 4 MiB für ELECROW und 16 MiB für Waveshare.
- Die erzeugte ELECROW-Tabelle setzt `app0` auf `0x10000` und `app1` auf `0x200000`. Beide sind ausgerichtet und gleich groß. Der Coredump endet bei `0x3FFFFF`. Die Tabelle ist bytegleich mit der unabhängig aus der CSV erzeugten Referenz. Entsprechendes gilt für die bestehende Waveshare-Tabelle.
- Die vorgesehenen Standard-Upload-Bereiche für Bootloader, Partitionstabelle, `boot_app0` und App beginnen bei `0x0000`, `0x8000`, `0xE000` und `0x10000`. Ihre Sektorbereiche überdecken das NVS `0x9000–0xDFFF` nicht. `boot_app0` initialisiert hingegen die OTA-Auswahl. Das wurde am Build und an den Upload-Parametern geprüft. NVS-Persistenz auf dem Gerät bleibt Teil der späteren Abnahme.
- Die ELF-Symbole bestätigen WiFiManager und UART0 für beide Builds. Der native Improv-Task ist im Waveshare-ELF vorhanden und fehlt im ELECROW-ELF. Das SDK für `qio_opi` aktiviert Octal-PSRAM beim Start. Der generische 8-MB-Boardname in der PlatformIO-Ausgabe ist unabhängig von der Flashgröße im Image-Header.

### Automatisierte Tests

Die sechs Python-Tests und die nativen Tests für Geräteeinstellungen und das Improv-Protokoll sind bestanden. `weather_validation_test.cpp` bricht bei Zeile 26 ab. Der Test erwartet, dass ein fehlender Wert am letzten Prognosetag den gesamten Datensatz ungültig macht. Der Upstream-Parser seit `78bb646` akzeptiert diesen Wert als Datenlücke. Der identische Abbruch wurde mit denselben Hostwerkzeugen auf Ausgangscommit `47a707f` reproduziert. Wetterparser und Test bleiben unverändert. [Test](tests/weather_validation_test.cpp#L25-L29) · [Parser](include/weather_validation.h#L39-L66)

## Auftrag 007 · Phase 2

- Das separate Environment `elecrow-7inch-rgb-test` baut mit Arduino-ESP32 `3.3.7` und LovyanGFX `d504ab7`. Auch `elecrow-7inch` und `esp32s3-7inch` wurden erfolgreich gebaut. Die sechs vorhandenen Python-Tests sind bestanden. [RGB-Profil](include/elecrow_display.h) · [Testprogramm](src/elecrow_rgb_test.cpp)
- Bootloader und App des Testimages haben gültige ESP32-S3-Header mit 4 MiB Flash, DIO und 80 MHz. Die Partitionstabelle ist bytegleich mit der geprüften Phase-1-Tabelle. Das App-Image umfasst 402.480 Byte. Je OTA-Slot bleiben 1.629.136 Byte frei.
- Nach Freigabe wurde das Testimage über die CH340-Brücke an `COM11` geflasht. esptool verifizierte Bootloader, Partitionstabelle, OTA-Auswahl und App. Die Schreibsektoren lagen außerhalb des NVS. Der Neustart über RTS startete das Testprogramm.
- UART meldete erfolgreiche LCD-Initialisierung, 8.388.608 Byte PSRAM und 7.614.644 Byte freien PSRAM nach der Initialisierung. Im LCD_CAM-Register waren die fallende Pixeltaktflanke und der Ruhepegel Low gesetzt. Der Pixeltakt ist auf 12 MHz konfiguriert.
- Der Nutzer bestätigte Schwarz, Weiß, Rot, Grün, Blau und die vier Farb- und Grauverläufe sowie eine korrekte, stabile Bildlage. Das Backlight war dabei über GPIO 2 fest eingeschaltet. Zum Abschluss von Phase 2 lief das CrowPanel mit dem RGB-Testimage. [Testablauf](RUNBOOK.md#rgb-farbtest-für-phase-2)

## Auftrag 008 · Phase 3

Phase 2 ist in `acbbfa0` auf `dk1aj-elecrow` veröffentlicht. Der Ergänzungsauftrag macht `elecrow-7inch` zum einzigen PlatformIO-Profil. Der abgenommene RGB-Treiber, die 4-MiB-Partitionstabelle und Pavleskis Referenzsketch bleiben unverändert. CH422G, native USB-Improv-Provisionierung, die 16-MiB-Partitionstabelle und die Waveshare-Installer-Automation wurden aus dem aktiven Quellstand entfernt. Die zugehörigen Lizenztexte bleiben erhalten.

Wetter-Firmware und Touch-Diagnose verwenden denselben ELECROW-Hardwaretreiber. Er steuert das Backlight per LEDC auf GPIO 2 mit 1.220 Hz und 8 Bit. Der PCA9557 setzt den GT911 über den V3.0-Resetablauf zurück. Der GT911-Treiber pollt auf dem I²C-Bus an GPIO 19/20 und prüft die Produkt-ID auf `0x5D` und `0x14`. Die ArduinoOTA-Einbindung der Wetter-Firmware und die beiden OTA-Slots bleiben erhalten. [Diagnose und OTA](RUNBOOK.md#backlight--und-touch-diagnose-für-phase-3)

- Beide ELECROW-Builds sind mit dem isolierten PlatformIO Core 6.1.19, Arduino-ESP32 `3.3.7` und LovyanGFX `d504ab7` erfolgreich. Bootloader und Apps melden gültige ESP32-S3-Header mit 4 MiB Flash, DIO und 80 MHz. Beide erzeugten Partitionstabellen stimmen mit der verifizierten Tabelle aus Phase 2 überein. `app0` beginnt bei `0x10000`, `app1` bei `0x200000`. Beide Slots fassen 2.031.616 Byte. Der letzte Sektor endet bei `0x3FFFFF`.
- Das Wetter-App-Image umfasst 1.447.424 Byte, damit bleiben 584.192 Byte je Slot frei. WiFiManager, WebUI, Render-Task und ArduinoOTA sind im ELF vorhanden. Das Diagnose-App-Image umfasst 1.003.456 Byte und lässt 1.028.160 Byte je Slot frei.
- Auf `COM11` wurde ausschließlich die Diagnose-App bei `0x10000` geschrieben. Bootloader, Partitionstabelle und NVS blieben erhalten. esptool verifizierte den Schreibvorgang. UART mit 115200 Baud bestätigte 8.388.608 Byte PSRAM, LCD-Initialisierung, das 12-MHz-Profil und den GT911 mit Adresse `0x5D`, Produkt-ID `911` und 800×480 konfigurierter Auflösung. Der Software-Neustart meldete `ESP_RST_SW`, der Kaltstart nach der USB-Stromtrennung `ESP_RST_POWERON`. LEDC meldete nach Warmstart 1.220 Hz bei 100 Prozent.
- Der Operator bestätigte alle fünf Helligkeitsstufen und nach dem Kaltstart der aktualisierten Diagnose das ruhende und fingerfolgende Fadenkreuz sowie das Loslassen. UART protokollierte alle vier Eckziele jeweils mit Druck- und Lösevorgang. Vor der Stromtrennung erschienen wiederholt Kontaktmeldungen bei X am rechten Rand. Diese Beobachtung bleibt als Prüfpunkt für weitere Warmstarts erhalten. Auf dem CrowPanel läuft das Diagnoseimage.
- Der native Geräteeinstellungstest besteht. Der native Wettertest scheitert weiterhin an der in Phase 1 reproduzierten Prüfung des letzten Prognosetags. Die früheren Installer- und Improv-Tests gehören zu den zusammen mit ihren Komponenten entfernten Prüfungen.

## Offene Technik

- Die Randkontaktmeldungen nach einem Warmstart erneut beobachten. Den Nachtmodus und Touch-Aufwecken mit der Wetter-Firmware abnehmen.
- Den ersten Start der Wetter-Firmware mit der ELECROW-Hardwareinitialisierung und die Pufferallokation des Dashboards prüfen. Bildstabilität unter WLAN-Last steht mit dem Dashboard aus.
- WLAN-Einrichtung, Wetterabruf, Kartendarstellung, WebUI und OTA auf dem CrowPanel wie im [Plan](PLAN.md) abnehmen.
- Die offenen Upstream-Punkte zu TLS-Zertifikatsprüfung, synchroner TFT-Spiegelung, Zugriff auf das lokale HTTP-WebUI und Kachelverkehr vor einer Veröffentlichung bewerten. [Upstream-Review](docs/PHASE_2_REVIEW.md#deferred-findings-and-recommendations) · [Installer-Abnahme](docs/WEB_INSTALLER.md#hardware-acceptance)

## Offene Erweiterungen

- Die WebUI-Überarbeitung aus `1.5.9` ist implementiert. Offen sind die manuelle Abnahme am realen Board auf Desktop und Mobilgerät, Reaktionszeit beim TFT-Spiegel sowie ein echter Screenshot für die Projekt-README. [WebUI-Erweiterung](ENHANCEMENTS.md#webui-format-refresh--health-app-template) · [Upstream-WebUI-Ausführung](CODE_REVIEW_AND_PHASED_PLAN.md#phase-6-webui-execution--12-october-2026)
- Ein separater Basiskarten-Cache ist ein offener Vorschlag. Vor einem Umbau Kachelanfragen, Renderzeit und freien PSRAM auf der stabilen Port-Basis messen. Die zusätzlichen Ideen zu getrennten Aktualisierungsintervallen, Verbindungswiederverwendung und Hintergrund-Vorladen bleiben Folgearbeiten. [Basiskarten-Cache](ENHANCEMENTS.md#base-map-cache-separation)
- Zum Upstream-Rückstand gehören außerdem Datumszuordnung aus API-Zeitstempeln bei Mitternacht und Sommerzeit, begrenzte JSON-Antworten über verifiziertes TLS, Fehlerbehandlung bei PWM-Ressourcen sowie die noch offenen Installer- und LAN-Zugriffsprüfungen. Diese Punkte sind für die spätere Freigabe zu bewerten. [Offene Upstream-Befunde](docs/PHASE_2_REVIEW.md#deferred-findings-and-recommendations) · [Installer-Rückstand](CODE_REVIEW_AND_PHASED_PLAN.md#phase-5--remaining-web-installer-work)

## Lizenz und Attribution

- Das [Hackster-Original von Mirko Pavleski](https://www.hackster.io/mircemk/esp32-weather-dashboard-with-satellite-maps-and-16-day-forec-7ee044) ist mit GPL-3.0-or-later gekennzeichnet. Die [Upstream-README](README.md) nennt Pavleski, die Firmware nennt ihn und Anthony Clarke. Für die Hauptfirmware fehlt im untersuchten Checkout ein Lizenztext. Vor Weitergabe der Firmware die Lizenzhinweise der bearbeiteten Fassung vervollständigen und den zum jeweiligen Binärbuild gehörenden Quellcode samt nötigen Build-Skripten gemäß den GPL-Bedingungen verfügbar machen. [GPLv3, Abschnitte 4–6](https://opensource.org/license/gpl-3.0)
- Die MIT-Hinweise zu [ImprovWiFi](lib/ImprovWiFi/LICENSE) und den früheren [Installer-Werkzeugen](tools/LICENSE.cyd-web-installer) bleiben erhalten. Die generierte Zeitzonentabelle nennt ihre Quelle im [Generator](tools/gen_tz_zones.py). Der vollständige MIT-Hinweis der Zeitzonenquelle fehlt im Checkout. Für eine Veröffentlichung auch die Lizenzhinweise der tatsächlich aufgelösten Abhängigkeiten einschließlich enthaltener Fonts erfassen. Bei einer Codeübernahme aus ELECROW-Beispielen vorab deren Lizenz prüfen.
- Datenquellen sind ein eigener Prüfpunkt. Auf TFT und WebUI die sichtbaren Anbieterhinweise und die Nutzungsbedingungen der verwendeten Wetter- und Kachelendpunkte klären. OpenStreetMap hat zusätzlich Vorgaben zu Caching und Client-Identifikation. [OSM Tile Usage Policy](https://operations.osmfoundation.org/policies/tiles/) · [RainViewer API](https://www.rainviewer.com/api.html)
