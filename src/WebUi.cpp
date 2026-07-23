#include "WebUi.h"

#include <WebServer.h>
#include <WiFi.h>

#include "Channels.h"
#include "config.h"

namespace {

WebServer server(80);
ShutterCommandHandler commandHandler = nullptr;
RadioStatusProvider radioStatusProvider = nullptr;
bool started = false;
// Demande d'ouverture du portail reçue : traitée dans webUiLoop, hors du
// handler HTTP, pour que la réponse parte avant l'arrêt du serveur.
bool portalRequested = false;

// Échappe une valeur pour un attribut value="..." HTML
String htmlEscape(const String &value) {
  String out = value;
  out.replace("&", "&amp;");
  out.replace("\"", "&quot;");
  out.replace("<", "&lt;");
  return out;
}

String buildPage() {
  String page = F(
      "<!doctype html><html lang=fr><head><meta charset=utf-8>"
      "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
      "<title>RTS Somfy Controller</title><style>"
      "body{font-family:system-ui,sans-serif;max-width:420px;margin:20px auto;"
      "padding:0 12px;background:#fafafa}h1{font-size:1.25em}"
      ".r{display:flex;align-items:center;gap:8px;margin:10px 0}"
      ".r span{flex:1}"
      "button{font-size:1.15em;padding:10px 14px;border:1px solid #ccc;"
      "border-radius:8px;background:#fff;cursor:pointer}"
      "button:active{background:#ddd}"
      ".p{font-size:.75em;color:#999;border:none;background:none}"
      "footer{margin-top:24px;font-size:.8em;color:#888}"
      "</style></head><body><h1>&#127968; RTS Somfy Controller</h1>");
  for (size_t i = 0; i < channelCount(); i++) {
    page += F("<div class=r><span>");
    page += htmlEscape(channelAt(i).name);
    page += F("</span>");
    const String &id = channelAt(i).id;
    page += String(F("<button onclick=\"c('")) + id + F("','up')\">&#9650;</button>");
    page += String(F("<button onclick=\"c('")) + id + F("','stop')\">&#9632;</button>");
    page += String(F("<button onclick=\"c('")) + id + F("','down')\">&#9660;</button>");
    page += String(F("<button class=p onclick=\"c('")) + id + F("','prog')\">prog</button>");
    page += F("</div>");
  }
  if (channelCount() == 0) {
    page += F("<p>Aucun canal — ajoutez votre premier volet dans"
              " <a href=/config>&#9881; reseau</a>.</p>");
  }
  page += F(
      "<footer>Appairage : mode PROG sur la telecommande d'origine, puis"
      " &laquo; prog &raquo; (docs/PAIRING.md) &middot;"
      " <a href=/api/status>status</a> &middot;"
      " <a href=/config>&#9881; reseau</a></footer>"
      "<script>function c(ch,a){if(a=='prog'&&!confirm('Envoyer PROG a '"
      "+ch+' ?'))return;fetch('/api/cmd?ch='+ch+'&a='+a,{method:'POST'})}"
      "</script></body></html>");
  return page;
}

String buildConfigPage() {
  String page = F(
      "<!doctype html><html lang=fr><head><meta charset=utf-8>"
      "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
      "<title>Reseau — RTS Somfy Controller</title><style>"
      "body{font-family:system-ui,sans-serif;max-width:420px;margin:20px auto;"
      "padding:0 12px;background:#fafafa}h1{font-size:1.25em}"
      "label{display:block;margin:12px 0 4px;font-size:.9em;color:#555}"
      "input{width:100%;box-sizing:border-box;font-size:1em;padding:8px;"
      "border:1px solid #ccc;border-radius:8px}"
      "button{font-size:1em;padding:10px 16px;border:1px solid #ccc;"
      "border-radius:8px;background:#fff;cursor:pointer;margin-top:14px}"
      ".warn{border-color:#e0a000}"
      ".row{display:flex;gap:6px;align-items:center;margin:8px 0}"
      ".row form{display:flex;gap:6px;flex:1;margin:0}"
      ".row button{margin-top:0;padding:8px 12px}"
      "h2{font-size:1em;margin-top:28px}"
      "footer{margin-top:24px;font-size:.8em;color:#888}"
      "</style></head><body><h1>&#9881; Reglages</h1>"
      "<h2>Canaux (volets, generales)</h2>");

  // Un canal par ligne : renommage (champ + ✓) et suppression (✕)
  for (size_t i = 0; i < channelCount(); i++) {
    const String id = htmlEscape(channelAt(i).id);
    page += F("<div class=row>");
    page += String(F("<form method=post action=/api/channels/rename>"
                     "<input type=hidden name=id value=\"")) +
            id + F("\"><input name=name value=\"") +
            htmlEscape(channelAt(i).name) +
            F("\"><button title=\"Renommer\">&#10003;</button></form>");
    page += String(F("<form method=post action=/api/channels/del "
                     "onsubmit=\"return confirm('Supprimer ce canal ?"
                     " Le volet devra etre re-appaire s&#39;il est"
                     " recree.')\"><input type=hidden name=id value=\"")) +
            id + F("\"><button class=warn title=\"Supprimer\">"
                   "&#10005;</button></form>");
    page += F("</div>");
  }
  page += F(
      "<form method=post action=/api/channels/add class=row>"
      "<input name=name placeholder=\"Nom du nouveau canal (ex. Volet"
      " cuisine)\"><button>Ajouter</button></form>"
      "<p style=\"font-size:.8em;color:#888\">Apres un ajout : appairez le"
      " canal au volet (bouton PROG de la telecommande d&#39;origine puis"
      " &laquo; prog &raquo; sur la page volets).</p>"
      "<h2>Broker MQTT (Home Assistant)</h2>");
  page += F(
      "<form method=post action=/api/netcfg>"
      "<label>Adresse du broker (IP du Raspberry, vide = MQTT desactive)"
      "</label><input name=host value=\"");
  page += htmlEscape(haMqttGetHost());
  page += F("\"><label>Port</label><input name=port value=\"");
  page += String(haMqttGetPort());
  page += F("\"><label>Utilisateur</label><input name=user value=\"");
  page += htmlEscape(haMqttGetUser());
  page += F("\"><label>Mot de passe</label>"
            "<input type=password name=pass value=\"");
  page += htmlEscape(haMqttGetPassword());
  page += F(
      "\"><button>Enregistrer</button></form>"
      "<h2 style=\"font-size:1em;margin-top:28px\">WiFi</h2>"
      "<form method=post action=/api/portal onsubmit=\"return confirm("
      "'L&#39;ESP32 va couper le WiFi et creer le reseau RTS-Somfy-Config"
      " pour le reconfigurer. Continuer ?')\">"
      "<button class=warn>Changer de reseau WiFi (portail)</button></form>"
      "<footer><a href=/>&larr; retour aux volets</a></footer>"
      "</body></html>");
  return page;
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", buildPage());
}

void handleConfigPage() {
  server.send(200, "text/html; charset=utf-8", buildConfigPage());
}

void handleNetcfgSave() {
  const long port = server.arg("port").toInt();
  haMqttSetConfig(server.arg("host"),
                  (port > 0 && port <= 65535) ? static_cast<uint16_t>(port)
                                              : 1883,
                  server.arg("user"), server.arg("pass"));
  server.send(200, "text/html; charset=utf-8",
              F("<!doctype html><meta charset=utf-8>"
                "<meta name=viewport content=\"width=device-width\">"
                "<body style=\"font-family:system-ui;max-width:420px;"
                "margin:20px auto;padding:0 12px\">"
                "<p>&#9989; Enregistre. MQTT se reconnecte...</p>"
                "<p><a href=/config>&larr; reseau</a> &middot;"
                " <a href=/>volets</a></p></body>"));
}

void redirectToConfig() {
  server.sendHeader("Location", "/config");
  server.send(303, "text/plain", "");
}

void handleChannelAdd() {
  if (!channelAdd(server.arg("name"))) {
    server.send(400, "text/plain",
                "Ajout impossible (nom vide ou liste pleine)");
    return;
  }
  redirectToConfig();
}

void handleChannelRename() {
  const int index = channelIndexById(server.arg("id"));
  if (index < 0 ||
      !channelRename(static_cast<size_t>(index), server.arg("name"))) {
    server.send(400, "text/plain", "Renommage impossible");
    return;
  }
  redirectToConfig();
}

void handleChannelDelete() {
  const String id = server.arg("id");
  const int index = channelIndexById(id);
  if (index < 0) {
    server.send(404, "text/plain", "Canal inconnu");
    return;
  }
  // Retire l'entité HA AVANT la suppression (l'id doit encore exister)
  haMqttRemoveChannelDiscovery(id);
  channelRemove(static_cast<size_t>(index));
  redirectToConfig();
}

void handlePortalRequest() {
  server.send(200, "text/html; charset=utf-8",
              F("<!doctype html><meta charset=utf-8>"
                "<meta name=viewport content=\"width=device-width\">"
                "<body style=\"font-family:system-ui;max-width:420px;"
                "margin:20px auto;padding:0 12px\">"
                "<p>&#128246; Portail ouvert : connectez-vous au WiFi"
                " <b>RTS-Somfy-Config</b> puis ouvrez"
                " <b>http://192.168.4.1/</b></p></body>"));
  portalRequested = true;  // traite dans webUiLoop, apres la reponse
}

void handleCmd() {
  const String ch = server.arg("ch");
  const String a = server.arg("a");

  for (size_t i = 0; i < channelCount(); i++) {
    if (ch != channelAt(i).id) {
      continue;
    }

    Command command;
    if (a == "up") {
      command = Command::Up;
    } else if (a == "down") {
      command = Command::Down;
    } else if (a == "stop" || a == "my") {
      command = Command::My;
    } else if (a == "prog") {
      command = Command::Prog;
    } else {
      server.send(400, "application/json",
                  "{\"ok\":false,\"error\":\"action inconnue\"}");
      return;
    }

    Serial.print(F("[Web] Commande "));
    Serial.print(a);
    Serial.print(F(" recue pour "));
    Serial.println(channelAt(i).id);
    if (commandHandler != nullptr) {
      commandHandler(i, command);
    }
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }

  server.send(404, "application/json",
              "{\"ok\":false,\"error\":\"canal inconnu\"}");
}

void handleStatus() {
  String json = F("{\"version\":\"");
  json += FIRMWARE_VERSION;
  json += F("\",\"radioOk\":");
  json += (radioStatusProvider != nullptr && radioStatusProvider()) ? F("true")
                                                                    : F("false");
  json += F(",\"channels\":[");
  for (size_t i = 0; i < channelCount(); i++) {
    if (i > 0) {
      json += ',';
    }
    json += F("{\"id\":\"");
    json += channelAt(i).id;
    json += F("\",\"name\":\"");
    json += channelAt(i).name;
    json += F("\"}");
  }
  json += F("]}");
  server.send(200, "application/json", json);
}

}  // namespace

