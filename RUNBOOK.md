# Runbook für Windows und ELECROW

Dieses Runbook gilt für das in [STATUS.md](STATUS.md) identifizierte CrowPanel. Schreibende Gerätebefehle in den Abschnitten Upload und Wiederherstellung sind Verfahren für spätere, ausdrücklich freigegebene Arbeiten.

## Arbeitsumgebung

Den Repository-Ordner in VS Code mit der PlatformIO-IDE-Erweiterung öffnen. Im PlatformIO-Terminal PowerShell verwenden. `pio` steht dort im Pfad. Falls nötig lässt sich der PlatformIO-Core aus dessen lokalem Python-Environment aufrufen. Für die serielle Diagnose dient das bereits verwendete Espressif-esptool `5.6.0`.

```powershell
rtk git --no-optional-locks status --short --branch
pio --version
pio device list
esptool version
```

Der Arbeitsbranch ist `dk1aj-elecrow`. Windows zeigte die CH340-Brücke als `COM11` mit VID:PID `1A86:7523`. Nach Wechsel des Rechners oder USB-Anschlusses zuerst die Portzuordnung prüfen. Vor esptool oder Upload alle seriellen Monitore schließen. Wenn esptool nicht im Pfad steht, die lokale ausführbare Datei der Espressif-Installation mit PowerShell `&` aufrufen. [PlatformIO-Geräteliste](https://docs.platformio.org/en/latest/core/userguide/device/cmd_list.html)

## Build und freigegebener USB-Upload

`elecrow-7inch` ist die einzige Umgebung und der Standardbuild der Wetter-Firmware. Der [Stand der Hardwarefreigabe](STATUS.md) bestimmt, ob ein ELECROW-Build für einen Upload bereit ist.

```powershell
pio run -e elecrow-7inch
```

Vor dem ersten Upload die frische App-Größe, Partitionstabelle und Upload-Offsets mit [SPEC.md](SPEC.md#flash-layout) abgleichen. Bei einem neuen Layout auch Bootloader, Partitionstabelle und die Initialisierung der OTA-Auswahl aus demselben Build verwenden. Nur nach Freigabe und bei geschlossenem Monitor ausführen.

```powershell
pio run -e elecrow-7inch -t upload --upload-port COM11
```

Ein erfolgreicher USB-Transfer ist der erste Nachweis. Danach im seriellen Log prüfen, welche Firmware startet und ob Flash, PSRAM, Display und Touch erwartungsgemäß initialisiert werden. OTA erst nach einem erfolgreichen lokalen Start mit der freigegebenen Partitionstabelle prüfen. Beim OTA nur das App-Image derselben Zielkonfiguration verwenden. OTA-Kennwörter lokal behandeln. [PlatformIO-Build und Upload](https://docs.platformio.org/en/latest/core/userguide/cmd_run.html)

### RGB-Farbtest für Phase 2

Der Farbtest verwendet dasselbe Environment und einen eigenen Buildordner. In einem separaten PlatformIO-Terminal den Quellfilter für diesen Build setzen und das Terminal nach dem Build schließen.

```powershell
$env:PLATFORMIO_BUILD_DIR = '.pio/rgb-diagnostic'
$env:PLATFORMIO_BUILD_SRC_FILTER = '-<*> +<elecrow_rgb_test.cpp>'
rtk pio run -e elecrow-7inch
```

Das Testimage zeigt je drei Sekunden Schwarz, Weiß, Rot, Grün, Blau und danach vier horizontale Verläufe in Rot, Grün, Blau und Grau. Reihenfolge, Farben, Abstufungen und Bildlage am Gerät prüfen. UART meldet PSRAM, LCD-Initialisierung und die Einstellung der Pixeltaktflanke.

### Backlight- und Touch-Diagnose für Phase 3

Verifiziert sind PlatformIO Core 6.1.19, pioarduino `55.03.37`, Arduino-ESP32 `3.3.7` und LovyanGFX `d504ab7`. `elecrow-7inch` verwendet die 4-MiB-Tabelle, `qio_opi`, den CH340 auf `COM11`, 230400 Baud für den Upload und 115200 Baud für UART. Der Quellfilter und der eigene Buildordner trennen das Diagnoseimage von der Wetter-Firmware.

```powershell
$env:PLATFORMIO_BUILD_DIR = '.pio/touch-diagnostic'
$env:PLATFORMIO_BUILD_SRC_FILTER = '-<*> +<elecrow_touch_test.cpp> +<elecrow_hardware.cpp> +<touch.cpp>'
rtk pio run -e elecrow-7inch
```

Auf dem Prüfrechner funktionierte bei Bedarf der isolierte Core unter Python 3.10. Mit demselben Quellfilter und Buildordner kann er wie folgt aufgerufen werden. Die beiden Verzeichnisse enthalten lokale Werkzeuge außerhalb der Versionsverwaltung.

```powershell
$env:PYTHONPATH = (Resolve-Path '.pio/phase01-python').Path
$env:PLATFORMIO_CORE_DIR = (Resolve-Path '.pio/phase01-core').Path
rtk python -B -m platformio run -e elecrow-7inch
```

Vor einem freigegebenen Upload den 4-MiB-Header, die Partitionstabelle und die Image-Größe prüfen. Ist die 4-MiB-Startkonfiguration bereits auf dem Gerät verifiziert und `app0` der Startslot, genügt das Diagnose-App-Image bei `0x10000`. Danach mit 115200 Baud am Monitor ohne DTR/RTS prüfen. `?` meldet Resetgrund, LCD und LEDC sowie GT911-Adresse und Produkt-ID. `r` löst einen Warmstart aus. Für den Kaltstart die Versorgung vollständig trennen und danach einschalten.

10, 25, 50, 75 und 100 Prozent nacheinander antippen. Die Helligkeit muss der Auswahl folgen. Danach oben links, oben rechts, unten links, unten rechts und in der Mitte jeweils den Kreis antippen und abheben. Ein Treffer färbt den Kreis grün. Beim Ziehen müssen X/Y und Fadenkreuz der Berührung folgen. Beim Abheben verschwindet das Kreuz, und die Anzeige wechselt auf „Freigegeben“. UART meldet Druckpunkt, Zieltreffer und Kontaktende.

### OTA mit dem ELECROW-App-Image

ArduinoOTA verwendet `ESP32S3-Weather.local` beziehungsweise die IP des Geräts und das in der WebUI konfigurierte OTA-Passwort. Nach Freigabe und mit laufender Wetter-Firmware das App-Image aus dem regulären Buildordner an das Gerät senden. `espota.py` gehört zum gepinnten Arduino-Framework. Der Core-Ordner ist bei Bedarf mit `pio system info` abrufbar.

```powershell
$pioCoreDir = if ($env:PLATFORMIO_CORE_DIR) { $env:PLATFORMIO_CORE_DIR } else { Join-Path $env:USERPROFILE '.platformio' }
$espota = Join-Path $pioCoreDir 'packages/framework-arduinoespressif32/tools/espota.py'
$otaPassword = Read-Host 'OTA-Passwort des Geräts' -MaskInput
try {
    python $espota -i ESP32S3-Weather.local -a $otaPassword -f .pio/build/elecrow-7inch/firmware.bin
} finally {
    Remove-Variable otaPassword
}
```

## Serielle Diagnose und Bootloader

Normale Startmeldungen mit 115200 Baud beobachten. DTR und RTS für den passiven Monitor deaktivieren. Solange das Gerät zur Vermeidung der bekannten Startschleife im ROM-Bootloader bleiben soll, dessen Zustand mit esptool prüfen.

```powershell
pio device monitor --port COM11 --baud 115200 --dtr 0 --rts 0
```

Für einen gezielten ROM-Start nutzt esptool den automatischen DTR/RTS-Reset. Falls dieser scheitert, BOOT halten, RESET kurz drücken und loslassen, anschließend BOOT loslassen. Für eine bereits manuell hergestellte ROM-Verbindung `--before no-reset` verwenden. `--after no-reset` hält das Gerät nach der Diagnose im Bootloader.

```powershell
esptool --chip esp32s3 --port COM11 --before default-reset --after no-reset --no-stub flash-id
esptool --chip esp32s3 --port COM11 --before no-reset --after no-reset --no-stub read-mac
```

Den Bootlog auf wiederholte Reset- und Flash-Probe-Meldungen prüfen. Beim bekannten Fehler meldet die Firmware im Image-Header 16 MiB und findet physisch 4 MiB. Das ist ein Befund zur vorhandenen Firmware-Konfiguration. Der Chip-Readout liefert unabhängig davon die tatsächlich erkannte Flashgröße. [PlatformIO-Monitor](https://docs.platformio.org/en/latest/core/userguide/device/cmd_monitor.html) · [esptool-Reset-Modi](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/advanced-options.html#reset-modes)

## Vollständige Sicherung

Für eine weitere freigegebene Sicherung einen neuen privaten lokalen Ordner außerhalb aller Git-Arbeitsbäume wählen. Zwei getrennte ROM-Auslesungen anfertigen. Ein Durchlauf kann wegen der kleinen ROM-Leseblöcke mehrere Minuten dauern. Die Routine erwartet einen neuen Ordner und beendet sich bei einem Lese-, Größen- oder Hashfehler.

```powershell
$backupDir = Read-Host 'Neuer absoluter Sicherungsordner außerhalb von Git'
if ($backupDir -notmatch '^[A-Za-z]:[\\/]') {
    throw 'Ein absoluter Pfad auf einem lokalen Laufwerk ist erforderlich.'
}
if (Test-Path -LiteralPath $backupDir) { throw 'Einen neuen Sicherungsordner wählen.' }
$backupDir = [System.IO.Path]::GetFullPath($backupDir)
$parent = Split-Path -Parent $backupDir
if (-not (Test-Path -LiteralPath $parent -PathType Container)) {
    throw 'Der übergeordnete Ordner muss bereits existieren.'
}
git -C $parent rev-parse --is-inside-work-tree 2>$null | Out-Null
if ($LASTEXITCODE -eq 0) { throw 'Sicherungsziel außerhalb von Git wählen.' }
$null = [System.IO.Directory]::CreateDirectory($backupDir)
$reads = @(
    (Join-Path $backupDir 'flash-0x000000-0x400000.bin'),
    (Join-Path $backupDir 'verification-read.bin')
)
foreach ($file in $reads) {
    esptool --chip esp32s3 --port COM11 --baud 460800 --before default-reset --after no-reset --no-stub read-flash --flash-size 4MB 0x000000 0x400000 $file
    if ($LASTEXITCODE -ne 0) { throw 'Flash-Auslesung fehlgeschlagen.' }
    if ((Get-Item -LiteralPath $file).Length -ne 4194304) { throw 'Dateigröße stimmt nicht.' }
}
$hashes = @(Get-FileHash -LiteralPath $reads -Algorithm SHA256)
if ($hashes[0].Hash -ne $hashes[1].Hash) { throw 'SHA-256-Prüfsummen unterscheiden sich.' }
$hashes
```

Die Schlussprüfung kann unmittelbar nach diesen Auslesungen mit dem bestehenden ROM-Port und derselben Baudrate erfolgen.

```powershell
esptool --chip esp32s3 --port COM11 --baud 460800 --before no-reset-no-sync --after no-reset --no-stub read-mac
```

Dateigröße, SHA-256, Adressbereich, Geräteidentität und Ablageort zusammen mit der Sicherung lokal protokollieren. In Git und öffentlichen Berichten genügt der Vermerk, dass beide Auslesungen übereinstimmten. Rohabbilder können Zugangsdaten enthalten. [esptool-Leseverfahren](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html#read-flash-contents-read-flash)

## Wiederherstellung

1. Zielgerät, Flashgröße und Bootloader-Zustand anhand der seriellen Diagnose bestätigen. Vor einem Eingriff eine aktuelle Sicherung nach obigem Verfahren anfertigen.
2. Einen ausdrücklich freigegebenen, startgeprüften Firmwarestand für DIS08070H V3.0 auswählen. App, Bootloader und Partitionstabelle anhand des freigegebenen Builds oder Manifests prüfen. Der derzeitige Rohdump dokumentiert den vorgefundenen Stand mit Flashgrößenfehler, siehe [STATUS.md](STATUS.md#aufträge-001-bis-003).
3. Ein bekanntermaßen startfähiges Layout kann über den freigegebenen USB-Upload wiederhergestellt werden. Bei abweichendem oder unbekanntem Layout die tatsächlich geschriebenen Bereiche und den Umgang mit NVS vorab prüfen. Eine vollständige Rohwiederherstellung oder Löschung braucht eine gesonderte Freigabe und überprüfte Image-Größe, Offsets und Prüfsumme.
4. Nach freigegebener Wiederherstellung Startlog, Firmwareversion und NVS-Verhalten prüfen. Anschließend die betroffenen [Abnahmekriterien](SPEC.md#abnahmekriterien) wiederholen. Bei einer erneuten Startschleife erst die Fehlermeldung erfassen und bei Bedarf in den ROM-Bootloader zurückkehren.
