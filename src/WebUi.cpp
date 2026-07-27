#include "WebUi.h"

#include <Preferences.h>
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

// --------------------------------------------------------------
// Internationalisation : tous les textes de l'interface web.
// La langue est choisie sur la page Réglages et persistée en NVS.
// --------------------------------------------------------------
struct UiText {
  const char *shuttersTitle;
  const char *settingsBtn;
  const char *noChannel;
  const char *noticeSummary;
  const char *noticeControlH;
  const char *noticeControl;
  const char *noticePairH;
  const char *noticePair;
  const char *noticeManageH;
  const char *noticeManage;
  const char *noticeHaH;
  const char *noticeHa;
  const char *noticeLedH;
  const char *noticeLed;
  const char *stateLink;
  const char *backBtn;
  const char *channelsH;
  const char *channelsHint;
  const char *renameTitle;
  const char *deleteTitle;
  const char *deleteConfirm;
  const char *addPlaceholder;
  const char *addBtn;
  const char *addHint;
  const char *haH;
  const char *haHint;
  const char *brokerLabel;
  const char *portLabel;
  const char *userLabel;
  const char *passLabel;
  const char *saveBtn;
  const char *wifiH;
  const char *wifiHint;
  const char *wifiBtn;
  const char *wifiConfirm;
  const char *langH;
  const char *savedMsg;
  const char *portalMsg;
  const char *progConfirm;
};

const UiText TEXT_FR = {
    /*shuttersTitle*/ "Volets",
    /*settingsBtn*/ "&#9881; R&eacute;glages",
    /*noChannel*/ "Aucun canal — ajoutez votre premier volet via"
                  " &#9881; R&eacute;glages.",
    /*noticeSummary*/ "&#128214; Notice d'utilisation",
    /*noticeControlH*/ "Piloter",
    /*noticeControl*/ "&#9650; monter &middot; &#9660; descendre &middot;"
                      " &#9632; stop en mouvement, position favorite"
                      " &agrave; l'arr&ecirc;t.",
    /*noticePairH*/ "Appairer un volet",
    /*noticePair*/ "1. Maintenez le bouton PROG au dos de la"
                   " t&eacute;l&eacute;commande Somfy d'origine (~3 s) :"
                   " le volet fait un bref va-et-vient.<br>"
                   "2. Dans les 2 minutes, appuyez sur &laquo; prog"
                   " &raquo; sur la ligne du volet ci-dessus.<br>"
                   "3. Le volet refait un va-et-vient : il est"
                   " appair&eacute;.",
    /*noticeManageH*/ "Ajouter, renommer ou supprimer un volet",
    /*noticeManage*/ "Bouton &#9881; R&eacute;glages, en haut de page.",
    /*noticeHaH*/ "Home Assistant",
    /*noticeHa*/ "Renseignez le broker MQTT dans &#9881;"
                 " R&eacute;glages : les volets apparaissent"
                 " automatiquement.",
    /*noticeLedH*/ "Voyant lumineux",
    /*noticeLed*/ "&#128994; Vert fixe : pr&ecirc;t (radio et WiFi"
                  " connect&eacute;s)<br>"
                  "&#128992; Orange clignotant : WiFi non"
                  " connect&eacute;<br>"
                  "&#128309; Bleu clignotant : mode configuration"
                  " (r&eacute;seau RTS-Somfy-Config ouvert)<br>"
                  "&#128308; Rouge fixe : probl&egrave;me radio (module"
                  " CC1101, v&eacute;rifier le c&acirc;blage)<br>"
                  "&#128309; Flash bleu : commande envoy&eacute;e<br>"
                  "&#128995; Flash violet : appairage (PROG)"
                  " envoy&eacute;",
    /*stateLink*/ "&eacute;tat",
    /*backBtn*/ "&larr; Volets",
    /*channelsH*/ "Canaux",
    /*channelsHint*/ "Un canal par volet, plus d'&eacute;ventuelles"
                     " g&eacute;n&eacute;rales (un canal appair&eacute;"
                     " sur plusieurs volets).",
    /*renameTitle*/ "Renommer",
    /*deleteTitle*/ "Supprimer",
    /*deleteConfirm*/ "Supprimer ce canal ? Le volet devra etre"
                      " re-appaire s&#39;il est recree.",
    /*addPlaceholder*/ "Nom du nouveau volet (ex. Volet cuisine)",
    /*addBtn*/ "Ajouter",
    /*addHint*/ "Apr&egrave;s un ajout, appairez le volet : bouton PROG"
                " de la t&eacute;l&eacute;commande d'origine (~3 s),"
                " puis &laquo; prog &raquo; sur la page Volets."
                " Supprimer un canal le retire de Home Assistant ; il"
                " devra &ecirc;tre r&eacute;-appair&eacute; s'il est"
                " recr&eacute;&eacute;.",
    /*haH*/ "Home Assistant (broker MQTT)",
    /*haHint*/ "Adresse du broker MQTT — en g&eacute;n&eacute;ral l'IP"
               " du Raspberry Home Assistant. Laissez vide si vous"
               " n'utilisez pas MQTT.",
    /*brokerLabel*/ "Adresse du broker",
    /*portLabel*/ "Port",
    /*userLabel*/ "Utilisateur",
    /*passLabel*/ "Mot de passe",
    /*saveBtn*/ "Enregistrer",
    /*wifiH*/ "WiFi",
    /*wifiHint*/ "L'appareil cr&eacute;e le r&eacute;seau"
                 " <b>RTS-Somfy-Config</b> : connectez-vous-y avec votre"
                 " t&eacute;l&eacute;phone pour choisir le nouveau"
                 " r&eacute;seau. Astuce : si vous avez chang&eacute; de"
                 " box et ne pouvez plus atteindre cette page, maintenez"
                 " le bouton de l'appareil 3 s pour rouvrir ce portail.",
    /*wifiBtn*/ "Changer de r&eacute;seau WiFi",
    /*wifiConfirm*/ "Le WiFi actuel va etre coupe et le reseau"
                    " RTS-Somfy-Config cree. Continuer ?",
    /*langH*/ "Langue / Language",
    /*savedMsg*/ "&#9989; Enregistr&eacute;. MQTT se reconnecte...",
    /*portalMsg*/ "&#128246; Portail ouvert : connectez-vous au WiFi"
                  " <b>RTS-Somfy-Config</b> puis ouvrez"
                  " <b>http://192.168.4.1/</b>",
    /*progConfirm*/ "Envoyer PROG a ",
};

