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
// Canaux (volets + télécommande générale)
// ============================================================

constexpr size_t SHUTTER_COUNT = 4;

// 4 volets + la télécommande « générale » (canal 0 de la CLI),
// à appairer sur chacun des 4 moteurs comme une générale physique.
constexpr size_t REMOTE_COUNT = SHUTTER_COUNT + 1;
constexpr size_t GROUP_INDEX = SHUTTER_COUNT;

// Adresse 24 bits de chaque télécommande virtuelle.
// Valeurs arbitraires mais UNIQUES (entre elles et vis-à-vis de vos
// vraies télécommandes). Ne plus les changer après appairage,
// sinon il faudra ré-appairer.
constexpr uint32_t REMOTE_ADDRESSES[REMOTE_COUNT] = {
    0x17A001,  // Volet 1
    0x17A002,  // Volet 2
    0x17A003,  // Volet 3
    0x17A004,  // Volet 4
    0x17A005,  // Télécommande générale (tous les volets)
};

// Identifiants de canal : servent de clés NVS pour les rolling codes
// ET de suffixes de topics MQTT. NE PAS CHANGER après appairage
// (perte des rolling codes) ni après intégration Home Assistant.
constexpr const char *CHANNEL_IDS[REMOTE_COUNT] = {
    "volet1",
    "volet2",
    "volet3",
    "volet4",
    "general",
};

// Noms affichés (CLI `status` et entités Home Assistant)
constexpr const char *CHANNEL_NAMES[REMOTE_COUNT] = {
    "Volet 1",
    "Volet 2",
    "Volet 3",
    "Volet 4",
    "Volets (general)",
};

// Les rolling codes sont persistés en NVS (partition flash dédiée de
// l'ESP32). Un reflashage du firmware ne les efface pas ; un effacement
// complet (`pio run -t erase`) oui -> ré-appairage nécessaire.
constexpr const char *NVS_NAMESPACE = "somfy";

// ============================================================
// LED RGB embarquée (WS2812) — indicateur d'état
//   vert  = CC1101 détecté (SPI OK)
//   rouge = CC1101 muet (SPI déconnecté)
//   flash bleu = trame RTS envoyée
// GPIO48 sur les premières révisions de l'ESP32-S3-DevKitC-1,
// GPIO38 sur les révisions récentes et la plupart des clones.
// Si la LED reste sur sa couleur aléatoire de boot, essayez 38.
// Mettre -1 si la carte n'a pas de LED RGB.
// ============================================================

constexpr int8_t PIN_RGB_LED = 38;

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

constexpr const char *FIRMWARE_VERSION = "0.4.0";

// Nom du réseau WiFi temporaire du portail de configuration
constexpr const char *CONFIG_AP_SSID = "RTS-Somfy-Config";

constexpr const char *MQTT_CLIENT_ID = "somfy-rts-controller";
// Préfixe des topics de commande/disponibilité (ex. somfy_rts/volet1/set)
constexpr const char *MQTT_BASE_TOPIC = "somfy_rts";
// Préfixe de découverte de Home Assistant (valeur par défaut de HA)
constexpr const char *HA_DISCOVERY_PREFIX = "homeassistant";
// Nom de l'appareil qui regroupe les 5 covers dans Home Assistant
constexpr const char *DEVICE_NAME = "Somfy RTS Controller";

// Publier la découverte Home Assistant. Mettre false pour utiliser un
// broker MQTT générique (Domoticz, OpenHAB, Jeedom, Node-RED...) : les
// topics de commande restent identiques, seule l'auto-configuration
// HA disparaît. Voir docs/INTEGRATIONS.md.
constexpr bool HA_DISCOVERY_ENABLED = true;

// ============================================================
// Divers
// ============================================================

constexpr unsigned long SERIAL_BAUD = 115200;
