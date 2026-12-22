# 35H sleep and touch wake on ESP32-P4

[Investigation #9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9)
uses the [J3 fixture and video_lp timing](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md) from
[#4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4).
The question is whether the **powered 35H** can go dark without losing
GT911. A transmitter state alone cannot establish that the panel is asleep.

This record describes the original [d23b82d firmware](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/tree/d23b82dfdf70924c05ea11b7cb1dcd383d52cfc0/target/mcu/waveshare_esp32_p4_wifi6_dev_kit).
For current passive startup and timed reads, follow [stage A](ICN6211_REINITIALIZATION.md#reproduce).
See the [research overview](README.md) for subsequent measurements.

## Build and recovery

Select ESP-IDF **v6.1.1**, Rev1.2 kit, P4 v3.1, 16 MiB DIO, PSRAM, J3 and
the 15-pin cable. Attach the 35H with power removed. Use the UART connector
at 115200 baud. Run the build from the [ESP32-P4 project](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md).

```sh
idf.py -B build-power -DWS35H_EXPERIMENT=ON -DWS35H_PROFILE=video_lp -DWS35H_DELAY_MS=0 build
```

The delay (0–60000 ms, rounded up to scheduler ticks when nonzero) starts
after bus creation. Compare separate builds e.g. 0, 100, 500 and 1000 ms
with identical power histories. A reset of P4 need not reset the module.
The original profiles and motion test remain selectable on 5.5.4 and 6.1.1.
Only this experiment requires the audited 6.1.1 driver and real bridge VSYNC.

Keep a private recovery directory outside Git with restricted permissions.
Close monitors, identify the port, set PORT and save the absolute path to
the new application in APP. These commands assume this fixture's **verified**
unencrypted, unsigned, single factory layout. Stop on any error or mismatch.

```sh
umask 077
esptool -p "$PORT" flash-id
esptool -p "$PORT" get-security-info
esptool -p "$PORT" -b 460800 --after no-reset read-flash 0 0x1000000 original.bin
shasum -a 256 original.bin > original.sha256
esptool -p "$PORT" --after no-reset verify-flash 0 original.bin
dd if=original.bin of=table.bin bs=4096 skip=8 count=1
python "$IDF_PATH/components/partition_table/gen_esp32part.py" table.bin
esptool image-info "$APP"
```

Confirm the factory slot starts at 0x10000 and spans 1 MiB. Check the
bootloader and image compatibility, device identity and size before
writing. If UART is noisy, read consecutive 1 MiB chunks without booting
the application, concatenate by increasing address and verify the whole.
Save the largest sector-rounded extent across all trial images.

```sh
size=$(wc -c < "$APP")
test "$size" -gt 0 && test "$size" -le 1048576 || exit 1
dd if=original.bin of=restore.bin bs=4096 skip=16 count=$(((size+4095)/4096))
esptool -p "$PORT" -b 460800 write-flash 0x10000 "$APP"
python -m serial.tools.miniterm "$PORT" 115200
```

Reset once with the monitor open for the startup readings. After the run
close the monitor, verify identity again, restore only the modified sectors,
verify the full image before boot and check the previous application starts.

```sh
shasum -a 256 -c original.sha256
esptool -p "$PORT" -b 460800 --after no-reset write-flash 0x10000 restore.bin
esptool -p "$PORT" verify-flash 0 original.bin
```

Do not use a whole-project flash, chip erase, eFuse programming or writes
to the bridge, the panel or persistent touch settings. Keep raw logs private.

## Operating the experiment

Send a line at a time after `35H experiment ready`. Each transition starts
from interactive `baseline` (the **video_lp** build, distinct from the old
33.60 MHz build called baseline). A white cross on green marks the last
frame for about 200 ms. Use `wake` before selecting another mode.

| UART | Action |
| --- | --- |
| `help`, `status`, `stats`, `touch status` | Commands or telemetry including time since boot in µs, state, lane flags, DMA, VSYNC, GT911, heap and failure counts |
| `baseline`, `black` | Show the marker and return to motion, or sustain black video with the same timing |
| `video stop`, `sleep video_stop` | Stop at the next frame and retain forced HS clock |
| `sleep lp11` | Stop video and require both lane stop bits |
| `sleep ulps`, `sleep phy_off` | Request both lanes in ULPS, or assert PHY shutdown and reset |
| `probe`, `dump`, `diff` | Take an ID-gated snapshot while stopped, or compare the last two |
| `snapshots off`, `snapshots on` | Isolate transitions from diagnostic traffic or enable automatic snapshots again |
| `wake`, `video start` | Cancel a batch and resume interactive video |
| `touch wake on`, `touch wake off` | Enable or disable wake on the first new contact in ULPS |
| `sleep touch_wake` | Enable touch wake and enter ULPS |
| `autosleep 15`, `autosleep 0` | Enter ULPS after 15 idle seconds, or disable. Enable touch wake separately |
| `cycle ulps 100` | Run timed host cycles, ignoring touch wake in the batch. Dwell at least 250 ms in ULPS and 200 ms awake before the next marker |

For an optical comparison, use the same light and angle. Look for the
cross, eight bands and backlight separately before touching and after
release. Check the center, colors, first visible frame and flicker after
wake. Compare short and long waits, with and without snapshots. Record
module supply current separately if an inline meter is available.

### Ownership and sequencing

- `display_test.c` owns the original clocks, frame buffers and callbacks.
  The experiment adds no task, system sleep or shared rail switch.
  `console.c` dispatches bounded lines. `experiment.c` serializes commands,
  touch polling and transitions. `diagnostics.c` reports cumulative counters.
  GT911 report acknowledgements remain the only touch writes beyond register
  addressing. Polling continues during dwell, with gaps for transitions and
  synchronous logging. A held contact inhibits idle sleep and cannot generate
  another wake until release. The timestamp is the first accepted report.
- `video.c` asks the transfer-complete ISR to skip one DMA rearm, then
  disables DPI at the following bridge VSYNC. The task waits up to 120 ms
  for this boundary, selects command mode and checks D0 Stop with HS
  clock requested. Gate values 0–3 mean running, last transfer requested,
  draining and stopped. The normal IDF driver rearms before the application
  callback. [experiment.cmake](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/experiment.cmake) checks both SDK file hashes,
  adapts only build-tree copies, counts underruns and bounds the SDK's two
  startup waits together at 200 ms. Re-audit on any SDK change.
- `phy.c` clears the HS request, checks both Stop bits, PLL lock, TX direction
  and command idle. It requests D0 first (bit 2), observes its active-low
  indication, then adds CLK (bit 0). Both ULPSACTIVENOT bits must be zero
  with host and PHY powered, reset released and clock lane enabled. Polls
  have 20 ms deadlines. PHY shutdown is a separate control with PHY_RSTZ
  register zero and lock clear. LDO3 and the module supply stay available.
- Wake clears requests, waits 100 µs, asserts CLK exit (bit 1), then D0
  exit (bit 3) 1500 µs later. After another 1500 µs it clears both and
  allows 1100 µs before testing lock, Stop and both activeNot bits high.
  On timeout the recovery path pulses **only the local PHY digital reset**
  and repeats the checks. No traffic runs in ULPS. A failed check leaves
  the test in `fault` with telemetry and touch polling. Reset P4 to retry.
  These timings and lane order are experimental. The
  [P4 TRM v1.0, chapter 44](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf)
  specifies idle entry and control/status fields without an exact wake
  algorithm. See [v6.1.1 rev3 registers](https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32p4/register/hw_ver3/soc/mipi_dsi_host_struct.h)
  and [host LL](https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hal_lcd/esp32p4/include/hal/mipi_dsi_host_ll.h).
- After recovery the program reinitializes the local host datapath via
  PWR_UP, forces HS, resets the DPI bridge and starts the existing descriptors.
  Require three new DMA completions and VSYNCs within 150 ms, submit the
  interactive frame and check progress again. Wake time includes these
  checks and optional reads. It measures host readiness. The counters can
  differ by one extra VSYNC per restart. `ok` counts host recoveries,
  `resets` counts PHY reset attempts after exit timeouts, and `fail` counts
  unrecovered faults or cycles with I²C failures or underruns. Inspect
  read errors and DSI masks separately. A recovered cycle can have failed
  the native exit or the optical test.

## Read path and register map

[ICN6211 v0.4 §§6.4–6.7 and figure 7-4](https://forum.cool-pi.com/assets/uploads/files/1674954399437-icn6211_mipi_rgb_specification_v04.pdf)
describes the generator, generic read, address strap and enable time.
[Linux chipone-icn6211.c](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/bridge/chipone-icn6211.c)
provides the names, readable ranges and polarity masks. The
[Q6A probe](../../../target/sbc/radxa_dragon_q6a/bridge-probe/ws35h_icn6211.c)
uses the same single-byte convention. The
[Configurator](https://github.com/tdjastrzebski/ICN6211-Configurator/blob/master/Form1.cs)
labels mode 4 as color bars and checks 0x14 as well. This is a secondary
interpretation. The [3.5 E trial](https://github.com/ZacharyLeahan/espkvm-xbox/blob/xbox-experiments/docs/DSI-PREVIEW.md)
motivated timing comparisons. Its 640×480 observations and writes do not
establish 35H behavior.

`icn6211.c` uses VC0 LP command mode, maximum return packet size 1
(DT 0x37), then Generic Read (DT 0x24, offset, 1) with BTA and RX VC0.
No unlock, configuration write, DCS or video-frame ACK. Each attempt has
one 12 ms deadline including FIFO admission and receipt. An initial errored
or unanswered 0x00 has one logged retry if the bus is still idle.
`snapshot.c` aborts on a mismatched ID or invalid result. `--` means unread,
`no-reply` means no payload without a separate transfer error, `error`
includes host errors and unexpected FIFO state, and `00` is a received byte.
Status masks are cumulative ORs. Error counts describe nonzero samples.
Multi-register snapshots are sequential and can straddle a module update.

| Hex range | Interpretation |
| --- | --- |
| 00–03 | C1 vendor, 62 11 device, observed FF revision byte |
| 08–09 | Firmware version, configuration finish |
| 0A–0D, 0E–0F, 10–14 | Power down, reset, system controls |
| 20–29 | Active geometry, horizontal and vertical porches and sync widths |
| 2A | Mode in 7:4, BIST_GEN in 3, H/V/DE in 2:0. 01 disables generation, 49 enables mode 4 with the same polarities |
| 2B–32 | RGB, checker dimensions and frame time |
| 80–81, 86, 8A | MIPI error vector, DSI control, ULPS control. 8A is not a live lane measurement |

Capture after PHY setup, before DPI, after stopping, before ULPS and after
PHY recovery before video. Live and restored running video deliberately
reject reads. The [IDF read helper](https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hal_lcd/mipi_dsi_hal.c)
switches to command mode and has unbounded waits. No safe BTA window was
qualified for this continuous stream. For a post-recovery sample use
`video stop` then `dump` and note the interruption.

## Bench record, 2026-12-18

Warm resets on the Rev1.2 J3 fixture, P4 v3.1, 32 MiB PSRAM, ESP-IDF
v6.1.1, 35H SKU 33087, video_lp, APLL 33,150,024 Hz, zero added delay.
The tested sources are [49ba463](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/commit/49ba4633b524ae5f6efa029299c87a64b9d8540a).
The 254624-byte application was built before committing (version
`c017867-dirty`), SHA-256
`7f5951566a5c9fdf36daa4037c9391b7d22942e40e29d3d70f1e18a777fc805c`.
GT911 identified at 0x5d (481×801). Address-only probes of 0x2c, 0x2d
and 0x45 returned ESP_ERR_NOT_FOUND. A private bus remains possible.

### Visual and host observations

The operator compared the screen under reflected light. Backlight entries
are visual. LED power and module current were not measured. The final
moving-finger sweep reported contacts and no I²C failures in black,
video_stop, lp11, phy_off and ulps. A held report does not establish a
new press in each state. New presses in ULPS were checked separately.

| Mode | Backlight and screen | Touch and recovery |
| --- | --- | --- |
| baseline | Lit, steady interactive dial, no bars | Rings followed touch |
| black | Lit black, no bars or cross | Contact present, DMA continued, motion resumed |
| video_stop | Dark at first inspection. Bars without visible light on repeat with automatic reads disabled. No retained cross | Press/release observed, DMA and VSYNC resumed |
| lp11 | Initially appeared dark. On repeat, flicker then bars, no retained cross | Contact count changed, both counters resumed |
| ulps | Bars visible without backlight before and after a tap with touch wake disabled | Both activeNot bits zero, host recovered via PHY reset |
| phy_off | Bars without backlight, no cross | Contact present, host recovered after PHY restart |
| touch_wake | ULPS dwell, then lit dial at the correct position with normal colors | Two operator-confirmed wakes without visible shift or flicker |

The first ULPS observation before tapping was uncertain. The repeat
confirmed bars before touch. Separate post-wake optical flicker checks for
black, video_stop, lp11 and phy_off remain open. The operator also saw
unlit bars after returning to the previous application.

### Measured register snapshots

Hex bytes in ascending order. Each row gives the start address. A repeated
read of ID byte 00 was needed in the initial capture. No read took place
during ULPS. Timestamps are snapshot starts in µs since startup.

```text
79971 after-phy
00  c1 62 11 ff
08  00 10 00 00 00 00 00 00 40 88 00 00 43
20  e0 20 31 14 0a 8c 00 04 04 2a 49 ff ff ff 01 01 00 78 04
80  00 00
86  28
8a  00

39685271 before-ulps
00  c1 62 11 ff
08  00 10 00 00 00 00 00 00 40 88 00 00 83
20  e0 20 31 14 0a 8c 00 04 04 2a 01 ff ff ff 01 01 00 78 04
80  00 00
86  28
8a  00
```

At 181070 before video only 14 differed from the first dump (04).
The 39659946 after-stop sample matched the before-ULPS dump. At 53376303,
after PHY reset recovery and before restoring video, the first dump
recurred. The same 14/2A transition from 83/01 to 43/49 occurred on the
second touch wake. In video_stop, two dumps around 24.6 s after stopping
also matched the first dump.

In a separate LP-11 observation, queue 16 `dump` lines after `sleep lp11`.
The first stopped sample began at 198829947. Snapshots at 198939894 and
198959894 bracketed a change of 14/2A from 83/01 to 43/49. At 199159894
2E/2F became 40/40, then at 199189894 14/2A read 04/01. During another
burst, two ID attempts ended with no reply. An ID-confirmed transient at
211249894 had the following values. Normal timing returned by 211309894.

```text
00  c1 62 11 ff
08  00 00 00 00 00 00 00 00 00 a8 00 00 83
20  00 58 24 54 64 38 00 04 04 14 01 ff ff ff 01 01 00 78 04
80  00 00
86  2b
8a  00
```

This suggests reconfiguration. Reads may disturb timing and snapshots may
mix states. Across this boot including diagnostic bursts, 10 read errors
and 3 unanswered attempts were counted. Host masks reached 0xf43/0x2.
These are separate from the bridge error vector.

### Exit and endurance

Simultaneous requests also reached ULPS. Earlier trials that required lock
before exit or tried toggling FORCEPLL and requesting both exits timed out.
With staged entry the intermediate PHY status was 0x150d. Both lanes
entered with control 5, PHY_RSTZ F, lock 0 and both activeNot bits zero.
CLK exit, combined exit and release still sampled 0x1500. **Native exit
failed.** Digital PHY reset restored lock and Stop. Earlier recovery produced
a shifted purple dial despite healthy counters. Resetting the DPI bridge
alone did not correct it. Adding the host PWR_UP cycle restored colors and
alignment in the operator checks.

With snapshots on, `touch wake on` and `autosleep 3`, host wake took
159488 and 159481 µs. Press/release totals advanced from 12/12 to 14/14
with one wake per contact. The requested five-second hold was not timed
independently. With `autosleep 0`, `touch wake off`, `snapshots off` and
`cycle ulps 100`, all 100 entries passed the two lane checks. **0/100**
exited natively. **100/100** restored DMA and VSYNC through reset.
The host counters ok/resets advanced from 4/4 to 104/104, fail stayed
zero. Entry took 9970–19986 µs after the marker. Wake took 129652–149652 µs.
There were no observed watchdog resets, hangs, new DSI errors, I²C errors,
malformed reports or underruns in the batch. All 200 boundary samples
reported free/minimum/largest heap sizes 30686667/30654636/29884416 bytes.
This checks for drift over the sample, without proving leak freedom.
Afterwards 1620 DMA completions and 1620 VSYNCs in 26999998 µs gave
60 Hz. The operator confirmed centered animation, color and touch after
the batch. Individual cycles were not filmed.

A private 16 MiB backup was verified before programming. Only 63 application
sectors starting at 0x10000 were changed. After restoring those sectors the
full flash digest matched before reboot, and the previous application
started. Bootloader, partition table and eFuses were left intact.

## Interpretation and Dragon Q6A follow-up

1. **Source of the bars.** The strongest candidate is ICN6211 BIST.
   The 35H reports 49 with mode 4 when bars are present and video is
   stopped. No controlled BIST change or RGB trace establishes causality.
2. **Trigger.** Unknown. The changes in system, timing and BIST registers
   without host writes are consistent with a module-side initialization
   sequence. They do not identify the writer or prove an automatic fallback.
3. **Read access.** Yes on this P4 in LP command mode, intermittently.
   The [legacy Q6A probe](../../guides/sbc/radxa_dragon_q6a.md#earlier-modes-and-bridge-diagnostics)
   did not establish the ID.
4. **Receiver ULPS.** The specification describes support. No receiver
   observation during ULPS was made. 8A read 00 on both sides. A post-reset
   snapshot cannot establish receiver entry or a normal exit.
5. **Bars in ULPS.** They remained visible. LP-11 alone also showed them.
6. **Panel sleep with touch.** Unproven. Stopping video, suppressing the
   generator and putting the LCD electronics into standby are three
   different tests. Establish the last with module-only current, RGB PCLK,
   DE, panel enable and panel bias measurements against running and
   fully unpowered controls. Check the touch rail and new reports separately.
7. **Nuvoton.** Its role is open. Capture the module's private control
   lines, bridge EN/RESET and video loss on a common timebase. Correlate
   writes to 14 and 2A with the observed changes. Obtain the panel and
   MCU control contracts before attempting a sleep sequence. The 15-pin
   connector has no separate GT911 INT/RESET. Touch sleep was not tested.
8. **Q6A.** Keep GPIO80 and Goodix polling active on the
   [shared J10 rail](../../guides/sbc/radxa_dragon_q6a.md#connection).
   The [HLP driver](../../../target/sbc/radxa_dragon_q6a/panel-ws35h-hlp.c) owns panel
   policy. Instrument the actual MSM DSI host and 7 nm PHY path on the
   installed kernel. Serialize BTA with modesets and runtime PM, while
   clocks are live before video or after frame drain. Compare stopped HS,
   Stop and supported per-lane ULPS before PHY collapse. Verify the
   platform's own status, timeouts, clock restore and first vblank. Use
   a reversible boot entry. Runtime suspend alone cannot identify ULPS.
   No P4 reset sequence is qualified for MSM. There is no evidence yet
   that a DRM change by itself can put the matrix to sleep.
9. **Hardware modification.** Undetermined. If the panel has no accessible
   standby control, investigate a separately switched display domain with
   independent touch power, including signal isolation and sequencing.
   Cutting the shared supply loses GT911. No hardware was modified.

Keep #9 open for native exit, repeatable module standby, current and signal
measurements, cold starts and separate Q6A verification.
