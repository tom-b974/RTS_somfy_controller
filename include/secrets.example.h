#pragma once

// ============================================================
// Secrets locaux — MODÈLE
//
// Copiez ce fichier vers include/secrets.h (git-ignoré) et renseignez
// vos valeurs. Rien ici n'est versionné : vos secrets restent locaux.
//
// Seul secret du projet : le mot de passe des mises à jour OTA (flash
// par WiFi sur le réseau local). Doit correspondre à la variable
// d'environnement OTA_PASSWORD utilisée par `pio run -e ota -t upload`
// (voir README). Laisser non défini -> OTA sans mot de passe.
// ============================================================

#define OTA_PASSWORD "choisissez-un-mot-de-passe-robuste"
