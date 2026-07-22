#include "FlashRollingCodeStorage.h"

#include <mbed.h>

uint16_t FlashRollingCodeStorage::nextCode() {
  uint16_t code = 1;
  size_t actualSize = 0;
  const int result = store->get(key, &code, sizeof(code), &actualSize);
  if (result != MBED_SUCCESS || actualSize != sizeof(code)) {
    code = 1;  // clé absente : première utilisation de cette télécommande
  }
  const uint16_t next = code + 1;
  store->set(key, &next, sizeof(next), 0);
  return code;
}
