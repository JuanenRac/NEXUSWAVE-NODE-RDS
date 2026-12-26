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
  <b>Français</b> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Nœud de génération RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.8-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**Où en est le projet :** version 0.0.8. Pour l'instant, il y a de premières pièces qui fonctionnent, essayées seulement avec des tests automatiques sur PC ; les autres fonctions décrites ci-dessous sont prévues. Rien n'a été essayé sur du matériel réel.

| | |
|---|---|
| Tests | 16 (`ctest`, `unittest`) |

## Vue d'ensemble

NEXUSWAVE est une plateforme modulaire de nœuds, de sous-systèmes et d'outils pour générer, traiter, distribuer, surveiller et contrôler la radiodiffusion FM analogique. Elle travaille en MPX bande de base ; elle ne génère ni n'amplifie de RF.

Génération RDS en équipement autonome ou en sous-système d'un autre nœud, avec des profils de données de base, avancé et complet sur un même moteur situé dans AUDIO-DSP. La plateforme n'est pas choisie. Aujourd'hui il y a, essayé uniquement avec des tests sur PC : les trois profils de données et le moteur RDS d'AUDIO-DSP sous forme de copie verrouillée (groupes 0A, 2A, 4A, 14A et 14B, un ordonnanceur et des réglages strictement vérifiés dans un format texte que NEXUSWAVE-STUDIO modifie). Le même moteur alimente le modulateur d'AUDIO-DSP, essayé là en simulation ; ce nœud ne génère pas encore la sous-porteuse et aucun récepteur radio ne l'a décodée. Les réglages peuvent aussi venir du serveur sous forme de l'ordre rds.apply, essayé sur un nœud simulé ; le firmware qui le reçoit par MQTT n'a jamais tourné sur une carte. Pour la carte Waveshare ESP32-P4-ETH, son micrologiciel contient aussi le réseau, les réglages par le port série et les mises à jour signées (depuis un paquet ou depuis GitHub, les deux désactivées par défaut) ; il n'a pas tourné sur la carte. Il accepte aussi une liste de noms de station, et son panneau web montre les réglages RDS que le nœud détient. Le panneau montre aussi la liste des noms de station reçue et le RadioText. Le nœud a aussi les entrées UECP, titre en cours et grille horaire, désactivées par défaut, et son panneau web indique lesquelles sont actives ; la sous-porteuse n'est toujours pas générée sur la puce. Essayé en boucle locale sur un PC, pas sur une carte. Le panneau web du nœud regroupe les réglages par domaine (nœud et réseau, panneau et mises à jour et, lorsque le nœud les a, audio sur le réseau et puissance de l'émetteur), avec des noms en huit langues et une liste pour tout ce qui s'active ou se désactive ; essayé sur un PC, pas sur une carte. Le panneau active aussi le programme horaire, les entrées du titre en cours et UECP, les indicateurs de trafic, l'heure et la rotation du nom de la station, et modifie le nom et le RadioText. Ses réglages RDS acceptent aussi les messages de trafic (TMC) et les alertes d'urgence (EWS), tous deux désactivés à la livraison ; le panneau web les active et ne lance ou ne termine une alerte qu'après une confirmation, et un redémarrage ne rétablit jamais une alerte. Essayé uniquement sur un PC, sans récepteur. Il peut aussi prendre le RadioText d'une source du réseau local (une adresse HTTP, les métadonnées d'un flux ou un serveur TCP), avec des filtres et un modèle, réglée par le port série et désactivée par défaut ; il simule aussi les porteuses supplémentaires du RDS2 à 66,5, 71,25 et 76 kHz, sans rien à l'antenne. Essayé uniquement avec des tests sur PC, ni sur une carte ni avec un récepteur.

## État du projet

🟢 Fait et vérifié · 🟡 Fonctionne avec des limites connues · 🟠 Partiel ou non vérifié · 🔴 Pas fait

| Domaine | État | Signification |
|---|---|---|
| Logiciel | 🟠 | Écrit en partie : les premières pièces existent ; les autres fonctions prévues ne sont pas écrites. |
| Tests | 🟠 | Tests automatiques sur PC avec des données inventées ; aucun matériel réel. |
| Matériel | 🔴 | Rien n'a tourné sur du matériel réel. |
| Documentation | 🟠 | Huit README et premières notes ; elle grandira avec le code. |

## Périmètre prévu

- Profils de données de base, avancé et complet
- Données de programme reçues du serveur
- Continue de fonctionner sans le serveur

## Architecture

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-NODE-RDS - Architecture" width="100%">
</p>

Parties principales: Data profiles, Group scheduler.

## Structure du dépôt

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-NODE-RDS - Structure du dépôt" width="100%">
</p>

## Démarrage

Clonez le dépôt puis lancez le contrôle et les tests (Python 3.11 ou plus récent ; les autres outils dépendent du langage du dépôt) :

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS.git
cd NEXUSWAVE-NODE-RDS
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Règles de base

- Rien ici n'est validé sur du matériel réel ; les résultats viennent de documents, de tests ou de simulateurs.
- Les protections critiques sont physiques ou dans un contrôleur indépendant ; aucun rôle ni commande ne les annule, et chaque nœud reste autonome.
- Au banc, utilisez une charge fictive ou aucun étage RF et respectez la loi de votre pays.

## Dépôts liés

**NEXUSWAVE** est composé de dépôts indépendants. Chacun a sa version, ses tests et son README ; voici toute la famille :

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentation, marque et générateur de README de NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contrats, modèles et schémas partagés de NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrat HTTP, WebSocket et MQTT versionné de NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Bibliothèques clientes de l'API NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulateurs, vecteurs de conformité et bancs de NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algorithmes DSP réutilisables et moteurs MPX et RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Logiciel embarqué commun des nœuds NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP vers MPX stéréo et RDS
* **NEXUSWAVE-NODE-RDS** (ce dépôt) - Nœud de génération RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nœud de traitement audio et de redondance des sources
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Moniteur et analyseur audio, MPX et RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Télémétrie, alarmes et contrôle autorisé d'émetteurs
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Serveur d'API de NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transport, découverte et communication sécurisée
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Service de télémétrie et d'alarmes du serveur
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Composants web partagés et règles de design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Console web de NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Écran tactile local d'exploitation
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Électronique, mécanique et chaîne MPX analogique
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilitaires de test, de diagnostic et de maintenance
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installe et met à jour NEXUSWAVE sur un ordinateur
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Exploitation et supervision à distance sur Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Exploitation et supervision à distance sur iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - État et alarmes sur une montre Wear OS

## 👤 Auteur

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licence

GPL-3.0-or-later. Voir [LICENSE](LICENSE). Vérifiez les licences du code tiers avant de le réutiliser.