const UiText TEXT_EN = {
    /*shuttersTitle*/ "Shutters",
    /*settingsBtn*/ "&#9881; Settings",
    /*noChannel*/ "No channel yet — add your first shutter via"
                  " &#9881; Settings.",
    /*noticeSummary*/ "&#128214; User guide",
    /*noticeControlH*/ "Control",
    /*noticeControl*/ "&#9650; open &middot; &#9660; close &middot;"
                      " &#9632; stop while moving, favourite position"
                      " when stopped.",
    /*noticePairH*/ "Pair a shutter",
    /*noticePair*/ "1. Press and hold the PROG button on the back of the"
                   " original Somfy remote (~3 s): the shutter briefly"
                   " jogs up and down.<br>"
                   "2. Within 2 minutes, press &ldquo;prog&rdquo; on the"
                   " shutter's row above.<br>"
                   "3. The shutter jogs again: it is paired.",
    /*noticeManageH*/ "Add, rename or delete a shutter",
    /*noticeManage*/ "&#9881; Settings button, top of page.",
    /*noticeHaH*/ "Home Assistant",
    /*noticeHa*/ "Set the MQTT broker in &#9881; Settings: the shutters"
                 " appear automatically.",
    /*noticeLedH*/ "Status light",
    /*noticeLed*/ "&#128994; Solid green: ready (radio and WiFi"
                  " connected)<br>"
                  "&#128992; Blinking orange: WiFi not connected<br>"
                  "&#128309; Blinking blue: configuration mode"
                  " (RTS-Somfy-Config network open)<br>"
                  "&#128308; Solid red: radio problem (CC1101 module,"
                  " check the wiring)<br>"
                  "&#128309; Blue flash: command sent<br>"
                  "&#128995; Purple flash: pairing (PROG) sent",
    /*stateLink*/ "status",
    /*backBtn*/ "&larr; Shutters",
    /*channelsH*/ "Channels",
    /*channelsHint*/ "One channel per shutter, plus optional group"
                     " channels (one channel paired with several"
                     " shutters).",
    /*renameTitle*/ "Rename",
    /*deleteTitle*/ "Delete",
    /*deleteConfirm*/ "Delete this channel? The shutter will need to be"
                      " paired again if recreated.",
    /*addPlaceholder*/ "New shutter name (e.g. Kitchen shutter)",
    /*addBtn*/ "Add",
    /*addHint*/ "After adding, pair the shutter: PROG button on the"
                " original remote (~3 s), then &ldquo;prog&rdquo; on the"
                " Shutters page. Deleting a channel removes it from Home"
                " Assistant; it will need pairing again if recreated.",
    /*haH*/ "Home Assistant (MQTT broker)",
    /*haHint*/ "MQTT broker address — usually the IP of the Home"
               " Assistant Raspberry Pi. Leave empty if you don't use"
               " MQTT.",
    /*brokerLabel*/ "Broker address",
    /*portLabel*/ "Port",
    /*userLabel*/ "Username",
    /*passLabel*/ "Password",
    /*saveBtn*/ "Save",
    /*wifiH*/ "WiFi",
    /*wifiHint*/ "The device starts the <b>RTS-Somfy-Config</b> network:"
                 " join it with your phone to pick the new WiFi. Tip: if"
                 " you changed router and can't reach this page anymore,"
                 " hold the device button for 3 s to reopen this portal.",
    /*wifiBtn*/ "Change WiFi network",
    /*wifiConfirm*/ "Current WiFi will disconnect and the"
                    " RTS-Somfy-Config network will start. Continue?",
    /*langH*/ "Langue / Language",
    /*savedMsg*/ "&#9989; Saved. MQTT is reconnecting...",
    /*portalMsg*/ "&#128246; Portal open: join the <b>RTS-Somfy-Config</b>"
                  " WiFi then open <b>http://192.168.4.1/</b>",
    /*progConfirm*/ "Send PROG to ",
};

