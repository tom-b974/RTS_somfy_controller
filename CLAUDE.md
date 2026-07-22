# RTS Somfy Controller

Contrôle de 4 volets Somfy RTS (433,42 MHz) avec un Arduino Nano 33 BLE Sense
Rev2 (nRF52840) et un module E07-M1101D (CC1101). Phase actuelle : test RF via
CLI série. Phase suivante : intégration Home Assistant (voir docs/ROADMAP.md).

## Commandes

```sh
pio run              # compiler
pio run -t upload    # téléverser
pio device monitor   # moniteur série (115200 bauds)
```

Sous Windows, si `pio` n'est pas dans le PATH :
`%USERPROFILE%\.platformio\penv\Scripts\platformio.exe`.

## Architecture

- `src/main.cpp` — CLI série (`1u`/`2d`/`3s`/`4p`, `check`, `help`) et
  orchestration.
- `src/CC1101.cpp` + `include/CC1101.h` — pilote CC1101 minimal **écrit pour ce
  projet** : OOK 433,42 MHz, mode série asynchrone (la trame RTS est bit-bangée
  sur GDO0 pendant que la radio est en TX).
- `src/FlashRollingCodeStorage.cpp` — persistance des rolling codes dans la
  flash interne via mbed TDBStore (le nRF52840 n'a ni EEPROM ni NVS).
- `lib/Somfy_Remote_Lib/` — protocole RTS **vendorisé** (Apache-2.0) et modifié,
  voir son README.
- `include/config.h` — toute la configuration (broches, fréquence, adresses des
  télécommandes, zone flash).

## Contraintes importantes

- **Cœur Arduino mbed** (pas ESP32/AVR) : pas de `EEPROM.h`, pas de NVS, pas de
  `Serial.printf`. Ne pas ajouter `SmartRC-CC1101-Driver-Lib` ni
  `Somfy_Remote_Lib` en `lib_deps` : incompatibles avec cette cible (c'est la
  raison du vendoring et du pilote maison).
- Les adresses de télécommande (`REMOTE_ADDRESSES`) et la zone flash
  (`FLASH_KV_ADDRESS`) ne doivent **pas changer** après appairage des volets,
  sous peine de devoir ré-appairer.
- Documentation utilisateur en **français**, dans `docs/`.
