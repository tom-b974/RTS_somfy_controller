#pragma once

#include <Arduino.h>

// ============================================================
// Câblage E07-M1101D (CC1101) <-> Arduino Nano 33 BLE Sense Rev2
// Voir docs/HARDWARE.md pour le schéma complet.
//
// Le bus SPI du Nano 33 BLE est FIXE :
//   SCK = D13, MISO (CIPO) = D12, MOSI (COPI) = D11
// Seules les broches CSN et GDO0 sont configurables ici.
// ============================================================

constexpr uint8_t PIN_CC1101_CSN  = 10;  // D10 -> CSB/CSN du module
constexpr uint8_t PIN_CC1101_GDO0 = 2;   // D2  -> GDO0 (données TX en bit-bang)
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

// ============================================================
// Stockage des rolling codes (flash interne, mbed TDBStore)
//
// Le nRF52840 n'a ni EEPROM ni NVS : les rolling codes sont stockés
// dans une zone réservée de la flash interne (1 MiB au total).
// 0xC0000 = 768 KiB : assez haut pour ne jamais chevaucher le
// firmware, et stable d'un flashage à l'autre.
// ============================================================

constexpr uint32_t FLASH_KV_ADDRESS = 0x000C0000;
constexpr uint32_t FLASH_KV_SIZE    = 0x00004000;  // 16 KiB (4 pages de 4 KiB)

constexpr const char *KV_KEYS[SHUTTER_COUNT] = {
    "volet1",
    "volet2",
    "volet3",
    "volet4",
};

// ============================================================
// Divers
// ============================================================

constexpr unsigned long SERIAL_BAUD = 115200;
