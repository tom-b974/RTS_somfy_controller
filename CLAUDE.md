# RTS Somfy Controller

Contrôle de 4 volets Somfy RTS (433,42 MHz) avec un ESP32-S3-WROOM et un
module E07-M1101D (CC1101). Phase actuelle : test RF via CLI série. Phase
suivante : intégration Home Assistant en MQTT/WiFi (voir docs/ROADMAP.md).

## Commandes

```sh
pio run              # compiler
pio run -t upload    # téléverser
pio device monitor   # moniteur série (115200 bauds)
```

Sous Windows, si `pio` n'est pas dans le PATH :
`%USERPROFILE%\.platformio\penv\Scripts\platformio.exe`.

## Architecture

- `src/main.cpp` — CLI série (`1u`/`2d`/`3s`/`4p`, canal `0` = télécommande
  générale, `check`, `status`, `help`) et orchestration.
- `src/HaMqtt.cpp` + `include/HaMqtt.h` — réseau : WiFi par **portail
  captif** WiFiManager (AP `RTS-Somfy-Config`, non bloquant, réouverture
  auto après 2 min sans WiFi), MQTT + découverte Home Assistant (5 covers,
  LWT). Config WiFi+MQTT persistée en NVS (namespace `netcfg`, distinct
  des rolling codes `somfy`) — aucun identifiant dans le code, pas de
  secrets.h. Commandes série `config`/`netreset`. MQTT désactivable
  (broker vide), découverte HA désactivable (`HA_DISCOVERY_ENABLED`).
- `src/WebUi.cpp` + `include/WebUi.h` — interface web embarquée + API HTTP
  (port 80, sans authentification : LAN uniquement). Page `/config` :
  modification du broker MQTT et réouverture du portail WiFi sans série.
  S'arrête quand le WiFi tombe (le portail WiFiManager utilise aussi le
  port 80).
- `src/CC1101.cpp` + `include/CC1101.h` — pilote CC1101 minimal **écrit pour
  ce projet** : OOK 433,42 MHz, mode série asynchrone (la trame RTS est
  bit-bangée sur GDO0 pendant que la radio est en TX). Ne pas remplacer par
  SmartRC-CC1101-Driver-Lib sans raison.
- `Somfy_Remote_Lib` (lib_deps) — protocole RTS + `NVSRollingCodeStorage`
  (rolling codes persistés en NVS).
- `include/config.h` — toute la configuration : broches, fréquence, et la
  table `CHANNELS` (une ligne par télécommande virtuelle : adresse, id
  NVS/MQTT, nom, touche CLI — nombre de volets/générales librement
  modifiable, toutes les interfaces s'y adaptent).
- `hardware/` — CAO du boîtier (Fusion 360) : committer source `.f3d` +
  export `.step`, STL regénérés dans `hardware/print/` (voir son README).

## Contraintes importantes

- Dans la table `CHANNELS`, les champs `address` et `id` (clé NVS du
  rolling code **et** suffixe du topic MQTT) ne doivent **pas changer**
  après appairage des volets, sous peine de devoir ré-appairer. Même chose
  pour un effacement complet de la flash (`pio run -t erase`).
- Le moniteur série passe par le port USB « UART » de la carte ; pour le port
  USB natif, activer les build_flags CDC commentés dans `platformio.ini`.
- Documentation utilisateur en **français**, dans `docs/`.
