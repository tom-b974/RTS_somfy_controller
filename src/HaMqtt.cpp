#include "HaMqtt.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define HAS_SECRETS 1
#else
#define HAS_SECRETS 0
#warning \
    "include/secrets.h absent : WiFi et MQTT desactives. Copiez include/secrets.example.h vers include/secrets.h pour l'integration Home Assistant."
#endif

#if HAS_SECRETS

#include <PubSubClient.h>
#include <WiFi.h>

#include "config.h"

namespace {

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
ShutterCommandHandler commandHandler = nullptr;
unsigned long lastMqttAttempt = 0;
bool wifiWasConnected = false;
bool mqttWasConnected = false;

// MQTT est optionnel : MQTT_HOST vide dans secrets.h = pas de broker,
// le contrôle passe par l'interface web / API HTTP (docs/INTEGRATIONS.md).
bool mqttEnabled() {
  return MQTT_HOST[0] != '\0';
}

String availabilityTopic() {
  return String(MQTT_BASE_TOPIC) + "/availability";
}

String commandTopic(size_t channel) {
  return String(MQTT_BASE_TOPIC) + "/" + CHANNEL_IDS[channel] + "/set";
}

// Publie (retenu) la configuration de découverte Home Assistant :
// une entité `cover` par canal, toutes rattachées au même appareil.
// Sans state_topic, HA gère les covers en mode « optimiste » — normal,
// RTS est unidirectionnel, le moteur ne renvoie jamais sa position.
void publishDiscovery() {
  if (!HA_DISCOVERY_ENABLED) {
    Serial.println(F("[MQTT] Decouverte HA desactivee (HA_DISCOVERY_ENABLED"
                     " = false) : broker MQTT generique."));
    return;
  }
  for (size_t i = 0; i < REMOTE_COUNT; i++) {
    char topic[96];
    snprintf(topic, sizeof(topic), "%s/cover/%s/%s/config",
             HA_DISCOVERY_PREFIX, MQTT_BASE_TOPIC, CHANNEL_IDS[i]);

    char payload[512];
    snprintf(payload, sizeof(payload),
             "{\"name\":\"%s\","
             "\"uniq_id\":\"%s_%s\","
             "\"cmd_t\":\"%s\","
             "\"avty_t\":\"%s\","
             "\"dev_cla\":\"shutter\","
             "\"opt\":true,"
             "\"dev\":{\"ids\":[\"%s\"],\"name\":\"%s\","
             "\"mdl\":\"ESP32-S3 + CC1101 (E07-M1101D)\","
             "\"mf\":\"DIY\",\"sw\":\"%s\"}}",
             CHANNEL_NAMES[i], MQTT_BASE_TOPIC, CHANNEL_IDS[i],
             commandTopic(i).c_str(), availabilityTopic().c_str(),
             MQTT_BASE_TOPIC, DEVICE_NAME, FIRMWARE_VERSION);

    mqtt.publish(topic, payload, /*retained=*/true);
  }
  Serial.println(F("[MQTT] Decouverte Home Assistant publiee (5 covers)."));
}

void onMqttMessage(char *topic, byte *payload, unsigned int length) {
  char message[16] = {0};
  unsigned int n = length;
  if (n > sizeof(message) - 1) {
    n = sizeof(message) - 1;
  }
  for (unsigned int i = 0; i < n; i++) {
    message[i] = static_cast<char>(toupper(payload[i]));
  }

  for (size_t channel = 0; channel < REMOTE_COUNT; channel++) {
    if (commandTopic(channel) != topic) {
      continue;
    }

    Command command;
    if (strcmp(message, "OPEN") == 0) {
      command = Command::Up;
    } else if (strcmp(message, "CLOSE") == 0) {
      command = Command::Down;
    } else if (strcmp(message, "STOP") == 0 || strcmp(message, "MY") == 0) {
      command = Command::My;
    } else if (strcmp(message, "PROG") == 0) {
      command = Command::Prog;
    } else {
      Serial.print(F("[MQTT] Payload inconnu : "));
      Serial.println(message);
      return;
    }

    Serial.print(F("[MQTT] Commande "));
    Serial.print(message);
    Serial.print(F(" recue pour "));
    Serial.println(CHANNEL_IDS[channel]);
    if (commandHandler != nullptr) {
      commandHandler(channel, command);
    }
    return;
  }

  Serial.print(F("[MQTT] Topic inattendu : "));
  Serial.println(topic);
}

void tryMqttConnect() {
  Serial.print(F("[MQTT] Connexion au broker "));
  Serial.print(MQTT_HOST);
  Serial.print(F(":"));
  Serial.print(MQTT_PORT);
  Serial.println(F("..."));

  const char *user = (MQTT_USER[0] != '\0') ? MQTT_USER : nullptr;
  const char *pass = (MQTT_PASSWORD[0] != '\0') ? MQTT_PASSWORD : nullptr;

  // LWT : le broker publie "offline" si l'ESP32 disparait sans prevenir
  if (mqtt.connect(MQTT_CLIENT_ID, user, pass, availabilityTopic().c_str(),
                   /*willQos=*/0, /*willRetain=*/true, "offline")) {
    mqtt.publish(availabilityTopic().c_str(), "online", /*retained=*/true);
    const String subscription = String(MQTT_BASE_TOPIC) + "/+/set";
    mqtt.subscribe(subscription.c_str());
    publishDiscovery();
    Serial.println(F("[MQTT] Connecte, en attente de commandes."));
  } else {
    Serial.print(F("[MQTT] Echec (rc="));
    Serial.print(mqtt.state());
    Serial.println(F("), nouvel essai dans 10 s."));
  }
}

}  // namespace

