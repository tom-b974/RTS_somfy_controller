# RTS Somfy Controller

Contrôle de **4 volets roulants Somfy RTS** (433,42 MHz) avec un **ESP32-S3-WROOM**
et un module radio **EBYTE E07-M1101D** (CC1101).

Le firmware émule 5 télécommandes Somfy : une par volet plus une
**générale** (tous les volets), avec *rolling codes* persistés en NVS.
Deux interfaces en parallèle :

- une **CLI série** pour les tests et l'appairage ;
- **MQTT en WiFi** vers **Home Assistant** (découverte automatique : les
  volets apparaissent tout seuls comme entités `cover`) — voir
  [docs/HOME_ASSISTANT.md](docs/HOME_ASSISTANT.md).

## Matériel

| Composant | Rôle |
|---|---|
| ESP32-S3-WROOM (carte type DevKitC-1) | Microcontrôleur (WiFi intégré) |
| EBYTE E07-M1101D (CC1101) + antenne 433 MHz | Émetteur radio |
| Fils Dupont / breadboard | Câblage |

Câblage détaillé : [docs/HARDWARE.md](docs/HARDWARE.md).

## Démarrage rapide

Prérequis : [VSCode](https://code.visualstudio.com/) avec l'extension
[PlatformIO](https://platformio.org/) (ou PlatformIO Core en CLI).

```sh
# (Optionnel — pour Home Assistant) créer sa copie locale des identifiants
cp include/secrets.example.h include/secrets.h   # puis renseigner WiFi + MQTT

# Compiler
pio run

# Téléverser (carte branchée en USB)
pio run -t upload

# Ouvrir le moniteur série (115200 bauds)
pio device monitor
```

Sans `secrets.h`, le firmware compile en mode **CLI série uniquement**.

### Commandes série

| Commande | Action |
|---|---|
| `1u` … `4u` | Monter le volet 1 à 4 |
| `1d` … `4d` | Descendre le volet 1 à 4 |
| `1s` … `4s` | Bouton « My » : stop si en mouvement, position favorite à l'arrêt |
| `1p` … `4p` | Appairage (bouton « Prog ») — voir [docs/PAIRING.md](docs/PAIRING.md) |
| `0u` / `0d` / `0s` / `0p` | Télécommande **générale** : tous les volets à la fois |
| `check` | Vérifier la liaison SPI avec le CC1101 |
| `status` | État radio + adresses + rolling codes |
| `help` | Afficher l'aide |

## Fonctionnement

- Le protocole **Somfy RTS** est un protocole 433,42 MHz en OOK avec *rolling
  code* : chaque trame contient une adresse de télécommande (24 bits) et un
  compteur qui s'incrémente à chaque envoi.
- Le CC1101 est configuré en **mode série asynchrone** : la trame RTS est
  générée en bit-bang sur la broche GDO0 pendant que la radio émet.
- Les rolling codes sont **persistés en NVS** ; un reflashage du firmware ne
  les efface pas (un effacement complet de la flash, si).

## Structure du projet

```
├── include/
│   ├── config.h            # Broches, fréquence, canaux, topics MQTT
│   ├── CC1101.h            # Pilote CC1101 minimal (maison)
│   ├── HaMqtt.h            # Interface WiFi/MQTT/Home Assistant
│   └── secrets.example.h   # Modèle d'identifiants (copier vers secrets.h)
├── src/
│   ├── main.cpp            # CLI série + orchestration
│   ├── CC1101.cpp
│   └── HaMqtt.cpp          # WiFi, MQTT, découverte HA, LWT
├── docs/
│   ├── HARDWARE.md         # Câblage E07-M1101D <-> ESP32-S3
│   ├── PAIRING.md          # Appairage des volets et de la générale
│   ├── HOME_ASSISTANT.md   # Intégration Home Assistant (MQTT)
│   ├── RASPBERRY.md        # Installation du Pi (HA + Mosquitto en Docker)
│   └── ROADMAP.md          # Feuille de route
└── platformio.ini
```

## Choix techniques

- **Pilote CC1101 maison** ([src/CC1101.cpp](src/CC1101.cpp)) plutôt qu'une
  librairie générique : Somfy RTS n'a besoin que d'une configuration OOK fixe
  en mode série asynchrone. ~150 lignes, registres documentés du datasheet,
  aucune dépendance.
- **[Somfy_Remote_Lib](https://github.com/Legion2/Somfy_Remote_Lib)** (Legion2)
  pour le protocole RTS et le stockage NVS des rolling codes : librairie de
  référence, native ESP32.

## Avertissements

- N'utilisez ce projet que sur **vos propres équipements**.
- Après appairage, ne changez pas les adresses dans `config.h` et n'effacez
  pas complètement la flash (`pio run -t erase`), sinon il faudra ré-appairer.

## Licence

[MIT](LICENSE).
