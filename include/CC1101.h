#pragma once

#include <Arduino.h>

/**
 * Pilote minimal du CC1101 (module E07-M1101D) pour l'émission Somfy RTS :
 * modulation OOK, mode série asynchrone — la trame est générée en bit-bang
 * sur la broche GDO0 pendant que la radio est en TX.
 *
 * Écrit pour ce projet car les librairies CC1101 existantes (dont
 * SmartRC-CC1101-Driver-Lib) ne supportent pas le cœur Arduino mbed
 * du Nano 33 BLE (nRF52840).
 */
class CC1101 {
 public:
  explicit CC1101(uint8_t csnPin) : csnPin(csnPin) {}

  /**
   * Initialise le bus SPI et configure la radio pour l'émission OOK
   * à la fréquence demandée. Retourne false si le CC1101 ne répond pas.
   */
  bool begin(float frequencyMHz);

  /** Vérifie la liaison SPI en lisant le registre VERSION. */
  bool isConnected();

  /** Contenu du registre VERSION (0x14 pour un CC1101 authentique). */
  uint8_t version();

  /** Passe en émission : la porteuse suit alors l'état de GDO0. */
  void setTx();

  /** Coupe l'émission (retour à l'état IDLE). */
  void setIdle();

 private:
  uint8_t csnPin;

  void reset();
  void select();
  void deselect();
  void strobe(uint8_t command);
  void writeReg(uint8_t reg, uint8_t value);
  void writeBurst(uint8_t reg, const uint8_t *values, size_t length);
  uint8_t readStatus(uint8_t reg);
};
