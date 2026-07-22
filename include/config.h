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
// Volets
// ============================================================

constexpr size_t SHUTTER_COUNT = 4;

// Adresse 24 bits de chaque télécommande virtuelle.
// Valeurs arbitraires mais UNIQUES (entre elles et vis-à-vis de vos
// vraies télécommandes). Ne plus les changer après appairage,
// sinon il faudra ré-appairer le volet.
constexpr uint32_t REMOTE_ADDRESSES[SHUTTER_COUNT] = {
    0x17A001,  // Volet 1
    0x17A002,  // Volet 2
    0x17A003,  // Volet 3
    0x17A004,  // Volet 4
};

// Télécommande virtuelle « générale » (canal 0 de la CLI) : une 5e
// télécommande à appairer sur chacun des 4 moteurs pour piloter tous
// les volets d'une seule trame, comme une télécommande générale
// physique. Mêmes règles d'unicité et de stabilité que ci-dessus.
constexpr uint32_t GROUP_REMOTE_ADDRESS = 0x17A005;

// Les rolling codes sont persistés en NVS (partition flash dédiée de
// l'ESP32). Un reflashage du firmware ne les efface pas ; un effacement
// complet (`pio run -t erase`) oui -> ré-appairage nécessaire.
constexpr const char *NVS_NAMESPACE = "somfy";
constexpr const char *NVS_KEYS[SHUTTER_COUNT] = {
    "volet1",
    "volet2",
    "volet3",
    "volet4",
};
constexpr const char *GROUP_NVS_KEY = "general";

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
// Divers
// ============================================================

constexpr unsigned long SERIAL_BAUD = 115200;
