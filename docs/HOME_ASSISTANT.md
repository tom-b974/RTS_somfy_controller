# Intégration Home Assistant (MQTT)

L'ESP32 se connecte en WiFi au broker MQTT de Home Assistant et publie sa
configuration en **découverte MQTT** : les volets apparaissent automatiquement,
sans rien écrire dans `configuration.yaml`.

## Prérequis (côté Raspberry Pi)

Installation complète du Pi (Home Assistant OS, add-on Mosquitto,
utilisateur MQTT) : voir **[RASPBERRY.md](RASPBERRY.md)**.

En résumé, il faut :

1. Home Assistant opérationnel ;
2. un broker **Mosquitto** qui écoute sur le port 1883 (add-on) ;
3. l'intégration **MQTT** de HA configurée vers ce broker ;
4. un utilisateur MQTT pour l'ESP32 (ex. `somfy`).

## Configuration du firmware

Tout se fait **depuis le téléphone**, sans toucher au code ni au câble :

- **Premier démarrage** (WiFi pas encore configuré) : l'ESP32 crée le
  réseau WiFi **`RTS-Somfy-Config`** — connectez-vous-y, la page de
  configuration s'ouvre (sinon `http://192.168.4.1/`) : choisissez votre
  WiFi et renseignez le broker MQTT (IP du Raspberry, port 1883,
  utilisateur/mot de passe).
- **WiFi déjà configuré** (broker ajouté après coup) : ouvrez simplement
  **`http://<IP-de-l'ESP32>/config`** et remplissez les champs MQTT —
  appliqué immédiatement, sans redémarrage.

Vérifiez ensuite dans le moniteur série (facultatif) :

   ```text
   [WiFi] Connecte a MonReseau, IP 192.168.1.42
   [MQTT] Connexion au broker 192.168.1.10:1883...
   [MQTT] Decouverte Home Assistant publiee (5 covers).
   [MQTT] Connecte, en attente de commandes.
   ```

   La commande `status` affiche aussi l'état WiFi/MQTT à tout moment.

> Changement de box ou de mot de passe WiFi ? Le portail se rouvre
> automatiquement après ~2 minutes sans réseau. `netreset` efface toute la
> configuration réseau (les appairages des volets sont conservés).

## Ce qui apparaît dans Home Assistant

Un appareil **« Somfy RTS Controller »** (Paramètres → Appareils et services →
MQTT) avec une entité `cover` par canal — par défaut **Volet 1** à
**Volet 4** et **Volets (general)** (la télécommande générale). Boutons
monter / stop / descendre. Ajoutez/renommez/supprimez des canaux sur la
page `/config` de l'ESP32 : les entités HA suivent immédiatement.

> **Pas de position réelle** : Somfy RTS est unidirectionnel, le moteur ne
> renvoie jamais son état. Les covers sont en mode « optimiste » : HA suppose
> que la commande a réussi. La disponibilité (online/offline) de l'ESP32 est
> en revanche fiable (LWT MQTT).

## Topics MQTT

| Topic | Sens | Contenu |
|---|---|---|
| `somfy_rts/volet1/set` … `volet4/set` | HA → ESP32 | `OPEN`, `CLOSE`, `STOP` (aussi `MY`, `PROG`) |
| `somfy_rts/general/set` | HA → ESP32 | idem, pour tous les volets |
| `somfy_rts/availability` | ESP32 → HA | `online` / `offline` (retenu, LWT) |
| `homeassistant/cover/somfy_rts/<canal>/config` | ESP32 → HA | Découverte (retenu) |

Le payload `PROG` permet même d'appairer depuis HA (Outils de développement →
MQTT) ou en ligne de commande, sans toucher au câble USB :

```sh
mosquitto_pub -h 192.168.1.10 -u somfy -P '...' -t somfy_rts/volet1/set -m OPEN
```

## Exemples d'automatisations (mode vacances)

Tout se fait dans l'interface (Paramètres → Automatisations et scènes), sans
YAML. Les équivalents YAML ci-dessous servent de référence — adaptez les
identifiants d'entités aux vôtres (visibles dans Paramètres → Appareils et
services → Entités, ex. `cover.volets_general`).

**1. L'interrupteur « Mode vacances »** — Paramètres → Appareils et
services → onglet *Entrées* → *Créer une entrée* → **Bouton à bascule**,
nom « Mode vacances ». Il apparaît dans l'app : activez-le en partant.

**2. Fermer tous les volets à 21 h en votre absence :**

```yaml
alias: "Vacances : fermeture du soir"
triggers:
  - trigger: time
    at: "21:00:00"
conditions:
  - condition: state
    entity_id: input_boolean.mode_vacances
    state: "on"
actions:
  # délai aléatoire 0-30 min : simulation de présence plus crédible
  - delay:
      minutes: "{{ range(0, 30) | random }}"
  - action: cover.close_cover
    target:
      entity_id: cover.volets_general
```

**3. Tout ouvrir à 8 h :** même chose avec `at: "08:00:00"` et
`cover.open_cover`.

**Variante sans interrupteur manuel** : l'app Companion gère la
géolocalisation — remplacez la condition par « personne à la maison »
(`condition: state`, `entity_id: zone.home`, `state: "0"`) pour que la
fermeture/ouverture automatique s'active seule dès que tout le monde est
parti.

## Dépannage

| Symptôme | Piste |
|---|---|
| `[MQTT] Echec (rc=-2)` | Broker injoignable : IP/port, ESP32 et Pi sur le même réseau ? |
| `[MQTT] Echec (rc=4)` ou `(rc=5)` | Identifiants refusés / non autorisé : `MQTT_USER`/`MQTT_PASSWORD` |
| Rien dans HA | Intégration MQTT active ? Chercher « Somfy » dans Appareils et services → MQTT |
| `MQTT : desactive (aucun broker configure)` | Renseigner le broker via la commande `config` (portail) |
| Entités « indisponibles » dans HA | L'ESP32 est hors ligne : vérifier alimentation/WiFi (`status` en série) |