void webUiSetup(ShutterCommandHandler handler, RadioStatusProvider radioStatus) {
  commandHandler = handler;
  radioStatusProvider = radioStatus;
}

void webUiLoop() {
  // Ouverture du portail demandée depuis la page /config : on libère le
  // port 80 AVANT de démarrer le portail (sinon son serveur ne peut pas
  // s'y attacher et le téléphone ne voit jamais la page).
  if (portalRequested) {
    portalRequested = false;
    webUiStop();
    haMqttStartConfigPortal();
    return;
  }

  // Le portail de configuration (WiFiManager) utilise aussi le port 80 :
  // on reste coupé tant qu'il est actif (même si le WiFi maison est
  // toujours connecté en parallèle), et quand le WiFi tombe.
  if (haMqttIsPortalActive() ||
      (started && WiFi.status() != WL_CONNECTED)) {
    webUiStop();
    return;
  }

  if (!started) {
    if (WiFi.status() != WL_CONNECTED) {
      return;  // démarrage paresseux : on attend le WiFi
    }
    server.on("/", handleRoot);
    server.on("/config", handleConfigPage);
    server.on("/api/cmd", HTTP_POST, handleCmd);
    server.on("/api/channels/add", HTTP_POST, handleChannelAdd);
    server.on("/api/channels/rename", HTTP_POST, handleChannelRename);
    server.on("/api/channels/del", HTTP_POST, handleChannelDelete);
    server.on("/api/netcfg", HTTP_POST, handleNetcfgSave);
    server.on("/api/portal", HTTP_POST, handlePortalRequest);
    server.on("/api/status", handleStatus);
    server.onNotFound([]() {
      server.sendHeader("Location", "/");
      server.send(302, "text/plain", "");
    });
    server.begin();
    started = true;
    Serial.print(F("[Web] Interface disponible sur http://"));
    Serial.print(WiFi.localIP());
    Serial.println(F("/"));
  }
  server.handleClient();
}

void webUiStop() {
  if (started) {
    server.stop();
    started = false;
    Serial.println(F("[Web] Interface arretee (port 80 libere)."));
  }
}
