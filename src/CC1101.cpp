#include "CC1101.h"

#include <SPI.h>

namespace {

// Registres de configuration (datasheet CC1101, table 43)
constexpr uint8_t REG_IOCFG0   = 0x02;
constexpr uint8_t REG_PKTCTRL0 = 0x08;
constexpr uint8_t REG_FSCTRL1  = 0x0B;
constexpr uint8_t REG_FREQ2    = 0x0D;
constexpr uint8_t REG_FREQ1    = 0x0E;
constexpr uint8_t REG_FREQ0    = 0x0F;
constexpr uint8_t REG_MDMCFG2  = 0x12;
constexpr uint8_t REG_MCSM0    = 0x18;
constexpr uint8_t REG_FREND0   = 0x22;
constexpr uint8_t REG_PATABLE  = 0x3E;

// Registre de statut (à lire avec le bit burst)
constexpr uint8_t REG_VERSION = 0x31;

// Commandes strobe
constexpr uint8_t STROBE_SRES  = 0x30;
constexpr uint8_t STROBE_STX   = 0x35;
constexpr uint8_t STROBE_SIDLE = 0x36;

constexpr uint8_t READ_BIT  = 0x80;
constexpr uint8_t BURST_BIT = 0x40;

// 1 MHz : le CC1101 accepte bien plus, mais avec des fils Dupont la
// marge d'intégrité du signal est faible — à 4 MHz on a observé des
// lectures corrompues (registre VERSION différent à chaque boot).
// Le SPI ne sert qu'à la configuration : la vitesse est sans enjeu.
const SPISettings kSpiSettings(1000000, MSBFIRST, SPI_MODE0);

}  // namespace

bool CC1101::begin(float frequencyMHz, int8_t sck, int8_t miso, int8_t mosi) {
  pinMode(csnPin, OUTPUT);
  digitalWrite(csnPin, HIGH);

#if defined(ARDUINO_ARCH_ESP32)
  if (sck >= 0) {
    SPI.begin(sck, miso, mosi, csnPin);
  } else {
    SPI.begin();
  }
#else
  // Sur les autres plateformes, le bus SPI a des broches fixes.
  (void)sck;
  (void)miso;
  (void)mosi;
  SPI.begin();
#endif

  reset();

  // FREQ = f * 2^16 / 26 MHz (quartz de 26 MHz)
  // Pour 433,42 MHz : 0x10AB85
  const uint32_t freq =
      static_cast<uint32_t>(frequencyMHz * 65536.0f / 26.0f + 0.5f);
  writeReg(REG_FREQ2, (freq >> 16) & 0xFF);
  writeReg(REG_FREQ1, (freq >> 8) & 0xFF);
  writeReg(REG_FREQ0, freq & 0xFF);

  writeReg(REG_MDMCFG2, 0x30);   // ASK/OOK, pas de préambule ni de sync word
  writeReg(REG_PKTCTRL0, 0x32);  // mode série asynchrone, longueur infinie
  writeReg(REG_IOCFG0, 0x0D);    // GDO0 = données série (entrée du modulateur en TX)
  writeReg(REG_FSCTRL1, 0x06);   // fréquence intermédiaire (valeur SmartRF Studio)
  writeReg(REG_MCSM0, 0x18);     // calibration auto du PLL au passage IDLE -> TX
  writeReg(REG_FREND0, 0x11);    // OOK : PATABLE[0] = porteuse coupée, [1] = émission

  const uint8_t paTable[2] = {0x00, 0xC0};  // 0xC0 = puissance max (~+10 dBm)
  writeBurst(REG_PATABLE, paTable, sizeof(paTable));

  return isConnected();
}

bool CC1101::isConnected() {
  const uint8_t v = version();
  // 0x00 ou 0xFF = bus SPI muet (MISO bloqué bas ou haut)
  return v != 0x00 && v != 0xFF;
}

uint8_t CC1101::version() {
  return readStatus(REG_VERSION);
}

void CC1101::setTx() {
  strobe(STROBE_STX);
  delay(1);  // laisse le PLL se caler (calibration auto : ~0,8 ms)
}

void CC1101::setIdle() {
  strobe(STROBE_SIDLE);
}

void CC1101::reset() {
  // Séquence de reset manuel (datasheet, §19.1.2)
  digitalWrite(csnPin, HIGH);
  delayMicroseconds(5);
  digitalWrite(csnPin, LOW);
  delayMicroseconds(10);
  digitalWrite(csnPin, HIGH);
  delayMicroseconds(41);
  strobe(STROBE_SRES);
  delay(2);  // laisse le reset et le quartz se stabiliser
}

void CC1101::select() {
  digitalWrite(csnPin, LOW);
  // La radio reste en IDLE/TX (jamais en SLEEP) : elle est prête
  // quasi immédiatement, un court délai fixe suffit.
  delayMicroseconds(5);
}

void CC1101::deselect() {
  digitalWrite(csnPin, HIGH);
}

void CC1101::strobe(uint8_t command) {
  SPI.beginTransaction(kSpiSettings);
  select();
  SPI.transfer(command);
  deselect();
  SPI.endTransaction();
}

void CC1101::writeReg(uint8_t reg, uint8_t value) {
  SPI.beginTransaction(kSpiSettings);
  select();
  SPI.transfer(reg);
  SPI.transfer(value);
  deselect();
  SPI.endTransaction();
}

void CC1101::writeBurst(uint8_t reg, const uint8_t *values, size_t length) {
  SPI.beginTransaction(kSpiSettings);
  select();
  SPI.transfer(reg | BURST_BIT);
  for (size_t i = 0; i < length; i++) {
    SPI.transfer(values[i]);
  }
  deselect();
  SPI.endTransaction();
}

uint8_t CC1101::readStatus(uint8_t reg) {
  SPI.beginTransaction(kSpiSettings);
  select();
  SPI.transfer(reg | READ_BIT | BURST_BIT);
  const uint8_t value = SPI.transfer(0x00);
  deselect();
  SPI.endTransaction();
  return value;
}
