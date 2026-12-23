# Stage B measurement tables

These are derived data for the [35H bench report](../ICN6211_STAGE_B.md).
The scope and ESP clocks have different origins. Match runs by name and
compare intervals within a clock. Do not subtract their timestamps.

## Scope measurements

| CSV | Timing and interpretation |
| --- | --- |
| [captures](captures.csv) | SHA-256, full window including pretrigger, rate per channel. Empty counts mean timing only. Zero means observed quiet. Time remaining starts at the first local START. Release refers to the final CH3 rise through 1.5 V. |
| [bursts](bursts.csv) | µs from the first START. Split after more than 10 ms from STOP to START. ACK times mark rising SCL on the data ACK. |
| [sequences](sequences.csv) | Join by `sequence` and sort by `ordinal` then `position`. Write index = `first_write + position - 1`. Each write contains wire byte `58`, register and data, each followed by ACK. |
| [en-intervals](en-intervals.csv) | ms from first START. `off_ack_ms` marks `2A=01` in `prepare`, last STOP ends `2F=40`. `setup_index` points to the first write after EN rises. |
| [contact-windows](contact-windows.csv) | CH3 crossings at 1.5 V, longest low `[start, end)`, minima on other channels. Bounds at the file edges are clipped. |
| [contact-en](contact-en.csv) | First sample below 1 V to first subsequent sample ≥2 V. Empty release delay means before release. |
| [contact-sda](contact-sda.csv) | 1.5 V transitions grouped at gaps over 10 ms, isolated crossings excluded. Timing only. |

The eight contact captures use CH1 SDA, CH2 SCL, CH3 contact and CH4
bridge EN. The two `reset-en-*` files use 500 kSa/s. The other six
use 100 kSa/s and support timing comparisons only. The contact tables
use nominal 2 or 10 µs sample spacing from the beginning of each file.
Sample indices are local to each capture.

## ESP32-P4 measurements

Times are in µs on the host. Registers, values and masks are hexadecimal.
Only valid reads supply a measured byte. Requests give intended values.
Errors carry no payload.

| CSV | Origin and pairing |
| --- | --- |
| [host](host.csv) | Stopped-state entry. The first two controls lack paired scope files. `delay` is a pacing control. |
| [en-runs](en-runs.csv) | Final VSYNC to restart request. Runs 1–4 pair with `en-6s`, `en-4s`, no file and `en-read`. Wake is host recovery. VSYNC and DMA are rates in Hz. |
| [en-reads](en-reads.csv) | Relative to `frame_us` in en-runs. `contacts` counts touches. |
| [contact-host](contact-host.csv) | Final frame to restart request. Poll deltas and touch totals bracket each command. Only the second forced-return stop belongs to that capture. |
| [dark-readback](dark-readback.csv) | Stopped-state entry for each switch trial. Only `dark-hold-repeat` has a scope capture. |

## Reproduction

Run `python3 -m unittest discover -s tests -q` from the repository root
for [offline checks](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/17) using the public tables and
[reference dumps](../../../../tests/fixtures/icn6211/).

To recheck the eight contact captures with Python 3.11+ and NumPy, run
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

Raw waveforms, UART logs, firmware, patches and backups stay private.

## WaveDrom

Each [standalone WaveJSON source](../diagrams/) has a matching SVG for
GitHub. Edit the JSON directly or in the [WaveDrom editor](https://wavedrom.com/editor.html).

| Diagram | Time per `wave` character | Source |
|---|---|---|
| [BIST enable write](../diagrams/i2c-bist.svg) · [JSON](../diagrams/i2c-bist.json) | 2 µs | `en-4s` SCL and SDA samples |
| [DSI trials](../diagrams/routes.svg) · [JSON](../diagrams/routes.json) | 50 ms | `ack_2a_us` and `ack_56_us` in [bursts.csv](bursts.csv) |
| [EN comparison](../diagrams/enable.svg) · [JSON](../diagrams/enable.json) | 25 ms | `start_us` in [bursts.csv](bursts.csv) and falling and rising edges in [en-intervals.csv](en-intervals.csv) |
| [EN edges](../diagrams/en-edges.svg) · [JSON](../diagrams/en-edges.json) | 20 µs falling, 2 µs rising | `en-4s` on all four channels |
| [Contact release](../diagrams/contact-release.svg) · [JSON](../diagrams/contact-release.json) | 20 ms | `reset-en-scl` STARTs and data ACKs from [bursts.csv](bursts.csv) plus the release-to-START delay in [captures.csv](captures.csv), EN from [contact-en.csv](contact-en.csv) |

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
The renderer prunes unused definitions from the standard skin.
`--check` compares the previews to fresh renders and flags orphan SVGs.
Neither operation requires the private waveforms or the Markdown report.

```sh
npm exec --package=wavedrom@3.11.1 -- python3 stage-b/render_wavedrom.py
npm exec --package=wavedrom@3.11.1 -- python3 stage-b/render_wavedrom.py --check
```
