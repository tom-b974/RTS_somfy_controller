#pragma once

#include <Arduino.h>
#include <SomfyRemote.h>

/**
 * Réseau : WiFi (portail captif) + MQTT vers Home Assistant.
 *
 * - WiFi et broker MQTT configurés via le portail captif WiFiManager
 *   (réseau CONFIG_AP_SSID, page 192.168.4.1) et persistés en NVS —
 *   aucun identifiant dans le code.
 * - Connexions non bloquantes avec reconnexion automatique : la CLI
 *   série reste utilisable en permanence. Si le WiFi devient
 *   introuvable (box changée...), le portail se rouvre tout seul.
 * - Découverte MQTT Home Assistant : publie une entité `cover` par
 *   canal de la table CHANNELS (config.h), regroupées dans un appareil.
 * - Disponibilité online/offline via LWT.
 * - MQTT optionnel : champ « broker » vide dans le portail = contrôle
 *   par interface web / API HTTP uniquement.
 */

// Appelée à la réception d'une commande MQTT valide.
// channel : indice dans la table CHANNELS (config.h).
using ShutterCommandHandler = void (*)(size_t channel, Command command);

void haMqttSetup(ShutterCommandHandler handler);
void haMqttLoop();
bool haMqttIsConnected();
void haMqttPrintStatus();

// Ouvre le portail de configuration à la demande (commande série `config`
// ou bouton « Changer de WiFi » de l'interface web).
// IMPORTANT : appeler webUiStop() avant — le portail utilise le port 80.
void haMqttStartConfigPortal();
// Portail de configuration actuellement ouvert ?
bool haMqttIsPortalActive();
// WiFi station actuellement connecté ?
bool haMqttWifiConnected();
// Efface WiFi + MQTT (PAS les rolling codes) puis redémarre (`netreset`)
void haMqttResetNetwork();

// Republication de la découverte HA (après ajout/renommage de canal)
void haMqttRefreshDiscovery();
// Retire l'entité HA d'un canal supprimé (payload retenu vide)
void haMqttRemoveChannelDiscovery(const String &id);

// Lecture/écriture de la configuration MQTT (utilisées par la page
// ⚙ Réseau de l'interface web ; l'écriture persiste en NVS et
// reconnecte MQTT à chaud)
String haMqttGetHost();
uint16_t haMqttGetPort();
String haMqttGetUser();
String haMqttGetPassword();
void haMqttSetConfig(const String &host, uint16_t port, const String &user,
                     const String &password);
