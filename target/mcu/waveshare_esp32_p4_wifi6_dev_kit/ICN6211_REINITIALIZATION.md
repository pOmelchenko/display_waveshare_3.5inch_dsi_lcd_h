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

The [previous transport](main/icn6211.c) uses VC0 LP maximum-return-size
one and Generic Read with two parameters (offset, 1). The command FIFO and
reply share a 12 ms attempt deadline. Scheduling can extend observed time.
The host enables BTA for the request and disables it afterwards. Startup
is passive by default. Ordinary video has frame ACK disabled. No bridge
writes, DCS, MCU programming, new GT911 settings, eFuse changes or SBC
changes. The 2C/2D/45 probes are address only. The lack of ACK on J3
cannot exclude private wiring.

[trace.c](main/trace.c) lists 100 unique offsets. Each is named in Linux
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

Use the [J3 setup](README.md) and [full backup, partition and recovery procedure](POWER.md#build-and-recovery)
including security and identity checks. Leave the FPC attached and never
change it with power present. Use ESP-IDF v6.1.1 and Python with pyserial.
Run from this directory. Keep all sessions outside Git.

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
python tools/measure.py --port "$PORT" --firmware "$APP" --commit "$REV" \
  --out "$PRIVATE/loss" --scenario loss
python tools/measure.py --port "$PORT" --firmware "$APP" --commit "$REV" \
  --out "$PRIVATE/reverse" --name reverse --boot "video passive 0" \
  "diag profile combined" "diag order reverse" "diag interval 17000" \
  "diag loss lp11 5000" "diag export"
python tools/analyze.py "$PRIVATE/loss/raw.jsonl" "$PRIVATE/reverse/raw.jsonl" \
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

Keep [old commands](POWER.md#operating-the-experiment) available. For timed
trials turn off auto-sleep, cycles, touch wake and automatic snapshots.
Only LP-11 and stopped HS permit reads. Black video, ULPS and PHY shutdown
are passive controls. A post-reset sample cannot describe ULPS.

[diag.c](main/diag.c) reserves 180000 rows (5,040,000 bytes) in PSRAM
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

[measure.py](tools/measure.py) keeps UART and JSONL private. Each read
has a session, experiment, trace, firmware identity and timing.
[analyze.py](tools/analyze.py) writes metadata, raw, sample and transition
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
alias a brief state. The first 60 s run recovered to 60 Hz with no
underruns, 5314 GT911 polls at wake and no I²C errors.