const UiText *T = &TEXT_FR;
constexpr const char *UI_NAMESPACE = "ui";

void loadLanguage() {
  Preferences prefs;
  if (prefs.begin(UI_NAMESPACE, /*readOnly=*/false)) {
    T = (prefs.getString("lang", "fr") == "en") ? &TEXT_EN : &TEXT_FR;
    prefs.end();
  }
}

void saveLanguage(const String &lang) {
  Preferences prefs;
  prefs.begin(UI_NAMESPACE, /*readOnly=*/false);
  prefs.putString("lang", lang == "en" ? "en" : "fr");
  prefs.end();
  loadLanguage();
}

// Échappe une valeur pour un attribut value="..." HTML
String htmlEscape(const String &value) {
  String out = value;
  out.replace("&", "&amp;");
  out.replace("\"", "&quot;");
  out.replace("<", "&lt;");
  return out;
}

// Styles communs aux deux pages
const char COMMON_CSS[] PROGMEM =
    "body{font-family:system-ui,sans-serif;max-width:420px;margin:0 auto;"
    "padding:16px;background:#f4f5f7;color:#222}"
    "header{display:flex;align-items:center;justify-content:space-between;"
    "margin-bottom:12px}h1{font-size:1.2em;margin:0}"
    ".btn{text-decoration:none;color:#222;border:1px solid #ccc;"
    "border-radius:8px;padding:8px 12px;background:#fff;font-size:.9em}"
    ".card{background:#fff;border:1px solid #e3e5e8;border-radius:12px;"
    "padding:12px 14px;margin-bottom:12px}"
    ".hint{font-size:.82em;color:#777;margin:6px 0 0}"
    "h2{font-size:1em;margin:0 0 4px}"
    "label{display:block;margin:12px 0 4px;font-size:.9em;color:#555}"
    "input{width:100%;box-sizing:border-box;font-size:1em;padding:8px;"
    "border:1px solid #ccc;border-radius:8px}"
    "button{font-size:1em;padding:9px 13px;border:1px solid #ccc;"
    "border-radius:8px;background:#fff;cursor:pointer;margin-top:8px}"
    "button:active{background:#e8e8e8}"
    ".warn{border-color:#e0a000}"
    ".row{display:flex;gap:6px;align-items:center;margin:8px 0}"
    ".row form{display:flex;gap:6px;flex:1;margin:0}"
    ".row button{margin-top:0;padding:8px 12px}"
    ".r{display:flex;align-items:center;gap:8px;margin:12px 0}"
    ".r span{flex:1;font-weight:500}"
    ".r button{font-size:1.1em;margin-top:0}"
    ".p{font-size:.72em;color:#999;border:none;background:none}"
    "details{font-size:.9em;color:#444;margin:4px 0 10px}"
    "summary{cursor:pointer;font-weight:600;padding:6px 0}"
    "details b{display:block;margin:10px 0 2px}"
    "footer{margin-top:14px;font-size:.75em;color:#999;text-align:center}"
    "footer a{color:#999}";

