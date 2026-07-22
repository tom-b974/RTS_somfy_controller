# Feuille de route

## Phase 1 — Test de la chaîne radio ✅ (en cours)

- [x] Pilote CC1101 minimal (OOK 433,42 MHz, mode série asynchrone)
- [x] Protocole Somfy RTS (Somfy_Remote_Lib) + rolling codes en NVS
- [x] CLI série : monter / descendre / stop / appairage pour 4 volets
- [ ] Validation sur les 4 volets réels (appairage + commandes)

## Phase 2 — Intégration Home Assistant (MQTT en WiFi)

Home Assistant tournera sur un **Raspberry Pi**. L'ESP32-S3 a le WiFi
intégré : il se connectera **directement en MQTT** au broker du Pi, sans
passerelle intermédiaire.

- [ ] Connexion WiFi (identifiants dans un fichier `secrets` non versionné)
- [ ] Client MQTT vers le broker Mosquitto du Raspberry Pi
- [ ] **Découverte MQTT Home Assistant** (`homeassistant/cover/...`) : les
      4 volets apparaissent automatiquement comme entités `cover`
      (open / close / stop)
- [ ] Disponibilité (LWT) et reconnexion automatique
- [ ] Position estimée par temps de course (optionnel — RTS est
      unidirectionnel, le moteur ne renvoie jamais son état)

## Phase 3 — Confort (idées)

- [ ] Commandes groupées (« tous les volets »)
- [ ] OTA (mise à jour du firmware par WiFi)
- [ ] Interface web embarquée de secours
- [ ] CI : vérification de format (clang-format) en plus de la compilation
