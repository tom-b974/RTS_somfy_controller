# Feuille de route

## Phase 1 — Test de la chaîne radio ✅

- [x] Pilote CC1101 minimal (OOK 433,42 MHz, mode série asynchrone)
- [x] Protocole Somfy RTS (Somfy_Remote_Lib) + rolling codes en NVS
- [x] CLI série : monter / descendre / stop / appairage pour 4 volets
- [x] Télécommande générale virtuelle (canal 0, tous les volets)
- [x] Chaîne validée sur volet réel (volet 1 appairé et piloté, 22/07/2026)
- [ ] Appairage des volets 2-4 + de la générale sur les 4 moteurs

## Phase 2 — Intégration Home Assistant (MQTT en WiFi) 🚧

Home Assistant tourne sur un **Raspberry Pi**. L'ESP32-S3 se connecte
**directement en MQTT** au broker du Pi — voir
[HOME_ASSISTANT.md](HOME_ASSISTANT.md).

- [x] Connexion WiFi par **portail captif** (aucun identifiant dans le
      code ; WiFi et broker MQTT configurables depuis le téléphone,
      réouverture auto si le réseau disparaît)
- [x] Client MQTT vers le broker Mosquitto (reconnexion auto, non bloquant)
- [x] **Découverte MQTT Home Assistant** : 5 entités `cover` (4 volets +
      générale) regroupées dans un appareil
- [x] Disponibilité (LWT online/offline)
- [ ] Validation de bout en bout avec Home Assistant sur le Raspberry Pi
- [ ] Position estimée par temps de course (optionnel — RTS est
      unidirectionnel, le moteur ne renvoie jamais son état)

## Phase 3 — Confort

- [x] Commandes groupées (télécommande générale, canal 0)
- [x] Canaux gérés depuis l'interface web (ajout/renommage/suppression,
      persistés en NVS, adresses auto-générées, entités HA synchronisées —
      config.h ne fournit que les canaux du premier démarrage)
- [x] Interface web bilingue FR/EN (choix persisté, notice intégrée)
- [x] Interface web embarquée + API HTTP (contrôle sans Home Assistant,
      voir [INTEGRATIONS.md](INTEGRATIONS.md))
- [x] MQTT générique (découverte HA désactivable, MQTT désactivable)
- [ ] OTA (mise à jour du firmware par WiFi)
- [ ] CI : vérification de format (clang-format) en plus de la compilation
