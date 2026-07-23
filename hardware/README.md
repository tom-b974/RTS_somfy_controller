# 3D-printed enclosure (CAD)

Enclosure design for the ESP32-S3 + E07-M1101D module, made with Autodesk
Fusion 360.

## File layout

```
hardware/
├── cad/     # Sources: .f3d (Fusion 360) + .step export (editable anywhere)
├── print/   # Print-ready: .stl or .3mf
└── README.md
```

Conventions:

- **Always commit the `.step` next to the `.f3d`**: STEP opens in FreeCAD,
  OnShape, SolidWorks… it's what makes the design genuinely open source.
  (Fusion 360: Export → STEP.)
- The `.stl`/`.3mf` files in `print/` are regenerated from the source on
  every change — never edit an STL directly.
- Naming: `enclosure-body.stl`, `enclosure-lid.stl`, etc. (no spaces or
  accents), `-vN` suffix only for major milestones (fine-grained history
  is git's job).

## Design constraints

- **433 MHz antenna**: SMA connector accessible, antenna outside the
  enclosure.
- Openings for the USB port (flashing/serial monitor) and a visible RGB
  LED (radio status: green/red).
- Light venting recommended (the ESP32-S3 runs cool, but a hermetic box
  brings nothing).
- Avoid metal inserts under the radio module (ground plane).

## Print settings

To fill in with the first export:

| Setting | Value |
|---|---|
| Material | PLA or PETG |
| Layer height | 0.2 mm |
| Supports | — |
| Orientation | — |

## External publishing (optional)

The GitHub repository remains the **source of truth**. Mirroring on
[Printables](https://www.printables.com/), [MakerWorld](https://makerworld.com/)
or Creality Cloud is welcome for visibility: link back to this repository,
and add the link here once published.
