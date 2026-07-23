# Contribuer

Merci de votre intérêt ! Ce projet est un contrôleur domotique personnel,
mais les contributions sont bienvenues.

## Signaler un problème

Ouvrez une *issue* avec : votre matériel (carte, module radio, révision),
les logs du moniteur série (115200 bauds) et les étapes pour reproduire.

## Proposer une modification

1. Fork + branche depuis `main` (`git checkout -b ma-modification`).
2. La compilation doit passer : `pio run` (la CI le vérifie sur chaque PR).
3. Style : celui du code existant (C++ Arduino, commentaires en français,
   config centralisée dans `include/config.h`).
4. Documentation utilisateur en **français**, dans `docs/`.
5. Ouvrez la *pull request* en décrivant le pourquoi.

## Points d'attention spécifiques

- Aucun identifiant en dur : WiFi et MQTT passent par le portail captif
  et la NVS (namespace `netcfg`), jamais par le code.
- Les `REMOTE_ADDRESSES` et `CHANNEL_IDS` de `config.h` ne doivent pas
  changer : cela désynchroniserait les volets déjà appairés des
  utilisateurs (rolling codes, NVS namespace `somfy`).
- CAO : committer la source (`.f3d`) **et** l'export `.step`, plus les
  STL regénérés — voir [hardware/README.md](hardware/README.md).