String pageHead(const String &title) {
  String head = F(
      "<!doctype html><html><head><meta charset=utf-8>"
      "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
      "<title>");
  head += title;
  head += F("</title><style>");
  head += FPSTR(COMMON_CSS);
  head += F("</style></head><body>");
  return head;
}

String buildPage() {
  String page = pageHead(F("RTS Somfy Controller"));
  page += F("<header><h1>&#127968; ");
  page += T->shuttersTitle;
  page += F("</h1><a class=btn href=/config>");
  page += T->settingsBtn;
  page += F("</a></header><div class=card>");

  for (size_t i = 0; i < channelCount(); i++) {
    page += F("<div class=r><span>");
    page += htmlEscape(channelAt(i).name);
    page += F("</span>");
    const String &id = channelAt(i).id;
    page += String(F("<button onclick=\"c('")) + id +
            F("','up')\">&#9650;</button>");
    page += String(F("<button onclick=\"c('")) + id +
            F("','stop')\">&#9632;</button>");
    page += String(F("<button onclick=\"c('")) + id +
            F("','down')\">&#9660;</button>");
    page += String(F("<button class=p onclick=\"c('")) + id +
            F("','prog')\">prog</button>");
    page += F("</div>");
  }
  if (channelCount() == 0) {
    page += String(F("<p>")) + T->noChannel + F("</p>");
  }

  page += F("</div><details><summary>");
  page += T->noticeSummary;
  page += F("</summary><b>");
  page += T->noticeControlH;
  page += F("</b>");
  page += T->noticeControl;
  page += F("<b>");
  page += T->noticePairH;
  page += F("</b>");
  page += T->noticePair;
  page += F("<b>");
  page += T->noticeManageH;
  page += F("</b>");
  page += T->noticeManage;
  page += F("<b>");
  page += T->noticeHaH;
  page += F("</b>");
  page += T->noticeHa;
  page += F("<b>");
  page += T->noticeLedH;
  page += F("</b>");
  page += T->noticeLed;
  page += F("</details><footer>RTS Somfy Controller ");
  page += FIRMWARE_VERSION;
  page += F(" &middot; <a href=/api/status>");
  page += T->stateLink;
  page += F("</a></footer><script>function c(ch,a){if(a=='prog'&&!confirm('");
  page += T->progConfirm;
  page += F("'+ch+' ?'))return;fetch('/api/cmd?ch='+ch+'&a='+a,"
            "{method:'POST'})}</script></body></html>");
  return page;
}

