# ICN6211 reinitialization on the powered 35H

[Stage A #11](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/11)
follows [#9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9),
[PR #10](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/pull/10)
and [#4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4).
[POWER.md](POWER.md) preserves the previous measurements at d23b82d.
The target is a sleeping LCD with a working GT911.

**Result.** With DPI stopped in LP-11, both the 1024×600/four-lane tuple
and its return to 480×800/one lane were observed repeatedly. The host
kept D0 as its only data lane throughout. The bridge settings describe
a receiver configuration, not four physical lanes or a new image from P4.
In a separate passive run the operator saw bars before the first read.
These observations do not establish the reset defaults, the writer or
LCD standby.

See the [research overview](README.md) for the later module-side measurements.

## Evidence and scope

- **Manufacturer.** [Chipone's Chinese product overview](https://www.chiponeic.com/Converter/212)
  describes one to four inputs. [ICN6211 v0.4 §§6.4–6.7 and figure 7-4](https://forum.cool-pi.com/assets/uploads/files/1674954399437-icn6211_mipi_rgb_specification_v04.pdf)
  describes a configurable generator, offset/length reads, the I²C address
  strap and EN/reset timing. EN low resets the bridge. This document does
  not give a complete register reset image or establish an automatic
  loss-of-video policy. The [N76E003 datasheet](https://www.nuvoton.com/export/resource-files/DS_N76E003_EN_Rev1.08.pdf)
  describes MCU capabilities. It cannot identify the firmware running here.
- **Driver evidence.** [Upstream Linux](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/bridge/chipone-icn6211.c)
  names fields, permits reads in the ranges below, programs the mode and
  writes 10 to CONFIG_FINISH. [Rockchip 4.19](https://github.com/rockchip-linux/kernel/blob/develop-4.19/drivers/gpu/drm/bridge/icn6211.c)
  computes porches from a supplied mode and programs 01 at 2A and 90 at 56.
  Neither programming sequence establishes power-on values. The
  [Waveshare DRM patch series](https://patchew.org/linux/20260330-ws-lcd-v1-0-309834a435c0%40oss.qualcomm.com/diff/20260412-ws-lcd-v3-0-db22c2631828%40oss.qualcomm.com/)
  includes a 1024-wide example with 100/100/100 horizontal intervals.
  No exact 1024×600 84/100/56 4/4/20 match was found in the checked material.
- **Secondary evidence.** [Configurator](https://github.com/tdjastrzebski/ICN6211-Configurator/blob/master/Form1.cs)
  associates mode 4 with bars and also checks 14. A
  [Chinese bring-up note](https://wenku.baidu.com/view/4b36adc6adf8941ea76e58fafab069dc5022473e.html)
  discusses I²C and MIPI configuration. The [3.5 E investigation](https://github.com/ZacharyLeahan/espkvm-xbox/blob/xbox-experiments/docs/DSI-PREVIEW.md)
  reports variable BIST values and tested writes on another module.
  Those writes were not repeated. The search for other N76E003 modules,
  reset tables, internal oscillator selection, clock loss, firmware loading
  and automatic BIST did not yield an attributable 35H firmware sequence.

## Read contract

The [previous transport](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/icn6211.c) uses VC0 LP maximum-return-size
one and Generic Read with two parameters (offset, 1). The command FIFO and
reply share a 12 ms attempt deadline. Scheduling can extend observed time.
The host enables BTA for the request and disables it afterwards. Startup
is passive by default. Ordinary video has frame ACK disabled. No bridge
writes, DCS, MCU programming, new GT911 settings, eFuse changes or SBC
changes. The 2C/2D/45 probes are address only. The lack of ACK on J3
cannot exclude private wiring.

[trace.c](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/trace.c) lists 100 unique offsets. Each is named in Linux
and inside its DSI read table. No blind scan, debug ports or unassigned
holes. Software read permission is weaker evidence than a complete
silicon side-effect specification. Treat every read, including the
existing error-vector reads, as potentially perturbing. No new fields
known to clear on read were included.

| Hex offsets | Use |
|---|---|
| 00–03, 08–09 | C1 62 11, revision, firmware, CONFIG_FINISH (10 configured, 00 incomplete in these observations) |
| 0A–0D, 0E–0F, 10–14 | Power, reset, SYS_CTRL. Preserve 14 as a raw byte |
| 20–22 | H low, V low, V high nibble above H high nibble |
| 23–29 | HFP/HSA/HBP low, upper pairs in 26 bits 5:4, 3:2, 1:0, then VFP/VSA/VBP |
| 2A, 2B–32 | BIST_MODE 7:4, GEN 3, H/V/DE 2:0, then color, checker size and frame time. 49 means enabled mode 4, 01 disabled |
| 33–37 | FIFO_MAX_ADDR_LOW, SYNC_EVENT_DLY, HSW_MIN, HFP_MIN, LOGIC_RST_NUM |
| 48–4D, 4E, 4F | OSC_CTRL, BG_CTRL, LDO_PLL |
| 50–5F, 60–6B | PLL_CTRL and PLL configuration. Linux labels PLL_CTRL6 (56) 90 external, 92 MIPI, 93 internal |
| 79, 7A, 7B–7C, 7D | GPIO_OEN, MIPI_CFG_PW (C1 DSI, 3E I²C), GPIO_SEL, IRQ_SEL |
| 80–81, 86, 8A | MIPI error vector, DSI_CTRL (low two bits plus one lane), ULPS control |
| 8E–8F, 95, 96–97 | CLK_CHK_VAR/INI, T_CLK_MISS, INIT_TIME |
| B0–B5, B6–B8 | RX/termination/HSRX/LPTX/LPRX/clock power, FORCE_0, RST_CTRL, MIPI_RST_NUM |

The PLL field describes selection. No frequency was measured at a receiver pin.
7A cannot identify a writer. Neither 37 nor B8 is established as a reset
counter. The two P4 interrupt masks include pending flags sampled on entry
and transfer flags. They are separate from 80–81 on the ICN6211.

## Reproduce

Use the [J3 setup](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md) and [full backup, partition and recovery procedure](POWER.md#build-and-recovery)
including security and identity checks. Leave the FPC attached and never
change it with power present. Use ESP-IDF v6.1.1 and Python with pyserial.
Run from the [ESP32-P4 project](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md).
Keep all sessions outside Git.

```sh
idf.py -B build-a -DWS35H_EXPERIMENT=ON -DWS35H_BOOT_WINDOW_MS=500 build
python3 -m unittest discover -s ../../../tests -q
python -m serial.tools.list_ports
export APP="$PWD/build-a/ws35h_p4.bin"
export REV="$(git rev-parse HEAD)"
export PRIVATE="$(mktemp -d)"
```

Set PORT to the verified UART. Program only the checked app slot using
POWER.md. Keep the SHA and exact binary together. The runner hashes the
supplied image. It relies on the operator's prior flash verification
and source revision. It never writes flash. A fresh directory is required
per run. With a single USB serial device the port can be omitted.

```sh
python research/tools/measure.py --port "$PORT" --firmware "$APP" --commit "$REV" \
  --out "$PRIVATE/loss" --scenario loss
python research/tools/measure.py --port "$PORT" --firmware "$APP" --commit "$REV" \
  --out "$PRIVATE/reverse" --name reverse --boot "video passive 0" \
  "diag profile combined" "diag order reverse" "diag interval 17000" \
  "diag loss lp11 5000" "diag export"
python research/tools/analyze.py "$PRIVATE/loss/raw.jsonl" "$PRIVATE/reverse/raw.jsonl" \
  --out "$PRIVATE/comparison"
```

The boot window is optional (default zero). During it send
`@lp11 full 125` or `@video_stop passive 0` at 115200 baud. Wait for
`READY`. With no serial selection, the build defaults to `video passive`.
For minimum boot overhead build with `-DWS35H_BOOT_WINDOW_MS=0`
`-DWS35H_BOOT="lp11 full"` and `-DWS35H_DELAY_MS=0`. Change only the
delay for each separate run. Zero is relative to bus creation.
Use `diag export` before the next capture overwrites RAM.
There are no automatic after-PHY or before-video reads in a passive boot.
For a separate before-video sample boot stopped, sample, then issue
`video start`. `snapshots on` enables only legacy transition reads. Explicit
`dump` and `probe` still request the original ID-gated map, including a
single retry for byte zero. Avoid those commands in any passive control.

| Command after READY | Meaning |
|---|---|
| `diag help`, `diag status` | Syntax, selection and last trace |
| `diag profile passive` | Zero attempts. Selecting any profile also disables legacy automatic snapshots |
| `diag profile identity` | 00 01 02 03 |
| `diag profile bist` | 09 14 2A 56 |
| `diag profile geometry` | 09 20 21 22 86 |
| `diag profile reset` | 09 10 11 14 37 56 7A 86 8A B7 B8 |
| `diag profile combined` | 09 14 2A 56 20 21 22 86 |
| `diag profile full` | Whitelist above |
| `diag order forward`, `diag order reverse` | Order of the main pass |
| `diag guards on`, `diag guards off` | Append first then last again, enabled by default |
| `diag interval 17000` | Nominal start spacing in µs. Zero runs back to back |
| `diag sample`, `diag sample 125` | One group now or after a delay in ms while stopped |
| `diag trace 5000`, `diag stop` | Observe up to 300000 ms, or cancel during acquisition without resetting |
| `diag frame red` | Last marker. Also green, blue, white, black or cross |
| `diag loss lp11 500` | From live video, show the selected frame, stop, acquire until deadline and wake |
| `diag loss video_stop 500 125` | Same with HS requested, one group scheduled at 125 ms |
| `diag changes`, `diag summary`, `diag export`, `diag clear` | Sparse rows, counters, all rows or discard trace |

The [old commands](POWER.md#operating-the-experiment) remain available. For timed
trials turn off auto-sleep, cycles, touch wake and automatic snapshots.
Only LP-11 and stopped HS permit reads. Black video, ULPS and PHY shutdown
are passive controls. A post-reset sample cannot describe ULPS.

[diag.c](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/diag.c) reserves 180000 rows (5,040,000 bytes) in PSRAM
before PHY initialization. No UART output or heap allocation in the
measurement loop. Touch polling and scheduler yields leave gaps. An attempted
group must fit, otherwise acquisition stops with overflow. A deadline or
cancellation can leave a partial group. Missed slots are counted. The
last bridge VSYNC ISR supplies the loss origin, including time spent
stopping the host. For black the origin is black-frame confirmation. For
manual traces use the command origin. The end timestamp precedes recovery.
The later firmware also reports the panel initialization call time on restart.
These are host events. They are not wire or optical edges.

Each command ends with `DONE <line>`. During acquisition send only
`diag stop`, then wait for the original completion. Trace headers are
decimal except PHY status. Hex rows give group, relative start and end µs,
address, result (1 valid, 2 unanswered, 3 error), payload slot, P4 ST0/ST1,
PHY status and latest GT911 count (FF unavailable). Ignore the payload
slot unless valid. The runner stores null for failed bytes and rejects
truncated exports. Logging is deferred. Export can take minutes at 115200.

[measure.py](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/tools/measure.py) keeps UART and JSONL private. Each read
has a session, experiment, trace, firmware identity and timing.
[analyze.py](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/tools/analyze.py) writes metadata, raw, sample and transition
CSV, an SVG per trace and a Markdown comparison. It never borrows bytes
from another group. CONFIG_480X800 and CONFIG_1024X600 require the matching
lane count. CONFIG_INCOMPLETE describes 09=00. BIST_DISABLED and
BIST_COLOR_BARS are independent flags. A guard mismatch, ID conflict,
mixed reference geometry or conflicting lane tuple is INCONSISTENT_SAMPLE.
READ_ERROR includes a distinct raw no_reply status. Incomplete groups
are marked separately. UNKNOWN means no recognized classification.
The conservative transition series excludes all three invalid classes.
Even matching guards cannot guarantee an atomic snapshot. A change CSV
brackets observations and gives the observed span of the old value and
time since a previous like transition. Hidden transitions remain possible.

## Bench record, 2026-12-18

Rev1.2 Waveshare ESP32-P4-WIFI6-DEV-KIT, P4 v3.1, J3 and SKU 33087.
ESP-IDF v6.1.1, 16 MiB DIO, 32 MiB PSRAM. All video used video_lp
480×800 RGB888, APLL 33,150,024 Hz, continuous HS clock, burst,
TX EoTP disabled. GT911 reported 481×801 at 5D. The host received no
ACK at 2C, 2D or 45. No separate current meter or logic analyzer data.
No tests on Q6A or BTT Pi 2 in stage A.

A3–A5 used [b08715e](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/commit/b08715e84afe36cdfa97b3b40ac73662991c7d5d)
with the 500 ms boot window, application SHA-256
`312d48a5324f114b3147cbcb70b94fe5d51a47c82be1ff6d0f313c21378537c2`.
A USB connection and P4 power-on reset message alone are insufficient
evidence of a cold module.

### A1. Startup

A1 and A2 used [71f1f71](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/commit/71f1f71bed64e1e5622b1947464bd0242f1bde2d),
SHA-256 `e0660a74acbeb9e984998866075880562aebdf9955f964a91274d282d6d8bb16`.
Same board and boot window. This revision accepts a synchronized UART
selection before PHY creation and avoids requesting initial continuous
HS in LP-11 boot. Both experiments leave the running DPI path unstarted.
GT911 polling starts after the initial sample and framebuffer preparation.
An unavailable touch count during a boot sample means discovery is pending.

Run `--scenario warm` for one hardware reset of P4 per delay without
intentionally removing module power. Use `--scenario cold` for a separate
physical power cycle per delay. The runner first establishes passive
video and prints an armed prompt. Remove all power including USB for
10 seconds, reapply it and wait for export before repeating. The UART
must see a new boot prompt and the expected selection. Use `--skip N`
and `--limit N` to resume in a new directory. Check with the operator
that the power was actually removed. App restarts, software resets,
hardware P4 resets and local D-PHY resets do not substitute for this.
The first two attempts waiting for a disappearing device path missed
the event and are excluded.

Time zero is the first timestamp after DSI bus creation and host setup.
The timer itself is the P4 ESP timer, not the supply edge. ROM, bootloader
and startup time precede it. No scope verified rail discharge or elapsed
time from power application. During the cold zero-delay run the first
00 attempt occupied 90094–102103 µs on the ESP timer and failed.
At 102576–102659 µs 20–22 read 00 58 24. At 104489–104515 µs 86 read
2B. The repeated 00 gave C1 at 104946–104972 µs. The valid bytes across
that group, including the repeat, match all 100 offsets in A5 group 36.
It remains a READ_ERROR group by the conservative analysis rule.

The operator removed power including USB, leaving the FPC attached.
All 18 requested cold selections were received with a new boot banner,
DMA and VSYNC zero, one sample per delay. In a separate series all 18
delays were run with P4 reset alone. This is a set of independent boots.
It is **not** a single time series. Cold and warm refer to the module.

Each delay is in ms. The two pairs of timestamps give actual start of
the **first attempt** relative to PHY setup and on the ESP timer, both
in µs. Bytes are hex. Warm 09/20/21/22/86 always read 10/E0/20/31/28.
The final pair counts failed attempts in the cold and warm group.

```text
delay   cold Δ   cold t   warm Δ   warm t   cold 09/14/2A/56/20/21/22/86 warm14/2A/56 E
    0      160    90094      160    90097   00 83 01 90 00 58 24 2b   43 49 93   1/1
   10    10040    99977    10040    99974   00 83 01 90 00 58 24 2b   43 49 93   1/1
   25    25032   114969    25031   114968   00 83 01 90 00 58 24 2b   43 49 93   1/1
   50    50031   139968    50031   139968   00 83 01 90 00 58 24 2b   43 49 93   1/1
   75    75032   164969    75032   164969   00 83 01 90 00 58 24 2b   43 49 93   1/1
  100   100032   189969   100031   189965   00 83 01 90 00 58 24 2b   04 01 93   1/1
  125   129976   219909   129972   219909   00 83 01 90 00 58 24 2b   04 01 93   1/1
  150   150032   239969   150032   239969   00 83 01 90 00 58 24 2b   43 49 93   1/1
  200   209972   299909   209972   299909   00 83 01 90 00 58 24 2b   43 49 93   1/1
  250   250032   339969   250032   339969   00 83 01 90 00 58 24 2b   43 49 93   1/1
  300   300031   389968   300031   389968   00 83 01 90 00 58 24 2b   43 49 93   1/1
  350   350031   439968   350032   439969   00 83 01 90 00 58 24 2b   43 49 93   1/1
  400   409972   499909   409972   499909   00 83 01 90 00 58 24 2b   43 49 93   1/1
  500   500032   589969   500032   589965   00 83 01 90 00 58 24 2b   43 49 93   1/1
  750   750032   839966   750032   839969   00 83 01 90 00 58 24 2b   43 49 93   1/1
 1000  1009972  1099909  1009972  1099909   00 83 01 90 00 58 24 2b   83 01 92   1/1
 2000  2009976  2099909  2009972  2099909   10 83 01 92 e0 20 31 28   43 49 93   1/0
 5000  5009972  5099909  5009972  5099909   10 43 49 92 e0 20 31 28   43 49 93   1/1
```

All failed attempts were at the first ID offset. The guard recovered C1
in every case. The timing and lane bytes used here were individually
valid. The classification still excludes the groups with any failure.
The first 16 cold maps (0 through 1000 ms) were identical across all
100 distinct offsets after including the repeated byte. At 2000 and
5000 ms geometry and lane count had returned to 480×800/one lane.
At 5000 ms BIST was enabled with PLL_CTRL6 still 92. This series
demonstrates that the normal settings can be present at the first
probe with no previous reads or video after power application.
It cannot prove a change during a completely silent interval. Even the
first probe sends a packet before any response is observed. No universal
transition time between one and two seconds follows from different boots.

### A2. No video since host boot

Run `--scenario no_video`. Each mode starts with a separate P4 reset.
On each boot the first sample is identity, followed by 5 s at 20 ms
combined polling and a full group. Only then request video. UART showed
DMA=VSYNC=0 before and after the trace in both runs. CLK/D0 Stop
read 1/1 with HSreq=0 in LP-11, 0/1 with HSreq=1 in video_stop.
PLL lock was set. These are warm starts with a possibly powered receiver.

Both runs yielded 230 groups, 7 invalid, 20 missed slots, 10 errors,
22 unanswered attempts, 6 BIST edges, 5 accepted 1024×600 groups,
4 returns and 11 PLL selection changes in the combined trace.
The final complete reads showed C1 62 11 FF and 09/14/2A/56/7A/86
equal to 10/43/49/93/3E/28 with 480×800 timing. At least 521 touch
polls ran per stopped trial with zero I²C errors. Host video started
successfully afterwards. Neither previous frames in this boot nor
continuous HS during observation are prerequisites. No optical or
electrical measurement of receiver clock lock was made.

### A3. Loss of video

Run `--scenario loss`. Each mode has a separate P4 hardware reset.
The primary passive sequence starts with no Generic Read or BTA.
Six trials per mode display red, green, blue, white, black and the cross
in that order. Each trial targets 500 ms. The host resumes motion
and checks DMA and VSYNC between trials.

| Mode | Passive recoveries | Diagnostic comparison |
|---|---:|---|
| LP-11 | 6/6 | One delayed group, then 20 ms and 1 ms polling in separate trials |
| HS without video | 6/6 | Same three trials |
| Black video | 6/6 | Continuous video reads gated off |
| ULPS | 6/6 | Six local PHY resets. No read while asleep |
| PHY shutdown | 6/6 | No read with PHY off |

No failed host recovery or underrun appeared in the 36 trials. GT911
polling continued. The automated matrix checks host progress, not the
appearance of every frame. In a separate manual **red → LP-11** test
the operator saw unlit bars before any diagnostic read since boot.
Later the first ID attempt failed, then 62 11 FF and repeated C1 FF
were received. A later extended group yielded 14=43, 2A=49, 56=93,
7A=3E, 86=28. The first 00 attempt in that group also failed.

Combined profile, guards on, from the final VSYNC. Each interval below
runs from the start of the last old byte to the end of the first new byte.
The readings do not time the actual write.

| Observed change | LP-11, 1 ms target (ms) | HS retained, 1 ms target (ms) |
|---|---:|---:|
| 14 83 → 43 | 121.031–122.058 | 124.032–125.058 |
| 2A 01 → 49 | 122.060–123.087 | 125.060–126.086 |
| 56 92 → 93 | 223.088–224.114 | 227.089–228.114 |
| 14 43 → 04 | 325.031–326.058 | 328.032–329.058 |
| 2A 49 → 01 | 328.059–329.086 | 331.060–332.086 |

At 20 ms the first BIST edge was bracketed at about 100–128 ms
in both modes. The one-group controls scheduled at 125 ms each had an
errored first byte. A separate 500 ms run at 10 ms after a fresh P4 reset
had **no** accepted change. The 1 s trial below first saw BIST on near
658 ms. Prior video history and phase matter. POWER.md's 110–130 ms
window used a different time origin. A universal 125 ms deadline is
unsupported.

#### Delayed single-group control

`--scenario dwell` starts with passive boot and uses the cross in LP-11.
Only one combined group is scheduled 35 ms before each deadline.
A first-attempt error at 09 is marked E even when the repeated 09
returns 10. Offsets and acquisition ends in µs use each trial's last
VSYNC. Video restart follows the end. This firmware does not timestamp
the exact first restored pixel.

```text
target ms   first µs     end µs   09 first   14 2A 56
       50      15031      50006      E       83 01 92
      100      65032     100005     10       83 01 92
      125      90032     126350      E       83 01 92
      150     115032     150005     10       83 01 92
      200     169437     209068      E       83 01 92
      250     215032     250005     10       43 49 92
      300     265032     300006      E       83 01 92
      350     315031     350006     10       43 49 93
      400     368509     408140      E       83 01 92
      500     465031     500005     10       43 49 93
      750     715032     750006      E       43 49 93
     1000     968970    1008601      E       43 49 93
     2000    1969902    2009533      E       43 49 93
     5000    4969902    5009533      E       43 49 93
    10000    9969912   10009543      E       43 49 93
    30000   29969904   30009535      E       43 49 93
    60000   59969903   60009534      E       43 49 93
   300000  299969904  300009535      E       43 49 93
```

All 18 trials restored host video. At 750 ms and longer the valid
14/2A/56 bytes all read 43/49/93. No continuous sequence can be inferred
from late samples. The operator saw continuous bars under reflected
light during a 10–15 s observation in the long silent interval. This
differs from the reported intermittent bars with 100 ms polling. The
runs had different reset and preceding video histories, without a
synchronized camera. Repeated reads could alter the cycle. This is
evidence for a controlled follow-up, not proof of causation.

### A4. Recurrence with no DPI

Run `--scenario periodicity`. Separate warm P4 starts, then cross and
LP-11 with the forward combined profile and guards. Each period is a
target. The last group may be partial. Errors and no replies are attempts,
invalid counts are groups. Returns count accepted 1024 → 480 observations.
BIST edges include both directions. A single observed value over a gap
cannot exclude intervening changes.

| Window | Target ms | Groups | Invalid | Missed | Error / no reply | BIST edges | 1024 groups / returns | Median on-to-on ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 s | 2 | 387 | 2 | 114 | 2 / 2 | 2 | 0 / 0 | — |
| 5 s | 17 | 271 | 6 | 25 | 11 / 23 | 8 | 5 / 3 | 1297.951 |
| 30 s | 43 | 655 | 23 | 43 | 51 / 129 | 44 | 22 / 22 | 1333.000 |
| 60 s | 73 | 777 | 52 | 45 | 112 / 255 | 91 | 1 / 1 | 1314.000 |
| 300 s | 100 | 3000 | 231 | 0 | 461 / 0 | 461 | 0 / 0 | 1300.000 |

Selected timing diagram from the 5 s run. Groups span approximately
0.28 ms when successful. Columns are sequential bytes in hex.
The duplicate 09/86 guard pair is shown on the right.

```text
begin µs  end µs     09 14 2A 56 20 21 22 86 | 09 86
  969004   969286    10 04 01 93 e0 20 31 28 | 10 28
  986004  1093011    E  -  -  -  -  -  -  E  | 00 2b
 1105003  1105284    00 83 01 90 00 58 24 2b | 00 2b
 1122002  1122286    00 83 01 90 00 58 24 2b | 00 2b
 1139003  1139286    10 83 01 92 e0 20 31 28 | 10 28
 ...
 2414004  2414288    00 83 01 90 00 58 24 2b | 00 2b
 2440953  2441236    00 83 01 90 e0 20 31 2b | 00 2b
 2448003  2448286    00 83 01 92 e0 20 31 28 | 00 28
 2465003  2465288    10 83 01 92 e0 20 31 28 | 10 28
```

E denotes error and a dash denotes no reply. Two consistent transient
groups 17 ms apart argue against every transient being a torn snapshot.
The 2440953 group mixes normal geometry with four lanes even though
both guards match. The 60 s run also yielded E0 58 24 twice (1248×600
if decoded literally). This is a byte-wise splice of the two known
geometries. Neither mixture is counted as a new operating mode.

In the 5 s run, the first observed BIST-on spans were 204–215 ms.
The first off span was about 629 ms and later ones about 1054–1063 ms.
These are spans from first to last accepted observations. At 43 ms the
median recurrence was exactly 31 slots. At 73 ms it was 18 slots, and
only one valid 1024 group was seen in a minute. Periodic sampling can
alias a brief state. The 60 s run recovered to 60 Hz with no
underruns, 5314 GT911 polls at wake and no I²C errors.

At 100 ms the first BIST-on observation was around 800 ms. The series
contained 231 rising edges. Each of 230 partial groups returned failed
09 and 14 attempts followed by valid 01 90 00 58 24 2B 00 2B.
The last eight bytes include the transient geometry, but **zero complete
groups** in this run qualify. All 461 errored rows contained host mask
evidence. The operator saw the bars flicker or disappear intermittently.
GT911 polling reached 22705 at wake with zero I²C errors. After export
the host reported 60 Hz. No attempt was made to synchronize individual
optical transitions with the reads.

### A5. Recovery order

Use `--scenario recovery` for separate P4 starts with forward and reverse
order. Within each start the geometry, BIST, reset and full passes each
interrupt video for 2.5 s, with nominal periods of 1, 1, 3 and 10 ms.
They have independent time origins. Two guards are appended to each group.
An individual full pass normally spans about 3 ms and can exceed 100 ms
during a reply gap. Compare groups across orders, never infer a sequence
of writes from adjacent bytes.

Forward full group 36, 570004–572924 µs from the last frame.
Both guards agreed. ID, geometry and the timing bytes match the previous
transient. This is the entire whitelist once, without the repeated guards.

```text
00 c1 62 11 ff
08 00 00 00 00 00 00 00 00 00 a8 00 00 83
20 00 58 24 54 64 38 00 04 04 14 01 ff ff ff 01 01 00 78 04 ff 40 08 08 10
48 20 48 00 00 00 1a 02 0a 00 20 00 00 00 1a 90 00 29 01 0e 1c 64 60 1b 43 00 00 00 ff 00 00 00 00 00 16 00 01
79 00 3e ff f1 01
80 00 00
86 2b
8a 00
8e 00 00
95 04 64 00
b0 00 00 00 0f 0f 00 00 00 0a
```

All differences relative to group 1 (2554–5491 µs). Hex offset, initial
value and transient value are shown. Alongside the geometry both PLL
and MIPI fields change.

```text
09=10>00 10=40>00 11=88>a8 20=e0>00 21=20>58 22=31>24 23=14>54
24=0a>64 25=8c>38 29=2a>14 34=80>40 36=10>08 56=92>90 5c=ff>64
69=20>16 6b=73>01 86=28>2b b5=a0>00 b6=20>00
```

Forward observations in different trials, in ms. The timer refers to
the beginning of each sequential group.

```text
geometry    1177.003      1204.287      1206.003      1211.002
             1024×600/4 -> 480×800/4  -> 480×800/1  -> 480×800/1
09               00            00            00            10

reset         582.004       612.003       615.003       618.004
10/11         00/a8    ->   00/a8    ->   40/a8    ->   40/88
56/86         90/2b    ->   90/28    ->   92/28    ->   92/28
09               00            00            00            10
```

The BIST pass read 43/01 then 43/49 at 145 and 146 ms, 56=93 at
248 ms, then 04/49 and 04/01 around 350 and 361 ms. A reply gap
followed. At 583 ms 09/14/2A/56 read 00/83/01/90, at 614 ms
00/83/01/92 and at 617 ms 10/83/01/92. In the reset pass 7A read
3E, 37 read 10 and B8 read 0A on both sides. A full valid ID was
available with transient timings. The gap cannot establish when
the interface became usable or whether EN went low.

The reverse full pass reproduced the same 100 bytes at 580003–583241 µs
(group 35). In both full runs every 7A read returned 3E, every 37
read 10, and every valid B8 read 0A. Two B8 attempts failed. Clock-miss
and init fields 95–97 remained 04 64 00. No value identifies the writer.

| Profile | Groups forward / reverse | Invalid forward / reverse | 1024 groups forward / reverse | Returns forward / reverse |
|---|---:|---:|---:|---:|
| Geometry | 1692 / 1692 | 12 / 13 | 43 / 44 | 2 / 2 |
| BIST | 1693 / 1714 | 4 / 4 | — | — |
| Reset | 601 / 599 | 2 / 2 | — | — |
| Full | 172 / 170 | 3 / 4 | 4 / 3 | 2 / 2 |

The reverse reset pass also saw lanes restored before SYS_CTRL0 and
PLL_CTRL6, then SYS_CTRL1 and finish. The reverse geometry pass saw
normal geometry with four lanes at 1204.286 ms. Two reverse geometry
groups had explicit guard disagreements. Here is one example. Times
include the actual transfer window for each byte, in µs after VSYNC.

```text
 start     end    addr  byte
1206003  1206029   86    2b
1206031  1206057   22    31
1206060  1206086   21    20
1206088  1206114   20    e0
1206117  1206143   09    00
1206145  1206172   86    28
1206174  1206200   09    00
```

At 1207.003 ms both 86 reads gave 28 and both 09 reads gave 00.
By 1211.003 ms the finish byte was 10. Thus there are genuine
within-group changes as well as consistent transient groups. The
short profiles support a partial order of *observations*. The exact
order of timing bytes, PLL programming and reset is unresolved.

## Verification and recovery

The 32 host tests cover the historical dumps, byte splices, failed
and absent replies, incomplete samples, valid zero, guard checks,
buffer capacity, cancellation, boot selection, export and comparison.
The six legacy profiles and motion built locally on 6.1.1. The PR
matrix builds them on 5.5.4 and 6.1.1 and the experiment on 6.1.1.

The UART cancellation test stopped a 30 s loss run and reported
cancelled=1, followed by recovery. A final smoke run on 71f1f71
tested passive ULPS, PHY off, combined polling, the touch-wake setting,
legacy probe/dump/diff and wake. Four host recoveries, one PHY reset,
60 Hz, zero underruns and zero I²C failures were recorded. A separate
5 s late-read trial again returned valid 43/49/93 after a failed first
09 attempt. No new claim of native ULPS exit or touch-wake endurance
is made here. See POWER.md for the previous 100-cycle run.

The original 16 MiB image was backed up privately, hashed and verified
against the device before programming. The single 1 MiB factory slot
started at 0x10000. Both test images fit in 66 sectors. Only these
sectors were restored. Full flash verification matched before resetting
into the previous application, which reached app_main. No bootloader,
partition table or eFuse changes. The hardware logs remain private.

## Hypotheses

| Hypothesis | Supporting evidence | Contrary evidence or missing control | Status |
|---|---|---|---|
| A 1024×600/four-lane tuple recurs after video loss | Both read orders, repeated guards and matching full maps | Sequential sampling cannot guarantee simultaneous latching | Confirmed |
| Every 1024 observation is a torn sample | Torn groups exist | Stable repeated short groups and identical full maps in both directions | Rejected |
| 1024×600 is the ICN6211 power-on default | Incomplete configuration and major field changes | No reset map or isolated power-on capture | Inconclusive |
| P4 video is required to restore the normal geometry | Video normally runs at that geometry | Multiple returns in one stopped interval | Rejected |
| Read traffic is necessary for bars | Reads coexist with bars | Operator observed bars before any read | Rejected |
| BIST produces the visible bars | 49, generator type, reflected-light observations and changing last frames | No synchronized RGB or panel trace | Strong evidence |
| A recurring process runs during polling | Repeated edges across rates, reply gaps, partial and finished settings | No direct observation of the controller | Confirmed |
| A fixed autonomous hardware watchdog explains the recurrence | Similar observed periods | Slot alignment, history and unobserved gaps | Inconclusive |
| A global reset or power dip precedes reconfiguration | Reply gaps, many changed fields and 09=00 | No EN or rail trace. Host errors can hide replies | Weak evidence |
| An external MCU reconfigures the bridge | Multiple groups recover in stages, 7A=3E, MCU present | No transaction source was observed. Internal logic remains possible | Weak evidence |
| The specific writer is N76E003AT20 | Plausible local controller | No signal attribution or firmware contract | Inconclusive |
| A single loss timeout explains the observations | Similar short-run onset under HS and LP-11 | No change in one 500 ms trace, later onsets in longer trials | Rejected |

## Answers for the next investigator

| Question | Stage A answer |
|---|---|
| 1. Reproducible 1024×600? | Yes, at cold startup and during recurrences in LP-11 |
| 2. Coherent? | Strong evidence for a repeatable tuple across both directions. Individual groups can still be torn |
| 3. Cold? | Yes for 16 of 18 first probes, with the initial ID errors documented in A1 |
| 4. After loss? | Yes under periodic LP-11 probing. The short HS traces do not establish the entire cycle |
| 5. Return without frames? | Yes, in stopped and never-started DPI trials |
| 6. Return without reads? | At 2 and 5 s the first probe already found normal geometry. No observation of a read-free transition itself |
| 7. CONFIG_FINISH? | 10 → 00 → 10, sometimes still 00 at restored geometry |
| 8. Clock source? | Selection 92 → 93 → 90 → 92 observed. Actual clocks unmeasured |
| 9. Hardware reset? | Broad changes and reply gaps are consistent with reset. No EN, rail or reset proof |
| 10. External MCU? | Staged restoration suggests module-side control. No unique signature of Nuvoton |
| 11. Loss timeout? | Roughly 120–150 ms to GEN in several repeated trials, much later in others |
| 12. Periodicity? | Around 1.3 s for observed BIST starts under polling. No proof of an autonomous watchdog |
| 13. Diagnostic effects? | Poll cadence strongly affects visibility of short states. The optical difference suggests possible perturbation |
| 14. Bars? | ICN6211 mode 4 is the leading explanation. The initiating agent is unidentified |
| 15. Next evidence? | Synchronous local bus, EN, rail, clock, RGB and optical capture below |

## What stage B must establish

Record one common timebase across passive, single and periodic trials.
Use accessible test points only after checking the schematic, I/O levels,
grounding and loading. Obtain the panel and local control contracts first.

1. Trigger on the last video boundary. Log module supply, bridge rails,
   EN/reset, oscillator/reference and any MCU reset. Capture several
   seconds on either side. An EN pulse, a droop and a clean EN with a
   software transaction are experimentally distinguishable.
2. Passively correlate local SCL/SDA and address direction, ACK, offset
   and payload with the timing bytes, 56, 86, 14, 2A and 09. Identify
   the source electrically. A write proves traffic, and a board net map
   or source trace is still needed to attribute it to a particular MCU.
3. Observe DSI clock activity with suitable high-impedance instrumentation,
   RGB PCLK, DE, sync and representative data lines. Time-align optical
   bars, backlight enable and panel bias. Repeat with no reads, a single
   late read, fixed frequencies and randomized intervals. Compare the
   distribution of EN, local programming and optical events. This tests
   whether reads trigger, delay or simply sample the sequence.
4. Measure display-only current against running, black, stopped and
   fully unpowered controls. Check the touch rail and new GT911 reports
   independently. A dark backlight, BIST off or stopped P4 cannot
   establish LCD standby. Keep Q6A driver policy unchanged pending this
   evidence.

An optional single GPIO marker is compiled out by default. No marker pin was
selected or driven on this fixture. Only set WS35H_VERIFIED_MARKER_GPIO
after verifying the exact Rev1.2 schematic and peripheral assignments.
Helpers pulse on video start request, final VSYNC, LP-11, confirmed ULPS
entry, recovered PHY after ULPS (possibly reset-assisted), restart request
and restored video progress. Each read is bracketed high then low. The
short pulses share one wire and require the UART sequence to label them.
Validate timing and analyzer bandwidth before relying on them.
