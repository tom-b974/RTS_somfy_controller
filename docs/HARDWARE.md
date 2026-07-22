# Câblage — E07-M1101D ↔ Arduino Nano 33 BLE Sense Rev2

## Vue d'ensemble

Le module EBYTE **E07-M1101D** embarque un transceiver TI **CC1101** piloté en
SPI. Le firmware ne se sert du SPI que pour configurer la radio ; la trame
Somfy RTS elle-même est générée en bit-bang sur la broche **GDO0** pendant que
la radio est en émission (mode série asynchrone du CC1101).

## Tableau de câblage

| E07-M1101D | Nano 33 BLE Sense Rev2 | Rôle |
|---|---|---|
| VCC | 3V3 | Alimentation **3,3 V uniquement** |
| GND | GND | Masse |
| SCK | D13 (SCK) | Horloge SPI |
| MISO (SO) | D12 (CIPO) | Données CC1101 → MCU |
| MOSI (SI) | D11 (COPI) | Données MCU → CC1101 |
| CSB (CSN) | D10 | Sélection de puce SPI |
| GDO0 | D2 | Données TX (bit-bang du protocole RTS) |
| GDO2 | — | Non connecté |

> Les broches SPI du Nano 33 BLE sont **fixes** (D11/D12/D13). CSN et GDO0
> sont configurables dans [include/config.h](../include/config.h).
> Le marquage du module peut indiquer `SI`/`SO` au lieu de `MOSI`/`MISO` —
> fiez-vous à la sérigraphie.

## Points d'attention

- **3,3 V impératif** : le CC1101 n'est pas tolérant au 5 V. Le Nano 33 BLE
  est en logique 3,3 V, aucun adaptateur de niveau n'est nécessaire.
- **Antenne obligatoire** avant toute émission (antenne 433 MHz sur le
  connecteur SMA) : émettre sans antenne peut endommager l'étage de sortie et
  la portée serait quasi nulle.
- Gardez les fils SPI **courts** (< 15 cm) : le bus tourne à 4 MHz.
- La broche 3V3 du Nano fournit largement les ~30 mA que consomme le module
  en émission à +10 dBm.

## Fréquence Somfy RTS

Somfy RTS émet à **433,42 MHz**, et non 433,92 MHz (fréquence usuelle des
modules 433 MHz). C'est configuré dans `config.h` et appliqué au registre
`FREQ` du CC1101 par le pilote maison ([src/CC1101.cpp](../src/CC1101.cpp)).

## Téléversement

- `pio run -t upload` avec la carte branchée en USB.
- Si la carte n'est pas détectée : **double-appui rapide** sur le bouton reset
  pour forcer le bootloader (la LED orange « respire »), puis relancer l'upload.
- Le port série est en USB natif : il disparaît/réapparaît à chaque reset,
  c'est normal.

## Vérification

Au démarrage, le firmware lit le registre `VERSION` du CC1101 :

- `[OK] CC1101 detecte (VERSION = 0x14)` → câblage SPI bon (0x14 = CC1101
  authentique ; certains clones renvoient d'autres valeurs non nulles).
- `[ERREUR] CC1101 introuvable` → vérifier VCC/GND, SCK/MISO/MOSI/CSN.

La commande série `check` refait ce test à la demande.
