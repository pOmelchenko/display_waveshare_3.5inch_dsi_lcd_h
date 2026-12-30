# Waveshare 3.5inch DSI LCD (H) in KiCad

Open [35H.kicad_pro](35H.kicad_pro) in KiCad 10. From the same project
manager, open both the [schematic](35H.kicad_sch) and the [board](35H.kicad_pcb).
This is a photo-based reconstruction of the controller side of one module.
See the [measurement log](MEASUREMENTS.md) for what has been verified.
Do not use the project for fabrication.

## Find a component on the photo

1. On the overview, double-click **Nuvoton**. Select R8 or one of its pins.
   The PCB editor should select the corresponding footprint or pad by U1.
   To go back, select the footprint in the PCB editor.
2. If the selection stays in one window, use **Select on PCB** in the
   schematic or **Select → Select on Schematic** on the board. Check
   selection cross-probing in **Preferences → Display Options**.
3. In the PCB Appearance panel, show **35H.Photo** and enable **Image**
   under **Objects**. Adjust opacity there. Toggle **35H.References** for
   designators and **35H.Probes** for four shared contacts. Hide the
   ratsnest to inspect the photo without unrouted connection lines.
4. To locate TP1, TP2, TP6 or TP8, select U1.12, U1.14, C1.1 or C2.1
   respectively. Those contacts already have pads. TP3, TP4, TP5 and TP7
   have their own footprints.

KiCad documents [selection cross-probing](https://docs.kicad.org/10.0/en/eeschema/eeschema.html#cross-probing_from_the_pcb)
and [reference images](https://docs.kicad.org/10.0/en/pcbnew/pcbnew.html#using_reference_images).
The photo is embedded and locked. Replacing the standalone JPEG does
not update the board.

## Sheet index

| Page | Sheet | Contents |
| ---: | --- | --- |
| 1 | [Overview](35H.kicad_sch) | Six interconnected functional sheets |
| 2 | [Power](Power.kicad_sch) | Host +3V3, local VDD, C1, ground and supply contacts |
| 3 | [MIPI DSI](DSI.kicad_sch) | J1, RN1–RN3, DSI inputs and host I²C |
| 4 | [ICN6211](Bridge.kicad_sch) | U2, all RGB outputs, EN and suspected local bus connections |
| 5 | [Nuvoton](MCU.kicad_sch) | U1, R8, C2, P2.0 and control signals |
| 6 | [Backlight](Backlight.kicad_sch) | U3 candidate and control path through R1–R3 |
| 7 | [Touch](Touch.kicad_sch) | J2 and the proposed R4/R5 links to the GT911 flex |

Keep [35H.kicad_sym](35H.kicad_sym), [35H.pretty](35H.pretty/),
[sym-lib-table](sym-lib-table) and [fp-lib-table](fp-lib-table) next to
the project. The other symbols and footprints use the KiCad libraries.

## Enclosure model

Press **Alt+3** in the board editor to inspect the module. The
[mechanical reference](../cad/README.md) includes the
[registered STEP](../cad/step/Waveshare_35H.step), layer groups and
rebuild procedure. Keep the adjacent `cad/step/components/` library with the project.

The original 22 placements still cross-probe to the seven schematic sheets.
The other 69 placements are board-only geometry without nets. The photo and
the placement notes in the measurement log document the electrical reconstruction
at revision 0.4. Use the mechanical reference for the current outline, cutouts,
posts and envelopes. The new placements supply no additional continuity evidence.

## Bench maps and checks

Open the [trace map](traces.html) and [probe map](measurements.html)
locally with [35H.jpg](35H.jpg) in the same directory.
[RGB.csv](RGB.csv) lists visible endpoints.

Run from this directory with KiCad CLI 10 and Python 3.

```sh
python3 check.py
kicad-cli sch export pdf -o 35H.pdf 35H.kicad_sch
```

The check generates the netlist, ERC and DRC reports in `.local/`.
It verifies the [documented baseline](MEASUREMENTS.md#electrical-check-of-revision-04),
including the sheet order, selection paths, board parity and original
JPEG bytes. The local PDF links the overview with its six child sheets.
Keep generated files out of Git.
