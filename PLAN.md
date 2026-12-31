# Entwicklungsplan für dk1aj-elecrow

Die Phasen bauen aufeinander auf. Erst den Nachweis der aktuellen Phase festhalten, dann die nächste beginnen. Die [Spezifikation](SPEC.md) enthält Hardwarevorgaben und Abnahmekriterien, das [Runbook](RUNBOOK.md) die Befehle und [STATUS.md](STATUS.md) den Ist-Stand. Dieser Plan beschreibt künftige Implementierung. Hardwaretests mit Upload erfolgen erst nach ausdrücklicher Freigabe.

## 1. Hardwarekonfiguration und 4-MiB-Partitionen

Eigenes PlatformIO-Environment und eigene Partitionstabelle für ELECROW anlegen. Flashgröße, PSRAM-Modus und Windows-Portzuordnung explizit setzen. Das native USB-Improv an das Waveshare-Profil binden, damit die Touch-Pins ab dem ersten ELECROW-Build frei bleiben. Das bestehende Waveshare-Profil weiter bauen. Zur Abnahme die erzeugten Offsets, Slotgrößen und tatsächliche Image-Größe prüfen sowie ein eventuelles Überschreiben des NVS durch die Upload-Schritte nachvollziehen.

## 2. Displayinitialisierung und RGB-Farbtest

Für den ersten Test Pavleskis RGB-Belegung und 12-MHz-Timing aus dem [Hardware-Abgleich](SPEC.md#vergleich-der-hardware-referenzen) verwenden. Der V3.0-Schaltplan stützt seine Reihenfolge der blauen Leitungen. Mit den Farbflächen und einem Verlauf die Panelbelegung am Gerät prüfen. Das Backlight für diesen Test gemäß Herstellerreferenz mit festem Pegel einschalten. Fehler bei der LCD- oder PSRAM-Initialisierung sollen im UART-Log erkennbar sein. Vor einer Abweichung von der Referenzbelegung oder dem Timing Rücksprache halten.

## 3. Backlight und Touch

Backlight auf GPIO 2 mit der für das Board passenden Hardware-PWM einbinden. Den PCA9557-Reset nach der V3.0-Referenz ausführen und danach die vorhandene GT911-Abfrage anbinden. Bus-Antworten, Produkt-ID, Adresse, Orientierung, Kontaktende, Kalt- und Warmstart, Nachtmodus und Touch-Aufwecken abnehmen. Bestätigte Werte in die Spezifikation übernehmen.

## 4. WLAN und Wetterdaten

WiFiManager und UART-Diagnose auf dem ELECROW-Profil starten. WLAN-Einrichtung, NVS-Persistenz, Wiederverbindung, NTP und einen echten Open-Meteo-Abruf prüfen. Fehlende Daten und Timeouts mit den vorhandenen Prüf- und Wiederholungsmechanismen abdecken.

## 5. Wetter-Dashboard und Radar

Vorhandene Darstellung, Karten-Sprites und Render-Task auf dem bestätigten Displayprofil verwenden. Kartenstile, RainViewer, Zoomgrenze, Prognosegrafiken und die optionalen OpenWeatherMap-Ebenen auf dem TFT abnehmen. Einen Kachelausfall und einen Wiederanlauf prüfen. Heap und PSRAM während des Renderns dokumentieren.

## 6. WebUI und OTA

Die vorhandene WebUI im LAN manuell auf Desktop und Mobilgerät prüfen, einschließlich TFT-Spiegel, Touch-Weitergabe, Geräteeinstellungen und Neustart. Reaktionszeit bei Spiegelabruf beobachten. OTA mit der erzeugten 4-MiB-Partitionstabelle und einem freigegebenen App-Image testen. Startslot, Versionswechsel, NVS-Erhalt und Verhalten bei abgebrochener Übertragung protokollieren. Die bestehende Waveshare-Installer-Konfiguration bleibt Upstream-Referenz. Ein öffentlicher ELECROW-Installer ist ein eigener Freigabeschritt.

## 7. Stabilität und Schlussabnahme

Die vollständige [Abnahmeliste](SPEC.md#abnahmekriterien) durchgehen. Kaltstarts, Nachtzyklus, WLAN-Ausfall, längeren Kartenbetrieb und gleichzeitige WebUI-Nutzung dokumentieren. Eine startfähige Firmware erst nach bestandener Abnahme als geprüften Wiederherstellungsstand kennzeichnen. Vor einer Firmware-Veröffentlichung die offenen Lizenz-, Anbieter- und Zugriffspunkte aus [STATUS.md](STATUS.md) klären.
