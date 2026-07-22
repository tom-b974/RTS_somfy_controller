# RTS Somfy Controller

Contrôle de **4 volets roulants Somfy RTS** (433,42 MHz) avec un **Arduino Nano
33 BLE Sense Rev2** (nRF52840) et un module radio **EBYTE E07-M1101D** (CC1101).

Le firmware émule jusqu'à 4 télécommandes Somfy indépendantes (une par volet),
avec gestion des *rolling codes* stockés dans la flash interne. La phase
actuelle est le **test de la chaîne radio** via des commandes tapées dans le
moniteur série ; l'intégration à Home Assistant (sur Raspberry Pi) viendra
ensuite — voir [docs/ROADMAP.md](docs/ROADMAP.md).

## Matériel

| Composant | Rôle |
|---|---|
| Arduino Nano 33 BLE Sense Rev2 (nRF52840) | Microcontrôleur |
| EBYTE E07-M1101D (CC1101) + antenne 433 MHz | Émetteur radio |
| Fils Dupont / breadboard | Câblage |

Câblage détaillé : [docs/HARDWARE.md](docs/HARDWARE.md).

## Démarrage rapide

Prérequis : [VSCode](https://code.visualstudio.com/) avec l'extension
[PlatformIO](https://platformio.org/) (ou PlatformIO Core en CLI).

```sh
# Compiler
pio run

# Téléverser (carte branchée en USB)
pio run -t upload

# Ouvrir le moniteur série (115200 bauds)
pio device monitor
```

### Commandes série

| Commande | Action |
|---|---|
| `1u` … `4u` | Monter le volet 1 à 4 |
| `1d` … `4d` | Descendre le volet 1 à 4 |
| `1s` … `4s` | Stop / position favorite (bouton « My ») |
| `1p` … `4p` | Appairage (bouton « Prog ») — voir [docs/PAIRING.md](docs/PAIRING.md) |
| `check` | Vérifier la liaison SPI avec le CC1101 |
| `help` | Afficher l'aide |

## Fonctionnement

- Le protocole **Somfy RTS** est un protocole 433,42 MHz en OOK avec *rolling
  code* : chaque trame contient une adresse de télécommande (24 bits) et un
  compteur qui s'incrémente à chaque envoi.
- Le CC1101 est configuré en **mode série asynchrone** : la trame RTS est
  générée en bit-bang sur la broche GDO0 pendant que la radio émet.
- Les rolling codes sont **persistés dans la flash interne** du nRF52840
  (zone dédiée, voir `include/config.h`), car cette puce n'a pas d'EEPROM.

## Structure du projet

```
├── include/
│   ├── config.h                  # Broches, fréquence, adresses des volets
│   ├── CC1101.h                  # Pilote CC1101 minimal (maison)
│   └── FlashRollingCodeStorage.h # Rolling codes en flash interne (mbed TDBStore)
├── src/
│   ├── main.cpp                  # CLI série + orchestration
│   ├── CC1101.cpp
│   └── FlashRollingCodeStorage.cpp
├── lib/
│   └── Somfy_Remote_Lib/         # Protocole RTS vendorisé (Apache-2.0, voir son README)
├── docs/
│   ├── HARDWARE.md               # Câblage E07-M1101D <-> Nano 33 BLE
│   ├── PAIRING.md                # Procédure d'appairage des volets
│   └── ROADMAP.md                # Étapes suivantes (Home Assistant…)
└── platformio.ini
```

## Pourquoi aucune dépendance externe ?

Les librairies Arduino habituelles pour ce montage ne fonctionnent pas sur le
cœur Arduino mbed du Nano 33 BLE :

- `SmartRC-CC1101-Driver-Lib` ne déclare que les plateformes AVR/ESP → remplacée
  par un pilote minimal écrit pour ce projet ([src/CC1101.cpp](src/CC1101.cpp)) ;
- `Somfy_Remote_Lib` n'émettait aucun signal hors ESP/AVR et dépend d'EEPROM.h →
  vendorisée et corrigée dans [lib/Somfy_Remote_Lib/](lib/Somfy_Remote_Lib/).

## Avertissements

- N'utilisez ce projet que sur **vos propres équipements**.
- Après appairage, ne réinitialisez pas la zone flash des rolling codes et ne
  changez pas les adresses dans `config.h`, sinon il faudra ré-appairer.

## Licence

Code du projet sous licence [MIT](LICENSE). Le sous-répertoire
`lib/Somfy_Remote_Lib/` est un extrait de
[Legion2/Somfy_Remote_Lib](https://github.com/Legion2/Somfy_Remote_Lib) sous
licence Apache-2.0.
