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

String channelsExport() {
  String out = F("# RTS Somfy Controller - sauvegarde des canaux\n");
  out += F("# id|adresse|nom (une ligne par canal)\n");
  char addr[12];
  for (size_t i = 0; i < count; i++) {
    snprintf(addr, sizeof(addr), "0x%06lX",
             static_cast<unsigned long>(channels[i].address));
    out += channels[i].id + "|" + addr + "|" + channels[i].name + "\n";
  }
  return out;
}

bool channelsImport(const String &text) {
  Channel parsed[MAX_CHANNELS];
  size_t n = 0;
  int start = 0;
  const int len = static_cast<int>(text.length());
  while (start < len && n < MAX_CHANNELS) {
    const int nl = text.indexOf('\n', start);
    String line = (nl < 0) ? text.substring(start) : text.substring(start, nl);
    start = (nl < 0) ? len : nl + 1;
    line.trim();
    if (line.length() == 0 || line[0] == '#') {
      continue;  // ligne vide ou commentaire
    }
    const int p1 = line.indexOf('|');
    const int p2 = (p1 >= 0) ? line.indexOf('|', p1 + 1) : -1;
    if (p1 < 0 || p2 < 0) {
      continue;  // format invalide
    }
    String id = line.substring(0, p1);
    String addrStr = line.substring(p1 + 1, p2);
    String name = line.substring(p2 + 1);
    id.trim();
    addrStr.trim();
    name.trim();
    const uint32_t address = strtoul(addrStr.c_str(), nullptr, 0);
    if (id.length() == 0 || name.length() == 0 || address == 0) {
      continue;
    }
    parsed[n].id = id;
    parsed[n].name = name;
    parsed[n].address = address;
    n++;
  }
  if (n == 0) {
    return false;  // rien de valide : on ne touche pas la liste existante
  }
  count = n;
  for (size_t i = 0; i < count; i++) {
    channels[i] = parsed[i];
  }
  assignCliKeys();
  persist();
  Serial.print(F("[Canaux] Import : "));
  Serial.print(count);
  Serial.println(F(" canaux restaures."));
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
