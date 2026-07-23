#pragma once

#include <Arduino.h>
#include <SomfyRemote.h>

#include "HaMqtt.h"  // ShutterCommandHandler

/**
 * Interface web embarquée + API HTTP (port 80) — contrôle des volets
 * sans Home Assistant ni broker MQTT, depuis un navigateur ou n'importe
 * quel client HTTP du réseau local.
 *
 *   GET  /             page de contrôle (boutons monter/stop/descendre)
 *   POST /api/cmd?ch=<canal>&a=<up|down|stop|prog>
 *   GET  /api/status   état radio + liste des canaux (JSON)
 *
 * Démarre automatiquement dès que le WiFi est connecté (portail captif,
 * voir HaMqtt.h). Aucune authentification : réseau local uniquement,
 * ne pas exposer sur Internet.
 */

using RadioStatusProvider = bool (*)();

void webUiSetup(ShutterCommandHandler handler, RadioStatusProvider radioStatus);
void webUiLoop();
// Libère le port 80 (obligatoire avant d'ouvrir le portail WiFiManager)
void webUiStop();
