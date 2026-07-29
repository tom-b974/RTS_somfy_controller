#include "HaMqtt.h"

#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <esp_task_wdt.h>

#include "Channels.h"
#include "config.h"

namespace {

WiFiManager wifiManager;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
ShutterCommandHandler commandHandler = nullptr;

// --------------------------------------------------------------
// Configuration réseau persistée en NVS (namespace distinct de
// celui des rolling codes : `netreset` ne touche pas aux volets).
// --------------------------------------------------------------
constexpr const char *NETCFG_NAMESPACE = "netcfg";

String mqttHost;
uint16_t mqttPort = 1883;
String mqttUser;
String mqttPassword;

// Texte d'aide affiché en tête du portail : rappelle l'adresse .local
// à ouvrir une fois le WiFi enregistré (l'IP n'a plus besoin d'être connue).
WiFiManagerParameter portalInfo(
    "<p style='padding:8px;background:#eef;border-radius:6px'>"
    "Apres enregistrement, l'appareil rejoint votre WiFi. Rouvrez alors "
    "votre navigateur sur <b>http://rts-somfy.local/</b></p>");

// Champs affichés dans le portail captif, en plus du choix du WiFi
WiFiManagerParameter paramMqttHost(
    "mqtt_host", "Broker MQTT (IP du Raspberry, vide = MQTT desactive)", "", 40);
WiFiManagerParameter paramMqttPort("mqtt_port", "Port MQTT", "1883", 6);
WiFiManagerParameter paramMqttUser("mqtt_user", "Utilisateur MQTT", "", 32);
WiFiManagerParameter paramMqttPass("mqtt_pass", "Mot de passe MQTT", "", 64);

unsigned long lastMqttAttempt = 0;
unsigned long lastReconnectNudge = 0;
bool wifiWasConnected = false;
bool mqttWasConnected = false;
bool hasSavedWifi = false;

bool mqttEnabled() {
  return mqttHost.length() > 0;
}

String availabilityTopic() {
  return String(MQTT_BASE_TOPIC) + "/availability";
}

String commandTopic(size_t channel) {
  return String(MQTT_BASE_TOPIC) + "/" + channelAt(channel).id + "/set";
}

void loadNetworkConfig() {
  Preferences prefs;
  // readOnly=false : cree le namespace au premier boot (sinon nvs_open
  // logue une erreur NOT_FOUND sans gravite mais trompeuse)
  if (prefs.begin(NETCFG_NAMESPACE, /*readOnly=*/false)) {
    mqttHost = prefs.getString("host", "");
    mqttPort = prefs.getUShort("port", 1883);
    mqttUser = prefs.getString("user", "");
    mqttPassword = prefs.getString("pass", "");
    prefs.end();
  }
}

void applyMqttConfig() {
  if (mqttEnabled()) {
    // mqttHost/mqttPort restent en vie au niveau namespace : le
    // pointeur passé à PubSubClient est stable.
    mqtt.setServer(mqttHost.c_str(), mqttPort);
  }
}

// Persiste la config MQTT, met à jour les champs du portail et
// reconnecte MQTT à chaud. Utilisée par le portail ET la page web.
void saveNetworkConfig(const char *host, uint16_t port, const char *user,
                       const char *pass) {
  Preferences prefs;
  prefs.begin(NETCFG_NAMESPACE, /*readOnly=*/false);
  prefs.putString("host", host);
  prefs.putUShort("port", port);
  prefs.putString("user", user);
  prefs.putString("pass", pass);
  prefs.end();

  loadNetworkConfig();
  mqtt.disconnect();  // force une reconnexion avec la nouvelle config
  applyMqttConfig();

  // Pré-remplissage du portail pour la prochaine ouverture
  paramMqttHost.setValue(mqttHost.c_str(), 40);
  char portStr[6];
  snprintf(portStr, sizeof(portStr), "%u", mqttPort);
  paramMqttPort.setValue(portStr, 6);
  paramMqttUser.setValue(mqttUser.c_str(), 32);
  paramMqttPass.setValue(mqttPassword.c_str(), 64);

  Serial.println(F("[Config] Parametres reseau enregistres."));
}

// Appelée par WiFiManager quand l'utilisateur enregistre le portail
void saveParamsCallback() {
  saveNetworkConfig(paramMqttHost.getValue(),
                    static_cast<uint16_t>(atoi(paramMqttPort.getValue())),
                    paramMqttUser.getValue(), paramMqttPass.getValue());
}

// Publie (retenu) la configuration de découverte Home Assistant :
// une entité `cover` par canal, CHACUNE comme son propre appareil nommé
// d'après le canal (ex. « Volet cuisine ») — sinon HA préfixe les
// entités avec le nom de l'appareil parent. `has_entity_name`+`name:null`
// fait porter à l'entité le nom de l'appareil (nom propre, sans préfixe).
// Sans state_topic, HA gère les covers en mode « optimiste » — normal,
// RTS est unidirectionnel, le moteur ne renvoie jamais sa position.
void publishDiscovery() {
  if (!HA_DISCOVERY_ENABLED) {
    Serial.println(F("[MQTT] Decouverte HA desactivee (HA_DISCOVERY_ENABLED"
                     " = false) : broker MQTT generique."));
    return;
  }
  for (size_t i = 0; i < channelCount(); i++) {
    char topic[96];
    snprintf(topic, sizeof(topic), "%s/cover/%s/%s/config",
             HA_DISCOVERY_PREFIX, MQTT_BASE_TOPIC, channelAt(i).id.c_str());

    char payload[512];
    snprintf(payload, sizeof(payload),
             "{\"name\":\"%s\",\"has_entity_name\":false,"
             "\"uniq_id\":\"%s_%s\","
             "\"cmd_t\":\"%s\","
             "\"avty_t\":\"%s\","
             "\"dev_cla\":\"shutter\","
             "\"opt\":true,"
             "\"dev\":{\"ids\":[\"%s_%s\"],\"name\":\"%s\","
             "\"mdl\":\"ESP32-S3 + CC1101 (E07-M1101D)\","
             "\"mf\":\"DIY\",\"sw\":\"%s\"}}",
             channelAt(i).name.c_str(), MQTT_BASE_TOPIC,
             channelAt(i).id.c_str(), commandTopic(i).c_str(),
             availabilityTopic().c_str(), MQTT_BASE_TOPIC,
             channelAt(i).id.c_str(), channelAt(i).name.c_str(),
             FIRMWARE_VERSION);

    mqtt.publish(topic, payload, /*retained=*/true);
  }
  Serial.print(F("[MQTT] Decouverte Home Assistant publiee ("));
  Serial.print(channelCount());
  Serial.println(F(" covers)."));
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

  for (size_t channel = 0; channel < channelCount(); channel++) {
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
    Serial.println(channelAt(channel).id);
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
  Serial.print(mqttHost);
  Serial.print(F(":"));
  Serial.print(mqttPort);
  Serial.println(F("..."));

  const char *user = mqttUser.length() > 0 ? mqttUser.c_str() : nullptr;
  const char *pass = mqttPassword.length() > 0 ? mqttPassword.c_str() : nullptr;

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

void printPortalHint() {
  Serial.print(F("  -> Connectez-vous au WiFi \""));
  Serial.print(CONFIG_AP_SSID);
  Serial.println(F("\" puis ouvrez http://192.168.4.1/ pour configurer"
                   " WiFi et MQTT."));
}

// Active la mise à jour OTA (par WiFi, sur le réseau local). Configuré
// une seule fois, (re)démarré après chaque (re)connexion WiFi.
void otaBegin() {
  static bool configured = false;
  if (!configured) {
    ArduinoOTA.setHostname(DEVICE_HOSTNAME);
    if (strlen(OTA_PASSWORD) > 0) {
      ArduinoOTA.setPassword(OTA_PASSWORD);
    }
    ArduinoOTA.onStart(
        []() { Serial.println(F("[OTA] Mise a jour du firmware...")); });
    ArduinoOTA.onEnd(
        []() { Serial.println(F("[OTA] Terminee, redemarrage.")); });
    ArduinoOTA.onProgress([](unsigned int, unsigned int) {
      esp_task_wdt_reset();  // la réception OTA bloque : on nourrit le WDT
    });
    ArduinoOTA.onError([](ota_error_t error) {
      Serial.print(F("[OTA] Erreur "));
      Serial.println(error);
    });
    configured = true;
  }
  ArduinoOTA.begin();
}

// Démarre (ou redémarre) l'annonce mDNS : l'appareil devient joignable
// à http://<hostname>.local/ sans connaître son IP. À rappeler après
// chaque (re)connexion WiFi.
void startMdns() {
  MDNS.end();
  if (MDNS.begin(DEVICE_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.print(F("[mDNS] Accessible sur http://"));
    Serial.print(DEVICE_HOSTNAME);
    Serial.print(F(".local/ (IP "));
    Serial.print(WiFi.localIP());
    Serial.println(F(")"));
  }
  otaBegin();  // (re)enregistre le service OTA sur le mDNS fraîchement démarré
}

}  // namespace

void haMqttSetup(ShutterCommandHandler handler) {
  commandHandler = handler;
  loadNetworkConfig();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(DEVICE_HOSTNAME);  // nom affiche dans la box + base mDNS
  WiFi.setAutoReconnect(true);        // reconnexion native au retour du WiFi

  // Portail non bloquant : la CLI série et la radio restent utilisables
  // pendant que le portail attend une configuration.
  wifiManager.setConfigPortalBlocking(false);
  wifiManager.setConnectTimeout(15);        // essai WiFi max au boot (s)
  wifiManager.setConfigPortalTimeout(300);  // fermeture auto du portail (s)
  // On ouvre le portail nous-mêmes : autoConnect ne doit PAS le lancer
  // tout seul quand le WiFi est juste momentanément absent (coupure
  // nocturne, box redémarrée...), sinon l'appareil resterait en mode
  // point d'accès au lieu de se reconnecter quand le WiFi revient.
  wifiManager.setEnableConfigPortal(false);
  // Avec WiFiManager, le hostname doit être posé via l'API du manager
  // pour être appliqué avant la requête DHCP : sinon la box affiche le
  // nom d'usine de l'ESP32 (esp32s3-xxxx) au lieu de DEVICE_HOSTNAME.
  wifiManager.setHostname(DEVICE_HOSTNAME);
  wifiManager.setTitle("RTS Somfy Controller");
  wifiManager.addParameter(&portalInfo);
  wifiManager.addParameter(&paramMqttHost);
  wifiManager.addParameter(&paramMqttPort);
  wifiManager.addParameter(&paramMqttUser);
  wifiManager.addParameter(&paramMqttPass);
  wifiManager.setSaveParamsCallback(saveParamsCallback);

  // Pré-remplit le portail avec la configuration actuelle
  paramMqttHost.setValue(mqttHost.c_str(), 40);
  char portStr[6];
  snprintf(portStr, sizeof(portStr), "%u", mqttPort);
  paramMqttPort.setValue(portStr, 6);
  paramMqttUser.setValue(mqttUser.c_str(), 32);
  paramMqttPass.setValue(mqttPassword.c_str(), 64);

  mqtt.setCallback(onMqttMessage);
  mqtt.setBufferSize(768);   // payloads de decouverte > 256 o par defaut
  // PubSubClient est bloquant par nature ; on borne le temps passé dans
  // mqtt.connect()/loop() pour que la boucle (LED, radio) ne se fige pas
  // plus de 2 s quand le broker est injoignable. On garde volontairement
  // MQTT dans la tâche loop (et pas un thread séparé) : l'accès radio SPI
  // doit rester sérialisé.
  mqtt.setSocketTimeout(2);
  mqtt.setKeepAlive(30);
  applyMqttConfig();

  hasSavedWifi = wifiManager.getWiFiSSID(true).length() > 0;

  // Tente la connexion aux identifiants enregistrés (sans ouvrir le
  // portail — cf. setEnableConfigPortal(false)).
  wifiManager.autoConnect(CONFIG_AP_SSID);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("[WiFi] Connecte a "));
    Serial.print(WiFi.SSID());
    Serial.print(F(", IP "));
    Serial.println(WiFi.localIP());
    startMdns();
    wifiWasConnected = true;
  } else if (!hasSavedWifi) {
    // Première configuration : aucun réseau enregistré -> portail.
    Serial.println(F("[WiFi] Aucun reseau enregistre : portail de"
                     " configuration."));
    printPortalHint();
    wifiManager.startConfigPortal(CONFIG_AP_SSID);
  } else {
    // Réseau connu mais momentanément indisponible : on NE lance PAS le
    // portail, on laisse la reconnexion automatique opérer.
    Serial.println(F("[WiFi] Reseau enregistre indisponible pour l'instant :"
                     " reconnexion automatique des qu'il revient."));
  }
}

void haMqttLoop() {
  wifiManager.process();  // fait vivre le portail quand il est actif

  const bool wifiConnected = (WiFi.status() == WL_CONNECTED);
  if (wifiConnected) {
    ArduinoOTA.handle();  // écoute les mises à jour OTA sur le réseau local
  }
  if (wifiConnected && !wifiWasConnected) {
    hasSavedWifi = true;
    Serial.print(F("[WiFi] Connecte a "));
    Serial.print(WiFi.SSID());
    Serial.print(F(", IP "));
    Serial.println(WiFi.localIP());
    startMdns();  // (re)démarre l'annonce mDNS après (re)connexion
  } else if (!wifiConnected && wifiWasConnected) {
    Serial.println(F("[WiFi] Connexion perdue, reconnexion automatique..."));
  }
  wifiWasConnected = wifiConnected;

  if (!wifiConnected) {
    if (wifiManager.getConfigPortalActive()) {
      return;  // portail ouvert (config manuelle) : on le laisse faire
    }
    if (!hasSavedWifi) {
      // Première configuration : garder le portail ouvert tant qu'aucun
      // réseau n'est enregistré (il peut expirer puis être relancé ici).
      Serial.println(F("[WiFi] En attente de configuration : portail."));
      printPortalHint();
      wifiManager.startConfigPortal(CONFIG_AP_SSID);
      return;
    }
    // Réseau connu mais absent (coupure volontaire, box éteinte...) :
    // on relance périodiquement la connexion et on attend son retour.
    // JAMAIS de bascule en portail ici -> reconnexion auto garantie.
    if (millis() - lastReconnectNudge > 30000UL) {
      lastReconnectNudge = millis();
      WiFi.reconnect();
    }
    return;
  }

  if (!mqttEnabled()) {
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
  if (wifiManager.getConfigPortalActive()) {
    Serial.print(F("WiFi  : portail de configuration actif — reseau \""));
    Serial.print(CONFIG_AP_SSID);
    Serial.println(F("\", page http://192.168.4.1/"));
  } else if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("WiFi  : connecte a "));
    Serial.print(WiFi.SSID());
    Serial.print(F(", IP "));
    Serial.print(WiFi.localIP());
    Serial.print(F(", RSSI "));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm"));
    Serial.print(F("Web   : http://"));
    Serial.print(DEVICE_HOSTNAME);
    Serial.print(F(".local/  ou  http://"));
    Serial.print(WiFi.localIP());
    Serial.println(F("/"));
  } else {
    Serial.println(F("WiFi  : non connecte ('config' pour ouvrir le"
                     " portail de configuration)"));
  }
  if (!mqttEnabled()) {
    Serial.println(F("MQTT  : desactive (aucun broker configure —"
                     " 'config' pour en definir un)"));
  } else if (mqtt.connected()) {
    Serial.print(F("MQTT  : connecte au broker "));
    Serial.print(mqttHost);
    Serial.print(F(":"));
    Serial.println(mqttPort);
  } else {
    Serial.println(F("MQTT  : non connecte"));
  }
}

