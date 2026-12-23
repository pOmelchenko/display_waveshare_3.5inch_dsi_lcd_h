# ICN6211 on the Waveshare 35H, stage B

**18–20 December 2026 · One SKU 33087 module · ESP32-P4 and Rigol DHO924S**

[Stage B #15](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/15) connects
[readback on the ESP32-P4](ICN6211_REINITIALIZATION.md) to local
transactions on the display. **The module requests bars even when
the host sends no diagnostics.** A temporary DSI clear succeeded,
but no repeatable dark standby with touch wake has been established.
See the [conclusions and evidence limits](README.md#evidence-by-hypothesis).

## What the bus shows

The [31 Memory BINs](stage-b/captures.csv) include 23 with decoded
transactions, two quiet windows and six timing-only records. All 1,119
decoded writes addressed local `0x2C` (wire `58`) with 3,357 ACK levels.
A local ACK cannot identify the sender or verify the change. The external
GT911 bus did not expose this address. Gaps over 10 ms separate
[117 bursts](stage-b/bursts.csv) into four sequences.

| Sequence | Occurrences | Writes per burst | Register order in hex |
|---|---:|---:|---|
| `bars` | 31 | 3 | `B6=20 14=43 2A=49` |
| `internal` | 22 | 1 | `56=93` |
| `prepare` | 28 | 5 | `14=04 11=88 2A=01 2E=40 2F=40` |
| `setup` | 36 | 24 | Starts at `20=E0` and finishes at `09=10` |

Every `internal` followed `bars`. The two data ACKs were 101.712–101.784 ms
apart. The `setup` sequence was identical on every occurrence.

The [24 setup writes](stage-b/sequences.csv) restore geometry before
the one-lane field, then BIST disable, MIPI clock selection and finally
`09=10`. This explains the mixed geometry/lane observations in Stage A.
No decoded sequence writes the 1024 × 600 tuple or `7A`.
See [register definitions](../../reference/icn6211.md).

### The local write that enables BIST

In `en-4s` the third write ran from 2.182 to 2.566 ms after the
first START. Data ACK was at 2.542 ms. SCL and SDA were sampled at
1.5 V. Read SDA on rising SCL. `A` denotes a low ACK bit.

![SCL and SDA for the 0x58, 0x2A, 0x49 write, with three ACKs](diagrams/i2c-bist.svg)

[WaveJSON · i2c-bist](diagrams/i2c-bist.json)

## Startup and passive stops

Four power-up captures lack a rail or video marker. The longest included
two `bars` bursts and ended with 3.557 s of quiet after `internal`.
A subsequent 30 s wait did not retrigger on `2A=49`. Neither observation
establishes a startup delay or a free-running watchdog.

The controlled [Stage A fixture](ICN6211_REINITIALIZATION.md#bench-record-2026-12-18)
ran `71f1f71` and `video_lp`. A white cross preceded each stop. Passive
means no DSI reads, BTA or configuration writes from boot.

| Capture | Host pause | Local bus and recovery |
|---|---|---|
| `lp11-12s` | 12 s, LP-11 | Four writes, `bars → internal`. Unlit bars and clock face on return |
| `ulps-12s` | 12 s, D0 and CLK in ULPS | Same four writes and visual result. P4 needed its local PHY reset to resume |
| `hs-12s-a`, `hs-12s-b` | 12 s each, `video_stop` with HS requested | Same four writes twice. Operator confirmed unlit bars and normal return on the last repeat |
| `lp11-3s`, `hs-3s` | 3 s, LP-11 or HS requested | Both include recovery. Identical 33 writes in order `bars → internal → prepare → setup` |

The 10 s records contain about 5 s after the first START. They do not
cover the entire 12 s pauses. The two long HS captures were assigned
by save order and have indistinguishable bytes. HS request is a host
status bit. Sustained clock activity on the wire was not measured.

## Can DSI keep BIST off?

These were **separate, temporary bench builds** made after stage A.
They used LP Generic Short Write, VC0, type `0x23`, for two specific
registers only. The requests below are a record of what was tested.
The committed firmware remains read-only. There were no DCS panel
commands, Nuvoton firmware changes or persistent GT911 changes.

The host kept the HS clock request asserted with video stopped. All
trials first confirmed `C1 62 11`, `7A=3E` and two readings of `2A=49`
after an initial read error. The [ESP attempt log](stage-b/host.csv)
distinguishes requests from successful readback. Its time origin is entry
to the stopped state. Delay and write rows are never read results.

| Trial | ESP action | Result before video restart |
|---|---|---|
| `control-1`, `control-2`, `control` | Reads and a matched delay, 16 s stop | Valid `2A` reads gave `49`. The operator saw flicker even without a write. Only the last control has a paired BIN |
| `clear` | Requested `2A=41` with `7A=3E`, 16 s stop | Every valid `2A` read gave `49`, including the read starting 76 µs after the request began. No confirmed clear |
| `switch` | Requested `7A=C1`, `2A=41`, then `7A=3E`, 16 s stop | Read back all three changes. `41` was still present 221, 649 and 3,076 µs from the clear request. Later valid reads gave `49`. The operator saw the bars disappear and return |
| `retain` | Requested `7A=C1` and `2A=41`, omitted the return request | Read back `C1` and `41`. After the quiet interval the ESP again read `3E` three times and `49` five times. The operator reported blinking bars |

In `retain` the first `7A` attempt after 5.007137 s of silence failed
with `INT_ST0=0x40`. The next valid read returned `3E`. The check itself
could have disturbed the receiver. The first three plotted records match
for 70 local writes. `retain` matches for 66. Its local `2A=49` ACK
followed `2A=01` by 1085.482 ms from `prepare` and 824.478 ms from
`setup`. Both intervals use local ACKs. EN was unprobed.

Each label starts at a local data ACK rounded to 50 ms. The two
`01` writes belong to `prepare` and `setup`. Width is for readability.

![Local writes to 2A and 56 in the control, clear, switch and retain trials](diagrams/routes.svg)

[WaveJSON · routes](diagrams/routes.json)

## Bridge EN during a passive stop and a read probe

The [ICN6211 v0.4 pin table, pp. 8–10](https://forum.cool-pi.com/assets/uploads/files/1674954399437-icn6211_mipi_rgb_specification_v04.pdf#page=10)
specifies reset when EN on chip pin 11 is low. The CH4 connection
measured approximately 1 kΩ to pin 12, 0 Ω to pin 11 and 5 kΩ to pin 10.
EN idled near 3.3 V. The read-only image ran with the contact open.
CH1 SDA and CH2 SCL were reversed relative to the earlier captures.
Decoding agreed at six thresholds from 0.8 to 2.2 V at 500 kSa/s.
Use the [data dictionary](stage-b/README.md) for time bases. The host
and scope clocks have no shared marker.

| Scope file | ESP run | Time from final VSYNC to restart request | EN low intervals from first local START | Visual check |
|---|---:|---:|---|---|
| `en-6s` | 1 | 6.000735 s | 6.092574–6.193412 s | Screen not observed |
| `en-4s` | 2 | 4.004066 s | 4.092638–4.193464 s | Unlit bars, normal clock on return |
| No paired file | 3 | 4.010034 s | Acquisition missed | Excluded from pulse counts |
| `en-read` | 4 | 4.003338 s | 1.789314–1.890176 s and 4.092654–4.193512 s | Bars blinked, video returned |

Both passive files show the same 33 writes as `hs-3s`. EN stayed high
through `bars → internal`. The read trial shows **two** full sequences.
Its `prepare` bursts were 2.303338 s apart, close to the host's 2.303303 s
from first read attempt to restart request. The extra pulse during the
pause supports an effect of probing. Attribution to a single packet
requires synchronization.

B, I, P and S mark `bars`, `internal`, `prepare` and `setup` burst
starts, rounded to 25 ms along with EN edges.

![One EN pulse at recovery in the passive run and an extra pulse with a read group](diagrams/enable.svg)

[WaveJSON · enable](diagrams/enable.json)

All four [measured pulses](stage-b/en-intervals.csv) follow the same order.

- From the `2A=01` data ACK to EN falling took 103.560–103.600 ms.
  The final `2F=40` STOP preceded EN falling by 101.354–101.394 ms.
- EN stayed low for 100.826–100.862 ms with a median near 0.09 V.
  Both bus wires spent about 99 ms low. CH3 remained high.
- The first timing write began 50.132–50.152 ms after EN rose.

The low level meets the documented reset condition if the supply is valid.
A collapsing supply or pull-up could also take EN and both bus lines low.
The EN traces alone cannot establish that the Nuvoton actively pulls EN
down, or that a reset caused the `7A` change in a different trial.

### EN and the local bus at both edges

In `en-4s`, EN fell first. SCL and SDA recovered just one 2 µs
sample apart. The bottom window magnifies time by 10×. Thresholds
are 1 V falling and 2 V rising. No supply rail was probed.

![The EN pulse starts before the extended SCL and SDA lows while the button stays high](diagrams/en-edges.svg)

[WaveJSON · en-edges](diagrams/en-edges.json)

See the [sampling scales and renderer](stage-b/README.md#wavedrom).

### Repeating the read-only comparison

Use the [bench build and console](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md#compare-passive-and-sampled-pauses).
Boot passive, leave the contact open, disable automatic snapshots,
autosleep and touch wake. Confirm motion and GT911. Arm and save a
separate full-memory acquisition for each stop. Use the same host state
for the delayed read.

```text
diag profile passive
diag frame cross
diag loss video_stop 6000
diag loss video_stop 4000
```

For the matched four-second stop, issue one delayed group with guards.

```text
diag profile bist
diag order forward
diag guards on
diag loss video_stop 4000 1700
diag export
```

In [run 4](stage-b/en-reads.csv) `09` failed after 12009 µs with
`INT_ST0=0x40`. The next reads gave `14=43 2A=49 56=93 09=10 56=93`.
All four [host runs](stage-b/en-runs.csv) resumed near 60 Hz with GT911
polling and no I²C errors.

## Button on the Nuvoton side

The [continuity map](../../../kicad/MEASUREMENTS.md) places C on U1.12
and bridge EN on U1.14. Verify the complete SDA/SCL path before assigning
a master. The test contact connected pad 4 through 2.2 kΩ to grounded
pad 5. CH3 measured the MCU side. A low level alone cannot prove MCU
reset. Use the final rising 1.5 V crossing after bounce as release.

In [five decoded releases](stage-b/captures.csv) the first START
followed release by 3171.046–3172.056 ms. All matched for 56 writes,
including `2A=49` at 5240.780–5242.340 ms. With live video,
`2A=01` followed 254.880–254.942 ms later. In `release` there were
no further writes for 4.760 s. Neither GT911 tap can be timed to release.

## Contact hold and release

For the eight follow-up captures, CH1–4 measured SDA, SCL, the
contact and ICN6211 EN. All pauses retained the HS request on a
configured module. The [ESP timings](stage-b/contact-host.csv) lack
a shared marker with the scope. Optical observations are visual.

During each [longest low](stage-b/contact-windows.csv) the contact
median was 0.602–0.605 V. All other channels stayed above 3 V.
The [first EN fall](stage-b/contact-en.csv) occurred 3019.790–3021.380 ms
after release in **7/7** captures where release was visible. The second
fell at 3759.650–3761.740 ms in all six records covering that interval. The third varied from 5599.030 to
26043.280 ms. All 20 pulses lasted 100.820–100.910 ms.

| Capture | Evidence beyond the timing tables |
| --- | --- |
| `reset-en-repeat` | 27 contact crossings in 1.382 ms. No release in window. |
| `reset-en-scl` | Release and three EN pulses with decoded setup writes. |
| `hold-minute` | One additional tap, dark before release then bars and motion. The 60 s refers to the host pause. Only 9.581320 s of stable closure was captured. |
| `hold-return-force` | Motion returned before release after a 10 s pause. No video marker. |
| `contact-bounce` | Three brief highs and no planned pause. Dimming unresolved. |
| `hold-three` | Three returns before release, no bars noticed. Capture ends before the usual 5.24 s event. |
| `backlight-ab` | In darkness the light went out with contact open and stayed on when held. |
| `dark-hold-repeat` | Closure lit the bars after blanking. The bars disappeared and the dial was visible after release. |

### A release with decoded writes

In `reset-en-scl` all 85 writes and 255 ACKs agreed at 1.2, 1.5,
1.7 and 2 V. After `2A=49` the next `2A=01` came 594.844 ms later.
EN was high at both ACKs and fell 103.574 ms after the clear ACK.
The diagram rounds STARTs and edges to 20 ms relative to release.

![Three EN pulses and six decoded I²C bursts after release in reset-en-scl](diagrams/contact-release.svg)

[WaveJSON · contact-release](diagrams/contact-release.json)

### Recovery and backlight with no bridge diagnostics

The six 100 kSa/s records contain [SDA timing](stage-b/contact-sda.csv)
only. In `hold-three`, each 5.004–5.010 s pause ended with 59.817–59.974 Hz
DMA and VSYNC, no DSI or I²C errors and no underruns. This covers
short stops on a configured link. CH4 measures EN, leaving the LED
driver control unobserved.

### Clearing BIST after the light went out

On 20 December the temporary **Switch** build repeated the same
`7A=C1 → 2A=41 → 7A=3E` requests with video stopped. The
[readback table](stage-b/dark-readback.csv) distinguishes requests,
failed attempts and valid bytes. Its time origin is entry to
`video_stop` on the ESP. Only the last row below has a scope capture.

| Trial | Valid `2A` before / immediately after | First valid later read from start of the clear request | Valid later `2A` | Read errors |
|---|---|---:|---|---|
| Open control | `49 / 41` | 9.999570 s | `49` twice | Initial ID and later `2A`, both `0x40` |
| Contact unverified | `49 / 41` | 9.999568 s | `49` twice | Initial `0x240`, later `0x40` |
| `dark-hold-repeat` | `49 / 41` | 9.987267 s | `41` three times | Initial ID `0x40` |

The open and held trials both read `41` in reads starting 63 µs after the request
began and again after returning to I²C. Both later read `7A=3E`.
A failed open-control check may itself have disturbed the receiver.
The gap cannot establish continuous suppression.

The held repeat counted 2,170 GT911 polls over 22.050 s with stationary
DMA and VSYNC. No touch was attempted. Video resumed at 60 Hz with two
DSI error indications, one failed read and no I²C errors.

## Implications for Linux and the next measurement

For Q6A, keep a passive DPMS-off baseline without bridge polling. Log
backlight, touch, actual frame cessation and restart separately. Do not
adopt a loop that repeatedly clears BIST or treat ULPS as panel standby.
The [Linux bridge disable path](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/bridge/chipone-icn6211.c#L456-L473)
uses available regulators and enable GPIO. Access to these controls
independently of GT911 on this board has not been demonstrated.

### Next measurements on the module

The [backlight map](../../../kicad/MEASUREMENTS.md#measured-paths-and-component-identification)
places X1 on Nuvoton pin 3. The measured path from X1 to Z through
the 01B part is about 1 kΩ. Record both sides together with the
contact and an optical or current measurement. Compare closing before
and after frame loss. Keep a separate run for SDA, SCL, EN and a common
host marker. Verify a fresh GT911 press and release while dark and test
whether it actually starts recovery. A timer-driven return cannot
demonstrate touch wake.

### Pending measurement of VDD1

**VDD1 is ICN6211 QFN pin 12.** Pin 12 on the 15-pin display connector
is SDA. With the DSI cable at the top, the left pad of the beige
capacitor immediately above the resistor marked `810` is a candidate
on this board. Its connection to VDD1 remains unverified.

Disconnect power and USB and verify zero voltage. Confirm continuity
from the proposed pickup to chip pin 12 and check for shorts before
attaching a probe. Keep CH4 on EN and both bus probes in place. Move
CH3 from the button to the verified VDD1 pickup. Use a confirmed common
ground. Do not drive VDD1 or EN. Repeat passive and single-read trials.

- If VDD1 stays up while EN falls, trace the EN drive and pull-up.
  This would narrow the reset mechanism without identifying the driver.
- If VDD1 falls too, measure the module input and local supply switching.
  Check VDD2 for the PLL, VDD3 for RGB and GT911 supply independently.
- Add a common video boundary marker for DSI and scope timing. Measure
  panel current, RGB activity and backlight alongside touch and wake.
  Those measurements are needed to distinguish a dark panel from sleep.

## Firmware provenance

The temporary applications were built on [277d77b](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/commit/277d77b99aefeb554b80cae7893051e2a1a04805)
with local changes. Their hashes identify the builds used on the bench.
Checking out the base alone produces no write commands.

| Trials | Application SHA-256 |
|---|---|
| Controls and direct clear | `322a4d09e4eaf041c03a9879e86452416227e8d78f8eba66ee7e982743431a68` |
| Switch, including the 20 December trials | `a167356b53a11aeff0af46dd2025c5bbe6281a16d859f6a91325b36d0033bc4b` |
| Retain | `f0d3d92d24ddaf699d05f449a5366f47ee50ac8480b837e2e74bf2beaccfd0cd` |

The 66 changed sectors (`0x10000–0x51FFF`) were restored to the requested
read-only Stage A image. Full 16 MiB verification passed.
