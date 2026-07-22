#pragma once

#include <TDBStore.h>

#include <RollingCodeStorage.h>

/**
 * Stockage persistant des rolling codes Somfy dans la flash interne
 * du nRF52840, via un TDBStore mbed partagé (le Nano 33 BLE n'a ni
 * EEPROM ni NVS). Implémente l'interface RollingCodeStorage de
 * Somfy_Remote_Lib.
 */
class FlashRollingCodeStorage : public RollingCodeStorage {
 public:
  FlashRollingCodeStorage(mbed::TDBStore *store, const char *key)
      : store(store), key(key) {}

  uint16_t nextCode() override;

 private:
  mbed::TDBStore *store;
  const char *key;
};
