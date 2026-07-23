#include "WebUi.h"

#if __has_include("secrets.h")
#define HAS_SECRETS 1
#else
#define HAS_SECRETS 0
#endif

#if HAS_SECRETS

#include <WebServer.h>
#include <WiFi.h>

#include "config.h"

namespace {

WebServer server(80);
ShutterCommandHandler commandHandler = nullptr;
RadioStatusProvider radioStatusProvider = nullptr;
bool started = false;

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
  for (size_t i = 0; i < REMOTE_COUNT; i++) {
    page += F("<div class=r><span>");
    page += CHANNEL_NAMES[i];
    page += F("</span>");
    const char *id = CHANNEL_IDS[i];
    page += String(F("<button onclick=\"c('")) + id + F("','up')\">&#9650;</button>");
    page += String(F("<button onclick=\"c('")) + id + F("','stop')\">&#9632;</button>");
    page += String(F("<button onclick=\"c('")) + id + F("','down')\">&#9660;</button>");
    page += String(F("<button class=p onclick=\"c('")) + id + F("','prog')\">prog</button>");
    page += F("</div>");
  }
  page += F(
      "<footer>Appairage : mode PROG sur la telecommande d'origine, puis"
      " &laquo; prog &raquo; (docs/PAIRING.md) &middot;"
      " <a href=/api/status>status</a></footer>"
      "<script>function c(ch,a){if(a=='prog'&&!confirm('Envoyer PROG a '"
      "+ch+' ?'))return;fetch('/api/cmd?ch='+ch+'&a='+a,{method:'POST'})}"
      "</script></body></html>");
  return page;
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", buildPage());
}

void handleCmd() {
  const String ch = server.arg("ch");
  const String a = server.arg("a");

  for (size_t i = 0; i < REMOTE_COUNT; i++) {
    if (ch != CHANNEL_IDS[i]) {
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
    Serial.println(CHANNEL_IDS[i]);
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
  for (size_t i = 0; i < REMOTE_COUNT; i++) {
    if (i > 0) {
      json += ',';
    }
    json += F("{\"id\":\"");
    json += CHANNEL_IDS[i];
    json += F("\",\"name\":\"");
    json += CHANNEL_NAMES[i];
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
  // Démarrage paresseux : on attend que le WiFi (géré par HaMqtt) soit là.
  if (!started) {
    if (WiFi.status() != WL_CONNECTED) {
      return;
    }
    server.on("/", handleRoot);
    server.on("/api/cmd", HTTP_POST, handleCmd);
    server.on("/api/status", handleStatus);
    server.begin();
    started = true;
    Serial.print(F("[Web] Interface disponible sur http://"));
    Serial.print(WiFi.localIP());
    Serial.println(F("/"));
  }
  server.handleClient();
}

#else  // !HAS_SECRETS — pas de WiFi, pas d'interface web

void webUiSetup(ShutterCommandHandler, RadioStatusProvider) {}
void webUiLoop() {}

#endif
