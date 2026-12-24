# 35H display power and touch wake

**Open question** — Can the powered Waveshare 3.5inch DSI LCD (H),
SKU 33087, enter standby without visible bars and still wake on GT911
touch? Turning off the backlight and stopping the host are insufficient
evidence of panel standby.

## Findings

After video stopped on the ESP32-P4 fixture, the module's local I²C bus
carried acknowledged writes of `14=43` and `2A=49`, followed by `56=93`.
The operator saw color bars with the backlight off. This happened with
a continuous HS clock request, LP-11 and ULPS, including trials without
DSI reads. The evidence points to the ICN6211 test generator. The identity
of the local master still needs confirmation.

A temporary DSI override cleared bit 3 of `2A`. The setting reverted even
without explicit handback to I²C. Holding a Nuvoton-side contact changed
the response but also turned the backlight on. Keep a passive control
when comparing [readbacks](../../reference/icn6211.md) with local writes.

## Evidence by experiment

| Record | What it establishes |
| --- | --- |
| [Power and ULPS](POWER.md) · [#9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9) | GT911 stayed responsive. All 100 ULPS cycles required a local ESP32-P4 PHY reset for video recovery. |
| [Stage A — read-only diagnostics](ICN6211_REINITIALIZATION.md) · [#11](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/11) | Register traces include transient 1024 × 600 settings and a return to 480 × 800 without video. The power-on defaults remain unknown. |
| [Stage B — local bus and EN](ICN6211_STAGE_B.md) · [#15](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/15) | Oscilloscope captures distinguish the initial BIST request from subsequent EN pulses and reconfiguration. See the [measurements and WaveDrom sources](stage-b/README.md). |

These records preserve the firmware revisions, timings and limitations
of each experiment. Use the [current ESP32-P4 bench project](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md)
for new measurements and the [examples](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/examples/README.md)
for continuous video checks.

## Evidence by hypothesis

| Hypothesis | Supporting evidence | Remaining limitation | Status |
|---|---|---|---|
| Local I²C explicitly requests the bridge's color bars | Repeated `14=43 2A=49` with ACK during passive stops | No simultaneous RGB pixel trace | Confirmed |
| BIST in ICN6211 produces the observed picture | Mode 4 readback, visual bars, temporary clearance and return | No synchronized optical marker | Strong evidence |
| A diagnostic read is required to start the bars | Some read trials blink | Passive stops reproduce the enable and bars | Rejected |
| Read traffic can provoke reconfiguration | Extra EN pulse and setup with one delayed group, timing changes with read schedule | No common marker or packet isolation | Strong evidence |
| N76E003AT20 participates in reconfiguration | EN continuity to pin 14, quiet bus during holds, first EN fall about 3.02 s after release in 7/7 windows | Drive direction and firmware function unverified | Strong evidence |
| The held contact is sufficient to turn off the backlight | One early pause looked dark, with uncertain contact timing | Light stayed on during closure in `backlight-ab` and returned in `dark-hold-repeat` | Rejected |
| A held contact can delay restoration of BIST after a DSI clear | At the later probe the repeat returned `41` three times, the open control returned `49` twice | One pair, different read errors and no common marker | Weak evidence |
| Leaving `7A=C1` keeps BIST off through the next probe | Temporary `41` verified | `3E` and `49` returned without an ESP handback | Rejected |
| 1024×600 is a power-on default | Stage A transient, EN low and no local writes of that geometry | No synchronized reset, power and readback trace or reset map | Inconclusive |
| A free-running watchdog periodically reloads the bridge | Repetitions during stage A polling | The schedule changed with diagnostic traffic and passive traces lack a stable period | Inconclusive |
| LCD standby with live GT911 | Backlight off and touch polling alive | Bars persist, panel rails and current unmeasured | Inconclusive |

## Reproducing on other hosts

- **Radxa Dragon Q6A** — The [GDM wake procedure](../../guides/sbc/radxa_dragon_q6a.md#tap-to-wake-at-gdm)
  exercises DPMS and the GT911. Compare the unlit panel under side light,
  the local bus and module current with the ESP32-P4 observations. The
  ESP32-P4 PHY reset is specific to that transmitter.
- **Other hosts** — Record the connector, module supply, link parameters,
  last frame, stop mode and power history. Include an unpolled control.
  Qualify the recovered picture and touch on each host independently.

Next, compare [backlight control and optical output](ICN6211_STAGE_B.md#next-measurements-on-the-module)
and record [VDD1 alongside EN](ICN6211_STAGE_B.md#pending-measurement-of-vdd1).
A Linux standby procedure still needs repeatable optical, current and wake
measurements on the destination hardware.

See the [board reconstruction](../../../kicad/README.md) and
[open connections #16](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/16).

The [Waveshare 35H FAQ](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29#FAQ)
covers compositor output control and lists backlight adjustment as unsupported. A [Raspberry Pi discussion](https://forums.raspberrypi.com/viewtopic.php?t=357266)
mentions MCU configuration on other boards and a similar `43/49` pair.
The [Configurator discussion](https://github.com/tdjastrzebski/ICN6211-Configurator/issues/1)
describes test patterns. None supplies a verified 35H standby contract.
Ask Waveshare for the SKU-specific schematic, EN and supply routing,
loss-of-video policy and supported standby command with touch active.
