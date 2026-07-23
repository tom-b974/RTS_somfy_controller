#include "Channels.h"

#include <Preferences.h>

#include "config.h"

namespace {

constexpr const char *CHANCFG_NAMESPACE = "chancfg";

// Touches CLI attribuées par position dans la liste
constexpr char CLI_KEYS[] = "1234567890abcdefghij";

Channel channels[MAX_CHANNELS];
size_t count = 0;
void (*onChangeCallback)() = nullptr;

void assignCliKeys() {
  for (size_t i = 0; i < count; i++) {
    channels[i].cliKey = (i < sizeof(CLI_KEYS) - 1) ? CLI_KEYS[i] : '?';
  }
}

void persist() {
  Preferences prefs;
  prefs.begin(CHANCFG_NAMESPACE, /*readOnly=*/false);
  prefs.putUChar("count", static_cast<uint8_t>(count));
  char key[8];
  for (size_t i = 0; i < count; i++) {
    snprintf(key, sizeof(key), "a%u", static_cast<unsigned>(i));
    prefs.putUInt(key, channels[i].address);
    snprintf(key, sizeof(key), "i%u", static_cast<unsigned>(i));
    prefs.putString(key, channels[i].id);
    snprintf(key, sizeof(key), "n%u", static_cast<unsigned>(i));
    prefs.putString(key, channels[i].name);
  }
  prefs.end();
}

void notifyChange() {
  if (onChangeCallback != nullptr) {
    onChangeCallback();
  }
}

bool addressInUse(uint32_t address) {
  for (size_t i = 0; i < count; i++) {
    if (channels[i].address == address) {
      return true;
    }
  }
  return false;
}

bool idInUse(const String &id) {
  return channelIndexById(id) >= 0;
}

// Adresse 24 bits unique : préfixe dérivé de la MAC de l'ESP32
// (12 bits, unique par appareil) + numéro de slot jamais réutilisé.
// Évite toute collision entre les canaux d'un même appareil et rend
// improbable une collision entre deux appareils ou avec une vraie
// télécommande Somfy.
void nextAddressAndId(uint32_t &address, String &id) {
  Preferences prefs;
  prefs.begin(CHANCFG_NAMESPACE, /*readOnly=*/false);
  uint8_t slot = prefs.getUChar("nextslot", 0);
  const uint32_t mac12 =
      static_cast<uint32_t>(ESP.getEfuseMac() & 0x0FFF);
  do {
    address = 0x100000 | (mac12 << 8) | slot;
    id = String("c") + String(slot);
    slot++;
  } while ((addressInUse(address) || idInUse(id)) && slot != 0);
  prefs.putUChar("nextslot", slot);
  prefs.end();
}

void seedFromDefaults() {
  count = DEFAULT_CHANNEL_COUNT < MAX_CHANNELS ? DEFAULT_CHANNEL_COUNT
                                               : MAX_CHANNELS;
  for (size_t i = 0; i < count; i++) {
    channels[i].address = DEFAULT_CHANNELS[i].address;
    channels[i].id = DEFAULT_CHANNELS[i].id;
    channels[i].name = DEFAULT_CHANNELS[i].name;
  }
  persist();
  Serial.print(F("[Canaux] Premier demarrage : "));
  Serial.print(count);
  Serial.println(F(" canaux d'usine importes (config.h)."));
}

}  // namespace

void channelsSetup() {
  Preferences prefs;
  prefs.begin(CHANCFG_NAMESPACE, /*readOnly=*/false);
  const bool initialized = prefs.isKey("count");
  if (initialized) {
    count = prefs.getUChar("count", 0);
    if (count > MAX_CHANNELS) {
      count = MAX_CHANNELS;
    }
    char key[8];
    for (size_t i = 0; i < count; i++) {
      snprintf(key, sizeof(key), "a%u", static_cast<unsigned>(i));
      channels[i].address = prefs.getUInt(key, 0);
      snprintf(key, sizeof(key), "i%u", static_cast<unsigned>(i));
      channels[i].id = prefs.getString(key, "");
      snprintf(key, sizeof(key), "n%u", static_cast<unsigned>(i));
      channels[i].name = prefs.getString(key, "");
    }
  }
  prefs.end();
  if (!initialized) {
    seedFromDefaults();
  }
  assignCliKeys();
}

void channelsSetOnChange(void (*callback)()) {
  onChangeCallback = callback;
}

size_t channelCount() {
  return count;
}

const Channel &channelAt(size_t index) {
  return channels[index];
}

int channelIndexById(const String &id) {
  for (size_t i = 0; i < count; i++) {
    if (channels[i].id == id) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

int channelIndexByKey(char key) {
  for (size_t i = 0; i < count; i++) {
    if (channels[i].cliKey == key) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

bool channelAdd(const String &name) {
  if (count >= MAX_CHANNELS || name.length() == 0) {
    return false;
  }
  Channel &channel = channels[count];
  nextAddressAndId(channel.address, channel.id);
  channel.name = name;
  count++;
  assignCliKeys();
  persist();
  Serial.print(F("[Canaux] Ajout de \""));
  Serial.print(name);
  Serial.print(F("\" (id "));
  Serial.print(channel.id);
  Serial.print(F(", telecommande 0x"));
  Serial.print(channel.address, HEX);
  Serial.println(F(")."));
  notifyChange();
  return true;
}

bool channelRename(size_t index, const String &name) {
  if (index >= count || name.length() == 0) {
    return false;
  }
  channels[index].name = name;
  persist();
  notifyChange();
  return true;
}

bool channelRemove(size_t index) {
  if (index >= count) {
    return false;
  }
  Serial.print(F("[Canaux] Suppression de \""));
  Serial.print(channels[index].name);
  Serial.println(F("\" (le volet devra etre re-appaire si recree)."));

  // Efface le rolling code du canal supprimé
  Preferences prefs;
  prefs.begin(NVS_NAMESPACE, /*readOnly=*/false);
  prefs.remove(channels[index].id.c_str());
  prefs.end();

  for (size_t i = index; i + 1 < count; i++) {
    channels[i] = channels[i + 1];
  }
  count--;
  assignCliKeys();
  persist();
  notifyChange();
  return true;
}
