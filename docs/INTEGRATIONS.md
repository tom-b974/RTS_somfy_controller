# Utiliser sans Home Assistant

Home Assistant n'est **pas obligatoire** : le contrôleur offre quatre modes
de pilotage indépendants, du plus simple au plus intégré.

| Mode | Prérequis | Pour qui |
|---|---|---|
| [CLI série](#1-cli-série) | Un câble USB | Tests, appairage, dépannage |
| [Interface web](#2-interface-web-embarquée) | WiFi (portail captif) | Contrôle au doigt depuis un navigateur, zéro hub |
| [API HTTP](#3-api-http) | WiFi (portail captif) | Scripts, Node-RED, Jeedom, cron… |
| [MQTT générique](#4-mqtt-générique) | WiFi + un broker | Domoticz, OpenHAB, ioBroker… |

Le WiFi se configure **sans recompiler** : au premier démarrage (ou via la
commande série `config`), l'ESP32 crée le réseau `RTS-Somfy-Config` —
s'y connecter ouvre la page de configuration (WiFi + broker MQTT).

## 1. CLI série

Toujours disponible, même sans WiFi configuré : moniteur série 115200
bauds, commandes `1u`/`1d`/`1s`/`1p` (volets 1-4), `0…` (générale),
`check`, `status`, `config`, `netreset`, `help`. Voir
[PAIRING.md](PAIRING.md).

## 2. Interface web embarquée

Une fois le WiFi configuré (portail captif), l'ESP32 sert une page de
contrôle sur le port 80 : ouvrez **`http://<IP-de-l'ESP32>/`** (l'IP
s'affiche au boot : `[Web] Interface disponible sur http://...`).

Boutons ▲ ■ ▼ + « prog » (appairage) pour chaque volet et pour la
générale — depuis n'importe quel navigateur du réseau local (téléphone
compris ; ajoutez la page à l'écran d'accueil pour un accès en 1 clic).
La page **`/config`** (lien ⚙ en bas) permet de modifier le broker MQTT
et de changer de WiFi sans passer par le câble USB.

MQTT n'est pas nécessaire : laissez le champ « Broker MQTT » vide pour le
désactiver complètement.

> ⚠️ L'interface n'a **pas d'authentification** : réseau local uniquement,
> ne jamais l'exposer sur Internet (pas de redirection de port).

## 3. API HTTP

Les mêmes actions, pilotables par n'importe quel client HTTP :

| Requête | Effet |
|---|---|
| `POST /api/cmd?ch=volet1&a=up` | Monter le volet 1 |
| `POST /api/cmd?ch=volet3&a=down` | Descendre le volet 3 |
| `POST /api/cmd?ch=general&a=stop` | Stop / position favorite (tous) |
| `POST /api/cmd?ch=volet2&a=prog` | Appairage du volet 2 |
| `GET /api/status` | État radio + canaux (JSON) |

Canaux : les `id` de la table `CHANNELS` de `include/config.h`
(par défaut `volet1` … `volet4` et `general` ; liste visible sur
`/api/status`). Actions : `up`, `down`, `stop` (ou `my`), `prog`.

```sh
curl -X POST "http://192.168.1.42/api/cmd?ch=general&a=down"
curl http://192.168.1.42/api/status
```

Exemples d'usage : nœud *http request* dans Node-RED, scénario Jeedom
(requête HTTP), script cron sur un NAS, raccourci iOS/Android…

## 4. MQTT générique

Les topics fonctionnent avec **n'importe quel broker** (Mosquitto seul,
Domoticz, OpenHAB, ioBroker…) — la découverte Home Assistant n'est qu'une
couche optionnelle par-dessus :

| Topic | Sens | Payload |
|---|---|---|
| `somfy_rts/volet1/set` … `volet4/set`, `general/set` | → ESP32 | `OPEN`, `CLOSE`, `STOP`, `MY`, `PROG` |
| `somfy_rts/availability` | ESP32 → | `online` / `offline` (retenu, LWT) |

```sh
mosquitto_pub -h 192.168.1.10 -u somfy -P '...' -t somfy_rts/volet1/set -m OPEN
```

Si vous n'utilisez pas Home Assistant, mettez `HA_DISCOVERY_ENABLED = false`
dans `include/config.h` : l'ESP32 arrête de publier les messages de
découverte `homeassistant/...` (tout le reste est identique).

## Et sans réseau du tout ?

Tant que rien n'est configuré dans le portail, le contrôleur fonctionne en
CLI série seule (le portail se referme au bout de 5 minutes et la radio
n'est jamais bloquée) — utile pour une première validation radio avant de
configurer le réseau.
