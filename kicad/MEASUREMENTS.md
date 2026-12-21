# 35H schematic evidence and measurement log

[KiCad project](35H.kicad_pro) · [Probe map](measurements.html) · [Trace map](traces.html) · [Photo](35H.jpg)

Revision 0.4 covers one Waveshare 3.5inch DSI LCD (H), SKU 33087.
The reference designators and probe IDs are local to this reconstruction.
See [display sleep](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9)
and [bridge reinitialization](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/11)
for the scope of the experiments. The latest drawing reuses the recorded
measurements. It adds no new physical observations.

## Reading the schematic

The seven sheets cover the controller board. U1 is the microcontroller,
U2 is the DSI bridge and U3 is the candidate backlight driver. The touch assembly ends at J2. The GT911, LCD glass and untraced
components on the flexes are outside the reconstruction. A bare pin means
its route is still unknown. No pin has been marked deliberately unused.

| Symbol | Package and pin source | Interpretation |
| --- | --- | --- |
| U1 | [N76E003AT20, TSSOP-20, Fig. 4.1 and pin table](https://www.nuvoton.com/export/resource-files/DS_N76E003_EN_Rev1.08.pdf#page=11) | All 20 pins appear once. Selected alternate functions are shown for orientation. Firmware can also remap SDA/SCL to pins 8/18. Pin names do not identify the active mux. |
| U2 | [ICN6211 v0.4, pin table pp. 9–10](https://bbs.aw-ol.com/assets/uploads/files/1628522626092-icn6211_mipi_rgb_specification_v04.pdf#page=9) and [package p. 23](https://bbs.aw-ol.com/assets/uploads/files/1628522626092-icn6211_mipi_rgb_specification_v04.pdf#page=23) | The QFN has 48 numbered perimeter pins. KiCad uses 49 for the exposed pad of its 6 × 6 mm footprint. Its connection on this module is unknown. VCORE is a regulator output. No VDD1, VDD2 or VDD3 routing is assumed. |
| U3 | [AP3032, SOT-23-6, pp. 2–3](https://www.mouser.com/datasheet/2/115/AP3032-271463.pdf#page=2) | The marking GJL and three traced pins support this six-pin candidate. SW, FB and OV still need verification. The question mark flags the provisional part identification. |

The IC footprints describe package candidates only. Other package sizes
and the panel connector pin count are unverified. Test points add no parts
to the BOM. Four correspond to distinct exposed pads on the board.

| Net | Schematic test points | Bench IDs | Evidence |
| --- | --- | --- | --- |
| LOCAL_SCL | TP1 | C | Continuity to U1.12 |
| BRIDGE_EN | TP2 | B | Continuity to U1.14 and U2.11 |
| BL_MCU | TP3 | X1 | Continuity to U1.3 and M |
| GND | TP4, TP5 | X2, G | Common return |
| VDD | TP6 | V | U1.9 and U3.6, called MCU_VDD in the earlier drawing |
| MCU_P20 | TP7, TP8 | T, D | U1.4, R8 and C2 |

BL_LINK and BL_CTRL distinguish the two sides of R2. The zero-ohm
link makes those sides hard to distinguish with a meter. The drawing
shows a possible order of branches. The reset experiment used an external 2.2 kΩ resistor.

The [host pin table](../docs/guides/sbc/radxa_dragon_q6a.md) supplies J1
numbering, ground contacts and +3V3 on pins 14–15. J2 markings read VDD,
GND, INT, SDA and SCL on pins 2 through 6. Pin 1 remains unidentified.
Ground symbols use the documented ground functions, including U2.35,
J1 and J2.3. Only the subset in the bench table below was measured.
The schematic treats +3V3 and VDD as distinct until their path is known.
J2.2 stays open. Power flags mark supply boundaries for ERC. They cannot
establish a physical source, a voltage or the state of a rail in sleep.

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

**35H.References** holds the board designators. The photograph provides
positions only. The meter readings and optical assumptions below retain
their original evidence status.

## Measured paths and component identification

Resistance measurements were taken with power disconnected.
Zero means within the resolution of the meter and leads. Continuity alone
cannot establish signal direction or which device drives a line.

| Path | Evidence and limits |
| --- | --- |
| Bridge enable | B (TP2), Nuvoton U1 pin 14 and Chipone U2 pin 11 measured near lead resistance, about 0.2 Ω. |
| Local clock | C (TP1) has continuity to U1 pin 12. The complete route to U2 still needs testing. |
| Ground | G (TP5), X2 (TP4), U1 pin 7 and U3 pin 2 share ground. |
| Shared supply | L (R3 pin 1) and V (TP6) have continuity. The VDD net includes U1 pin 9 (VDD) and U3 pin 6 (VIN). Its voltage and source remain unknown. |
| R6 and R7 | Both parts are marked 472 (nominally 4.7 kΩ). The two checks below disagree on which ends are common. The connection to VDD remains unresolved. |
| C1 | The upper capacitor beside U1 connects V (left terminal) to W (right terminal, ground). Its capacitance remains unknown. |
| U1 pin 4 | T (TP7, second square pad from the right) and D (TP8, left terminal of the lower capacitor beside U1) share the MCU_P20 net with U1 pin 4. The temporary 2.2 kΩ resistor is external. F (right terminal of C2) has continuity to ground. C2 spans MCU_P20 and GND. Its capacitance remains unknown. |
| R8, U1 pin 4 pull-up | RL (left end, R8 pin 1) connects to T. RR (right end, pin 2) connects to V. The 01C marking indicates a nominal 10 kΩ. The in-circuit reading was 9.6 kΩ. |
| Backlight control | X1 (TP3) connects to U1 pin 3 and the M end of the 01B resistor. K is the opposite end. U1.3 to Z measured about 1 kΩ. Z has continuity to U3 pin 4 through the 0 Ω link. Branch order across that link remains uncertain. |
| Bias resistor | L connects to U3 pin 6 and P to U3 pin 4. The 01C marking suggests 10 kΩ. The in-circuit reading was about 7 kΩ. Supply voltage remains open. |
| Driver U3 | The GJL marking and traced pins 2, 4 and 6 agree with an AP3032. This identification is provisional. Backlight state alone cannot establish LCD sleep. |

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

The V readings would put A2 and B2 on one rail. The later cross-check
gave 9.4 kΩ between those pads and 0 Ω between A1 and B1. The higher
reading is consistent with two nominal 4.7 kΩ resistors in series. It cannot
identify the common node. The table retains the reported order of both
runs. Use the bridge package as the orientation reference for the repeat check.

The operator saw 2.3 MΩ and later 7.4 kΩ on the pin 12 pairs and reported
2.3 MΩ on the pin 11 pairs, then flagged drifting readings. These are
transient indications only. All four checks remain inconclusive. The model
uses none of these numbers for connectivity or component values.
Keep pickup C distinct from A1 and B1 pending
identification. The [first hand count](../docs/research/power-management/ICN6211_STAGE_B.md#button-on-the-nuvoton-side)
suggested pins 5 and 6. Check this separately. The [Nuvoton pin table](https://www.nuvoton.com/export/resource-files/DS_N76E003_EN_Rev1.08.pdf#page=17)
lists GPIO functions P3.0 and P1.7 for these pins. Continuity would identify
a physical path only.

The RL to T and V to RR continuity readings locate R8 between VDD and MCU_P20. The
[marking table](https://www.stackpole-europe.com/PDF/SEI-Packaging.pdf#page=16)
gives 10 kΩ for 01C. The measurement across R8 includes parallel paths.
Probe polarity for that reading was not recorded. The capacitance of C2
and the time constant at pin 4 remain unknown.

In a fixed network of linear resistors, the [effective resistance](https://math.pku.edu.cn/teachers/yaoy/Fall2011/KleinRandic1993.pdf#page=9)
from X2 to RL would be at most 3.5 + 9.6 = 13.1 kΩ. The measured 29.4 kΩ
exceeds that bound. The [Fluke resistance measurement notes](https://www.fluke-direct.com/pdfs/cache/www.fluke-direct.com/flk-87-vmax-cal/manual/flk-87-vmax-cal-manual.pdf#page=21)
explain how the meter can bias semiconductor junctions. The cause on this
board is unresolved. The model uses the two direct continuity readings for
the connections and retains the three resistance readings for comparison.

The [Nuvoton pin table](https://www.nuvoton.com/export/resource-files/DS_N76E003_EN_Rev1.08.pdf#page=17)
lists P2.0 and active-low reset on pin 4. The measurements locate the
temporary contact electrically. They cannot establish the configured pin
function or which device sent a command on the local I²C bus.

X2 is the middle of the three narrow edge pads. X3 is the upper pad.
The V to X3 and L to X3 readings sample the same rail from two points.
Neither shows continuity to X3. With the black lead on X3, both ends of
R1 (M and K) read 2.3 MΩ. Those readings show no direct connection to
either side of the control resistor. The 2.3 kΩ reading from X3 to ground
is an in-circuit measurement. X3 remains unassigned. The 3.5 kΩ reading spans
the entire unpowered supply rail and cannot determine the capacitance of C1.
Continuity between the supply pins does not establish how the backlight is
switched or whether the LCD panel or GT911 shares that rail.

## Routes inferred from the photograph

The J1 signal paths, RN1–RN3, R4/R5 and OPT_SCL/OPT_SDA connections
are **photo hypotheses**. Their placement on separate sheets does not change their status.
The map and CSV retain the visible trace endpoints. The old M1–M3
placeholders have no physical counterpart and are omitted from the circuit.

The stock R_Pack02 symbol pairs 1 with 4 and 2 with 3. Each RN uses
pins 1 and 2 at the connector and pins 4 and 3 at the receiver,
with the negative leg first on each side. This is a pin convention for the proposed
topology. It replaces the former drawing's local pin numbering. RN2.4
and RN2.3 end at the V3/V4 side of the hidden clock route. U2.19 and
U2.18 end at V1/V2 on the opposite side. Those pairs are deliberately
separate. No DC continuity across the hidden region has been established.

R6.1 and R7.1 are the suggested bridge ends A1 and B1. The OPT_SCL and
OPT_SDA names mark that tentative placement. R6.2 and R7.2 remain open.
Neither bus has been joined to LOCAL_SCL, U1.11 or the touch bus. This
separation in the drawing cannot establish physical isolation.

| Group | Remaining checks |
| --- | --- |
| J1 and RN1–3 | Verify connector orientation, links inside the three four-terminal parts and the hidden clock route. Visible D1 traces do not establish a two-lane operating mode. |
| Touch bus | Check the two 0 Ω links from J1 pins 11 and 12 toward J2 pins 6 and 5. The latter numbers come from the flex markings. |
| Local I²C | Recheck V to A1 and A2 on R6 using the component landmarks. Defer MCU pin assignments until continuity is reproducible. Their assignments to U2 pins 9 and 10 remain provisional. The shared rail voltage is unknown. |
| RGB | [RGB.csv](RGB.csv) lists 24 proposed endpoints, including 11 pads, 12 vias and one edge. The panel pin numbers and RGB bit order remain unknown. |

Coordinates use the top left of [35H.jpg](35H.jpg) as the origin on a
1820 × 1170 grid with the Waveshare lettering upright. L01 is the leftmost
visible solder joint in the upper row of the large panel connector. Dashed
segments cross obscured areas. The macro photograph combines views of the
same board. Verify continuity before promoting any inferred route.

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

## Electrical check of revision 0.4

KiCad CLI 10.0.9 exported seven sheets. The 25 nets with at least two
endpoints match revision 0.3 by terminal set, including the eight control
and supply nets. Some net names now include the parent sheet. The remaining
connections include documented pin assignments and the photo hypotheses.
[check.py](check.py) compares the exported nets, the three pin tables,
the RGB list and the set of open terminals. See the [run instructions](README.md).

Board DRC with schematic parity reported zero parity issues and zero
other design-rule violations. It separately reported 42 unrouted
connections. All 22 physical footprints use their child sheet and symbol
UUIDs. This checks data links offline. Live window selection and the
mechanical fit on a physical assembly have not been tested.

ERC reports 78 errors on 65 unresolved terminals. No exclusions or no-connect flags hide missing routes.

| ERC category | Count | Affected pins |
| --- | ---: | --- |
| pin_not_connected | 65 | U1 (14), U2 (41), U3 (3), J2 (3), R6/R7 (2), RN2 (2) |
| pin_not_driven | 10 | U2.8, 13, 18–23 and U3.3, 5 |
| power_pin_not_driven | 3 | U2.3, 12, 24 |

The last two rows refer to pins already counted in the first. The
verification checks for unexpected changes to this partial drawing.
A passing comparison does not imply a clean ERC or a working PCB.

## References

- [Nuvoton N76E003, rev. 1.08, TSSOP-20, p. 11](https://www.nuvoton.com/export/resource-files/DS_N76E003_EN_Rev1.08.pdf#page=11)
- [Chipone ICN6211, v0.4, pp. 9–10](https://forum.cool-pi.com/assets/uploads/files/1674954399437-icn6211_mipi_rgb_specification_v04.pdf#page=9)
- [Diodes AP3032, rev. 1.2, pp. 2–3](https://www.mouser.com/datasheet/2/115/AP3032-271463.pdf#page=2)
- [Stackpole EIA-96 marking table](https://www.stackpole-europe.com/PDF/SEI-Packaging.pdf#page=16)
- [Fluke resistance measurement procedure](https://media.fluke.com/e1cd3028-893f-4a9a-8a67-b10800c0e814_original%20file.pdf#page=12)
- [Waveshare 3.5inch DSI LCD (H)](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29)
