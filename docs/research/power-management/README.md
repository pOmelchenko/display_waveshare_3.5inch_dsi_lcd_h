# 35H display power and touch wake

**Open question** — Can the powered Waveshare 3.5inch DSI LCD (H),
SKU 33087, enter standby without visible bars and still wake on GT911
touch? Turning off the backlight and stopping the host are insufficient
evidence of panel standby.

## What we know

After video stopped on the ESP32-P4 fixture, the module's local I²C bus
carried acknowledged writes of `14=43` and `2A=49`, followed by `56=93`.
The operator saw color bars with the backlight off. This happened with
a continuous HS clock request, LP-11 and ULPS, including trials without
DSI reads. The evidence points to the ICN6211 test generator. The identity
of the local master still needs confirmation.

A temporary DSI override cleared BIST only briefly. Diagnostic reads can
also disturb the receiver. Start host comparisons with a passive run and
record touch, backlight, visible pixels and video recovery separately.

## Evidence by experiment

| Record | What it establishes |
| --- | --- |
| [Power and ULPS](POWER.md) · [#9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9) | GT911 stayed responsive. All 100 ULPS cycles required a local ESP32-P4 PHY reset for video recovery. |
| [Stage A — read-only diagnostics](ICN6211_REINITIALIZATION.md) · [#11](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/11) | Register traces include transient 1024 × 600 settings and a return to 480 × 800 without video. The power-on defaults remain unknown. |
| [Stage B — local bus and EN](ICN6211_STAGE_B.md) | Oscilloscope captures distinguish the initial BIST request from subsequent EN pulses and reconfiguration. See the [measurements and WaveDrom sources](stage-b/README.md). |

These records preserve the firmware revisions, timings and limitations
of each experiment. Use the [current ESP32-P4 bench project](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md)
for new measurements and the [examples](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/examples/README.md)
for continuous video checks.

## Reproducing on other hosts

- **Radxa Dragon Q6A** — The [GDM wake procedure](../../guides/sbc/radxa_dragon_q6a.md#tap-to-wake-at-gdm)
  exercises DPMS and the GT911. Compare the unlit panel under side light,
  the local bus and module current with the ESP32-P4 observations. The
  ESP32-P4 PHY reset is specific to that transmitter.
- **Other hosts** — Record the connector, module supply, link parameters,
  last frame, stop mode and power history. Include an unpolled control.
  Qualify the recovered picture and touch on each host independently.

The next module measurement is [VDD1 alongside EN](ICN6211_STAGE_B.md#pending-measurement-of-vdd1).
A Linux standby procedure still needs repeatable optical, current and wake
measurements on the destination hardware.
