/**
 * RTS Somfy Controller
 *
 * Pilote des volets roulants Somfy RTS (433,42 MHz) avec un
 * ESP32-S3-WROOM et un module E07-M1101D (CC1101). Les canaux
 * (volets, générales) sont définis par la table CHANNELS de
 * include/config.h — tout le reste s'y adapte.
 *
 * Interfaces simultanées : CLI série, interface web + API HTTP,
 * MQTT + découverte Home Assistant. Voir docs/ROADMAP.md.
 */

#include <Arduino.h>
#include <NVSRollingCodeStorage.h>
#include <Preferences.h>
#include <SomfyRemote.h>
#include <esp_task_wdt.h>

#include "CC1101.h"
#include "Channels.h"
#include "HaMqtt.h"
#include "WebUi.h"
#include "config.h"

namespace {

CC1101 radio(PIN_CC1101_CSN);

bool radioOk = false;

bool radioStatusForWeb() {
  return radioOk;
}

// ============================================================
// LED RGB d'état (WS2812) — voir la légende dans la notice web.
//   Etats permanents (par priorité) :
//     rouge fixe          = probleme radio (CC1101)
//     bleu clignotant     = portail de configuration ouvert
//     orange clignotant   = WiFi non connecte
//     vert fixe           = pret (radio + WiFi OK)
//   Evenements (flash bref, prioritaire) :
//     flash bleu   = commande envoyee
//     flash violet = appairage (PROG) envoye
// Sans pilotage, la LED s'allume en couleur aleatoire au boot
// (parasites sur sa ligne de donnees). Broche dans config.h.
// ============================================================

uint8_t lastLedR = 255, lastLedG = 255, lastLedB = 255;  // force 1er rendu
unsigned long ledFlashUntil = 0;
uint8_t ledFlashR = 0, ledFlashG = 0, ledFlashB = 0;

void renderLed(uint8_t r, uint8_t g, uint8_t b) {
  if (r == lastLedR && g == lastLedG && b == lastLedB) {
    return;  // n'écrit que sur changement (pas de scintillement)
  }
  lastLedR = r;
  lastLedG = g;
  lastLedB = b;
  if (PIN_RGB_LED >= 0) {
    neopixelWrite(static_cast<uint8_t>(PIN_RGB_LED), r, g, b);
  }
}

// Déclenche un flash coloré non bloquant, prioritaire sur l'état de base.
void ledFlash(uint8_t r, uint8_t g, uint8_t b, unsigned long durationMs) {
  ledFlashR = r;
  ledFlashG = g;
  ledFlashB = b;
  ledFlashUntil = millis() + durationMs;
}

// Rafraîchit la LED selon l'état courant (appelée en continu dans loop).
void updateLed() {
  const unsigned long now = millis();
  if (now < ledFlashUntil) {
    renderLed(ledFlashR, ledFlashG, ledFlashB);
    return;
  }
  // Intensités volontairement faibles (WS2812 très lumineuse) : ~2 à
  // 10 sur 255, largement suffisant en intérieur.
  if (!radioOk) {
    renderLed(6, 0, 0);  // rouge fixe : radio muette
  } else if (haMqttIsPortalActive()) {
    const bool on = (now / 400) % 2;  // bleu clignotant : configuration
    renderLed(0, 0, on ? 8 : 0);
  } else if (!haMqttWifiConnected()) {
    const bool on = (now / 700) % 2;  // orange clignotant : pas de WiFi
    renderLed(on ? 7 : 0, on ? 2 : 0, 0);
  } else {
    renderLed(0, 4, 0);  // vert fixe : pret
  }
}

// Une télécommande virtuelle par canal (liste gérée en NVS via
// l'interface web — voir Channels.h). Reconstruites à chaque
// modification de la liste.
NVSRollingCodeStorage *rollingCodeStorages[MAX_CHANNELS];
SomfyRemote *remotes[MAX_CHANNELS];
size_t builtRemotes = 0;
String inputLine;
unsigned long lastRadioPoll = 0;
uint8_t radioMissCount = 0;

void rebuildRemotes() {
  for (size_t i = 0; i < builtRemotes; i++) {
    delete remotes[i];
    // NVSRollingCodeStorage (lib Somfy) dérive de RollingCodeStorage, qui
    // a une méthode virtuelle mais pas de destructeur virtuel. On détruit
    // ici le type concret exact (jamais via un pointeur de base) : c'est
    // sûr. La lib n'est pas modifiable pour ajouter le destructeur virtuel,
    // on fait donc taire l'avertissement défensif du compilateur.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdelete-non-virtual-dtor"
    delete rollingCodeStorages[i];
#pragma GCC diagnostic pop
  }
  builtRemotes = channelCount();
  for (size_t i = 0; i < builtRemotes; i++) {
    rollingCodeStorages[i] =
        new NVSRollingCodeStorage(NVS_NAMESPACE, channelAt(i).id.c_str());
    remotes[i] = new SomfyRemote(PIN_CC1101_GDO0, channelAt(i).address,
                                 rollingCodeStorages[i]);
    remotes[i]->setup();  // GDO0 en sortie, niveau bas
  }
}

// Après ajout/renommage/suppression d'un canal : reconstruit les
// télécommandes (les pointeurs vers les ids ont pu changer) et met
// à jour les entités Home Assistant.
void onChannelsChanged() {
  rebuildRemotes();
  haMqttRefreshDiscovery();
}

const char *commandLabel(Command command) {
  switch (command) {
    case Command::Up:
      return "MONTEE";
    case Command::Down:
      return "DESCENTE";
    case Command::My:
      return "STOP / position favorite (My)";
    case Command::Prog:
      return "PROG (appairage)";
    default:
      return "?";
  }
}

void printHelp() {
  Serial.println();
  Serial.println(F("=== RTS Somfy Controller ==="));
  Serial.println(F("Commandes (valider par Entree) :"));
  Serial.println(F("  <canal><action>, canaux :"));
  for (size_t i = 0; i < channelCount(); i++) {
    Serial.print(F("     "));
    Serial.print(channelAt(i).cliKey);
    Serial.print(F(" = "));
    Serial.println(channelAt(i).name);
  }
  Serial.println(F("  actions :"));
  Serial.println(F("     u = monter (Up)"));
  Serial.println(F("     d = descendre (Down)"));
  Serial.println(F("     s = bouton My : stop si en mouvement,"));
  Serial.println(F("         position favorite si a l'arret"));
  Serial.println(F("     p = appairage (Prog) — voir docs/PAIRING.md"));
  Serial.println(F("  check    : verifier la liaison SPI avec le CC1101"));
  Serial.println(F("  status   : etat radio/reseau + rolling codes"));
  Serial.println(F("  config   : portail de configuration WiFi/MQTT"));
  Serial.println(F("  netreset : effacer la config reseau et redemarrer"));
  Serial.println(F("  help     : afficher cette aide"));
  if (channelCount() > 0) {
    Serial.print(F("Exemple : "));
    Serial.print(channelAt(0).cliKey);
    Serial.println(F("u pour monter le premier canal"));
  }
  Serial.println(F("Gestion des canaux (ajout/suppression) : page /config"
                   " de l'interface web."));
  Serial.println(F("NB : RTS est unidirectionnel, le seul accuse de reception"));
  Serial.println(F("     possible est le mouvement du volet."));
  Serial.println();
}

// Lit (sans le consommer) le prochain rolling code stocke en NVS.
// Il doit s'incrementer a chaque envoi et survivre aux reboots ;
// sinon, la persistance NVS est en cause.
uint16_t peekNextRollingCode(size_t index) {
  Preferences prefs;
  uint16_t code = 0;  // 0 = cle pas encore creee (premier envoi a venir)
  if (prefs.begin(NVS_NAMESPACE, /*readOnly=*/true)) {
    code = prefs.getUShort(channelAt(index).id.c_str(), code);
    prefs.end();
  }
  return code;
}

bool checkRadio() {
  radioOk = radio.isConnected();
  if (radioOk) {
    Serial.print(F("[OK] CC1101 detecte (VERSION = 0x"));
    Serial.print(radio.version(), HEX);
    Serial.println(F("), liaison SPI fonctionnelle."));
  } else {
    Serial.println(F("[ERREUR] CC1101 introuvable ! Verifiez le cablage SPI"
                     " (SCK/MISO/MOSI/CSN) et l'alimentation 3,3 V."));
  }
  updateLed();
  return radioOk;
}

void transmit(size_t index, Command command) {
  // Controle SPI juste avant d'emettre : si le CC1101 ne repond plus,
  // la trame ne partirait pas — autant le dire clairement.
  radioOk = radio.isConnected();
  if (!radioOk) {
    Serial.println(F("[ATTENTION] CC1101 muet au moment de l'envoi : la trame"
                     " ne partira probablement pas ! Verifiez le cablage puis"
                     " tapez 'check'."));
  }

  Serial.print(channelAt(index).name);
  Serial.print(F(" -> "));
  Serial.print(commandLabel(command));
  Serial.print(F(" | telecommande 0x"));
  Serial.print(channelAt(index).address, HEX);
  Serial.print(F(" | rolling code "));
  Serial.println(peekNextRollingCode(index));

  // Flash distinctif : violet pour un appairage (PROG), bleu sinon.
  if (command == Command::Prog) {
    ledFlash(8, 0, 8, 600);
  } else {
    ledFlash(0, 0, 10, 250);
  }
  updateLed();

  digitalWrite(PIN_CC1101_GDO0, LOW);
  radio.setTx();
  remotes[index]->sendCommand(command);
  radio.setIdle();
  digitalWrite(PIN_CC1101_GDO0, LOW);

  Serial.println(F("Trame envoyee."));
}

void printStatus() {
  Serial.println();
  Serial.println(F("--- Etat ---"));
  if (radio.isConnected()) {
    Serial.print(F("Radio : CC1101 OK (VERSION = 0x"));
    Serial.print(radio.version(), HEX);
    Serial.print(F("), "));
    Serial.print(CC1101_FREQUENCY_MHZ, 2);
    Serial.println(F(" MHz"));
  } else {
    Serial.println(F("Radio : CC1101 INTROUVABLE (verifier le cablage SPI)"));
  }
  haMqttPrintStatus();
  for (size_t i = 0; i < channelCount(); i++) {
    Serial.print(channelAt(i).name);
    Serial.print(F(" ("));
    Serial.print(channelAt(i).id);
    Serial.print(F(") : telecommande 0x"));
    Serial.print(channelAt(i).address, HEX);
    Serial.print(F(", prochain rolling code "));
    Serial.println(peekNextRollingCode(i));
  }
  Serial.println();
}

// Appui long sur le bouton de configuration -> rouvre le portail WiFi.
// Seule façon de reconfigurer le WiFi sans câble après un changement de
// box (l'appareil ne bascule plus jamais en portail tout seul).
void checkConfigButton() {
  if (PIN_CONFIG_BUTTON < 0) {
    return;
  }
  static unsigned long pressedSince = 0;
  static bool handled = false;
  const bool down = digitalRead(PIN_CONFIG_BUTTON) == LOW;  // actif bas
  if (!down) {
    pressedSince = 0;
    handled = false;
    return;
  }
  if (pressedSince == 0) {
    pressedSince = millis();
  } else if (!handled && millis() - pressedSince >= CONFIG_BUTTON_HOLD_MS) {
    handled = true;
    Serial.println(F("[Config] Bouton maintenu : ouverture du portail WiFi."));
    webUiStop();  // le portail a besoin du port 80
    haMqttStartConfigPortal();
  }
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
  if (line == "status") {
    printStatus();
    return;
  }
  if (line == "config") {
    webUiStop();  // le portail a besoin du port 80
    haMqttStartConfigPortal();
    return;
  }
  if (line == "netreset") {
    haMqttResetNetwork();
    return;
  }

  if (line.length() == 2) {
    const int found = channelIndexByKey(line[0]);
    if (found >= 0) {
      const size_t index = static_cast<size_t>(found);
      switch (line[1]) {
        case 'u':
          transmit(index, Command::Up);
          return;
        case 'd':
          transmit(index, Command::Down);
          return;
        case 's':
        case 'm':
          transmit(index, Command::My);
          return;
        case 'p':
          transmit(index, Command::Prog);
          return;
        default:
          break;
      }
    }
  }

  Serial.println(F("Commande inconnue — tapez 'help'."));
}

}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(500);  // laisse le temps au port série de s'établir

  renderLed(0, 0, 0);  // éteint la couleur aléatoire du boot

  if (PIN_CONFIG_BUTTON >= 0) {
    pinMode(PIN_CONFIG_BUTTON, INPUT_PULLUP);
  }

  // Crée l'espace NVS s'il n'existe pas encore, pour que les lectures
  // de peekNextRollingCode ne loguent pas "nvs_open failed: NOT_FOUND".
  {
    Preferences prefs;
    prefs.begin(NVS_NAMESPACE, /*readOnly=*/false);
    prefs.end();
  }

  channelsSetup();  // charge la liste des canaux (ou importe l'usine)
  channelsSetOnChange(onChannelsChanged);
  rebuildRemotes();

  if (!radio.begin(CC1101_FREQUENCY_MHZ, PIN_CC1101_SCK, PIN_CC1101_MISO,
                   PIN_CC1101_MOSI)) {
    Serial.println(F("[ERREUR] Init radio echouee."));
  }
  checkRadio();
  haMqttSetup(transmit);  // les commandes MQTT passent par transmit()
  webUiSetup(transmit, radioStatusForWeb);  // idem pour l'interface web

  // Watchdog : redémarre l'ESP32 si loop() se fige > WDT_TIMEOUT_S.
  // Ajouté APRÈS haMqttSetup (dont l'autoConnect peut bloquer au boot).
  esp_task_wdt_init(WDT_TIMEOUT_S, /*panic=*/true);
  esp_task_wdt_add(NULL);  // surveille la tâche loop()

  printHelp();
}

void loop() {
  esp_task_wdt_reset();  // « je suis vivant » — évite le reboot watchdog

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

  // Surveillance continue de la liaison SPI. Anti-rebond : 3 échecs
  // consécutifs (~1,5 s) avant de déclarer la radio perdue, un seul
  // succès pour la déclarer de retour. La LED suit via updateLed().
  if (millis() - lastRadioPoll >= 500) {
    lastRadioPoll = millis();
    if (radio.isConnected()) {
      radioMissCount = 0;
    } else if (radioMissCount < 3) {
      radioMissCount++;
    }
    const bool okDebounced = (radioMissCount < 3);
    if (okDebounced != radioOk) {
      radioOk = okDebounced;
      Serial.println(radioOk ? F("[INFO] CC1101 de retour (SPI OK).")
                             : F("[INFO] CC1101 perdu (SPI muet) !"));
    }
  }

  checkConfigButton();
  updateLed();  // rafraîchit la LED d'état (clignotements, flashs)
  haMqttLoop();
  webUiLoop();
}
