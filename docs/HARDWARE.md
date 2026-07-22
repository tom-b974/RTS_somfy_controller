# Câblage — E07-M1101D ↔ ESP32-S3-WROOM

## Vue d'ensemble

Le module EBYTE **E07-M1101D** embarque un transceiver TI **CC1101** piloté en
SPI. Le firmware ne se sert du SPI que pour configurer la radio ; la trame
Somfy RTS elle-même est générée en bit-bang sur la broche **GDO0** pendant que
la radio est en émission (mode série asynchrone du CC1101).

## Tableau de câblage

Valable pour une carte type **ESP32-S3-DevKitC-1** (module WROOM) et un
**E07-M1101D V2.0** (numérotation officielle EBYTE ci-dessous). Toutes les
broches côté ESP32 sont configurables dans
[include/config.h](../include/config.h).

| Broche module (V2.0) | Nom | ESP32-S3 | Rôle |
|---|---|---|---|
| 1 | GND | GND | Masse |
| 2 | VCC | 3V3 | Alimentation **3,3 V uniquement** (1,8–3,6 V) |
| 3 | GDO0 | GPIO4 | Données TX (bit-bang du protocole RTS) |
| 4 | CSN (CSB) | GPIO10 | Sélection de puce SPI |
| 5 | SCK | GPIO12 | Horloge SPI |
| 6 | MOSI (SI) | GPIO11 | Données MCU → CC1101 |
| 7 | MISO (SO/GDO1) | GPIO13 | Données CC1101 → MCU |
| 8 | GDO2 | — | Non connecté |

> ⚠️ **Attention aux versions du module** : la V2.0 du E07-M1101D n'a **pas le
> même ordre de broches** que la V1 (source de câblages faux très difficiles à
> diagnostiquer). Le tableau ci-dessus suit le manuel EBYTE actuel (V2.0) —
> dans tous les cas, **fiez-vous à la sérigraphie** de votre module, pas à la
> position des broches. Le marquage peut indiquer `SI`/`SO` au lieu de
> `MOSI`/`MISO`. Côté firmware, rien ne change entre V1 et V2 : c'est le même
> CC1101.

## Points d'attention

- **3,3 V impératif** : le CC1101 n'est pas tolérant au 5 V. L'ESP32-S3 est en
  logique 3,3 V, aucun adaptateur de niveau n'est nécessaire.
- **Antenne obligatoire** avant toute émission (antenne 433 MHz sur le
  connecteur SMA) : émettre sans antenne peut endommager l'étage de sortie et
  la portée serait quasi nulle.
- Gardez les fils SPI **courts** (< 15 cm) et bien enfoncés. Symptôme typique
  d'un câblage limite : le registre `VERSION` change d'une lecture à l'autre
  (ex. 0x1E puis 0x1B) — une puce saine renvoie toujours la même valeur.
- Évitez de déplacer le câblage vers les broches de *strapping* de l'ESP32-S3
  (GPIO0, GPIO3, GPIO45, GPIO46) ou vers les broches réservées à la flash/PSRAM
  (GPIO26 à GPIO37 selon les modules).
- La broche 3V3 de la carte fournit largement les ~30 mA que consomme le
  module en émission à +10 dBm.

## Fréquence Somfy RTS

Somfy RTS émet à **433,42 MHz**, et non 433,92 MHz (fréquence usuelle des
modules 433 MHz). C'est configuré dans `config.h` et appliqué au registre
`FREQ` du CC1101 par le pilote maison ([src/CC1101.cpp](../src/CC1101.cpp)).

## Téléversement et moniteur série

- `pio run -t upload` avec la carte branchée en USB.
- La plupart des cartes DevKitC ont **deux ports USB** : utilisez le port
  **« UART »/« COM »** (convertisseur USB-série embarqué). Si vous préférez le
  port **« USB »** (USB natif du S3), décommentez les build_flags
  `ARDUINO_USB_CDC_ON_BOOT` dans [platformio.ini](../platformio.ini).
- Si l'upload ne démarre pas : maintenir **BOOT**, appuyer sur **RST**,
  relâcher BOOT, puis relancer l'upload.

## Vérification

Au démarrage, le firmware lit le registre `VERSION` du CC1101 :

- `[OK] CC1101 detecte (VERSION = 0x14)` → câblage SPI bon (0x14 = CC1101
  authentique ; certains clones renvoient d'autres valeurs non nulles).
- `[ERREUR] CC1101 introuvable` → vérifier VCC/GND, SCK/MISO/MOSI/CSN.

La commande série `check` refait ce test à la demande.
