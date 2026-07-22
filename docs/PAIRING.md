# Appairage des volets Somfy RTS

Chaque volet est piloté par une **télécommande virtuelle** (adresse 24 bits +
rolling code) définie dans [include/config.h](../include/config.h). Il faut
appairer chaque télécommande virtuelle à son volet, **une seule fois**, comme
on appairerait une télécommande Somfy supplémentaire.

## Prérequis

- Le firmware est flashé et le moniteur série ouvert (`pio device monitor`).
- La commande `check` répond `[OK]` (liaison SPI fonctionnelle).
- Vous avez la **télécommande d'origine** du volet à portée de main.
- Placez le montage à quelques mètres du volet.

## Procédure (à répéter pour chaque volet)

1. Avec la **télécommande d'origine** du volet : appui **long** (~3 s) sur le
   bouton **PROG** au dos, jusqu'à ce que le volet fasse un bref
   **va-et-vient**. Le moteur est alors en mode programmation (~2 minutes).
2. Dans le moniteur série, envoyez la commande d'appairage du volet
   correspondant : `1p` (volet 1), `2p`, `3p` ou `4p`.
3. Le volet refait un bref **va-et-vient** : l'appairage est confirmé.
4. Testez : `1u` (monter), `1d` (descendre), `1s` (stop).

## Notes importantes

- **Un seul volet à la fois** : le mode programmation ne doit être actif que
  sur le moteur visé, sinon plusieurs volets pourraient enregistrer la
  télécommande.
- Les rolling codes sont stockés dans une zone dédiée de la **flash interne**
  (voir `FLASH_KV_ADDRESS` dans `config.h`). Reflasher le firmware **ne les
  efface pas**.
- En revanche, un **effacement complet de la puce** (full chip erase) ou un
  changement d'adresse dans `config.h` désynchronise la télécommande
  virtuelle → il faudra ré-appairer (même procédure).
- Pour **supprimer** une télécommande virtuelle d'un moteur : même procédure
  qu'un ajout (PROG sur une télécommande déjà appairée, puis `<n>p`) — le
  moteur retire une télécommande déjà connue au lieu de l'ajouter.

## Dépannage

| Symptôme | Piste |
|---|---|
| Aucune réaction du volet à `<n>p` | Antenne branchée ? Distance < 5 m ? Mode PROG encore actif (fenêtre de ~2 min) ? |
| Réaction un jour sur deux | Rolling code désynchronisé : ré-appairer le volet |
| `check` en erreur | Problème de câblage SPI, voir [HARDWARE.md](HARDWARE.md) |
| Volet appairé mais portée très faible | Antenne inadaptée (il faut une antenne 433 MHz) ou alimentation instable |
