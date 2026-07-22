# Somfy_Remote_Lib (vendorisée)

Copie partielle de [Legion2/Somfy_Remote_Lib](https://github.com/Legion2/Somfy_Remote_Lib)
v0.4.1 (licence Apache-2.0, voir [LICENSE](LICENSE)), intégrée directement au
projet car la version publiée ne compile pas et ne fonctionne pas sur le cœur
Arduino mbed du Nano 33 BLE (nRF52840).

## Modifications par rapport à l'original

- Fichiers `EEPROMRollingCodeStorage.*` et `NVSRollingCodeStorage.*` **non
  repris** : `EEPROM.h` et le NVS ESP32 n'existent pas sur nRF52840. Ils sont
  remplacés par `FlashRollingCodeStorage` (dans `src/` du projet), basé sur le
  TDBStore mbed.
- `SomfyRemote.cpp` : `sendHigh()`/`sendLow()` réécrits **sans gardes de
  plateforme**. L'original ne générait aucun signal hors
  ESP32/ESP8266/AVR (les fonctions étaient vides sur les autres cibles).
