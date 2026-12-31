# Arbeitsregeln für ESP32S3-Weather

Arbeite am ELECROW-Port auf `dk1aj-elecrow`. Die [Spezifikation](SPEC.md) beschreibt das Zielgerät und seine Abnahme, der [Plan](PLAN.md) die Reihenfolge, das [Runbook](RUNBOOK.md) die Bedienung und der [Status](STATUS.md) die bisherigen Nachweise.

- Arbeite nach dem 80/20-Prinzip. Löse zuerst das Problem, das den nächsten Test oder die nächste Abnahme verhindert. Bevorzuge eine kleine, verständliche Änderung.
- Erhalte funktionierenden Upstream-Code. Nutze bestehende Typen, Treiber und Abläufe, wenn sie die Aufgabe erfüllen. Bündele boardspezifische Einstellungen im Profil und in der Hardwareinitialisierung. Vermeide Umbauten auf Verdacht.
- Prüfe bei Codefragen zuerst, ob am Repository-Root `.codegraph/` existiert. Verwende dann vor Textsuche oder Dateilektüre `codegraph_explore` oder `codegraph explore`. Ohne Index verwende RTK und die vorhandene Textsuche. Lege einen CodeGraph-Index erst auf ausdrücklichen Auftrag an. Nutze RTK für unterstützte Lese-, Such-, Git- und Build-Befehle, soweit dessen Ausgabe vollständig genug ist.
- Kompiliere nach jeder Quellcodeänderung das betroffene PlatformIO-Environment. Prüfe bei Änderungen an gemeinsamem Code auch das bestehende Waveshare-Environment. Melde Buildfehler und ausstehende Hardwaretests ausdrücklich.
- Erhalte bestätigte Pinbelegungen und Hardwareparameter. Kennzeichne Herstellerreferenzen und offene Punkte als solche. Frage vor einer Änderung von Hardwareannahmen nach, etwa bei RGB-Reihenfolge, Reset-Leitungen, I²C-Adresse, Pixeltakt oder Flash-/PSRAM-Konfiguration.
- Schreibe Ergebnisse in einfachem Deutsch. Nenne die betroffene Datei oder Funktion, den beobachteten Befund und die Prüfung, die ihn trägt.
- Halte Credentials, WLAN- und OTA-Passwörter, API-Schlüssel, `secrets.h`, Flash-Abbilder und private Sicherungsprotokolle aus Git und öffentlichen Berichten heraus. Sichere Flash-Abbilder lokal außerhalb des Repositorys.
- Erhalte die Nennung von Mirko Pavleski und Anthony Clarke sowie vorhandene Lizenzhinweise. Kläre offene Lizenz- und Quellenpflichten vor einer Firmware-Veröffentlichung. Der aktuelle Stand steht in [STATUS.md](STATUS.md).
- Verwende keine Browserautomation. Prüfe die WebUI bei der Hardwareabnahme von Hand. Nutze Git, PlatformIO, esptool und lokale Dateien für die reguläre Arbeit.
- Upload, OTA, Löschen, Schreiben des Flashs und Änderungen an eFuses erfordern einen ausdrücklichen Auftrag. Prüfe dafür zuerst Zielgerät, Port und Build-Environment anhand des [Runbooks](RUNBOOK.md).
