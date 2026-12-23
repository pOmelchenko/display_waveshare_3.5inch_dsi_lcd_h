# Stage A · ICN6211 reinitialization on the 35H

[Stage A #11](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/11) reproduced the
[1024 × 600 transient](POWER.md#measured-register-snapshots) without
any bridge configuration writes by the ESP32-P4. Forward and reverse
reads produced the same 100 bytes. The identity of the
writer and the power-on defaults remain unresolved. [Stage B](ICN6211_STAGE_B.md)
measures local I²C traffic and EN independently.

## Reproduce

Follow the [backup and recovery procedure](POWER.md#build-and-recovery),
[bench firmware and serial scenarios](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md#serial-automation) and
[register map](../../reference/icn6211.md). Each byte has its own read
window. Exclude failed, incomplete and inconsistent groups from transitions.
An error or missing reply cannot demonstrate a reset. The
[full trial tables](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/blob/bb0349dba63676b358e0a61da60664e8ab11cce4/docs/research/power-management/ICN6211_REINITIALIZATION.md#bench-record-2026-12-18)
include the individual delays, attempts and host timestamps.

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
A1 and A2 used [71f1f71](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/commit/71f1f71bed64e1e5622b1947464bd0242f1bde2d),
SHA-256 `e0660a74acbeb9e984998866075880562aebdf9955f964a91274d282d6d8bb16`.

### A1. Startup

Each boot yielded one group before the first frame. The operator removed
USB and all power for `--scenario cold`. `--scenario warm` reset the P4
only. Both used the same UART window. Delays in ms from host setup were
0, 10, 25, 50, 75, 100, 125, 150, 200, 250, 300, 350, 400, 500, 750,
1000, 2000 and 5000. No scope measured the rail edge or discharge.

| Independent boots | Valid 09 / 20–22 / 86 bytes | Limit |
| --- | --- | --- |
| Cold, 0–1000 ms (16) | `00 / 00 58 24 / 2B` | Same 100 offsets as A5 group 36 when including the ID retry |
| Cold, 2000 and 5000 ms | `10 / E0 20 31 / 28` | Working geometry at first probe. BIST on with `56=92` at 5000 ms |
| Warm (18) | `10 / E0 20 31 / 28` | The receiver could retain prior state |

At zero cold delay the first ID attempt started 160 µs after PHY setup
(90094 µs on the ESP timer). Geometry came back at 102576–102659 µs,
lanes at 104489–104515 µs and the ID guard at 104946–104972 µs.
All 18 cold and 17 warm groups had a first-byte error despite a valid
`C1` retry. They remain `READ_ERROR`. The first probe can affect the
receiver. These separate boots cannot time a spontaneous transition.

### A2. No video since host boot

`--scenario no_video` performed an ID check, 5 s of combined polling
at 20 ms, then a full group before starting video. Each warm run had
DMA=VSYNC=0 and PLL lock. CLK/D0 Stop was 1/1 in LP-11 and 0/1 with HS
requested. Each yielded 230 groups, seven invalid, 20 missed slots,
10 errors and 22 unanswered attempts. Both saw six BIST changes, five
accepted 1024 × 600 groups, four returns and 11 PLL changes.

Both ended at `C1 62 11 FF`, `09/14/2A/56/7A/86=10/43/49/93/3E/28`.
GT911 had at least 521 polls per trial without I²C errors. Recovery
of the register map required neither a previous frame in that boot nor
continuous HS during observation. The bridge was being polled.

### A3. Loss of video

`--scenario loss` used one reset per mode and six 500 ms passive trials
per reset (red, green, blue, white, black, cross). LP-11, retained HS,
black video, ULPS and PHY shutdown each recovered 6/6. ULPS needed
six local PHY resets. In a separate red → LP-11 trial, the operator
saw unlit bars before any diagnostic read since boot.

LP-11 and stopped HS also ran one delayed group, 20 ms polling and
1 ms polling separately. All 36 trials restored host progress without
underruns. GT911 polling continued. The intervals below bracket changes
at 1 ms polling with combined reads and guards, relative to final VSYNC.
Each spans the last old byte's start through the first new byte's end.

| Observed change | LP-11, 1 ms target (ms) | HS retained, 1 ms target (ms) |
|---|---:|---:|
| 14 83 → 43 | 121.031–122.058 | 124.032–125.058 |
| 2A 01 → 49 | 122.060–123.087 | 125.060–126.086 |
| 56 92 → 93 | 223.088–224.114 | 227.089–228.114 |
| 14 43 → 04 | 325.031–326.058 | 328.032–329.058 |
| 2A 49 → 01 | 328.059–329.086 | 331.060–332.086 |

The single groups at 125 ms had first-byte errors. Another 500 ms trial
with 10 ms polling had no accepted change. The 1 s trial first saw BIST
near 658 ms. No fixed 125 ms threshold follows from these trials.

`--scenario dwell` scheduled one group 35 ms before the end of each of
18 LP-11 pauses (50 ms to 300 s). All 18 recovered. From 750 ms onward
the valid `14/2A/56` bytes read `43/49/93`. During 10–15 s of the long
quiet interval the operator saw steady bars. With 100 ms polling they
flickered. Prior video and reset histories differed.

### A4. Recurrence with no DPI

`--scenario periodicity` used separate warm starts, cross → LP-11,
forward combined reads and guards. Invalid counts refer to groups.
Errors and missing replies count attempts. BIST edges include both
directions. Returns count accepted 1024 → 480 observations.

| Window | Target ms | Groups | Invalid | Missed | Error / no reply | BIST edges | 1024 groups / returns | Median on-to-on ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 s | 2 | 387 | 2 | 114 | 2 / 2 | 2 | 0 / 0 | — |
| 5 s | 17 | 271 | 6 | 25 | 11 / 23 | 8 | 5 / 3 | 1297.951 |
| 30 s | 43 | 655 | 23 | 43 | 51 / 129 | 44 | 22 / 22 | 1333.000 |
| 60 s | 73 | 777 | 52 | 45 | 112 / 255 | 91 | 1 / 1 | 1314.000 |
| 300 s | 100 | 3000 | 231 | 0 | 461 / 0 | 461 | 0 / 0 | 1300.000 |

- At 17 ms, two consistent transient groups at 1105.003 and 1122.002 ms
  preceded the working map at 1139.003 ms. At 2440.953 ms normal geometry
  appeared with four lanes despite matching guards. A mixed `E0 58 24`
  in the 60 s trial also fails classification.
- At 43 and 73 ms the median recurrence equalled 31 and 18 polling
  intervals. Periodic sampling can miss brief states. The observations
  cannot establish a free-running watchdog.
- Over 300 s there were 231 rising edges. 230 partial groups returned
  errors at `09` and `14` followed by `01 90 00 58 24 2B 00 2B`.
  **Zero complete transient groups** qualified. All 461 error rows had
  host mask evidence. GT911 recorded 22,705 polls without I²C errors.
  Video resumed at 60 Hz.

### A5. Recovery order

`--scenario recovery` compared separate forward and reverse runs.
Each profile used its own 2.5 s interruption and repeated both endpoints.
Geometry, BIST, reset and full periods targeted 1, 1, 3 and 10 ms.
Full groups normally spanned 3 ms, sometimes over 100 ms on a reply gap.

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

The short passes had independent time origins. Group starts in ms
illustrate the observed order during forward polling.

```text
geometry    1177.003      1204.287      1206.003      1211.002
             1024×600/4 -> 480×800/4  -> 480×800/1  -> 480×800/1
09               00            00            00            10

reset         582.004       612.003       615.003       618.004
10/11         00/a8    ->   00/a8    ->   40/a8    ->   40/88
56/86         90/2b    ->   90/28    ->   92/28    ->   92/28
09               00            00            00            10
```

The reverse reset pass also observed lane recovery before SYS_CTRL0
and PLL_CTRL6, then SYS_CTRL1 and finish. One reverse group read
`86=2B` at 1206003–1206029 µs and `86=28` at 1206145–1206172 µs with
`09=00`. A single group can straddle a change. The BIST pass observed
`56` move from `92` to `93`, then `90` after a gap and `92` again.
Only the [local bus measurements](ICN6211_STAGE_B.md#what-the-bus-shows)
establish the order of the captured writes.

## Verification and recovery

UART cancellation recovered from a 30 s run. The `71f1f71` smoke test
had four host recoveries, one local PHY reset, 60 Hz and no underruns
or I²C errors. Both test images fit in 66 sectors at 0x10000. Restoring
those sectors passed full 16 MiB verification and the previous application
reached `app_main`. See the [separate endurance test](POWER.md#exit-and-endurance).
