#pragma once

#include <Arduino.h>

// ============================================================
// Câblage E07-M1101D (CC1101) <-> ESP32-S3-WROOM (DevKitC-1)
// Voir docs/HARDWARE.md pour le schéma complet.
// ============================================================

// Bus SPI (FSPI, broches par défaut de l'ESP32-S3)
constexpr uint8_t PIN_CC1101_SCK  = 12;
constexpr uint8_t PIN_CC1101_MISO = 13;  // SO / MISO du module
constexpr uint8_t PIN_CC1101_MOSI = 11;  // SI / MOSI du module
constexpr uint8_t PIN_CC1101_CSN  = 10;  // CSB / CSN du module

// GDO0 : entrée données du CC1101 en mode série asynchrone.
// Le protocole RTS est généré en bit-bang sur cette broche.
constexpr uint8_t PIN_CC1101_GDO0 = 4;
// GDO2 : non utilisé, laisser déconnecté.

// ============================================================
// Radio
// ============================================================

// Somfy RTS émet à 433,42 MHz (et non 433,92 MHz !)
constexpr float CC1101_FREQUENCY_MHZ = 433.42f;

// ============================================================
// Canaux d'usine — importés au TOUT PREMIER démarrage seulement
//
// Ensuite, la liste des canaux vit en NVS et se gère depuis
// l'interface web (page /config : ajouter, renommer, supprimer),
// comme sur un produit fini — plus besoin de toucher au code.
// Les nouveaux canaux reçoivent une adresse auto-générée à partir
// de la MAC de l'ESP32.
//
// Une « générale » n'est qu'un canal ordinaire appairé sur
// PLUSIEURS moteurs (docs/PAIRING.md).
//
//  - address : adresse 24 bits de la télécommande, unique.
//  - id : clé NVS du rolling code ET suffixe du topic MQTT
//    (15 caractères max, minuscules sans espaces ni accents).
// ============================================================

struct DefaultChannel {
  uint32_t address;
  const char *id;
  const char *name;
};

constexpr DefaultChannel DEFAULT_CHANNELS[] = {
    {0x17A001, "volet1", "Volet 1"},
    {0x17A002, "volet2", "Volet 2"},
    {0x17A003, "volet3", "Volet 3"},
    {0x17A004, "volet4", "Volet 4"},
    {0x17A005, "general", "Volets (general)"},
};

constexpr size_t DEFAULT_CHANNEL_COUNT =
    sizeof(DEFAULT_CHANNELS) / sizeof(DEFAULT_CHANNELS[0]);

// Nombre maximal de canaux gérables depuis l'interface web
constexpr size_t MAX_CHANNELS = 16;

// Les rolling codes sont persistés en NVS (partition flash dédiée de
// l'ESP32). Un reflashage du firmware ne les efface pas ; un effacement
// complet (`pio run -t erase`) oui -> ré-appairage nécessaire.
constexpr const char *NVS_NAMESPACE = "somfy";

// ============================================================
// LED RGB embarquée (WS2812) — indicateur d'état
//   vert fixe         = prêt (radio + WiFi OK)
//   orange clignotant = WiFi non connecté
//   bleu clignotant   = portail de configuration ouvert
//   rouge fixe        = problème radio (CC1101)
//   flash bleu        = commande envoyée
//   flash violet      = appairage (PROG) envoyé
// (voir le code couleur détaillé dans src/main.cpp)
// GPIO48 sur les premières révisions de l'ESP32-S3-DevKitC-1,
// GPIO38 sur les révisions récentes et la plupart des clones.
// Si la LED reste sur sa couleur aléatoire de boot, essayez 38.
// Mettre -1 si la carte n'a pas de LED RGB.
// ============================================================

constexpr int8_t PIN_RGB_LED = 38;

// ============================================================
// Bouton de configuration
//
// Un appui LONG (CONFIG_BUTTON_HOLD_MS) rouvre le portail WiFi
// (réseau RTS-Somfy-Config) — indispensable pour reconfigurer le
// WiFi après un changement de box, sans câble ni série. Par défaut
// le bouton BOOT de la carte (GPIO0). Mettre -1 pour désactiver.
// ============================================================

constexpr int8_t PIN_CONFIG_BUTTON = 0;  // bouton BOOT (actif à l'état bas)
constexpr unsigned long CONFIG_BUTTON_HOLD_MS = 3000;

// ============================================================
// WiFi / MQTT / Home Assistant
//
// Aucun identifiant dans le code : WiFi et broker MQTT se
// configurent depuis le téléphone via le portail captif.
// Au premier démarrage (ou WiFi introuvable, ou commande série
// `config`), l'ESP32 crée le réseau WiFi CONFIG_AP_SSID —
// s'y connecter ouvre la page de configuration (192.168.4.1).
// Tout est persisté en NVS (namespace "netcfg", distinct des
// rolling codes). Commande `netreset` pour tout effacer.
// ============================================================

constexpr const char *FIRMWARE_VERSION = "0.10.3";

// Nom du réseau WiFi temporaire du portail de configuration
constexpr const char *CONFIG_AP_SSID = "RTS-Somfy-Config";

// Nom d'hôte mDNS : l'appareil est toujours joignable à
// http://<DEVICE_HOSTNAME>.local/ quelle que soit l'IP attribuée
// par la box (plus besoin de connaître l'IP). En cas de plusieurs
// appareils sur le même réseau, donnez-leur des noms différents.
constexpr const char *DEVICE_HOSTNAME = "rts-somfy";

// Mise à jour du firmware par WiFi (OTA), depuis le même réseau local :
// `pio run -e ota -t upload` (voir README). Le mot de passe OTA se
// définit dans include/secrets.h (git-ignoré — copiez
// include/secrets.example.h) : rien de secret n'est versionné. Absent
// -> OTA sans mot de passe. Jamais exposé sur Internet.
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""
#endif

constexpr const char *MQTT_CLIENT_ID = "somfy-rts-controller";
// Préfixe des topics de commande/disponibilité (ex. somfy_rts/volet1/set)
constexpr const char *MQTT_BASE_TOPIC = "somfy_rts";
// Préfixe de découverte de Home Assistant (valeur par défaut de HA)
constexpr const char *HA_DISCOVERY_PREFIX = "homeassistant";
// Nom de l'appareil qui regroupe les covers dans Home Assistant
constexpr const char *DEVICE_NAME = "Somfy RTS Controller";

// Publier la découverte Home Assistant. Mettre false pour utiliser un
// broker MQTT générique (Domoticz, OpenHAB, Jeedom, Node-RED...) : les
// topics de commande restent identiques, seule l'auto-configuration
// HA disparaît. Voir docs/INTEGRATIONS.md.
constexpr bool HA_DISCOVERY_ENABLED = true;

// Identifiant (login) de l'interface web quand un mot de passe est
// défini depuis la page Réglages. Le mot de passe, lui, est stocké en
// NVS (jamais dans le code). Interface sans mot de passe par défaut.
constexpr const char *WEB_AUTH_USER = "admin";

// ============================================================
// Robustesse
// ============================================================

// Watchdog matériel : si la boucle principale se fige plus de N
// secondes (blocage réseau, client web bloqué...), l'ESP32 redémarre
// automatiquement. Généreux pour couvrir une mise à jour OTA.
constexpr uint32_t WDT_TIMEOUT_S = 20;

// ============================================================
// Divers
// ============================================================

constexpr unsigned long SERIAL_BAUD = 115200;
