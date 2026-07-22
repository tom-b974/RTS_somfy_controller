# Intégration Home Assistant (MQTT)

L'ESP32 se connecte en WiFi au broker MQTT de Home Assistant et publie sa
configuration en **découverte MQTT** : les volets apparaissent automatiquement,
sans rien écrire dans `configuration.yaml`.

## Prérequis (côté Raspberry Pi)

Installation complète du Pi (Raspberry Pi OS + Docker, Home Assistant et
Mosquitto en conteneurs, utilisateur MQTT) : voir **[RASPBERRY.md](RASPBERRY.md)**.

En résumé, il faut :

1. Home Assistant opérationnel ;
2. un broker **Mosquitto** qui écoute sur le port 1883 ;
3. l'intégration **MQTT** de HA configurée vers ce broker ;
4. un utilisateur MQTT pour l'ESP32 (ex. `somfy`).

> Si vous utilisez plutôt Home Assistant OS (Pi dédié, sans SSH complet) :
> add-on « Mosquitto broker » + un utilisateur HA dédié font la même chose.

## Configuration du firmware

1. Copiez `include/secrets.example.h` vers `include/secrets.h` (ce fichier
   est ignoré par git, vos identifiants restent locaux).
2. Renseignez le WiFi (`WIFI_SSID`, `WIFI_PASSWORD`) et le broker
   (`MQTT_HOST` = IP du Raspberry Pi, `MQTT_USER`/`MQTT_PASSWORD`).
3. Compilez et téléversez.
4. Vérifiez dans le moniteur série :

   ```text
   [WiFi] Connexion a MonReseau...
   [WiFi] Connecte, IP 192.168.1.42
   [MQTT] Connexion au broker 192.168.1.10:1883...
   [MQTT] Decouverte Home Assistant publiee (5 covers).
   [MQTT] Connecte, en attente de commandes.
   ```

   La commande `status` affiche aussi l'état WiFi/MQTT à tout moment.

## Ce qui apparaît dans Home Assistant

Un appareil **« Somfy RTS Controller »** (Paramètres → Appareils et services →
MQTT) avec 5 entités `cover` : **Volet 1** à **Volet 4** et **Volets
(general)** (la télécommande générale). Boutons monter / stop / descendre.

> **Pas de position réelle** : Somfy RTS est unidirectionnel, le moteur ne
> renvoie jamais son état. Les covers sont en mode « optimiste » : HA suppose
> que la commande a réussi. La disponibilité (online/offline) de l'ESP32 est
> en revanche fiable (LWT MQTT).

## Topics MQTT

| Topic | Sens | Contenu |
|---|---|---|
| `somfy_rts/volet1/set` … `volet4/set` | HA → ESP32 | `OPEN`, `CLOSE`, `STOP` (aussi `MY`, `PROG`) |
| `somfy_rts/general/set` | HA → ESP32 | idem, pour tous les volets |
| `somfy_rts/availability` | ESP32 → HA | `online` / `offline` (retenu, LWT) |
| `homeassistant/cover/somfy_rts/<canal>/config` | ESP32 → HA | Découverte (retenu) |

Le payload `PROG` permet même d'appairer depuis HA (Outils de développement →
MQTT) ou en ligne de commande, sans toucher au câble USB :

```sh
mosquitto_pub -h 192.168.1.10 -u somfy -P '...' -t somfy_rts/volet1/set -m OPEN
```

## Dépannage

| Symptôme | Piste |
|---|---|
| `[MQTT] Echec (rc=-2)` | Broker injoignable : IP/port, ESP32 et Pi sur le même réseau ? |
| `[MQTT] Echec (rc=4)` ou `(rc=5)` | Identifiants refusés / non autorisé : `MQTT_USER`/`MQTT_PASSWORD` |
| Rien dans HA | Intégration MQTT active ? Chercher « Somfy » dans Appareils et services → MQTT |
| `[WiFi] Desactive : include/secrets.h absent` | Créer `secrets.h` (étape 1 ci-dessus) et recompiler |
| Entités « indisponibles » dans HA | L'ESP32 est hors ligne : vérifier alimentation/WiFi (`status` en série) |
