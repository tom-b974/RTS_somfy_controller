#pragma once

// ============================================================
// Identifiants WiFi et MQTT — MODÈLE
//
// Copiez ce fichier vers include/secrets.h puis renseignez vos
// valeurs. include/secrets.h est ignoré par git : vos identifiants
// ne seront jamais versionnés. Sans secrets.h, le firmware compile
// quand même, en mode CLI série uniquement (WiFi/MQTT désactivés).
// ============================================================

#define WIFI_SSID "MonReseau"
#define WIFI_PASSWORD "MotDePasseWifi"

// Broker MQTT (Mosquitto sur le Raspberry Pi Home Assistant).
// Laisser MQTT_HOST vide ("") pour désactiver complètement MQTT :
// le contrôle passe alors par l'interface web embarquée / API HTTP
// (voir docs/INTEGRATIONS.md).
#define MQTT_HOST "192.168.1.10"
#define MQTT_PORT 1883

// Laisser vide ("") si le broker n'exige pas d'authentification
#define MQTT_USER "somfy"
#define MQTT_PASSWORD "MotDePasseMqtt"
