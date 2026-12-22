# Waveshare 3.5inch DSI LCD (H)

## Radxa Dragon Q6A

The [Radxa Dragon Q6A guide](docs/guides/sbc/radxa_dragon_q6a.md)
covers the J10 adapter, installation, recovery and hardware checks for
Waveshare SKU 33087 and its Goodix GT911 touchscreen.

On Q6A the recommended trial now uses 480 × 800 at 60 Hz with a 33.15 MHz
pixel clock and low-power intervals in both horizontal porches. The previous
picture / stripes / black cycle did not recur in the recorded warm-start
sample. Cold-start repeatability remains open in
[#2](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/2).

Copy the [Q6A package](target/sbc/radxa_dragon_q6a/) to the board and run
`sudo python3 install.py` from that directory. Select **Waveshare 35H
(33.15 MHz, burst, HFP/HBP LP)** in embloader. The original boot entry
remains available. The installer leaves the current boot selection unchanged.

After booting the 35H profile, see [tap to wake at the GDM login screen](docs/guides/sbc/radxa_dragon_q6a.md#tap-to-wake-at-gdm).

[Original board work](https://github.com/pOmelchenko/radxa_dragon_q6a/pull/2)

## ESP32-P4 examples

The [ESP32-P4 project](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md)
builds a [static cross and an animated GT911 demo](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/examples/README.md)
on ESP-IDF v5.5.4 and v6.1.1.

## Display power research

The [35H power investigation](docs/research/power-management/README.md)
tracks color bars after video stops, bridge configuration and touch wake
across hosts. The [ESP32-P4 bench firmware](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md)
is a separate v6.1.1 build. A repeatable LCD standby sequence with
touch active remains open.

The [Stage B report](docs/research/power-management/ICN6211_STAGE_B.md)
compares 31 scope captures. The [KiCad project](kicad/) links the seven
schematic sheets to the board photograph. The [measurement log](kicad/MEASUREMENTS.md)
separates measured connections from routes inferred from the photo.

## Qualification issues

- Flicker and cold-start stability · [#2](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/2)
- [ESP32-P4 display test and DSI profiles](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md) · [#4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4)
- [35H sleep, ICN6211 readback and GT911 wake](docs/research/power-management/POWER.md) · [#9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9)
- [ICN6211 reinitialization on ESP32-P4](docs/research/power-management/ICN6211_REINITIALIZATION.md) · [#11](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/11)
- [35H local I²C, BIST and EN measurements](docs/research/power-management/ICN6211_STAGE_B.md) · [#9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9)
- [BTT Pi 2 console and GT911](docs/guides/sbc/btt_pi_2.md) · [#6](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/6)

Check the linked issues for scope, prerequisites and current decisions.
Only the documented test configuration carries a hardware result.

## BTT Pi 2

The [BTT Pi 2 guide](docs/guides/sbc/btt_pi_2.md) covers the universal
DSI socket, CB2 Armbian overlay and recovery. The 35H displayed a stable
console after reboot. Linux detected the GT911 on I²C2. Physical touch
and cold-start checks remain open.
