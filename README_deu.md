<!-- =============================================================================
NEXUSWAVE-NODE-RDS
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-NODE-RDS banner" width="100%">
</p>

# NEXUSWAVE-NODE-RDS

<p align="center">
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <b>Deutsch</b> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Knoten für die RDS-Erzeugung

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.7-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**Stand:** Version 0.0.7. Bisher gibt es erste funktionierende Teile, nur mit automatischen Tests am PC erprobt; die übrigen unten beschriebenen Funktionen sind geplant. Nichts wurde auf echter Hardware erprobt.

| | |
|---|---|
| Tests | 14 (`ctest`, `unittest`) |

## Überblick

NEXUSWAVE ist eine modulare Plattform aus Knoten, Teilsystemen und Werkzeugen, um analogen UKW-Rundfunk zu erzeugen, zu verarbeiten, zu verteilen, zu überwachen und zu steuern. Sie arbeitet mit MPX im Basisband; sie erzeugt und verstärkt kein HF-Signal.

RDS-Erzeugung als eigenes Gerät oder als Teilsystem eines anderen Knotens, mit Basis-, erweitertem und vollem Datenprofil auf einer Engine aus AUDIO-DSP. Die Plattform ist nicht gewählt. Heute gibt es, nur mit Tests am PC erprobt: die drei Datenprofile und die RDS-Engine von AUDIO-DSP als gesperrte Kopie (Gruppen 0A, 2A, 4A, 14A und 14B, einen Ablaufplaner und streng geprüfte Einstellungen in einem Textformat, das NEXUSWAVE-STUDIO bearbeitet). Dieselbe Engine speist den Modulator von AUDIO-DSP, dort in der Simulation erprobt; dieser Knoten erzeugt den Unterträger noch nicht, und kein Radioempfänger hat ihn decodiert. Die Einstellungen können auch als Befehl rds.apply vom Server kommen, erprobt an einem simulierten Knoten; die Firmware, die ihn über MQTT empfängt, lief noch auf keiner Platine. Für die Platine Waveshare ESP32-P4-ETH enthält die Firmware außerdem das Netzwerk, die Einstellungen über den seriellen Anschluss und signierte Aktualisierungen (aus einem Paket oder von GitHub, beide standardmäßig aus); auf der Platine lief sie noch nicht. Er nimmt außerdem eine Liste von Sendernamen an, und sein Webpanel zeigt die RDS-Einstellungen, die der Knoten hält. Das Panel zeigt außerdem die empfangene Liste der Sendernamen und den RadioText. Der Knoten hat außerdem die Eingänge für UECP, laufenden Titel und Zeitplan, ab Werk aus, und sein Webpanel zeigt, welche eingeschaltet sind; der Unterträger wird weiterhin nicht auf dem Chip erzeugt. Über die Loopback-Schnittstelle eines PC erprobt, nicht auf einer Platine. Das Web-Panel des Knotens gruppiert die Einstellungen nach Bereichen (Knoten und Netzwerk, Panel und Updates sowie, wo der Knoten sie hat, Audio im Netzwerk und Senderleistung), mit Namen in acht Sprachen und einer Auswahlliste für alles, was ein- oder ausgeschaltet wird; am PC erprobt, nicht auf einer Platine. Das Panel schaltet außerdem den Zeitplan, die Eingänge für den laufenden Titel und UECP, die Verkehrskennungen, die Uhrzeit und den Wechsel des Sendernamens und bearbeitet Name und RadioText. Seine RDS-Einstellungen nehmen außerdem Verkehrsmeldungen (TMC) und Notfallwarnungen (EWS) an, beide ab Werk ausgeschaltet; das Web-Panel schaltet sie ein und startet oder beendet eine Warnung erst nach einer Bestätigung, und ein Neustart stellt nie eine Warnung wieder her. Nur am PC erprobt, ohne Empfänger. Er kann den RadioText auch aus einer Quelle im lokalen Netz beziehen (eine HTTP-Adresse, die Metadaten eines Streams oder ein TCP-Server), mit Filtern und einer Vorlage, eingestellt über den seriellen Anschluss und ab Werk aus; außerdem simuliert er die zusätzlichen RDS2-Träger bei 66,5, 71,25 und 76 kHz, ohne dass etwas gesendet wird. Nur mit Tests auf einem PC erprobt, weder auf einer Platine noch mit einem Empfänger.

