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

## Appairer la télécommande générale (canal 0)

Le firmware embarque une 5ᵉ télécommande virtuelle « générale » (`0u`/`0d`/`0s`),
équivalente à une télécommande générale physique : il faut l'enregistrer sur
**chacun des 4 moteurs**, un par un. Pour chaque volet N (déjà appairé à son
canal N) :

1. `Np` → le volet fait un va-et-vient : le moteur ouvre le mode
   programmation (le canal N est une télécommande qu'il connaît déjà).
2. `0p` dans les 2 minutes → deuxième va-et-vient : la générale est
   enregistrée sur ce moteur.
3. Si l'étape 1 ne produit pas de va-et-vient, utilisez à la place l'appui
   long (~3 s) sur **PROG** de la télécommande physique du volet, puis `0p`.

Répétez pour les volets 2, 3 et 4, puis testez : `0d` → **tous** les volets
appairés à la générale descendent d'une seule trame.

## Position favorite (bouton My)

Le bouton **My** (commande `s`) a deux effets selon l'état du volet :
**stop** s'il est en mouvement, aller à la **position favorite** s'il est à
l'arrêt. Pour (ré)enregistrer la position favorite : amenez le volet à la
hauteur voulue, puis **appui long (~5 s) sur My** de la télécommande physique
jusqu'au va-et-vient.

## Notes importantes

- **Un seul volet à la fois** : le mode programmation ne doit être actif que
  sur le moteur visé, sinon plusieurs volets pourraient enregistrer la
  télécommande.
- Les rolling codes sont stockés en **NVS** (partition flash dédiée de
  l'ESP32). Reflasher le firmware **ne les efface pas**.
- En revanche, un **effacement complet de la flash** (`pio run -t erase`) ou
  un changement d'adresse dans `config.h` désynchronise la télécommande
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

### Comprendre le rolling code

Chaque trame contient l'adresse de la télécommande (fixe) et un **compteur**
qui s'incrémente à chaque envoi. À l'appairage, le moteur mémorise l'adresse
et la valeur courante du compteur ; ensuite il n'accepte que des codes **en
avance** sur celui qu'il connaît (fenêtre ≈ 100) — protection anti-rejeu.

- **Avant appairage** : envoyez autant de trames de test que vous voulez,
  même hors de portée — aucun risque, le moteur apprendra le compteur
  courant au moment de l'appairage.
- **Après appairage** : évitez des centaines d'envois hors de portée du
  volet (au-delà de la fenêtre de ~100, le moteur ignore la télécommande →
  ré-appairage).

### Lire les logs

Chaque envoi affiche l'adresse et le **rolling code** utilisés, et la commande
`status` fait le point (radio + les 4 volets). Deux choses à surveiller :

- le rolling code doit **s'incrémenter à chaque envoi** (`1u` deux fois de
  suite → codes N puis N+1) — sinon l'écriture NVS échoue ;
- il doit **survivre à un reboot** (notez la valeur via `status`, appuyez sur
  RST, revérifiez) — s'il repart à zéro, rien n'est persisté et le volet se
  désynchronisera.

Un message `[ATTENTION] CC1101 muet...` avant un envoi signifie que la trame
n'est probablement pas partie du tout (câblage SPI à revoir).