void haMqttStartConfigPortal() {
  if (wifiManager.getConfigPortalActive()) {
    Serial.println(F("[Config] Portail deja actif."));
    printPortalHint();
    return;
  }
  Serial.println(F("[Config] Ouverture du portail de configuration..."));
  printPortalHint();
  wifiManager.startConfigPortal(CONFIG_AP_SSID);
}

bool haMqttIsPortalActive() {
  return wifiManager.getConfigPortalActive();
}

bool haMqttWifiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

void haMqttResetNetwork() {
  wifiManager.resetSettings();  // identifiants WiFi
  Preferences prefs;
  prefs.begin(NETCFG_NAMESPACE, /*readOnly=*/false);
  prefs.clear();  // config MQTT — les rolling codes ("somfy") sont intacts
  prefs.end();
  Serial.println(F("[Config] Configuration reseau effacee, redemarrage..."));
  delay(500);
  ESP.restart();
}

String haMqttGetHost() {
  return mqttHost;
}

uint16_t haMqttGetPort() {
  return mqttPort;
}

String haMqttGetUser() {
  return mqttUser;
}

String haMqttGetPassword() {
  return mqttPassword;
}

void haMqttSetConfig(const String &host, uint16_t port, const String &user,
                     const String &password) {
  saveNetworkConfig(host.c_str(), port, user.c_str(), password.c_str());
}

void haMqttRefreshDiscovery() {
  if (mqtt.connected()) {
    publishDiscovery();
  }
}

void haMqttRemoveChannelDiscovery(const String &id) {
  if (!HA_DISCOVERY_ENABLED || !mqtt.connected()) {
    return;
  }
  char topic[96];
  snprintf(topic, sizeof(topic), "%s/cover/%s/%s/config", HA_DISCOVERY_PREFIX,
           MQTT_BASE_TOPIC, id.c_str());
  // Payload retenu vide : Home Assistant supprime l'entité
  mqtt.publish(topic, "", /*retained=*/true);
  Serial.print(F("[MQTT] Entite HA retiree pour "));
  Serial.println(id);
}
