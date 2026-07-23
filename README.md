# RTS Somfy Controller

> Contrôleur DIY pour volets roulants **Somfy RTS** (433,42 MHz) — ESP32-S3 +
> CC1101, intégré à **Home Assistant** via MQTT.

<!-- Après publication sur GitHub, remplacer VOTRE-COMPTE puis décommenter :
[![Build](https://github.com/VOTRE-COMPTE/RTS_somfy_controller/actions/workflows/build.yml/badge.svg)](https://github.com/VOTRE-COMPTE/RTS_somfy_controller/actions)
-->
[![Licence: MIT](https://img.shields.io/badge/licence-MIT-green.svg)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--S3-orange.svg)](https://platformio.org/)

Le firmware émule **5 télécommandes Somfy** : une par volet plus une
**générale** (tous les volets d'un coup), avec *rolling codes* persistés en
NVS — les volets le voient comme des télécommandes Somfy authentiques.

## ✨ Fonctionnalités

- 🎛️ **Canaux gérés depuis le navigateur** : ajoutez, renommez, supprimez
  vos volets et générales sur la page web de l'ESP32, comme sur un produit
  fini — adresses radio auto-générées, entités Home Assistant créées et
  retirées en direct, zéro modification de code
- 🏠 **Home Assistant** : découverte MQTT automatique (les volets apparaissent
  seuls comme entités `cover`), disponibilité online/offline (LWT)
- 🌐 **Interface web embarquée + API HTTP** : contrôle depuis un navigateur
  ou un script, sans hub ni broker — HA n'est pas obligatoire
- 🌍 **Français ou anglais** : langue de l'interface sélectionnable dans
  Réglages (notice d'utilisation intégrée dans les deux langues)
- 📡 **MQTT générique** : compatible Domoticz, OpenHAB, ioBroker…
  (découverte HA désactivable)
- 🔧 **CLI série** pour les tests, l'appairage et le diagnostic
  (`status`, surveillance SPI continue, rolling codes visibles)
- 💡 **LED d'état** : vert = radio OK, rouge = problème SPI, flash bleu = envoi
- 📲 **Configuration sans recompiler** : WiFi et MQTT se règlent depuis le
  téléphone via un **portail captif** (aucun identifiant dans le code) —
  changement de box ? Le portail réapparaît tout seul
- 📴 Sans réseau configuré, fonctionne en mode CLI série seule

## 🛠️ Matériel

| Composant | Rôle | Prix indicatif |
|---|---|---|
| ESP32-S3-WROOM (DevKitC-1 ou clone) | Microcontrôleur WiFi | ~8 € |
| EBYTE E07-M1101D (CC1101) | Émetteur 433 MHz | ~5 € |
| Antenne 433 MHz (SMA) | **Obligatoire** pour émettre | ~3 € |
| Fils Dupont | Câblage | — |

Câblage (détails et pièges dans [docs/HARDWARE.md](docs/HARDWARE.md)) :

| E07-M1101D | VCC | GND | GDO0 | CSN | SCK | MOSI | MISO |
|---|---|---|---|---|---|---|---|
| **ESP32-S3** | 3V3 | GND | GPIO4 | GPIO10 | GPIO12 | GPIO11 | GPIO13 |

## 🚀 Démarrage rapide

Prérequis : [VSCode](https://code.visualstudio.com/) +
[extension PlatformIO](https://platformio.org/) (ou PlatformIO Core).

```sh
git clone https://github.com/VOTRE-COMPTE/RTS_somfy_controller.git
cd RTS_somfy_controller

pio run                 # compiler
pio run -t upload       # téléverser
pio device monitor      # moniteur série, 115200 bauds
```

Au démarrage, le firmware vérifie la liaison avec le CC1101 :
`[OK] CC1101 detecte (VERSION = 0x14)`.

### Configuration WiFi + MQTT (sans toucher au code)

Au premier démarrage, l'ESP32 crée le réseau WiFi **`RTS-Somfy-Config`** :

1. Connectez-vous-y avec votre téléphone — la page de configuration s'ouvre
   (sinon : `http://192.168.4.1/`).
2. Choisissez votre WiFi, entrez son mot de passe, et renseignez si besoin
   le broker MQTT (IP du Raspberry, utilisateur, mot de passe — laisser
   vide pour se passer de MQTT).
3. Validez : l'ESP32 mémorise tout et se connecte.

Ensuite, tout se gère **sans câble ni recompilation** :

- broker MQTT à modifier (Raspberry installé plus tard, IP changée…) →
  page **`http://<IP-de-l'ESP32>/config`** ;
- WiFi introuvable (nouvelle box…) → le portail se rouvre automatiquement
  après ~2 min ; bouton « Changer de WiFi » sur `/config` pour le forcer.

Le moniteur série reste un plan B : `config` (portail), `netreset`
(tout effacer — les appairages des volets sont conservés).

### Commandes série

| Commande | Action |
|---|---|
| `1u` / `1d` / `1s` | Volet 1 : monter / descendre / stop-favori |
| `2u` … `4s` | Idem volets 2 à 4 |
| `0u` / `0d` / `0s` | Télécommande générale (tous les volets) |
| `1p` … `4p`, `0p` | Appairage (bouton Prog) → [docs/PAIRING.md](docs/PAIRING.md) |
| `check` / `status` / `help` | Diagnostic radio / état complet / aide |
| `config` / `netreset` | Portail WiFi-MQTT / effacer la config réseau |

### Appairage d'un volet (résumé)

1. Bouton **PROG** (~3 s) de la télécommande d'origine → le volet fait un
   va-et-vient.
2. Taper `1p` dans le moniteur série → nouveau va-et-vient : appairé ✅

Procédure complète, rolling codes et dépannage : [docs/PAIRING.md](docs/PAIRING.md).

## 🧩 Adapter à votre installation

**Tout se fait depuis l'interface web**, comme sur un produit du commerce :
la page **`http://<IP-de-l'ESP32>/config`** permet d'**ajouter**,
**renommer** et **supprimer** des canaux (volets, générales) — la liste
vit dans la flash de l'ESP32, les adresses radio sont auto-générées
(uniques par appareil), et la CLI, l'interface web, l'API et Home
Assistant se mettent à jour instantanément (entités créées/retirées).

Après un ajout : appairez le canal à son volet (bouton PROG de la
télécommande d'origine, puis « prog » sur la page volets). Une
« générale » est un canal ordinaire appairé sur plusieurs moteurs.
Supprimer un canal retire son entité HA et son rolling code.

La table `DEFAULT_CHANNELS` de [include/config.h](include/config.h)
(4 volets + 1 générale) ne sert qu'au **tout premier démarrage**.

## 🏠 Home Assistant

L'ESP32 se connecte au broker Mosquitto et publie sa configuration en
**découverte MQTT** : un appareil « Somfy RTS Controller » avec 5 entités
`cover` apparaît, sans une ligne de YAML.

- Installation du Raspberry Pi (Home Assistant OS, Mosquitto, app mobile,
  accès à distance) : [docs/RASPBERRY.md](docs/RASPBERRY.md)
- Intégration, topics MQTT, automatisations « mode vacances » :
  [docs/HOME_ASSISTANT.md](docs/HOME_ASSISTANT.md)

> ⚠️ Somfy RTS est **unidirectionnel** : le moteur ne renvoie jamais sa
> position. Les entités fonctionnent en mode « optimiste ».

## 🔌 Sans Home Assistant

HA est optionnel — quatre modes de pilotage indépendants
([docs/INTEGRATIONS.md](docs/INTEGRATIONS.md)) :

- **Interface web embarquée** : `http://<IP-de-l'ESP32>/` — boutons
  ▲ ■ ▼ dans le navigateur, zéro hub ;
- **API HTTP** : `POST /api/cmd?ch=volet1&a=up`, `GET /api/status` —
  scripts, Node-RED, Jeedom… ;
- **MQTT générique** : topics `somfy_rts/<canal>/set` avec n'importe quel
  broker (`HA_DISCOVERY_ENABLED = false` pour couper la découverte HA) ;
- **CLI série** : sans aucun réseau (laisser le champ broker vide dans le
  portail désactive MQTT).

## 📦 Boîtier 3D

CAO du boîtier (Fusion 360) dans [hardware/](hardware/) : sources `.f3d` +
`.step`, STL prêts à imprimer et paramètres d'impression.

## 📁 Structure du projet

```
├── include/
│   ├── config.h            # Broches, fréquence, canaux, topics MQTT
│   ├── CC1101.h            # Pilote CC1101 minimal (maison)
│   ├── HaMqtt.h            # Réseau : portail captif, MQTT, découverte HA
│   └── WebUi.h             # Interface web embarquée + API HTTP
├── src/
│   ├── main.cpp            # CLI série + orchestration
│   ├── CC1101.cpp          # OOK 433,42 MHz, mode série asynchrone
│   ├── HaMqtt.cpp          # WiFiManager, MQTT, découverte HA, LWT
│   └── WebUi.cpp           # Interface web embarquée + API HTTP
├── docs/                   # Documentation (français)
├── hardware/               # CAO du boîtier (.f3d/.step/.stl)
└── platformio.ini
```

Choix techniques notables : pilote CC1101 écrit pour le projet (~150 lignes,
registres documentés — Somfy RTS n'a besoin que d'une config OOK fixe en mode
série asynchrone, la trame étant bit-bangée sur GDO0) ; protocole RTS via
[Somfy_Remote_Lib](https://github.com/Legion2/Somfy_Remote_Lib).

## 🗺️ Feuille de route

Voir [docs/ROADMAP.md](docs/ROADMAP.md) — phase 1 (chaîne radio) validée,
phase 2 (Home Assistant) en cours de déploiement.

## 🤝 Contribuer

Issues et PR bienvenues — voir [CONTRIBUTING.md](CONTRIBUTING.md).
La CI compile chaque commit et PR.

## ⚠️ Avertissements

- N'utilisez ce projet que sur **vos propres équipements**.
- Vérifiez la réglementation locale d'émission radio (433 MHz, bande ISM).
- Après appairage : ne changez pas les adresses dans `config.h` et
  n'effacez pas la flash (`pio run -t erase`), sinon ré-appairage.
- Émettre **sans antenne** peut endommager le module radio.

## 🙏 Remerciements

- [Legion2/Somfy_Remote_Lib](https://github.com/Legion2/Somfy_Remote_Lib) —
  protocole RTS et stockage NVS (Apache-2.0)
- [knolleary/PubSubClient](https://github.com/knolleary/pubsubclient) —
  client MQTT (MIT)
- [Pushstack](https://pushstack.wordpress.com/somfy-rts-protocol/) —
  rétro-ingénierie du protocole Somfy RTS

## 📄 Licence

[MIT](LICENSE) — firmware, documentation et fichiers CAO.
