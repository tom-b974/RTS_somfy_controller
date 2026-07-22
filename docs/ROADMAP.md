# Feuille de route

## Phase 1 — Test de la chaîne radio ✅ (en cours)

- [x] Pilote CC1101 minimal (OOK 433,42 MHz, mode série asynchrone)
- [x] Protocole Somfy RTS (vendorisé et adapté au nRF52840)
- [x] Rolling codes persistants en flash interne
- [x] CLI série : monter / descendre / stop / appairage pour 4 volets
- [ ] Validation sur les 4 volets réels (appairage + commandes)

## Phase 2 — Intégration Home Assistant

Home Assistant tournera sur un **Raspberry Pi**. Le Nano 33 BLE Sense Rev2
n'a **pas de WiFi** (uniquement du BLE) : la liaison avec le Pi devra passer
par l'une de ces options —

1. **USB série (recommandé)** : le Nano reste branché en USB sur le Raspberry
   Pi ; un petit service Python sur le Pi traduit MQTT ↔ commandes série.
   - Découverte MQTT Home Assistant (`homeassistant/cover/...`) pour exposer
     4 entités `cover` automatiquement.
   - Simple, fiable, pas de radio supplémentaire.
2. **BLE** : le Nano expose un service GATT, HA le pilote en Bluetooth.
   Plus complexe et moins robuste (portée, reconnexions) — non prioritaire.

Travaux prévus :

- [ ] Protocole série structuré (commandes/acquittements, ex. JSON par ligne)
- [ ] Service Python `somfy-bridge` sur le Pi (MQTT ↔ série, systemd)
- [ ] Découverte MQTT HA (4 entités cover : open/close/stop)
- [ ] Position estimée par temps de course (optionnel — RTS est unidirectionnel,
      le moteur ne renvoie jamais son état)

## Phase 3 — Confort (idées)

- [ ] Commandes groupées (« tous les volets »)
- [ ] Bouton physique / retour LED sur le montage
- [ ] CI : vérification de format (clang-format) en plus de la compilation
