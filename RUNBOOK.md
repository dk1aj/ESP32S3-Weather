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

Für den ELECROW-Build `elecrow-7inch` explizit auswählen. Die Standardumgebung `esp32s3-7inch` erzeugt einen Waveshare-Build für 16 MiB. Der [Stand der Hardwarefreigabe](STATUS.md) bestimmt, ob ein ELECROW-Build für einen Upload bereit ist.

```powershell
pio run -e elecrow-7inch
```

Vor dem ersten Upload die frische App-Größe, Partitionstabelle und Upload-Offsets mit [SPEC.md](SPEC.md#flash-layout) abgleichen. Bei einem neuen Layout auch Bootloader, Partitionstabelle und die Initialisierung der OTA-Auswahl aus demselben Build verwenden. Nur nach Freigabe und bei geschlossenem Monitor ausführen.

```powershell
pio run -e elecrow-7inch -t upload --upload-port COM11
```

Ein erfolgreicher USB-Transfer ist der erste Nachweis. Danach im seriellen Log prüfen, welche Firmware startet und ob Flash, PSRAM, Display und Touch erwartungsgemäß initialisiert werden. OTA erst nach einem erfolgreichen lokalen Start mit der freigegebenen Partitionstabelle prüfen. Beim OTA nur das App-Image derselben Zielkonfiguration verwenden. OTA-Kennwörter lokal behandeln. [PlatformIO-Build und Upload](https://docs.platformio.org/en/latest/core/userguide/cmd_run.html)

### RGB-Farbtest für Phase 2

Das separate Testimage erbt das 4-MiB-Layout, die PSRAM-Konfiguration und `COM11` von `elecrow-7inch`.

```powershell
pio run -e elecrow-7inch-rgb-test
```

Nach ausdrücklicher Freigabe das Testimage aus genau diesem Environment per USB laden. Danach den Monitor mit 115200 Baud öffnen. Das UART-Log nennt den erkannten PSRAM, den größten freien PSRAM-Block und das Ergebnis der LCD-Initialisierung. Nach erfolgreicher Initialisierung schaltet GPIO 2 das Backlight ein.

Das Display zeigt je drei Sekunden Schwarz, Weiß, Rot, Grün, Blau und danach vier horizontale Verläufe für Rot, Grün, Blau und Grau. Beim Mitlesen im UART-Log Reihenfolge, Farben, Abstufungen und Bildlage vergleichen. Flackern, Verschiebungen und Unterschiede zwischen Kalt- und Warmstart in [STATUS.md](STATUS.md) festhalten. Die Prüfung unter WLAN-Last folgt mit dem Dashboard.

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