void haMqttSetup(ShutterCommandHandler handler) {
  commandHandler = handler;

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print(F("[WiFi] Connexion a "));
  Serial.print(WIFI_SSID);
  Serial.println(F("..."));

  if (mqttEnabled()) {
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(onMqttMessage);
    mqtt.setBufferSize(768);   // payloads de decouverte > 256 o par defaut
    mqtt.setSocketTimeout(3);  // limite le blocage si broker injoignable
  } else {
    Serial.println(F("[MQTT] Desactive (MQTT_HOST vide) : controle via"
                     " l'interface web / API HTTP."));
  }
}

void haMqttLoop() {
  const bool wifiConnected = (WiFi.status() == WL_CONNECTED);
  if (wifiConnected && !wifiWasConnected) {
    Serial.print(F("[WiFi] Connecte, IP "));
    Serial.println(WiFi.localIP());
  } else if (!wifiConnected && wifiWasConnected) {
    Serial.println(F("[WiFi] Connexion perdue, reconnexion auto..."));
  }
  wifiWasConnected = wifiConnected;
  if (!wifiConnected || !mqttEnabled()) {
    return;
  }

  if (!mqtt.connected()) {
    if (mqttWasConnected) {
      Serial.println(F("[MQTT] Connexion perdue."));
      mqttWasConnected = false;
    }
    if (millis() - lastMqttAttempt >= 10000) {
      lastMqttAttempt = millis();
      tryMqttConnect();
      mqttWasConnected = mqtt.connected();
    }
    return;
  }

  mqttWasConnected = true;
  mqtt.loop();
}

bool haMqttIsConnected() {
  return mqttEnabled() && WiFi.status() == WL_CONNECTED && mqtt.connected();
}

void haMqttPrintStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("WiFi  : connecte a "));
    Serial.print(WIFI_SSID);
    Serial.print(F(", IP "));
    Serial.print(WiFi.localIP());
    Serial.print(F(", RSSI "));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm"));
  } else {
    Serial.println(F("WiFi  : non connecte (tentative en cours...)"));
  }
  if (!mqttEnabled()) {
    Serial.println(F("MQTT  : desactive (MQTT_HOST vide)"));
  } else if (mqtt.connected()) {
    Serial.print(F("MQTT  : connecte au broker "));
    Serial.print(MQTT_HOST);
    Serial.print(F(":"));
    Serial.println(MQTT_PORT);
  } else {
    Serial.println(F("MQTT  : non connecte"));
  }
}

#else  // !HAS_SECRETS — le firmware fonctionne en CLI serie seule

void haMqttSetup(ShutterCommandHandler) {
  Serial.println(F("[WiFi] Desactive : include/secrets.h absent (copiez"
                   " include/secrets.example.h puis recompilez)."));
}

void haMqttLoop() {}

bool haMqttIsConnected() {
  return false;
}

void haMqttPrintStatus() {
  Serial.println(F("WiFi/MQTT : desactives (include/secrets.h absent)"));
}

#endif
