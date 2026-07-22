#pragma once

#include <Arduino.h>
#include <SomfyRemote.h>

/**
 * Liaison WiFi + MQTT vers Home Assistant (phase 2).
 *
 * - Connexion WiFi et broker MQTT non bloquantes, avec reconnexion
 *   automatique : la CLI série reste utilisable en permanence.
 * - Découverte MQTT Home Assistant : publie 5 entités `cover`
 *   (4 volets + générale) regroupées dans un appareil.
 * - Disponibilité online/offline via LWT.
 *
 * Si include/secrets.h est absent, toutes ces fonctions compilent
 * en no-op : le firmware fonctionne en CLI série seule.
 */

// Appelée à la réception d'une commande MQTT valide.
// channel : 0..SHUTTER_COUNT-1 = volets, GROUP_INDEX = générale.
using ShutterCommandHandler = void (*)(size_t channel, Command command);

void haMqttSetup(ShutterCommandHandler handler);
void haMqttLoop();
bool haMqttIsConnected();
void haMqttPrintStatus();
