# Waveshare 3.5inch DSI LCD (H)

Bring-up and diagnostics for the **35H, SKU 33087**. The module uses an
ICN6211 DSI-to-RGB bridge and a GT911 touch controller. The tested video
mode is 480 × 800 RGB888 at 60 Hz on one DSI lane.

## Start with your host

| Guide | Working configuration on the tested fixture | Still to verify |
| --- | --- | --- |
| [Radxa Dragon Q6A](docs/guides/sbc/radxa_dragon_q6a.md) | J10 via AC005, 33.15 MHz horizontal LP. A tap restored the GDM login screen. | [Cold start, repeated wake and rollback](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/2) |
| [BTT Pi 2 / CB2](docs/guides/sbc/btt_pi_2.md) | Armbian DSI console after reboot. Linux detected GT911. | [Packaged install, cold start and physical touch](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/6) |
| [ESP32-P4](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md) | J3, `video_lp`. Steady cross, motion and five simultaneous contacts. | [Remaining profile comparisons](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4) |

Check the [connector and supply](docs/reference/hardware.md) before connecting
the flex. The [examples](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/examples/README.md)
support ESP-IDF v5.5.4 and v6.1.1. The [video timing table](docs/reference/timings.md) explains how
the same geometry maps to the three hosts.

## Bench work

- [KiCad project](kicad/README.md) · [Continuity measurements](kicad/MEASUREMENTS.md) · [Schematic reconstruction #16](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/16)
- [Power and touch wake](docs/research/power-management/README.md) · [ICN6211 register reference](docs/reference/icn6211.md)
- [ESP32-P4 research firmware](target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md) for ESP-IDF v6.1.1, controlled frame stops and read-only bridge diagnostics.

**Standby remains open.** With video stopped, the backlight can go out
while color bars remain visible in reflected light. Check this separately
from flicker during active video.
