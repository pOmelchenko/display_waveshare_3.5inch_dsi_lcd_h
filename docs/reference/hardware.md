# 35H hardware and connectors

These connections apply to the [Waveshare 3.5inch DSI LCD (H), SKU 33087](https://www.waveshare.com/3.5inch-dsi-lcd-h.htm).
Check the module suffix, board revision, connector orientation and pin
numbers before connecting a cable. Remove power and USB before changing
the flex. The 3.5 E uses a different panel.

## Host connection

J1 in the [schematic](../../kicad/README.md) is the 15-pin DISPLAY connector.
The Q6A column describes the required routing from the [V1.21 schematic,
sheets 6 and 31](https://github.com/pOmelchenko/radxa_dragon_q6a/blob/025dce5f15c1bcffed1d3b4cfa24ce6f895c3146/docs/vendor/radxa-q6a-schematic-v1.21.pdf).
Continuity through the specific AC005 still needs verification.

| J1 pin | Signal | Q6A J10 |
| --- | --- | --- |
| 1, 4, 7, 10, 13 | GND | Common ground, e.g. 6, 9, 12, 15, 28 |
| 2, 3 | D1−, D1+ | 10, 11 (unused in the one-lane profile) |
| 5, 6 | CLK−, CLK+ | 13, 14 |
| 8, 9 | D0−, D0+ | 7, 8 |
| 11, 12 | SCL, SDA | 27, 26 (TP_SCL and TP_SDA on the 3.3 V side of U8) |
| 14, 15 | +3.3 V | 30, 31 (VCC_3V3_LCD) |

J1 carries no separate touch INT or RESET signal. The tested GT911
responded at `0x5D`. The host bus and the module's local bridge control
bus require separate observations.

| Host | Display connector | GT911 |
| --- | --- | --- |
| [Q6A](../guides/sbc/radxa_dragon_q6a.md#connection) | 39-pin J10 via AC005 | I²C13, polled |
| [BTT Pi 2](../guides/sbc/btt_pi_2.md) | Universal DSI, CB2 DSI1 | I²C2 |
| [ESP32-P4 Rev1.2](../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md) | J3, 15-to-15-pin cable | GPIO7 SDA, GPIO8 SCL, 400 kHz |

## Module-side measurements

| KiCad reference | Role | Evidence boundary |
| --- | --- | --- |
| U1 | Nuvoton N76E003AT20 | Pin 14 has continuity to bridge EN. Drive direction and firmware policy remain open. |
| U2 | Chipone ICN6211 | DSI to parallel RGB. [Register map and read limits](icn6211.md). |
| U3 | LED driver marked GJL | AP3032 candidate. Check the three unresolved pins before relying on its pinout. |
| J2 | Touch flex | Pin 3 is ground. Verify the VDD route before assuming independent touch power. |

On Q6A, GPIO80 controls the supply shared by the panel and GT911.
Interrupting it also removes touch power. On the controller board the
connection from J1 +3.3 V to the measured VDD net remains unresolved.
See the [probe map and electrical evidence](../../kicad/MEASUREMENTS.md).
The [power study](../research/power-management/README.md) separates
the visible picture, backlight, host state and panel activity.
