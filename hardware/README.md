# Boîtier 3D (CAO)

Conception du boîtier pour l'ESP32-S3 + module E07-M1101D, sous Autodesk
Fusion 360.

## Organisation des fichiers

```
hardware/
├── cad/     # Sources : .f3d (Fusion 360) + export .step (éditable partout)
├── print/   # Prêts à imprimer : .stl ou .3mf
└── README.md
```

Conventions :

- **Toujours committer le `.step` à côté du `.f3d`** : le STEP s'ouvre dans
  FreeCAD, OnShape, SolidWorks… c'est lui qui rend le design réellement
  open source. (Fusion 360 : Exporter → STEP.)
- Les `.stl`/`.3mf` de `print/` sont regénérés depuis la source à chaque
  modification — ne jamais éditer un STL directement.
- Nommage : `boitier-corps.stl`, `boitier-couvercle.stl`, etc. (pas
  d'espaces ni d'accents), suffixe `-vN` seulement pour les jalons majeurs
  (l'historique fin, c'est le rôle de git).

## Contraintes de conception

- **Antenne 433 MHz** : connecteur SMA accessible, antenne hors du boîtier.
- Ouvertures pour le port USB (flash/moniteur série) et la LED RGB visible
  (état radio : vert/rouge).
- Aération légère conseillée (l'ESP32-S3 chauffe peu, mais un boîtier fermé
  hermétique n'apporte rien).
- Éviter les inserts métalliques sous le module radio (plan de masse).

## Paramètres d'impression

À compléter avec le premier export :

| Paramètre | Valeur |
|---|---|
| Matériau | PLA ou PETG |
| Hauteur de couche | 0,2 mm |
| Supports | — |
| Orientation | — |

## Publication externe (optionnel)

Le dépôt GitHub reste la **source de vérité**. Une publication miroir sur
[Printables](https://www.printables.com/), [MakerWorld](https://makerworld.com/)
ou Creality Cloud est bienvenue pour la visibilité : y mettre un lien vers ce
dépôt, et ajouter ici le lien retour une fois publiée.
