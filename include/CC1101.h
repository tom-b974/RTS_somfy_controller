#pragma once

#include <Arduino.h>

/**
 * Pilote minimal du CC1101 (module E07-M1101D) pour l'émission Somfy RTS :
 * modulation OOK, mode série asynchrone — la trame est générée en bit-bang
 * sur la broche GDO0 pendant que la radio est en TX.
 *
 * Écrit pour ce projet : ne configure que ce dont Somfy RTS a besoin,
 * registres documentés, aucune dépendance externe.
 */
class CC1101 {
 public:
  explicit CC1101(uint8_t csnPin) : csnPin(csnPin) {}

  /**
   * Initialise le bus SPI et configure la radio pour l'émission OOK
   * à la fréquence demandée. Retourne false si le CC1101 ne répond pas.
   *
   * Sur ESP32, les broches SPI sont configurables : les passer ici
   * (sinon les broches par défaut de la carte sont utilisées).
   */
  bool begin(float frequencyMHz, int8_t sck = -1, int8_t miso = -1,
             int8_t mosi = -1);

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
