# Installation du Raspberry Pi (Home Assistant OS)

Le Raspberry Pi héberge **Home Assistant** et le broker **Mosquitto** auxquels
l'ESP32 se connecte. Ce guide installe **Home Assistant OS** : le système
officiel « clé en main » — le Pi est entièrement dédié à Home Assistant,
tout se gère depuis l'interface web (add-ons en 1 clic, sauvegardes,
mises à jour).

> Matériel conseillé : Raspberry Pi 4 (2 Go ou plus) ou Pi 5, carte SD 32 Go+
> de bonne qualité, et de préférence branché en **Ethernet** (le WiFi est
> configurable mais moins simple sur Home Assistant OS).

## 1. Flasher la carte SD

Avec [Raspberry Pi Imager](https://www.raspberrypi.com/software/) :

1. **Choisir l'OS** → *Other specific-purpose OS* → *Home assistants and
   home automation* → **Home Assistant** → votre modèle de Pi.
2. Flasher la carte, l'insérer dans le Pi, brancher l'**Ethernet** et
   l'alimentation.

> Remarque : les options avancées de l'Imager (SSH, WiFi, utilisateur) ne
> s'appliquent pas à Home Assistant OS — c'est normal, tout se configure
> ensuite dans le navigateur.

## 2. Premier démarrage

1. Attendre 10 à 20 minutes (le Pi télécharge la dernière version de HA).
2. Ouvrir `http://homeassistant.local:8123` (ou l'IP du Pi, visible dans
   l'interface de votre box).
3. Créer le compte administrateur, nommer l'installation, choisir
   l'emplacement.

**IP fixe recommandée** : faites une **réservation DHCP** dans l'interface de
votre box (associer l'adresse MAC du Pi à une IP fixe, ex. `192.168.1.10`).
Le `MQTT_HOST` du `secrets.h` de l'ESP32 pointera vers cette IP.

## 3. Installer le broker Mosquitto (add-on)

1. **Paramètres → Modules complémentaires → Boutique des modules**.
2. Chercher **Mosquitto broker** → *Installer*.
3. Activer « Démarrer au boot » puis *Démarrer*.

## 4. Créer l'utilisateur MQTT de l'ESP32

L'add-on Mosquitto accepte les comptes Home Assistant :

1. **Paramètres → Personnes → Utilisateurs** (onglet) → *Ajouter un
   utilisateur*.
2. Nom : `somfy`, mot de passe solide. Cocher « Peut uniquement se connecter
   depuis le réseau local ».

## 5. Activer l'intégration MQTT

1. **Paramètres → Appareils et services** : l'intégration **MQTT** se
   propose en général toute seule dès que Mosquitto tourne → *Configurer* et
   valider (elle pointe automatiquement vers l'add-on).
2. Sinon : *Ajouter une intégration* → MQTT → broker `core-mosquitto`,
   port `1883`.

## 6. Côté ESP32

Ouvrez la page réseau de l'ESP32 — **`http://<IP-de-l'ESP32>/config`** si
son WiFi est déjà configuré, sinon via le portail `RTS-Somfy-Config` — et
renseignez : broker = IP du Pi (ex. `192.168.1.10`), port 1883,
utilisateur `somfy` + mot de passe de l'étape 4. Aucune recompilation.
L'appareil « Somfy RTS Controller » et ses 5 covers apparaissent dans
**Paramètres → Appareils et services → MQTT**
(voir [HOME_ASSISTANT.md](HOME_ASSISTANT.md)).

## 7. Application mobile et accès depuis l'extérieur

L'app officielle **Home Assistant Companion** (iOS/Android) : à la maison,
entrer `http://192.168.1.10:8123` au premier lancement.

Pour piloter les volets **depuis l'extérieur**, deux options :

- **Home Assistant Cloud (Nabu Casa)** — ~6,50 €/mois : zéro configuration
  réseau, l'app marche partout, et ça finance le développement de HA
  (Paramètres → Home Assistant Cloud).
- **Tailscale** (gratuit) — VPN privé, rien n'est exposé sur Internet :
  installer l'**add-on Tailscale** (même boutique qu'à l'étape 3), lier son
  compte via le lien affiché dans les logs de l'add-on, installer l'app
  Tailscale sur le téléphone (même compte), puis utiliser l'IP Tailscale du
  Pi (`100.x.y.z`) dans l'app HA. L'app bascule toute seule entre URL
  interne et externe si vous renseignez les deux.

À éviter si vous débutez : ouvrir le port 8123 sur la box (exposition
directe de HA sur Internet).

## 8. Sauvegardes

**Paramètres → Système → Sauvegardes** : programmer une sauvegarde
automatique hebdomadaire. Elle inclut la configuration HA et les add-ons
(dont Mosquitto et ses utilisateurs).

## Dépannage

| Symptôme | Piste |
|---|---|
| `homeassistant.local` introuvable | Utiliser l'IP directement (visible dans la box) ; premier boot long (10-20 min) |
| ESP32 : `rc=-2` | IP du Pi correcte dans `secrets.h` ? Add-on Mosquitto démarré ? |
| ESP32 : `rc=4`/`rc=5` | Utilisateur/mot de passe (étape 4) ≠ `secrets.h` |
| Rien dans HA | Intégration MQTT configurée (étape 5) ? Chercher « Somfy » dans Appareils et services → MQTT |
| Entités « indisponibles » | L'ESP32 est hors ligne : vérifier son alimentation/WiFi (`status` en série) |
