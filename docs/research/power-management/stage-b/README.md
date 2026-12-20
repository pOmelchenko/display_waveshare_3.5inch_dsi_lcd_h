# Stage B measurement tables

These are derived data for the [35H bench report](../ICN6211_STAGE_B.md).
The scope and ESP clocks have different origins. Match runs by name and
compare intervals within a clock. Do not subtract their timestamps.

## Rigol DHO924S

- [captures.csv](captures.csv) identifies 31 distinct Memory BIN files by
  SHA-256. `window_s` covers the whole file, including pretrigger samples.
  Blank write, ACK and burst counts mark the six timing-only records.
  Zero counts mark the two observed quiet windows. Both cases lack
  a decoded first START.
  `end_from_start_s` gives the time left after the first observed local I²C
  START. `release_to_start_ms` measures the delay from the final rising
  crossing of 1.5 V on CH3 to that START in the four button trials.
  Both fields are empty when there was no START. Rates are per channel.
- [bursts.csv](bursts.csv) groups adjacent local writes. Split when the gap
  from STOP to the next START exceeds 10 ms. The longest gap within a
  burst was 0.710 ms and the shortest between bursts was 101.330 ms.
  Times are microseconds from each capture's first START. `start_us` and
  `stop_us` bracket a burst. `ack_2a_us` and `ack_56_us` locate the rising
  clock edge of the data byte ACK for the indicated register if present.
  Fractional digits retain conversions between units. At 500 kSa/s the
  sample interval is 2 µs.
- [sequences.csv](sequences.csv) gives every register and value in each
  distinct burst, in bus order. Join on `sequence` and order by `ordinal`,
  then `position` within the capture. The one-based write index equals
  `first_write + position - 1`. Each row expands to wire byte `58`,
  register and data with an ACK after each byte. This preserves the
  byte stream and selected timings. Electrical checks and arbitrary
  per-bit timing require the private waveforms.
- [en-intervals.csv](en-intervals.csv) uses the same START origin in
  milliseconds. `off_ack_ms` marks the `2A=01` ACK in `prepare`.
  `last_stop_to_fall_ms` starts at the end of `2F=40`.
  `setup_index` points to the first write after EN rises.
  CH1 and CH2 are SDA and SCL respectively in these three files.
  The low durations refer to the extended lows around the EN pulse.

## Contact follow-up

The eight new captures use CH1 SDA, CH2 SCL, CH3 contact and CH4
bridge EN. The two `reset-en-*` files use 500 kSa/s. The other six
use 100 kSa/s and support timing comparisons only. The contact tables
use nominal 2 or 10 µs sample spacing from the beginning of each file.
Sample indices are local to each capture.

- [contact-windows.csv](contact-windows.csv) gives every file's count
  of 1.5 V contact crossings and the longest uninterrupted low interval
  including its first sample and excluding the end. Boundaries at zero
  or the window length are clipped. Minima for the other three channels
  refer to that interval. The last rising crossing after bounce supplies
  the release reference, blank when outside the file.
- [contact-en.csv](contact-en.csv) records the first sample below 1 V
  through the first subsequent sample at or above 2 V. A blank release
  delay marks a pulse before release.
- [contact-sda.csv](contact-sda.csv) groups 1.5 V SDA crossings across the
  six slower captures. Gaps over 10 ms start a new group. Isolated
  crossings are excluded. Group counts cannot substitute for I²C decodes.
- [contact-host.csv](contact-host.csv) gives passive stops on the ESP
  clock. The pause spans the last frame to the restart request. Poll
  deltas and touch totals bracket the command. Rates use the first two
  post-stop status samples, or the first to last in the forced return.
  Only the second stop in the forced-return log belongs to this capture.
  The quiet repeat has only a summary, and the bounce control had no
  planned stop. The three returns and both backlight trials each share
  a capture within their group.
- [dark-readback.csv](dark-readback.csv) lists DSI requests and reads
  from the three switch trials on 20 December. Times are ESP microseconds
  from stopped-state entry. The index restarts for each command.
  A request carries its intended byte. A failed read has no value.
  Only `dark-hold-repeat` has a saved scope file. The other trials are
  `open` (operator confirmed) and `unverified` (contact state unknown).

### Reproduction

