#pragma once

#include <Arduino.h>

/**
 * Gestion des canaux (volets, générales) façon « produit fini » :
 * la liste vit en NVS et se modifie depuis l'interface web
 * (ajouter / renommer / supprimer), sans toucher au code.
 *
 * - config.h ne fournit que les canaux d'usine (DEFAULT_CHANNELS),
 *   importés au tout premier démarrage.
 * - Les adresses des nouvelles télécommandes virtuelles sont
 *   auto-générées à partir de la MAC de l'ESP32 (uniques par
 *   appareil), et jamais réutilisées (compteur de slots).
 * - Les touches CLI sont attribuées par position : 1..9, 0, a, b...
 * - Supprimer un canal efface aussi son rolling code : le volet
 *   concerné devra être ré-appairé si le canal est recréé.
 */

struct Channel {
  uint32_t address;
  String id;    // clé NVS du rolling code + suffixe du topic MQTT
  String name;  // nom affiché (HA, web, CLI)
  char cliKey;  // touche CLI, dérivée de la position
};

// Charge la liste depuis la NVS (ou importe DEFAULT_CHANNELS au
// premier démarrage).
void channelsSetup();

// Appelé après chaque modification (ajout/renommage/suppression) —
// le firmware y reconstruit les télécommandes et la découverte HA.
void channelsSetOnChange(void (*callback)());

size_t channelCount();
const Channel &channelAt(size_t index);
int channelIndexById(const String &id);
int channelIndexByKey(char key);

// Retournent false si liste pleine, nom vide ou index invalide.
bool channelAdd(const String &name);
bool channelRename(size_t index, const String &name);
bool channelRemove(size_t index);

// Sauvegarde / restauration de la liste (texte, une ligne
// "id|adresse|nom" par canal). L'import PRÉSERVE les adresses (donc les
// appairages, si les rolling codes existent encore en NVS) et remplace
// toute la liste. Retourne false si rien de valide n'a été importé.
String channelsExport();
bool channelsImport(const String &text);
