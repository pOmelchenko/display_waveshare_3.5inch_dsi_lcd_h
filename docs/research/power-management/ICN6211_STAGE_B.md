# ICN6211 on the Waveshare 35H, stage B

**18–19 December 2026 · One SKU 33087 module · ESP32-P4 and Rigol DHO924S**

**The module requests color bars over its local I²C bus when video stops.**
With ESP bridge diagnostics disabled, LP-11, ULPS and a stop with the HS
clock request held all produced `B6=20 14=43 2A=49`, then `56=93`.
The operator saw bars with the backlight off. A later DSI experiment
briefly cleared the generator bit. The bars and the original settings
returned even when the ESP omitted its request to return control to I²C.

**There is still no demonstrated LCD sleep sequence that preserves touch.**
The strongest new lead is an approximately 101 ms low on the bridge EN
pin during reconfiguration. The initial request for bars occurred with
EN high. Measuring VDD1 alongside EN is the next test.

[Stage A](ICN6211_REINITIALIZATION.md) established what the bridge reported
over DSI. [Power and ULPS](POWER.md) covers the earlier host tests.
The [research overview](README.md) links the host implementations. This
record adds observations from the module side and separates later bench
writes from the read-only experiment in this branch.
Related work includes [#4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4),
[#9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9)
and [#11](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/11).

## What the bus shows

The [23 scope captures](stage-b/captures.csv) include one quiet window.
In the other 22 files, all **1,034 decoded writes** address local 7-bit
`0x2C`, wire byte `58`. Address, register and data each received an ACK
level, 3,102 in total. The ESP's external bus saw GT911 at `5D` and no ACK
at `2C`, `2D` or `45` in stage A. These observations can coexist because
the probes are on the display PCB. An ACK alone cannot verify a register
change or identify the initiator.

Splitting at more than 10 ms of idle time gives [111 bursts](stage-b/bursts.csv).
Only four distinct [ordered sequences](stage-b/sequences.csv) occur.
Counts describe captured windows, including short excerpts and repeated
tests on one unit. They do not measure event rates.

| Sequence | Occurrences | Writes per burst | Register order in hex |
|---|---:|---:|---|
| `bars` | 30 | 3 | `B6=20 14=43 2A=49` |
| `internal` | 22 | 1 | `56=93` |
| `prepare` | 26 | 5 | `14=04 11=88 2A=01 2E=40 2F=40` |
| `setup` | 33 | 24 | Starts at `20=E0` and finishes at `09=10` |

Every `internal` followed `bars`. The two data ACKs were 101.712–101.784 ms
apart. The `setup` sequence was identical on every occurrence.

```text
20=E0 21=20 22=31 23=14 24=0A 25=8C 26=00 27=04
28=04 29=2A 34=80 36=10 86=28 B5=A0 5C=FF 2A=01
56=92 6B=73 69=20 10=40 11=88 B6=20 51=20 09=10
```

This restores the stage A working values. Geometry comes first, then
the one-lane field, BIST disable, MIPI clock selection and finally
`CONFIG_FINISH`. The porches and sync lengths in pixels or lines are
20/10/140 horizontally and 4/4/42 vertically in front/sync/back order.
The bus order explains how stage A could observe 480×800 with four lanes,
then one lane while `09` was still zero. **No decoded sequence writes the
1024×600 tuple** (`20–22=00 58 24`, `86=2B`). Its presence after a reset
is plausible. Its factory origin remains unverified.

The [Linux register definitions](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/bridge/chipone-icn6211.c)
give the following interpretation. `2A=49` selects mode 4 with bit 3 set
and polarity bits `001`. Both `01` and `41` clear the generator bit.
`41` retains the mode nibble. `56=92` selects MIPI and `56=93` selects
the internal clock. These are configuration values. Actual clocks were
not probed. `7A=C1` selects DSI configuration and `7A=3E` selects I²C
configuration. None of the captured local writes targets `7A`.

### The local write that enables BIST

In `en-4s` the third transfer started at 2.182 ms and stopped at
2.566 ms after the first local START. The data ACK was at 2.542 ms.
The two lower traces show the actual clock and data samples at a
1.5 V threshold, including the clock pulse before STOP. Each WaveJSON
character covers 2 µs and each grid division spans 4 µs. The upper
rows decode SDA on SCL rising edges. `A` denotes a low ACK bit.

![SCL and SDA for the 0x58, 0x2A, 0x49 write, with three ACKs](stage-b/i2c-bist.svg)

<details>
<summary>Show editable WaveDrom source</summary>

```wavedrom
{"signal": [
    {"name": "Byte", "wave": "z............3.........................................................4...........................................................5..........................................................z...............", "period": 0.5, "data": ["0x58 (0x2C W)", "0x2A (register)", "0x49 (BIST)"]},
    {"name": "Bits", "wave": "z............=.....=....=......=.....=......=......=.....=......5......=......=.....=.....=.....=......=......=......=.....5.......=......=.....=.....=......=.....=......=......=.....5......z...............", "period": 0.5, "data": "0 1 0 1 1 0 0 0 A 0 0 1 0 1 0 1 0 A 0 1 0 0 1 0 0 1 A"},
    {"name": "SCL", "wave": "1..........0....1.0..1..0..1..0...1.0...1.0....1.0....1.0...1..0...1.0.....1.0..1..0...1.0...1.0...1.0....1.0....1.0....1.0...1.0......1.0...1.0...1.0...1.0....1.0...1.0....1.0....1.0...1.0.....1...........", "period": 0.5},
    {"name": "SDA", "wave": "1.....0...........1.....0......1............0.......................1..0............1....0......1......0......1.....0..........1....0.....1.....0............1.....0.............1...0......1..0......1.......", "period": 0.5}
  ],
  "config": {"skin": "narrower"},
  "head": {"text": "35H   /   en-4s     ·     2.170–2.580 ms     ·     2 µs per sample"},
  "foot": {"text": "CH2 = SCL      CH1 = SDA      A = ACK      Threshold 1.5 V"}
}
```

</details>

## Startup and passive stops

The first four captures were taken around power application before the
controlled display tests. The operator armed SINGLE before applying power.
Neither a rail edge nor the host DSI state was recorded. An I²C trigger
can occur long after power-up. These files cannot date a cold reset.

| Capture | Observation |
|---|---|
| `boot-setup` | One 24-write `setup` lasting 9.799 ms |
| `boot-bist` | One `bars` burst |
| `boot-2s` | `bars → prepare → setup`. The `49 → 01` ACK gap was 254.927 ms |
| `boot-10s` | `setup → prepare → setup → bars → prepare → setup → bars → internal`. No further decoded traffic for 3.557 s |

The operator saw steady unlit bars after the longer run. A separate
30 s wait did not retrigger on `2A=49`. That observation excludes
neither other commands nor repetitions outside the window.

The controlled runs used J3 on a Waveshare ESP32-P4-WIFI6-DEV-KIT Rev1.2,
P4 v3.1, ESP-IDF v6.1.1 and the [stage A test image](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/commit/71f1f71bed64e1e5622b1947464bd0242f1bde2d)
identified in A1. `video_lp` drove 480×800 RGB888 at 60 Hz with one data
lane, 33.15 MHz pixel clock, continuous HS request, burst mode and TX EoTP
disabled. A white cross preceded the pause. Passive runs had no diagnostic
DSI reads, BTA or configuration writes from boot.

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
No DSI access during ULPS was needed to see the local writes. Resetting
the P4 PHY and asserting the ICN6211 EN input are separate events.

## Button on the Nuvoton side

The operator reported continuity from the local bus to pins 5 and 6
of the N76E003AT20. A momentary switch linked pad 4 on the pin 4 net
through 2.2 kΩ to pad 5, verified ground. CH3 observed the MCU side of the
resistor. The experiment leaves the pin's programmed function open.

The first `contact` file had uncertain contact bounce and no CH3 timing.
It contains the same first 85 writes as `boot-10s`. Later trials used
the final rising crossing of 1.5 V on CH3 as the release reference.

| Capture | First START after release | `2A=49` data ACK after release | Time to next `2A=01` ACK |
|---|---:|---:|---:|
| `button-a`, live video | 3,171.660 ms | 5,242.072 ms | 254.942 ms |
| `button-b`, live video | 3,172.056 ms | 5,242.262 ms | 254.880 ms |
| `hold`, uncertain video timing | 3,171.906 ms | 5,242.340 ms | 254.926 ms |
| `release`, long frame stop | 3,171.046 ms | 5,240.780 ms | No further writes in 4.760 s |

The first three rows repeat the same 85 writes. The operator saw
darkness, brief bars and the clock face in a no-tap repeat. `release`
matches the first 56 writes, ending at `2A=49` without `56=93` in the
remaining capture. The 2.7 V scope trigger differs from the 1.5 V
analysis threshold. GT911 recorded taps 15.220 and 18.420 s into the
host pause. Neither tap can be assigned to release.

The separate `hold-60s` file covers only 20 s of a 60 s trial. CH3 was
low for the final 9.999 s at about 0.61 V. SCL and SDA stayed high and
no I²C START was detected. Release was outside the file. The video
boundary is missing from these captures. The repeatable delay from
release strongly implicates the MCU in startup, but the measurements
cannot uniquely identify which device drove SCL, SDA or EN.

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

In `retain` the last early read ended at 2.112815 s. There was no DSI
diagnostic traffic for 5.007137 s. The next `7A` attempt failed with
`INT_ST0=0x40`. The first valid read at 7.132256 s returned `3E`.
There was no continuous readback during the gap. This leaves the lifetime
of `C1` and the precise cause of its loss open. Even the check at the
end of the gap could have disturbed the bridge.

The diagram covers the first 10 s from the first local I²C START of
each capture. The left edge of each label marks the data ACK of a
write to `2A` or `56`, rounded to the nearest 50 ms. Label width
only makes the byte readable. Two adjacent `01` labels show separate
writes in `prepare` and `setup`. The latter also writes `56=92`.
The [burst table](stage-b/bursts.csv) preserves the individual times.

![Local writes to 2A and 56 in the control, clear, switch and retain trials](stage-b/routes.svg)

<details>
<summary>Show editable WaveDrom source</summary>

```wavedrom
{"signal": [
    ["control",
      {"name": "2A", "wave": "4....z....................................5....3....z..........4....z.......................................................................................................5....3....z...........4....z....", "period": 0.5, "data": "49 01 01 49 01 01 49"},
      {"name": "56", "wave": "z.7....z.......................................3....z.............7....z.........................................................................................................3....z.............7....z..", "period": 0.5, "data": "93 92 93 92 93"}
    ],
    {},
    ["clear",
      {"name": "2A", "wave": "4....z....................................5....3....z..........4....z.......................................................................................................5....3....z..........4....z.....", "period": 0.5, "data": "49 01 01 49 01 01 49"},
      {"name": "56", "wave": "z.7....z.......................................3....z.............7....z.........................................................................................................3....z.............7....z..", "period": 0.5, "data": "93 92 93 92 93"}
    ],
    {},
    ["switch",
      {"name": "2A", "wave": "4....z....................................5....3....z..........4....z.......................................................................................................5....3....z...........4....z....", "period": 0.5, "data": "49 01 01 49 01 01 49"},
      {"name": "56", "wave": "z.7....z.......................................3....z.............7....z.........................................................................................................3....z.............7....z..", "period": 0.5, "data": "93 92 93 92 93"}
    ],
    {},
    ["retain",
      {"name": "2A", "wave": "4....z....................................5....3....z..........4....z.........................................................................5....3....z...................................................", "period": 0.5, "data": "49 01 01 49 01 01"},
      {"name": "56", "wave": "z.7....z.......................................3....z.............7....z...........................................................................3....z...................................................", "period": 0.5, "data": "93 92 93 92"}
    ]
  ],
  "config": {"skin": "narrower"},
  "head": {"text": "Local I²C data ACKs     ·     Seconds from first local START     ·     100 ms per division", "tick": "0 0.1", "every": 10},
  "foot": {"text": "Bars   49       ·       Internal   93       ·       Prepare   01       ·       Setup   01 and 92       ·       Left edge marks the ACK"}
}
```

</details>

The first three plotted records contain identical sequences of 70 local
writes. `retain` matches the first 66, with the second `prepare` earlier
when the second read group moved earlier. In `retain` the local master
requested `2A=49` again 1,085.482 ms after the first `2A=01` ACK in
`prepare` and 824.478 ms after the second in `setup`. Neither interval
starts at the ESP write. EN had no probe in these trials. An explicit
ESP request to return to `3E` was unnecessary for the observed return.
There is no evidence here of a persistent DSI override.

## Bridge EN during a passive stop and a read probe

The [ICN6211 v0.4 pin table, pp. 8–10](https://forum.cool-pi.com/assets/uploads/files/1674954399437-icn6211_mipi_rgb_specification_v04.pdf#page=10)
specifies reset when EN on chip pin 11 is low. The CH4 connection
measured approximately 1 kΩ to pin 12, 0 Ω to pin 11 and 5 kΩ to pin 10.
A short during hookup was corrected before the trials. The clock face
worked and EN was about 3.3 V at idle. CH3 stayed on the released button
line. These runs used the restored read-only image, with no button action.

For the two four-second trials, each I²C label begins at the first
START of a burst. B, I, P and S stand for `bars`, `internal`, `prepare`
and `setup`. Burst starts and EN edges use the nearest 25 ms. The
annotations give the measured low widths before rounding.

![One EN pulse at recovery in the passive run and an extra pulse with a read group](stage-b/enable.svg)

<details>
<summary>Show editable WaveDrom source</summary>

```wavedrom
{"signal": [
    ["en-4s",
      {"name": "I²C", "wave": "4...7...z......................................................................................................................................................5...z......3...z.........", "period": 0.5, "data": "B I P S"},
      {"name": "EN", "wave": "1...................................................................................................................................................................0...1...............", "period": 0.5, "node": "..........................................................................................................................................A........................B"}
    ],
    {},
    ["en-read",
      {"name": "I²C", "wave": "4...7...z..........................................................5...z......3...z............................4...7...z.......................................5...z......3...z.........", "period": 0.5, "data": "B I P S B I P S"},
      {"name": "EN", "wave": "1.......................................................................0...1.......................................................................................0...1...............", "period": 0.5, "node": "..............................................C........................D..................................................................E........................F"}
    ]
  ],
  "edge": ["A->B 100.826 ms low", "C->D 100.862 ms low", "E->F 100.858 ms low"],
  "config": {"skin": "narrower"},
  "head": {"text": "EN during a 4 s stop     ·     Seconds from first local START     ·     50 ms per division", "tick": "0 0.05", "every": 10},
  "foot": {"text": "B   bars (2A=49)        I   internal (56=93)        P   prepare (2A=01)        S   setup (24 writes)"}
}
```

</details>

| Scope file | ESP run | Time from final VSYNC to restart request | EN low intervals from first local START | Visual check |
|---|---:|---:|---|---|
| `en-6s` | 1 | 6.000735 s | 6.092574–6.193412 s | Screen not observed |
| `en-4s` | 2 | 4.004066 s | 4.092638–4.193464 s | Unlit bars, normal clock on return |
| No paired file | 3 | 4.010034 s | Acquisition missed | Excluded from pulse counts |
| `en-read` | 4 | 4.003338 s | 1.789314–1.890176 s and 4.092654–4.193512 s | Bars blinked, video returned |

**The two passive files contain the same 33 writes as `hs-3s`.**
The earlier `bars → internal` takes place with EN high. Both passive
files show only one low interval in the subsequent recovery sequence.

**The read trial contains the 33 writes twice.** The extra cycle begins
while frames are still stopped. The local `2A=01` ACK in the first
`prepare` precedes the next `2A=49` ACK by 1.085996 s. This interval
does not measure optical blanking. The two `prepare` bursts start
2.303338 s apart. The ESP measured 2.303303 s from its first read
attempt to its restart request. The close spacing supports an effect
of probing. Separate instrument clocks prevent attribution to a specific
packet or a precise offset from the last transmitted pixel.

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

The two windows show opposite ends of the same 100.826 ms pulse in
`en-4s`. The bottom window magnifies time by 10×. CH3 is the button,
CH4 is EN. The extended lows on SCL and SDA follow EN. Their
returns are only one sample apart. A 2 µs sample interval limits any
inference about their order.

![The EN pulse starts before the extended SCL and SDA lows while the button stays high](stage-b/en-edges.svg)

<details>
<summary>Show editable WaveDrom source</summary>

```wavedrom
{"signal": [
    ["Fall",
      {"name": "EN", "wave": "1......0............................................................................................"},
      {"name": "SCL", "wave": "1.....................................................................................0............."},
      {"name": "SDA", "wave": "1..........................................................................................0........"},
      {"name": "Button", "wave": "1..................................................................................................."}
    ],
    {},
    ["Rise",
      {"name": "EN", "wave": "0........................................................1.........................................."},
      {"name": "SCL", "wave": "0............................1......................................................................"},
      {"name": "SDA", "wave": "0...........................1......................................................................."},
      {"name": "Button", "wave": "1..................................................................................................."}
    ]
  ],
  "config": {"skin": "narrower"},
  "head": {"text": "35H   /   en-4s     ·     Falling edges from 4092.500 ms     ·     20 µs per division"},
  "foot": {"text": "Rising edges from 4193.350 ms     ·     2 µs per division     ·     10× zoom"}
}
```

</details>

| Signal | Falling edge in ms | Rising edge in ms |
|---|---:|---:|
| EN | 4,092.638 | 4,193.464 |
| SCL | 4,094.204 | 4,193.408 |
| SDA | 4,094.308 | 4,193.406 |

Times use the original 2 µs samples from the first local START.
The upper plot shows every tenth sample. The lower plot shows each
sample. All four signals use the same 1 V falling and 2 V rising
thresholds as the pulse table. These digital traces omit the analog
slope. VDD1 was unmeasured.
See [how to regenerate the diagrams](stage-b/README.md#wavedrom).

### Repeating the read-only comparison

Use the [stage A build and console](ICN6211_REINITIALIZATION.md) with
passive boot. Disable automatic snapshots, autosleep and touch wake.
Verify stable video and GT911 first. Start each trial from the moving
clock. Arm a single acquisition with enough pretrigger history and
save the full memory after each stop. Keep the button released.
Run the following passive pair separately, saving between commands.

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

In run 4 the [six attempts](stage-b/en-reads.csv) occupied
1.700035–1.712548 s on the ESP clock. The first `09` attempt failed
after 12,009 µs with `INT_ST0=0x40`. The subsequent values were
`14=43 2A=49 56=93 09=10 56=93`. Run 3 gave the same sequence of
results. Each group had one error and zero no-reply results. The
[host counters](stage-b/en-runs.csv) show about 60 Hz VSYNC and DMA
after all four runs. GT911 polling progressed without host I²C errors.
No touch was required to restart video.

### Acquisition limits

The DHO924S Memory BIN files were decoded from analog samples.
CH1 was SCL and CH2 SDA on the earlier bus captures. The **three EN
files have CH1 SDA and CH2 SCL**, verified by decoding both orders.
All three stored 20 s at 500 kSa/s per channel despite a requested
shorter time base on the repeats. The files do not establish that the
intended CH4 trigger was used. A USB-UART interruption after run 1
required reopening the port and rechecking baseline after restart.

At this rate a strict check near the end of SCL high was ambiguous.
For the EN files, each decoded frame had START and STOP around 28 SCL
rises. The decoder sampled 27 data and response bits at each relevant
rising sample and one sample earlier. The results agreed at 0.8, 1,
1.5, 1.65, 2 and 2.2 V. Isolated line releases during EN recovery were
checked separately. The matching 2.5 MSa/s `hs-3s` capture supports
the decode. These checks do not certify electrical setup and hold times.
EN width uses a falling crossing below 1 V and recovery to at least 2 V.
See the [data dictionary](stage-b/README.md) for all time origins.

## Implications for Linux and the next measurement

| Hypothesis | Supporting evidence | Remaining limitation | Status |
|---|---|---|---|
| Local I²C explicitly requests the bridge's color bars | Repeated `14=43 2A=49` with ACK during passive stops | No simultaneous RGB pixel trace | Confirmed |
| BIST in ICN6211 produces the observed picture | Mode 4 readback, visual bars, temporary clearance and return | No synchronized optical marker | Strong evidence |
| A diagnostic read is required to start the bars | Some read trials blink | Passive stops reproduce the enable and bars | Rejected |
| Read traffic can provoke reconfiguration | Extra EN pulse and setup with one delayed group, timing changes with read schedule | No common marker or packet isolation | Strong evidence |
| N76E003AT20 initiates local setup | Bus continuity and reproducible response to pin 4 release | Master drive direction and reset function unverified | Strong evidence |
| Leaving `7A=C1` keeps BIST off through the next probe | Temporary `41` verified | `3E` and `49` returned without an ESP handback | Rejected |
| 1024×600 is a power-on default | Stage A transient, EN low and no local writes of that geometry | No synchronized reset, power and readback trace or reset map | Inconclusive |
| A free-running watchdog periodically reloads the bridge | Repetitions during stage A polling | The schedule changed with diagnostic traffic and passive traces lack a stable period | Inconclusive |
| LCD standby with live GT911 | Backlight off and touch polling alive | Bars persist, panel rails and current unmeasured | Inconclusive |

For Q6A, keep a passive DPMS-off baseline without bridge polling. Log
backlight, touch, actual frame cessation and restart separately. Do not
adopt a loop that repeatedly clears BIST or treat ULPS as panel standby.
The [Linux bridge disable path](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/bridge/chipone-icn6211.c#L456-L473)
uses available regulators and enable GPIO. Access to these controls
independently of GT911 on this board has not been demonstrated.

The [Waveshare 35H FAQ](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29)
covers compositor output control. A [Raspberry Pi discussion](https://forums.raspberrypi.com/viewtopic.php?t=357266)
mentions MCU configuration on other boards and a similar `43/49` pair.
The [Configurator discussion](https://github.com/tdjastrzebski/ICN6211-Configurator/issues/1)
describes test patterns. None supplies a verified 35H standby contract.
Ask Waveshare for the SKU-specific schematic, EN and supply routing,
loss-of-video policy and supported standby command with touch active.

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
| Switch | `a167356b53a11aeff0af46dd2025c5bbe6281a16d859f6a91325b36d0033bc4b` |
| Retain | `f0d3d92d24ddaf699d05f449a5366f47ee50ac8480b837e2e74bf2beaccfd0cd` |

Only 66 factory application sectors (`0x10000–0x51FFF`) were changed
temporarily. Full 16 MiB verification passed on return to the requested
read-only stage A test image. The earlier unrelated application remains
backed up privately. No Linux driver changes were made in this study.
