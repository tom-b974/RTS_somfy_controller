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
  gestion des canaux, broker MQTT, portail WiFi, langue. Bilingue FR/EN
  (struct `UiText`, choix persisté en NVS namespace `ui`) avec notice
  d'utilisation intégrée — ne jamais référencer les fichiers du dépôt
  dans l'UI (l'utilisateur final n'a que l'appareil). S'arrête quand le
  WiFi tombe (le portail WiFiManager utilise aussi le port 80).
- `src/CC1101.cpp` + `include/CC1101.h` — pilote CC1101 minimal **écrit pour
  ce projet** : OOK 433,42 MHz, mode série asynchrone (la trame RTS est
  bit-bangée sur GDO0 pendant que la radio est en TX). Ne pas remplacer par
  SmartRC-CC1101-Driver-Lib sans raison.
- `Somfy_Remote_Lib` (lib_deps) — protocole RTS + `NVSRollingCodeStorage`
  (rolling codes persistés en NVS).
- `src/Channels.cpp` + `include/Channels.h` — liste des canaux en NVS
  (namespace `chancfg`), gérée depuis la page web `/config` (ajout,
  renommage, suppression). Adresses auto-générées (MAC + slot jamais
  réutilisé). Callback `channelsSetOnChange` → main reconstruit les
  SomfyRemote et rafraîchit la découverte HA.
- `include/config.h` — broches, fréquence, MQTT, et `DEFAULT_CHANNELS`
  (canaux d'usine importés au tout premier démarrage uniquement).
- `hardware/` — CAO du boîtier (Fusion 360) : committer source `.f3d` +
  export `.step`, STL regénérés dans `hardware/print/` (voir son README).

## Contraintes importantes

- Les `address`/`id` des canaux sont figés à la création (gérés par
  Channels.cpp) ; ne jamais les modifier après appairage sous peine de
  ré-appairage. Un effacement complet de la flash (`pio run -t erase`)
  perd canaux ET rolling codes. `DEFAULT_CHANNELS` ne sert qu'au premier
  boot : le modifier ensuite est sans effet (la NVS fait foi).
- Le moniteur série passe par le port USB « UART » de la carte ; pour le port
  USB natif, activer les build_flags CDC commentés dans `platformio.ini`.
- Documentation utilisateur en **français**, dans `docs/`.
