/**
 * RTS Somfy Controller — firmware de test RF
 *
 * Pilote jusqu'à 4 volets roulants Somfy RTS (433,42 MHz) avec un
 * ESP32-S3-WROOM et un module E07-M1101D (CC1101), via des commandes
 * tapées dans le moniteur série.
 *
 * Étape 1 du projet : valider la chaîne radio avant l'intégration
 * Home Assistant (voir docs/ROADMAP.md).
 */

#include <Arduino.h>
#include <NVSRollingCodeStorage.h>
#include <SomfyRemote.h>

#include "CC1101.h"
#include "config.h"

namespace {

CC1101 radio(PIN_CC1101_CSN);

NVSRollingCodeStorage *rollingCodeStorages[SHUTTER_COUNT];
SomfyRemote *remotes[SHUTTER_COUNT];
String inputLine;

void printHelp() {
  Serial.println();
  Serial.println(F("=== RTS Somfy Controller ==="));
  Serial.println(F("Commandes (valider par Entree) :"));
  Serial.println(F("  <volet><action>   avec volet = 1 a 4"));
  Serial.println(F("     u = monter (Up)"));
  Serial.println(F("     d = descendre (Down)"));
  Serial.println(F("     s = stop / position favorite (My)"));
  Serial.println(F("     p = appairage (Prog) — voir docs/PAIRING.md"));
  Serial.println(F("  check : verifier la liaison SPI avec le CC1101"));
  Serial.println(F("  help  : afficher cette aide"));
  Serial.println(F("Exemples : 1u, 2d, 3s, 4p"));
  Serial.println();
}

bool checkRadio() {
  if (radio.isConnected()) {
    Serial.print(F("[OK] CC1101 detecte (VERSION = 0x"));
    Serial.print(radio.version(), HEX);
    Serial.println(F("), liaison SPI fonctionnelle."));
    return true;
  }
  Serial.println(F("[ERREUR] CC1101 introuvable ! Verifiez le cablage SPI"
                   " (SCK/MISO/MOSI/CSN) et l'alimentation 3,3 V."));
  return false;
}

void transmit(size_t shutterIndex, Command command, const char *label) {
  Serial.print(F("Volet "));
  Serial.print(shutterIndex + 1);
  Serial.print(F(" -> "));
  Serial.print(label);
  Serial.print(F(" (telecommande 0x"));
  Serial.print(REMOTE_ADDRESSES[shutterIndex], HEX);
  Serial.println(F(")"));

  digitalWrite(PIN_CC1101_GDO0, LOW);
  radio.setTx();
  remotes[shutterIndex]->sendCommand(command);
  radio.setIdle();
  digitalWrite(PIN_CC1101_GDO0, LOW);

  Serial.println(F("Trame envoyee."));
}

void handleLine(String line) {
  line.trim();
  line.toLowerCase();
  if (line.length() == 0) {
    return;
  }

  if (line == "help" || line == "?") {
    printHelp();
    return;
  }
  if (line == "check") {
    checkRadio();
    return;
  }

  if (line.length() == 2 && line[0] >= '1' &&
      line[0] < static_cast<char>('1' + SHUTTER_COUNT)) {
    const size_t index = static_cast<size_t>(line[0] - '1');
    switch (line[1]) {
      case 'u':
        transmit(index, Command::Up, "MONTEE");
        return;
      case 'd':
        transmit(index, Command::Down, "DESCENTE");
        return;
      case 's':
      case 'm':
        transmit(index, Command::My, "STOP (My)");
        return;
      case 'p':
        transmit(index, Command::Prog, "PROG (appairage)");
        return;
      default:
        break;
    }
  }

  Serial.println(F("Commande inconnue — tapez 'help'."));
}

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(500);  // laisse le temps au port série de s'établir

  for (size_t i = 0; i < SHUTTER_COUNT; i++) {
    rollingCodeStorages[i] = new NVSRollingCodeStorage(NVS_NAMESPACE, NVS_KEYS[i]);
    remotes[i] = new SomfyRemote(PIN_CC1101_GDO0, REMOTE_ADDRESSES[i],
                                 rollingCodeStorages[i]);
    remotes[i]->setup();  // GDO0 en sortie, niveau bas
  }

  if (!radio.begin(CC1101_FREQUENCY_MHZ, PIN_CC1101_SCK, PIN_CC1101_MISO,
                   PIN_CC1101_MOSI)) {
    Serial.println(F("[ERREUR] Init radio echouee."));
  }
  checkRadio();
  printHelp();
}

void loop() {
  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\n' || c == '\r') {
      if (inputLine.length() > 0) {
        handleLine(inputLine);
        inputLine = "";
      }
    } else {
      inputLine += c;
    }
  }
}