## Projektstatus

🟢 Fertig und geprüft · 🟡 Funktioniert mit bekannten Grenzen · 🟠 Teilweise oder ungeprüft · 🔴 Nicht vorhanden

| Bereich | Stand | Bedeutung |
|---|---|---|
| Software | 🟠 | Teilweise geschrieben: die ersten Teile sind da; die übrigen geplanten Funktionen fehlen. |
| Tests | 🟠 | Automatische Tests am PC mit erfundenen Daten; keine echten Geräte. |
| Hardware | 🔴 | Nichts lief auf echter Hardware. |
| Dokumentation | 🟠 | Acht README und erste Notizen; wächst mit dem Code. |

## Geplanter Umfang

- Basis-, erweitertes und volles Datenprofil
- Programmdaten vom Server
- Arbeitet auch ohne Server weiter

## Architektur

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-NODE-RDS - Architektur" width="100%">
</p>

Hauptbestandteile: Data profiles, Group scheduler.

## Aufbau des Repositorys

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-NODE-RDS - Aufbau des Repositorys" width="100%">
</p>

## Erste Schritte

Repository klonen, dann Prüfung und Tests ausführen (Python 3.11 oder neuer; die übrigen Werkzeuge hängen von der Sprache des Repositorys ab):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS.git
cd NEXUSWAVE-NODE-RDS
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Grundregeln

- Nichts hier ist auf echter Hardware validiert; Ergebnisse stammen aus Dokumenten, Tests oder Simulatoren.
- Kritische Schutzfunktionen sind physisch oder in einer unabhängigen Steuerung; keine Rolle und kein Befehl setzt sie außer Kraft, und jeder Knoten bleibt eigenständig.
- Am Prüfstand mit Kunstlast oder ohne HF-Stufe arbeiten und die Gesetze des Landes einhalten.

## Verwandte Repositorys

**NEXUSWAVE** besteht aus unabhängigen Repositorys. Jedes hat seine eigene Version, eigene Tests und ein eigenes README; das ist die ganze Familie:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Dokumentation, Marke und README-Generator von NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Gemeinsame Verträge, Modelle und Schemata von NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Versionierter HTTP-, WebSocket- und MQTT-Vertrag von NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Client-Bibliotheken der NEXUSWAVE-API
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulatoren, Konformitätsvektoren und Prüfstände von NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Wiederverwendbare DSP-Algorithmen sowie MPX- und RDS-Engine
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Gemeinsame Embedded-Software der NEXUSWAVE-Knoten
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP-Audio zu Stereo-MPX und RDS
* **NEXUSWAVE-NODE-RDS** (dieses Repository) - Knoten für die RDS-Erzeugung
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Knoten für Audioverarbeitung und Quellenredundanz
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor und Analysator für Audio, MPX und RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetrie, Alarme und autorisierte Steuerung von Sendern
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - API-Server von NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transport, Erkennung und sichere Kommunikation
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Telemetrie- und Alarmdienst des Servers
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Gemeinsame Web-Komponenten und Designregeln
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Webkonsole von NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Lokaler Touchscreen zur Bedienung
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Elektronik, Mechanik und analoge MPX-Kette
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Werkzeuge für Test, Diagnose und Wartung
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installiert und aktualisiert NEXUSWAVE auf einem Rechner
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Fernbedienung und Überwachung auf Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Fernbedienung und Überwachung auf dem iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Zustand und Alarme auf einer Wear-OS-Uhr

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Lizenz

GPL-3.0-or-later. Siehe [LICENSE](LICENSE). Lizenzen von Drittcode vor der Wiederverwendung prüfen.
