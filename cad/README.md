# Waveshare 3.5inch DSI LCD (H) mechanical reference

Use the [registered STEP](step/Waveshare_35H.step) for enclosure work.
Edit placements in the existing [KiCad 10 project](../kicad/35H.kicad_pro).
The [FreeCAD document](freecad/PCB.FCStd) separates the core, lands, mask,
legend, controller components, sockets, standoffs and display.
[Acceptance criteria for the mechanical model](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/19).

| Controller side | Display side |
| --- | --- |
| [![Connectors, flexes and mounting points](controller.png)](controller.png) | [![Glass and viewing area](display.png)](display.png) |

## Registration and mounting

All dimensions are in millimetres. Looking at the controller with the
15-pin DSI connector on the right, X increases to the right, Y upwards
and Z towards the standoffs. The origin is at the lower left of the
extended board edges on the mask facing the glass. The KiCad grid
origin is (105.25, 133). The [Waveshare outline][drawing] gives the
glass, visible area, board dimensions and mounting pattern.

| Feature | Controller coordinates |
| --- | --- |
| Board | 86.50 × 56 × 1.60, R2.50 corners |
| MH1–MH4 | X = 25 or 83, Y = 3.5 or 52.5. Ø4.30 PCB clearances for the post collars |
| Standoffs | M2.5 × 0.45, Ø5.50 body, 4.00 projection, mating plane Z = 5.60 |
| Panel slot | X = 2.60–19.60, Y = 3.20–5.70 |
| Touch slot | X = 32.10–34.60, Y = 18.00–24.50 |
| Lens | 88.87 × 52.56, centre (43.12, 28), outer face Z = −5.10 |
| Viewing area | 75.80 × 45.36, centre (46.025, 28) |

The final STEP uses the local axes of the [reference 3D assembly][vendor].
Reuse its placement without an additional transform. The conversion from
the controller frame is `(43.12 − X, Y − 28, −5.10 − Z)`. The lens face
is at Z = 0, the post faces at Z = −10.70 and the four axes at X = −39.88
or 18.12, Y = ±24.50. The flex extends 0.20 beyond the glass at one end.
The assembled envelope is 89.07 × 56.00 × 10.70.

The drawing specifies four M2.5 threads. The source geometry repeats
at 0.50, while [PEM SMTSO-M25-4ET][post] specifies a 0.45 pitch.
The local post has a swept right-hand groove with clearance and lead-ins.
The groove follows the screw phase in the reference placement.
Four M2.5 × 6 countersunk screws at 2 mm insertion showed zero volumetric
interference in the CAD fit check. Screw length includes the head. Verify
the available insertion depth, enclosure thickness and thread on the
physical unit. The model is unsuitable for machining threads.

## Evidence and limits

The [original controller photograph](../kicad/35H.jpg) supplies the fitted
population and artwork. The 22 schematic placements, their locations and
the probe overlay are unchanged. Mechanical additions use the board-only
attribute and carry no signal nets. Of the 91 footprints, 60 have 3D
models. Bare pads, fiducials and unpopulated lands account for the rest.
The nine [local models](step/components) supplement the KiCad libraries.
The two cable slots have estimated corner radii. J3 uses the reference
49-position, 0.30 mm pitch geometry. Its electrical pinout remains open.

The glass layers, adhesive, contacts, component bodies, markings and flex
bends are simplified. Component values, hidden copper and the production
stackup cannot be inferred from these shapes. Allow space for the external
DSI cable, latch travel and real assembly tolerances. The mechanical
reconstruction adds no electrical measurements. Do not fabricate the PCB.

## Rebuild and check

Tested with KiCad CLI 10.0.9 and FreeCAD 26.3. Install the standard
[KiCad 3D libraries](https://gitlab.com/kicad/libraries/kicad-packages3D)
and set `KICAD10_3DMODEL_DIR` to their parent directory if necessary.
Credit for the standard parts belongs to the KiCad Libraries contributors
under the [KiCad libraries licence and exception](https://www.kicad.org/libraries/license/).
Keep the relative path from `kicad/` to `cad/step/components/` intact.

1. From `cad/`, verify the schematic links and generate the intermediate
   [KiCad STEP](step/pcb.step). This file uses the lower dielectric plane
   and contains flat artwork.

   ```sh
   python3 ../kicad/check.py
   kicad-cli pcb export step --grid-origin --no-dnp --no-extra-pad-thickness \
     --include-tracks --include-pads --include-soldermask --include-silkscreen \
     --force -o step/pcb.step ../kicad/35H.kicad_pcb
   ```

2. Run [Rebuild.FCMacro](freecad/Rebuild.FCMacro) from its current location
   in FreeCAD. Save the resulting document as `freecad/PCB.FCStd`. The macro
   seats the models, extrudes the coatings, changes to the reference frame
   and reimports the STEP before replacing the output. It checks the closed
   solids, envelope, four mounting centres and ten thread periods per post.
   `Core.SourceSHA256` identifies the input STEP.
3. Inspect the controller and display in the KiCad 3D viewer. This revision
   exports 779 closed solids, including 306 lands and 155 legend elements.
   Rerun the fit check after moving a socket or changing the mounting stack.

[drawing]: https://files.waveshare.com/wiki/3.5inch_DSI_LCD_H/3.5_inch_DSI_LCD_H-2D-PDF.pdf
[vendor]: https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29
[post]: https://catalog.pemnet.com/item/uts-and-spacers-standoffs-surface-mount-type-smtso/nt-nuts-and-spacers-standoffs-br-type-smtso-metric/smtso-m25-4et
