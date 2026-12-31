# Entwicklungsplan für dk1aj-elecrow

Die Phasen bauen aufeinander auf. Erst den Nachweis der aktuellen Phase festhalten, dann die nächste beginnen. Die [Spezifikation](SPEC.md) enthält Hardwarevorgaben und Abnahmekriterien, das [Runbook](RUNBOOK.md) die Befehle und [STATUS.md](STATUS.md) den Ist-Stand. Dieser Plan beschreibt künftige Implementierung. Hardwaretests mit Upload erfolgen erst nach ausdrücklicher Freigabe.

## 1. Hardwarekonfiguration und 4-MiB-Partitionen

Eigenes PlatformIO-Environment und eigene Partitionstabelle für ELECROW anlegen. Flashgröße, PSRAM-Modus und Windows-Portzuordnung explizit setzen. Das native USB-Improv an das Waveshare-Profil binden, damit die Touch-Pins ab dem ersten ELECROW-Build frei bleiben. Das bestehende Waveshare-Profil weiter bauen. Zur Abnahme die erzeugten Offsets, Slotgrößen und tatsächliche Image-Größe prüfen sowie ein eventuelles Überschreiben des NVS durch die Upload-Schritte nachvollziehen.

## 2. Displayinitialisierung und RGB-Farbtest

Für das ELECROW-Profil den LovyanGFX-RGB-Bus und das Panel mit den V3.0-Referenzen abgleichen. Die widersprüchliche Belegung der blauen Leitungen anhand des Schaltplans klären und vor Änderung einer Hardwareannahme Rücksprache halten. Zuerst ein minimales Testbild mit den Farbflächen und dem Verlauf aus der Spezifikation ausgeben. Das Backlight für diesen Test mit bestätigtem Pegel einschalten. Fehler bei der LCD- oder PSRAM-Initialisierung sollen im UART-Log erkennbar sein.

## 3. Backlight und Touch

Backlight auf GPIO 2 mit der für das Board passenden PWM einbinden. PCA9557-Resetsequenz und GT911-Polling über den gemeinsamen Touch-Bus umsetzen. Adresse, Orientierung, Kontaktende, Kaltstart, Nachtmodus und Touch-Aufwecken abnehmen. Bestätigte Werte in die Spezifikation übernehmen.

## 4. WLAN und Wetterdaten

WiFiManager und UART-Diagnose auf dem ELECROW-Profil starten. WLAN-Einrichtung, NVS-Persistenz, Wiederverbindung, NTP und einen echten Open-Meteo-Abruf prüfen. Fehlende Daten und Timeouts mit den vorhandenen Prüf- und Wiederholungsmechanismen abdecken.

## 5. Wetter-Dashboard und Radar

Vorhandene Darstellung, Karten-Sprites und Render-Task auf dem bestätigten Displayprofil verwenden. Kartenstile, RainViewer, Zoomgrenze, Prognosegrafiken und die optionalen OpenWeatherMap-Ebenen auf dem TFT abnehmen. Einen Kachelausfall und einen Wiederanlauf prüfen. Heap und PSRAM während des Renderns dokumentieren.

## 6. WebUI und OTA

WebUI im LAN manuell prüfen, einschließlich TFT-Spiegel, Touch-Weitergabe, Geräteeinstellungen und Neustart. Reaktionszeit bei Spiegelabruf beobachten. OTA mit der erzeugten 4-MiB-Partitionstabelle und einem freigegebenen App-Image testen. Startslot, Versionswechsel, NVS-Erhalt und Verhalten bei abgebrochener Übertragung protokollieren. Die bestehende Waveshare-Installer-Konfiguration bleibt Upstream-Referenz. Ein öffentlicher ELECROW-Installer ist ein eigener Freigabeschritt.

## 7. Stabilität und Schlussabnahme

Die vollständige [Abnahmeliste](SPEC.md#abnahmekriterien) durchgehen. Kaltstarts, Nachtzyklus, WLAN-Ausfall, längeren Kartenbetrieb und gleichzeitige WebUI-Nutzung dokumentieren. Eine startfähige Firmware erst nach bestandener Abnahme als geprüften Wiederherstellungsstand kennzeichnen. Vor einer Firmware-Veröffentlichung die offenen Lizenz-, Anbieter- und Zugriffspunkte aus [STATUS.md](STATUS.md) klären.