From the repository root with Python 3.11+ and NumPy, run
`python3 tools/research/stage_b_contacts.py` against the local archive.
The [extractor](../../../../tools/research/stage_b_contacts.py) accepts
`--archive PATH` for the same dated directory layout elsewhere.
It checks each BIN against its SHA-256 sidecar, parses the four RG03
channels and compares the derived tables with the saved CSV files.
For the fast captures it checks for three acknowledged bytes at wire
address 58 hex and matches the full byte sequence at four thresholds.
Use `--write` to refresh these measurements. The original 23 capture
rows and their bursts are retained. The private archive is needed
to repeat these measurements. Public tables suffice to check the totals.

## WaveDrom

All five diagrams in the [stage B report](../ICN6211_STAGE_B.md) have
editable WaveJSON under the SVG preview. Expand **Show editable WaveDrom
source** to copy a block into a [WaveDrom editor](https://wavedrom.com/editor.html).
GitHub displays the local SVG files without JavaScript or a rendering
service.

| Diagram | Time per `wave` character | Source |
|---|---|---|
| [BIST enable write](i2c-bist.svg) | 2 µs | `en-4s` SCL and SDA samples |
| [DSI trials](routes.svg) | 50 ms | `ack_2a_us` and `ack_56_us` in [bursts.csv](bursts.csv) |
| [EN comparison](enable.svg) | 25 ms | `start_us` in [bursts.csv](bursts.csv) and falling and rising edges in [en-intervals.csv](en-intervals.csv) |
| [EN edges](en-edges.svg) | 20 µs falling, 2 µs rising | `en-4s` on all four channels |
| [Contact release](contact-release.svg) | 20 ms | `reset-en-scl` STARTs and data ACKs from [bursts.csv](bursts.csv) plus the release-to-START delay in [captures.csv](captures.csv), EN from [contact-en.csv](contact-en.csv) |

The DSI and EN comparison diagrams align captures at their first local
START. The contact diagram starts 2800 ms after final contact release.
Its arrow links the `2A=49` ACK and the next `2A=01` ACK.
Each division contains two characters. Round each event time to the
nearest character. The left edge of a colored label marks that event.
Label widths convey neither burst duration nor register state between
writes. The EN signal follows measured crossings. Use the CSV tables for
intervals shorter than the plotting resolution.

To rebuild, run these commands from `docs/research/power-management/`
with Python 3, Node.js and npm. The first use may download the
[WaveDrom CLI](https://github.com/wavedrom/wavedrom#cli).
The renderer uses the report as input and requires no scope or raw BIN.

```sh
npm exec --package=wavedrom@3.11.1 -- python3 stage-b/render_wavedrom.py
npm exec --package=wavedrom@3.11.1 -- python3 stage-b/render_wavedrom.py --check
```

Keep the source block immediately below the local image inside the
existing `details` element. `--check` compares freshly rendered SVGs
with the saved files. It does not reprocess the private analog samples.

## ESP32-P4

- [host.csv](host.csv) records the six bench trials in the order
  `control-1`, `control-2`, `clear`, `control`, `switch`, `retain`.
  The first two have no paired scope file. Time is in microseconds
  from the firmware's stopped-state timestamp. `delay` is the pacing
  control. A `request` row holds the intended value. Only a `valid`
  read returns a measured byte. Empty fields denote missing or
  inapplicable data. Errors have no byte. Register, value and interrupt
  words are hexadecimal.
- [en-runs.csv](en-runs.csv) records all four later read-only firmware
  runs. The scope names by run number are 1 `en-6s`, 2 `en-4s`, 3 no
  paired file and 4 `en-read`. `frame_us` is the firmware's final VSYNC
  marker on its monotonic clock. `frame_to_restart_us` ends at the
  host restart request. `ESP_wake_us` measures host recovery. VSYNC
  and DMA columns are rates in Hz. GT911 availability is a flag.
- [en-reads.csv](en-reads.csv) measures microseconds from `frame_us`.
  Register, value, DSI interrupt and PHY words are hexadecimal.
  An empty result byte on an error must stay empty. `contacts` is the
  touch count, not the number of I²C polls.

Raw waveforms, console logs, bench patches, firmware images and backups
stay under the ignored `.local/` directory in the display checkout.
