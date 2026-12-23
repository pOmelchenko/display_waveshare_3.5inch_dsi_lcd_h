# 35H controller board · electrical evidence

[KiCad project](35H.kicad_pro) · [Probe map](measurements.html) · [Trace map](traces.html) · [Photo](35H.jpg)

Revision 0.4 covers one Waveshare 3.5inch DSI LCD (H), SKU 33087.
The reference designators and probe IDs are local to this reconstruction.
[Reconstruction #16](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/16) tracks missing routes.
See [how to use KiCad](README.md) for sheet navigation and
[Stage B #15](../docs/research/power-management/ICN6211_STAGE_B.md#contact-hold-and-release)
for live observations. A bare terminal means an unknown route. The
GT911, glass and circuitry on the flexes are outside the reconstruction.

## Reading the schematic

| Symbol | Package and pin source | Interpretation |
| --- | --- | --- |
| U1 | [N76E003AT20, TSSOP-20, Fig. 4.1 and pin table](https://www.nuvoton.com/export/resource-files/DS_N76E003_EN_Rev1.08.pdf#page=11) | All 20 pins appear once. Selected alternate functions are shown for orientation. Firmware can also remap SDA/SCL to pins 8/18. Pin names do not identify the active mux. |
| U2 | [ICN6211 v0.4, pin table pp. 9–10](https://bbs.aw-ol.com/assets/uploads/files/1628522626092-icn6211_mipi_rgb_specification_v04.pdf#page=9) and [package p. 23](https://bbs.aw-ol.com/assets/uploads/files/1628522626092-icn6211_mipi_rgb_specification_v04.pdf#page=23) | The QFN has 48 numbered perimeter pins. KiCad uses 49 for the exposed pad of its 6 × 6 mm footprint. Its connection on this module is unknown. VCORE is a regulator output. No VDD1, VDD2 or VDD3 routing is assumed. |
| U3 | [AP3032, SOT-23-6, pp. 2–3](https://www.mouser.com/datasheet/2/115/AP3032-271463.pdf#page=2) | The marking GJL and three traced pins support this six-pin candidate. SW, FB and OV still need verification. The question mark flags the provisional part identification. |

The [host pin table](../docs/reference/hardware.md#host-connection)
supplies J1 numbering. J2 pins 2–6 are marked VDD, GND, INT, SDA and SCL.
Pin 1 is unknown. Ground symbols include documented U2.35, J1 and J2.3.
Keep J1 +3V3 distinct from VDD and J2.2 open. Power flags mark ERC
boundaries. The meter readings below identify the verified paths.

## Measured paths and component identification

Resistance measurements were taken with power disconnected.
Zero means within the resolution of the meter and leads. Continuity alone
cannot establish signal direction or which device drives a line.
Use the [offline maps](#offline-bench-maps) for meter positions.
TP1, TP2, TP6 and TP8 mark shared pads. TP3, TP4, TP5 and TP7 are
separate exposed contacts. Test points add no parts to the BOM.

| Net | Schematic | Bench IDs | Measured path |
| --- | --- | --- | --- |
| LOCAL_SCL | TP1 | C | U1.12. Route to U2 unverified. |
| BRIDGE_EN | TP2 | B | U1.14 and U2.11, about 0.2 Ω. |
| BL_MCU | TP3 | X1, M | U1.3 to left end of R1 (01B). About 1 kΩ to K and Z. |
| GND | TP4, TP5 | X2, G, W, F | U1.7, U3.2 and right terminals of C1 and C2. |
| VDD | TP6 | V, L, RR | U1.9, U3.6, C1.1, R3.1 and R8.2. Voltage and source open. |
| MCU_P20 | TP7, TP8 | T, D, RL | U1.4, C2.1 and R8.1. Test contact used an external 2.2 kΩ resistor. |

**Backlight.** K is the right terminal of R1. Z reaches U3.4 through
R2 (0 Ω). The meter cannot establish the branch order across this link
(BL_LINK and BL_CTRL). R3 runs from L at U3.6 to P at U3.4.
Its 01C marking indicates 10 kΩ, with about 7 kΩ measured in circuit.

<details>
<summary>All 33 unpowered probe readings, including four unstable pairs</summary>

| Probe pair | Reading |
| --- | ---: |
| X1 to M | 0 Ω |
| X1 to K | 1 kΩ |
| X1 to Z | 1 kΩ |
| X1 to U1 pin 3 | 0 Ω |
| Z to K | 0 Ω |
| X2 to G | 0 Ω |
| X3 to G | 2.3 kΩ |
| V to U1 pin 9 | 0 Ω |
| V to X3 | 2.3 MΩ |
| X2 to W | 0 Ω |
| X2 to V | 3.5 kΩ |
| L to X3 | 2.4 MΩ |
| L to V | 0 Ω |
| X3 to M | 2.3 MΩ |
| X3 to K | 2.3 MΩ |
| T to D | 0 Ω |
| T to U1 pin 4 | 0 Ω |
| X2 to F | 0 Ω |
| X2 to RL | 29.4 kΩ |
| X2 to RR | 3.5 kΩ |
| RL to RR | 9.6 kΩ |
| RL to T | 0 Ω |
| V to RR | 0 Ω |
| V to A1 | 4.6 kΩ |
| V to A2 | 0 Ω |
| V to B1 | 4.6 kΩ |
| V to B2 | 0 Ω |
| A2 to B2 | 9.4 kΩ |
| A1 to B1 | 0 Ω |
| U1 pin 12 to A1 | Unstable |
| U1 pin 12 to B1 | Unstable |
| U1 pin 11 to A1 | Unstable |
| U1 pin 11 to B1 | Unstable |

</details>

### Unresolved measurements

- **R6 and R7 (472).** Continuity to V suggests A2 and B2 are common,
  yet A2–B2 measured 9.4 kΩ and A1–B1 measured 0 Ω. These results
  conflict. The apparent 2.3 MΩ and 7.4 kΩ readings at U1.12 and
  2.3 MΩ at U1.11 drifted. Leave C, A1 and B1 distinct. An early
  hand count suggesting U1.5/6 remains unverified.
- **R8 (01C).** RL–T and RR–V locate it between MCU_P20 and VDD.
  X2–RL measured 29.4 kΩ, above the [linear-network bound](https://math.pku.edu.cn/teachers/yaoy/Fall2011/KleinRandic1993.pdf#page=9)
  of 3.5 + 9.6 = 13.1 kΩ. Probe polarity across R8 was unrecorded.
  [Meter bias](https://www.fluke-direct.com/pdfs/cache/www.fluke-direct.com/flk-87-vmax-cal/manual/flk-87-vmax-cal-manual.pdf#page=21)
  may affect junctions. The cause remains unknown. [U1.4](https://www.nuvoton.com/export/resource-files/DS_N76E003_EN_Rev1.08.pdf#page=17)
  supports P2.0 and active-low reset. Its configured function is unknown.
- **X3.** The upper edge pad showed no continuity to V, L or either side
  of R1 (black lead on X3 for M and K). Leave X3 unassigned. Its 2.3 kΩ
  to ground and the rail's 3.5 kΩ are in-circuit readings. C1 and C2
  capacitances, panel and touch supply paths remain open.

## Routes inferred from the photograph

The following connections are **photo hypotheses**. Verify them before
joining nets. `R_Pack02` pairs 1–4 and 2–3, connector to receiver,
negative leg first. Keep RN2.4/3 at V3/V4 separate from U2.19/18 at
V1/V2 across the hidden clock route. R6.1 and R7.1 are proposed A1/B1
(OPT_SCL/OPT_SDA). R6.2 and R7.2 remain open.

| Group | Remaining checks |
| --- | --- |
| J1 and RN1–3 | Verify connector orientation, links inside the three four-terminal parts and the hidden clock route. Visible D1 traces do not establish a two-lane operating mode. |
| Touch bus | Check the two 0 Ω links from J1 pins 11 and 12 toward J2 pins 6 and 5. The latter numbers come from the flex markings. |
| Local I²C | Recheck V to A1 and A2 on R6 using the component landmarks. Defer MCU pin assignments until continuity is reproducible. Their assignments to U2 pins 9 and 10 remain provisional. The shared rail voltage is unknown. |
| RGB | [RGB.csv](RGB.csv) lists 24 proposed endpoints, including 11 pads, 12 vias and one edge. The panel pin numbers and RGB bit order remain unknown. |

L01 is the leftmost visible upper joint on the panel connector.
Dashed paths cross obscured areas.

## Offline bench maps

Keep the two HTML files beside the shared photo and open them locally in a
browser. The controls and probe instructions are in Russian.

1. In [the trace map](traces.html), select a group or RGB output. Click the
   photo to enlarge a region. Hide the overlay to inspect the underlying image.
2. Before measuring resistance, disconnect all power, USB and scope leads.
   Leave the temporary reset contact open and verify zero voltage. Do not
   connect or disconnect the flex under power. Do not drive unknown pads.
3. Check lead resistance. Open [the measurement map](measurements.html)
   and select a field to highlight both probe points. The 33 entries
   include four unstable results. In the third group, keep the black lead
   on V and check both ends of R6 with the red lead. A1 faces the ICN6211
   and A2 is the opposite end. Record drifting readings as unstable.
   A1 and B1 are the upper ends of the left and right 472 resistors below U2.
   The earlier point B on EN is distinct from B1 and B2 on the 472 resistor.
4. Record units, keep unmeasured fields empty and use OL for overrange.
   Export the CSV before reloading or closing the page. Store local exports
   in this folder under the default name or in `.local/`.

## Photo registration and board scope

The locked image on **35H.Photo** contains the original [35H.jpg](35H.jpg)
bytes at 5460 × 3510 pixels. The board faces the viewer with the Waveshare
lettering upright. F.Cu denotes the photographed side for this reconstruction.
The image centre is at (148.5, 105) mm. The existing bench maps use a grid
of 1820 × 1170, with three image pixels per grid unit.

The fit uses 20.85 grid units per millimetre (62.55 source pixels/mm).
The visible spans of nine U1 intervals, eleven U2 intervals and fourteen
J1 intervals are approximately 122, 92 and 291 grid units. The corresponding
nominal pitches are 0.65, 0.40 and 1.00 mm. The KiCad image width is about
87.29 mm. For an existing grid position (x, y), the board position in mm is
`(148.5 + (x − 910) / 20.85, 105 + (y − 585) / 20.85)`.

The 22 footprints follow the image. Overlapping macro frames, perspective
and obscured solder joints limit accuracy. The outline follows the visible
rim approximately. Mounting holes, hidden copper, panel connector footprint,
remaining passives and the layer stack have not been reconstructed. There
are no copper tracks. A ratsnest line indicates schematic connectivity only.

| Objects | Placement basis |
| --- | --- |
| U1, U2, U3 | KiCad TSSOP-20, QFN-48 with EP and SOT-23-6, rotated 180°, 90° and 90° from the library orientations |
| R1–R8, C1–C2 | Standard 0603 footprints used as estimates of contact spacing |
| J1, J2 | Project footprints for the visible contacts only, with nominal 1.0 and 0.5 mm pitches. No connector part or hold-down geometry assumed |
| RN1–RN3 | Project footprint matching the photo orientation and the link numbering below |
| TP3, TP4, TP5, TP7 | Project footprints for X1, X2, G and T |
| TP1, TP2, TP6, TP8 | Rings and labels on **35H.Probes** at U1.12, U1.14, C1.1 and C2.1. The first two identify known nodes and do not locate the original hook points C and B |

## Electrical check of revision 0.4

[check.py](check.py) verifies seven sheets, 25 multi-terminal nets,
22 placements, symbol paths, pin tables, RGB endpoints and open pins.
KiCad CLI 10.0.9 reported zero board DRC violations and parity issues,
42 unrouted connections and **78 ERC errors on 65 unresolved terminals**.
No exclusions or no-connect flags hide missing routes. Cross-probing
in live windows and mechanical fit remain untested.

| ERC category | Count | Affected pins |
| --- | ---: | --- |
| pin_not_connected | 65 | U1 (14), U2 (41), U3 (3), J2 (3), R6/R7 (2), RN2 (2) |
| pin_not_driven | 10 | U2.8, 13, 18–23 and U3.3, 5 |
| power_pin_not_driven | 3 | U2.3, 12, 24 |

The last two rows refer to pins already counted in the first. The
verification checks for unexpected changes to this partial drawing.
A passing comparison does not imply a clean ERC or a working PCB.

## Additional references

- [Chipone ICN6211, v0.4, pp. 9–10](https://forum.cool-pi.com/assets/uploads/files/1674954399437-icn6211_mipi_rgb_specification_v04.pdf#page=9)
- [Stackpole EIA-96 marking table](https://www.stackpole-europe.com/PDF/SEI-Packaging.pdf#page=16)
- [Fluke resistance measurement procedure](https://media.fluke.com/e1cd3028-893f-4a9a-8a67-b10800c0e814_original%20file.pdf#page=12)
- [Waveshare 3.5inch DSI LCD (H)](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29)
