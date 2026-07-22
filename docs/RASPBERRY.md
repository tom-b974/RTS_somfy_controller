# Installation du Raspberry Pi (Home Assistant + broker MQTT)

Le Raspberry Pi héberge **Home Assistant** et le broker **Mosquitto** auxquels
l'ESP32 se connecte. Ce guide installe **Raspberry Pi OS + Docker** (et non
Home Assistant OS) : le Pi reste un Linux complet, accessible en SSH, sur
lequel on peut installer d'autres outils (Claude Code, scripts, etc.).

> Matériel conseillé : Raspberry Pi 4 (2 Go ou plus) ou Pi 5, carte SD 32 Go+,
> de préférence branché en **Ethernet**. Un Pi 3 fonctionne mais est juste en
> RAM. L'OS **64 bits est obligatoire** pour Claude Code.

## 1. Flasher la carte SD

Avec [Raspberry Pi Imager](https://www.raspberrypi.com/software/) :

1. Modèle : votre Pi — OS : **Raspberry Pi OS Lite (64-bit)** (pas besoin de
   bureau graphique).
2. Roue dentée (options avancées) :
   - nom d'hôte : `rpi-domotique` ;
   - **SSH activé** (par clé publique de préférence) ;
   - utilisateur/mot de passe ;
   - WiFi seulement si pas d'Ethernet.
3. Flasher, insérer, démarrer.

## 2. Premier accès et mise à jour

```sh
ssh <utilisateur>@rpi-domotique.local
sudo apt update && sudo apt full-upgrade -y
```

**IP fixe indispensable** : le `MQTT_HOST` du `secrets.h` de l'ESP32 pointe
vers cette IP. Le plus simple : une **réservation DHCP** dans l'interface de
votre box (associer l'adresse MAC du Pi à une IP fixe, ex. `192.168.1.10`).

## 3. Installer Docker

```sh
curl -fsSL https://get.docker.com | sh
sudo usermod -aG docker $USER
# se déconnecter/reconnecter pour que le groupe docker soit pris en compte
```

## 4. Home Assistant + Mosquitto (docker compose)

```sh
mkdir -p ~/domotique/mosquitto/config && cd ~/domotique
```

Créer `~/domotique/compose.yaml` :

```yaml
services:
  homeassistant:
    image: ghcr.io/home-assistant/home-assistant:stable
    container_name: homeassistant
    restart: unless-stopped
    network_mode: host
    volumes:
      - ./homeassistant:/config
      - /etc/localtime:/etc/localtime:ro

  mosquitto:
    image: eclipse-mosquitto:2
    container_name: mosquitto
    restart: unless-stopped
    ports:
      - "1883:1883"
    volumes:
      - ./mosquitto/config:/mosquitto/config
      - ./mosquitto/data:/mosquitto/data
      - ./mosquitto/log:/mosquitto/log
```

Créer `~/domotique/mosquitto/config/mosquitto.conf` :

```text
listener 1883
persistence true
persistence_location /mosquitto/data/
allow_anonymous false
password_file /mosquitto/config/passwd
```

Puis démarrer :

```sh
docker compose up -d
```

## 5. Créer l'utilisateur MQTT de l'ESP32

```sh
docker exec mosquitto mosquitto_passwd -c -b /mosquitto/config/passwd somfy 'MotDePasseMqtt'
docker restart mosquitto
```

Test rapide depuis le Pi (deux terminaux) :

```sh
docker exec mosquitto mosquitto_sub -u somfy -P 'MotDePasseMqtt' -t 'somfy_rts/#' -v
docker exec mosquitto mosquitto_pub -u somfy -P 'MotDePasseMqtt' -t somfy_rts/test -m hello
```

## 6. Configurer Home Assistant

1. Ouvrir `http://192.168.1.10:8123` (l'IP du Pi), créer le compte au premier
   lancement (l'initialisation prend quelques minutes).
2. Paramètres → Appareils et services → **Ajouter une intégration** → *MQTT* :
   - broker : `127.0.0.1` (Mosquitto tourne sur la même machine), port `1883` ;
   - utilisateur `somfy` + mot de passe créés à l'étape 5.

## 7. Claude Code sur le Pi (optionnel)

```sh
curl -fsSL https://claude.ai/install.sh | bash
claude   # première exécution : connexion au compte
```

Fonctionne sur ARM 64 bits — d'où l'importance de l'OS 64 bits. L'extension
**Remote-SSH** de VSCode est aussi très pratique pour éditer les fichiers du
Pi depuis le PC.

## 8. Côté ESP32

Dans `include/secrets.h` : `MQTT_HOST` = IP du Pi (ex. `192.168.1.10`),
`MQTT_USER "somfy"`, `MQTT_PASSWORD` = celui de l'étape 5. Recompiler,
téléverser : l'appareil « Somfy RTS Controller » apparaît dans HA
(voir [HOME_ASSISTANT.md](HOME_ASSISTANT.md)).

## 9. Application mobile et accès depuis l'extérieur

L'app officielle **Home Assistant Companion** (iOS/Android) se connecte à
votre HA quel que soit son mode d'installation. À la maison : entrer
simplement `http://192.168.1.10:8123` au premier lancement.

Pour piloter les volets **depuis l'extérieur**, deux options :

- **Home Assistant Cloud (Nabu Casa)** — ~6,50 €/mois : zéro configuration
  réseau, l'app marche partout, et ça finance le développement de HA.
  (Paramètres → Home Assistant Cloud.)
- **Tailscale** (gratuit, recommandé) — VPN privé : le téléphone « rentre à
  la maison » virtuellement, rien n'est exposé sur Internet.

  ```sh
  # Sur le Pi
  curl -fsSL https://tailscale.com/install.sh | sh
  sudo tailscale up   # ouvrir le lien affiché pour lier son compte
  ```

  Installer l'app Tailscale sur le téléphone (même compte), puis dans l'app
  HA Companion, utiliser l'IP Tailscale du Pi (`100.x.y.z`, visible via
  `tailscale ip -4`) : `http://100.x.y.z:8123`. L'app bascule toute seule
  entre URL interne et externe si vous renseignez les deux (Paramètres de
  l'app → serveurs).

À éviter si vous débutez : ouvrir le port 8123 sur la box (exposition
directe de HA sur Internet).

## Dépannage

| Symptôme | Piste |
|---|---|
| ESP32 : `rc=-2` | Port 1883 ouvert ? `docker ps`, `ss -tlnp \| grep 1883` |
| ESP32 : `rc=4`/`rc=5` | Utilisateur/mot de passe (étape 5) ≠ `secrets.h` |
| HA ne voit rien | Intégration MQTT configurée (étape 6) ? `docker logs mosquitto` |
| `mosquitto` redémarre en boucle | Erreur dans `mosquitto.conf` : `docker logs mosquitto` |
| HA inaccessible sur :8123 | Premier démarrage long (image à télécharger) : `docker logs homeassistant` |
