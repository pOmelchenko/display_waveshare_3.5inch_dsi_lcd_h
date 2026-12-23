# ESP32-P4 bench firmware for the 35H

Use this application to stop video, compare PHY states and collect
ICN6211 register traces. The [research overview](../../../../docs/research/power-management/README.md)
summarizes the cross-platform findings. For continuous video and touch, build the
[standalone examples](../examples/README.md).

## Build

Activate ESP-IDF **v6.1.1**. From the [parent project](../README.md),
use a separate build directory and the `video_lp` profile.

```sh
idf.py -B build-a -DWS35H_EXPERIMENT=ON -DWS35H_PROFILE=video_lp -DWS35H_BOOT_WINDOW_MS=500 build
```

`WS35H_EXPERIMENT=ON` selects [startup.c](startup.c) even if an old
cache has `WS35H_INTERACTIVE=ON`. Only this build includes the
[bench sources](firmware.cmake) and [driver adaptations](experiment.cmake).
The latter check both SDK source hashes and edit copies in the build tree.
See [backup and recovery](../../../../docs/research/power-management/POWER.md#build-and-recovery) before flashing.

## Compare passive and sampled pauses

At 115200 baud wait for `READY`. With no boot selection, the application
starts video with no automatic DSI reads. It polls GT911 and checks the
external I²C addresses 0x2C, 0x2D and 0x45. The bridge interface is read-only.
Start each trial with the dial moving. Send one command at a time and
wait for video to return after each `diag loss`.

```text
status
diag profile passive
diag loss lp11 4000
diag profile bist
diag loss lp11 4000 1700
diag summary
diag export
```

The first pause is a control. The second schedules one group of reads
1.7 seconds into the same four-second pause. Reads can affect the receiver.
Save the export before starting another capture. Use `diag stop` to
interrupt acquisition. The bench firmware excludes reads in ULPS and
with the PHY off.

## Manual control

Start each transition from interactive `baseline` (the running `video_lp`
build, distinct from the `baseline` build profile). A white cross on green
marks the last frame for about 200 ms. Use `wake` before switching modes.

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

## Boot and timed capture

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
| `diag profile full` | [100 readable offsets](../../../../docs/reference/icn6211.md#register-map) |
| `diag order forward`, `diag order reverse` | Order of the main pass |
| `diag guards on`, `diag guards off` | Append first then last again, enabled by default |
| `diag interval 17000` | Nominal start spacing in µs. Zero runs back to back |
| `diag sample`, `diag sample 125` | One group now or after a delay in ms while stopped |
| `diag trace 5000`, `diag stop` | Observe up to 300000 ms, or cancel during acquisition without resetting |
| `diag frame red` | Last marker. Also green, blue, white, black or cross |
| `diag loss lp11 500` | From live video, show the selected frame, stop, acquire until deadline and wake |
| `diag loss video_stop 500 125` | Same with HS requested, one group scheduled at 125 ms |
| `diag changes`, `diag summary`, `diag export`, `diag clear` | Sparse rows, counters, all rows or discard trace |

For timed trials disable auto-sleep, cycles, touch wake and snapshots.
Only LP-11 and stopped HS permit reads. Black video, ULPS and PHY shutdown
are passive controls. A post-reset sample cannot describe ULPS.

## Serial automation

Use Python with pyserial from the [parent directory](../README.md).
Keep raw sessions outside any Git checkout. Use a clean revision and the
exact binary for the selected boot window.

```sh
python3 -m unittest discover -s ../../../tests -q
python -m serial.tools.list_ports
export APP="$PWD/build-a/ws35h_p4.bin"
export REV="$(git rev-parse HEAD)"
export PRIVATE="$(mktemp -d)"
```

Set PORT to the verified UART. Program only the checked app slot using
[the recovery procedure](../../../../docs/research/power-management/POWER.md#build-and-recovery). Keep the SHA and exact binary together. The runner hashes the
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

Run `--scenario warm` for one hardware reset of P4 per delay without
intentionally removing module power. Use `--scenario cold` for a separate
physical power cycle per delay. The runner first establishes passive
video and prints an armed prompt. Remove all power including USB for
10 seconds, reapply it and wait for export before repeating. The UART
must see a new boot prompt and the expected selection. Use `--skip N`
and `--limit N` to resume in a new directory. Check with the operator
that the power was actually removed. App restarts, software resets,
hardware P4 resets and local D-PHY resets do not substitute for this.

## Capture format and limits

[diag.c](diag.c) reserves 180000 rows (5,040,000 bytes) in PSRAM
before PHY initialization. No UART output or heap allocation in the
measurement loop. Touch polling and scheduler yields leave gaps. An attempted
group must fit, otherwise acquisition stops with overflow. A deadline or
cancellation can leave a partial group. Missed slots are counted. The
last bridge VSYNC ISR supplies the loss origin, including time spent
stopping the host. For black the origin is black-frame confirmation. For
manual traces use the command origin. The end timestamp precedes recovery.
The firmware also reports the panel initialization call time on restart.
These host timestamps cannot locate electrical or optical edges.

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

## External synchronization

An optional single GPIO marker is compiled out by default. No marker pin was
selected or driven on this fixture. Only set WS35H_VERIFIED_MARKER_GPIO
after verifying the exact Rev1.2 schematic and peripheral assignments.
Helpers pulse on video start request, final VSYNC, LP-11, confirmed ULPS
entry, recovered PHY after ULPS (possibly reset-assisted), restart request
and restored video progress. Each read is bracketed high then low. The
short pulses share one wire and require the UART sequence to label them.
Validate timing and analyzer bandwidth before relying on them.

Compare [power transitions](../../../../docs/research/power-management/POWER.md),
[Stage A readbacks](../../../../docs/research/power-management/ICN6211_REINITIALIZATION.md)
and [Stage B scope captures](../../../../docs/research/power-management/ICN6211_STAGE_B.md).
The temporary Stage B write images are excluded from this build.
