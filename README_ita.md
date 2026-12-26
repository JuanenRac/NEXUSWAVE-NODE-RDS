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
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <b>Italiano</b> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Nodo di generazione RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.7-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**A che punto è:** versione 0.0.7. Finora ci sono i primi pezzi funzionanti, provati solo con test automatici su PC; le altre funzioni descritte sotto sono previste. Nulla è stato provato su hardware reale.

| | |
|---|---|
| Test | 14 (`ctest`, `unittest`) |

## Panoramica

NEXUSWAVE è una piattaforma modulare di nodi, sottosistemi e strumenti per generare, elaborare, distribuire, sorvegliare e controllare la radiodiffusione FM analogica. Lavora con MPX in banda base; non genera né amplifica RF.

Generazione RDS come apparato autonomo o come sottosistema di un altro nodo, con profili dati base, avanzato e completo su un unico motore in AUDIO-DSP. La piattaforma non è scelta. Oggi ci sono, provati solo con test su PC: i tre profili di dati e il motore RDS di AUDIO-DSP come copia bloccata (gruppi 0A, 2A, 4A, 14A e 14B, uno schedulatore e impostazioni con validazione rigorosa in un formato di testo che NEXUSWAVE-STUDIO modifica). Lo stesso motore alimenta il modulatore di AUDIO-DSP, provato lì in simulazione; questo nodo non genera ancora la sottoportante e nessun ricevitore radio l'ha decodificata. Le impostazioni possono arrivare anche dal server con il comando rds.apply, provato su un nodo simulato; il firmware che lo riceve via MQTT non è mai stato eseguito su una scheda. Per la scheda Waveshare ESP32-P4-ETH il firmware ha anche la rete, le impostazioni dalla porta seriale e gli aggiornamenti firmati (da un pacchetto o da GitHub, entrambi disattivati per impostazione predefinita); non è stato eseguito sulla scheda. Accetta anche un elenco di nomi dell'emittente, e il suo pannello web mostra le impostazioni RDS che il nodo conserva. Il pannello mostra anche l'elenco ricevuto dei nomi dell'emittente e il RadioText. Il nodo ha anche gli ingressi UECP, brano in corso e orario, spenti per impostazione predefinita, e il suo pannello web indica quali sono accesi; la sottoportante non è ancora generata sul chip. Provato in loopback su un PC, non su una scheda. Il pannello web del nodo raggruppa le impostazioni per aree (nodo e rete, pannello e aggiornamenti e, dove il nodo le ha, audio in rete e potenza del trasmettitore), con nomi in otto lingue e un elenco per tutto ciò che si attiva o disattiva; provato su un PC, non su una scheda. Il pannello attiva anche l'orario, gli ingressi del brano in onda e UECP, gli indicatori di traffico, l'ora e la rotazione del nome dell'emittente, e modifica il nome e il RadioText. Le sue impostazioni RDS accettano anche i messaggi sul traffico (TMC) e gli avvisi di emergenza (EWS), entrambi disattivati di fabbrica; il pannello web li attiva e avvia o termina un avviso solo dopo una conferma, e un riavvio non ripristina mai un avviso. Provato solo su un PC, senza ricevitore. Può anche prendere il RadioText da una sorgente della rete locale (un indirizzo HTTP, i metadati di un flusso o un server TCP), con filtri e un modello, impostata dalla porta seriale e spenta per impostazione predefinita; e simula le portanti aggiuntive dell'RDS2 a 66,5, 71,25 e 76 kHz, senza nulla in onda. Provato solo con test su PC, né su una scheda né con un ricevitore.

## Stato del progetto

🟢 Fatto e verificato · 🟡 Funziona con limiti noti · 🟠 Parziale o non verificato · 🔴 Non fatto

| Area | Stato | Cosa significa |
|---|---|---|
| Software | 🟠 | Scritto in parte: esistono i primi pezzi; le altre funzioni previste non sono scritte. |
| Test | 🟠 | Test automatici su PC con dati inventati; nessun apparecchio reale. |
| Hardware | 🔴 | Nulla è stato eseguito su hardware reale. |
| Documentazione | 🟠 | Otto README e prime note; crescerà con il codice. |

## Ambito previsto

- Profili dati base, avanzato e completo
- Dati del programma ricevuti dal server
- Continua a funzionare senza il server

## Architettura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-NODE-RDS - Architettura" width="100%">
</p>

Parti principali: Data profiles, Group scheduler.

## Struttura del repository

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-NODE-RDS - Struttura del repository" width="100%">
</p>

## Per iniziare

Clona il repository ed esegui il controllo e i test (Python 3.11 o superiore; gli altri strumenti dipendono dal linguaggio del repository):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS.git
cd NEXUSWAVE-NODE-RDS
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Regole di base

- Qui nulla è validato su hardware reale; i risultati vengono da documenti, test o simulatori.
- Le protezioni critiche sono fisiche o in un controllore indipendente; nessun ruolo o comando le esclude e ogni nodo resta autonomo.
- Al banco usa un carico fittizio o nessuno stadio RF e rispetta la legge del tuo paese.

## Repository collegati

**NEXUSWAVE** è formato da repository indipendenti. Ognuno ha la sua versione, i suoi test e il suo README; questa è l'intera famiglia:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentazione, marchio e generatore di README di NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratti, modelli e schemi condivisi di NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contratto HTTP, WebSocket e MQTT versionato di NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Librerie client dell'API di NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulatori, vettori di conformità e banchi di NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algoritmi DSP riutilizzabili e motori MPX e RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embedded comune dei nodi NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP in MPX stereo e RDS
* **NEXUSWAVE-NODE-RDS** (questo repository) - Nodo di generazione RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nodo di elaborazione audio e ridondanza delle sorgenti
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor e analizzatore di audio, MPX e RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetria, allarmi e controllo autorizzato dei trasmettitori
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Server API di NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Trasporto, rilevamento e comunicazione sicura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Servizio di telemetria e allarmi del server
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componenti web condivisi e regole di design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Console web di NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Schermo tattile locale di esercizio
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Elettronica, meccanica e catena MPX analogica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilità di prova, diagnostica e manutenzione
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installa e aggiorna NEXUSWAVE su un computer
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Controllo remoto e supervisione su Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Gestione e monitoraggio remoti su iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Stato e allarmi su un orologio Wear OS

## 👤 Autore

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licenza

GPL-3.0-or-later. Vedi [LICENSE](LICENSE). Controlla le licenze del codice di terzi prima di riutilizzarlo.