String buildConfigPage() {
  String page = pageHead(F("RTS Somfy Controller"));
  page += F("<header><h1>");
  page += T->settingsBtn;
  page += F("</h1><a class=btn href=/>");
  page += T->backBtn;
  page += F("</a></header>");

  // --- Canaux ---
  page += F("<div class=card><h2>");
  page += T->channelsH;
  page += F("</h2><p class=hint>");
  page += T->channelsHint;
  page += F("</p>");
  for (size_t i = 0; i < channelCount(); i++) {
    const String id = htmlEscape(channelAt(i).id);
    page += F("<div class=row>");
    page += String(F("<form method=post action=/api/channels/rename>"
                     "<input type=hidden name=id value=\"")) +
            id + F("\"><input name=name value=\"") +
            htmlEscape(channelAt(i).name) + F("\"><button title=\"") +
            T->renameTitle + F("\">&#10003;</button></form>");
    page += String(F("<form method=post action=/api/channels/del "
                     "onsubmit=\"return confirm('")) +
            T->deleteConfirm +
            F("')\"><input type=hidden name=id value=\"") + id +
            F("\"><button class=warn title=\"") + T->deleteTitle +
            F("\">&#10005;</button></form>");
    page += F("</div>");
  }
  page += String(F("<form method=post action=/api/channels/add class=row>"
                   "<input name=name placeholder=\"")) +
          T->addPlaceholder + F("\"><button>") + T->addBtn +
          F("</button></form><p class=hint>") + T->addHint +
          F("</p></div>");

  // --- Broker MQTT / Home Assistant ---
  page += F("<div class=card><h2>");
  page += T->haH;
  page += F("</h2><p class=hint>");
  page += T->haHint;
  page += F("</p><form method=post action=/api/netcfg><label>");
  page += T->brokerLabel;
  page += F("</label><input name=host value=\"");
  page += htmlEscape(haMqttGetHost());
  page += F("\"><label>");
  page += T->portLabel;
  page += F("</label><input name=port value=\"");
  page += String(haMqttGetPort());
  page += F("\"><label>");
  page += T->userLabel;
  page += F("</label><input name=user value=\"");
  page += htmlEscape(haMqttGetUser());
  page += F("\"><label>");
  page += T->passLabel;
  page += F("</label><input type=password name=pass value=\"");
  page += htmlEscape(haMqttGetPassword());
  page += F("\"><button>");
  page += T->saveBtn;
  page += F("</button></form></div>");

  // --- WiFi ---
  page += F("<div class=card><h2>");
  page += T->wifiH;
  page += F("</h2><p class=hint>");
  page += T->wifiHint;
  page += F("</p><form method=post action=/api/portal onsubmit=\"return"
            " confirm('");
  page += T->wifiConfirm;
  page += F("')\"><button class=warn>");
  page += T->wifiBtn;
  page += F("</button></form></div>");

  // --- Langue ---
  page += F("<div class=card><h2>");
  page += T->langH;
  page += F("</h2><div class=row>"
            "<form method=post action=/api/lang>"
            "<input type=hidden name=l value=fr><button>");
  page += (T == &TEXT_FR) ? F("&#10003; Fran&ccedil;ais") : F("Fran&ccedil;ais");
  page += F("</button></form>"
            "<form method=post action=/api/lang>"
            "<input type=hidden name=l value=en><button>");
  page += (T == &TEXT_EN) ? F("&#10003; English") : F("English");
  page += F("</button></form></div></div>");

  page += F("<footer>RTS Somfy Controller ");
  page += FIRMWARE_VERSION;
  page += F("</footer></body></html>");
  return page;
}

String smallPage(const char *message, const char *backHref) {
  String page = pageHead(F("RTS Somfy Controller"));
  page += F("<div class=card><p>");
  page += message;
  page += F("</p><p><a href=");
  page += backHref;
  page += F(">&larr;</a></p></div></body></html>");
  return page;
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", buildPage());
}

void handleConfigPage() {
  server.send(200, "text/html; charset=utf-8", buildConfigPage());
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

void handleNetcfgSave() {
  const long port = server.arg("port").toInt();
  haMqttSetConfig(server.arg("host"),
                  (port > 0 && port <= 65535) ? static_cast<uint16_t>(port)
                                              : 1883,
                  server.arg("user"), server.arg("pass"));
  server.send(200, "text/html; charset=utf-8",
              smallPage(T->savedMsg, "/config"));
}

void handleLangSave() {
  saveLanguage(server.arg("l"));
  redirectToConfig();
}

void handlePortalRequest() {
  server.send(200, "text/html; charset=utf-8", smallPage(T->portalMsg, "/"));
  portalRequested = true;  // traite dans webUiLoop, apres la reponse
}

}  // namespace

void webUiSetup(ShutterCommandHandler handler, RadioStatusProvider radioStatus) {
  commandHandler = handler;
  radioStatusProvider = radioStatus;
  loadLanguage();
}

void webUiLoop() {
  // Ouverture du portail demandée depuis la page Réglages : on libère le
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
    server.on("/api/lang", HTTP_POST, handleLangSave);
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
