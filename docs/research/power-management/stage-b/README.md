# Stage B measurement tables

These are derived data for the [35H bench report](../ICN6211_STAGE_B.md).
The scope and ESP clocks have different origins. Match runs by name and
compare intervals within a clock. Do not subtract their timestamps.

## Rigol DHO924S

- [captures.csv](captures.csv) identifies 23 distinct Memory BIN files by
  SHA-256. `window_s` covers the whole file, including pretrigger samples.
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

## WaveDrom

All four diagrams in the [stage B report](../ICN6211_STAGE_B.md) have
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

The two overview diagrams align captures at their first local START.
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
stay local.
