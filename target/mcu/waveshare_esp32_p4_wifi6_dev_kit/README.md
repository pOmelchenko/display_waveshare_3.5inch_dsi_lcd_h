# Waveshare 3.5inch DSI LCD (H) on ESP32-P4

Use `video_lp` on this fixture. The operator reported a steady picture
with LP enabled for both the horizontal and vertical video periods.
The horizontal-only profile at the same clock still flickered.

This standalone ESP-IDF project targets the ESP32-P4-WIFI6-DEV-KIT Rev1.2
with ESP32-P4 v3.1, PSRAM and 16 MiB DIO flash. Connect the
[35H](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29) to J3 with
the 15-to-15-pin DSI cable for Raspberry Pi 4 while power is disconnected.
Use the separate UART connector for logs at 115200 baud.

[Issue #4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4)
tracks visible flicker on this board. The default static green field with a
16-pixel white cross makes interruptions easy to spot. Every profile uses 480 × 800
RGB888, VC0, one data lane (D0), continuous HS clock, no frame ACK and
internal LDO3 at 2.5 V for the MIPI PHY. The test sends no panel DCS
commands and leaves the backlight alone. The static build does not use I²C.

## Power experiment

The separate [ICN6211 and touch wake record](POWER.md) covers
[issue #9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9).
Use `-DWS35H_EXPERIMENT=ON` in a fresh v6.1.1 build directory for UART
control and read-only bridge diagnostics. On the tested 35H the bars
remained visible in ULPS. All 100 host recoveries required a PHY reset.
The ordinary static and interactive builds keep their original behavior.

## Read-only reinitialization study

[Stage A, issue #11](ICN6211_REINITIALIZATION.md) adds passive boot,
no-video startup, timed register profiles and UART acquisition. The
experiment now boots without automatic reads. The power record above
describes the earlier firmware. Use the stage A procedure to select
startup reads, capture a trace, compare sessions and recover the original
application. The powered receiver resumed its 480×800 settings in LP-11
without restarting video. The identity of the writer remains open.

## Stage B oscilloscope measurements

[Local I²C, BIST and bridge EN](ICN6211_STAGE_B.md) documents the
on-board requests for color bars, the effect of diagnostic reads and
a temporary BIST override. The [measurement tables](stage-b/README.md)
separate scope events from ESP timestamps. The write trials used
temporary bench applications. This target keeps the read-only interface.

## Build without a board

Activate ESP-IDF v5.5.4 or v6.1.1 and run the following in this directory.

```sh
idf.py -B build-video-lp -DWS35H_PROFILE=video_lp build
idf.py -B build-baseline -DWS35H_PROFILE=baseline build
idf.py -B build-motion -DWS35H_PROFILE=video_lp -DWS35H_INTERACTIVE=ON build
```

A fresh build defaults to `video_lp`. CMake caches the selection per
build directory. Use a distinct directory per profile to keep the images
side by side. The two SDK versions use different clock, burst mode and
frame callback APIs. Keep the SDK fixed during each comparison.

## Motion and touch

The optional interactive build cycles through three PSRAM frame buffers.
A white dot moves around a 60-position dial. The bar and number below
show the frame index modulo 60. The center reports rounded submissions
per second after the first 300 DMA completions. UART logs give the exact
elapsed microseconds, DMA completions, VSYNC count and submitted buffers.
On ESP-IDF v5.5.4 the separate VSYNC counter is unavailable and prints
zero. The v6.1.1 build uses the bridge VSYNC callback on P4 v3.1.
To check the panel optically, film the index at 240 fps and look for
roughly four camera frames per step, allowing for rolling shutter and
capture timing. Count source frames before slow-motion retiming.

The [35H](https://www.waveshare.com/3.5inch-dsi-lcd-h.htm) supports up to
five contacts. The test polls the GT911 at 400 kHz on GPIO7 SDA and GPIO8
SCL, trying the addresses 0x5d and 0x14. It checks the product ID before
acknowledging reports at 0x814e. It leaves the controller configuration
unchanged. If detection fails, the corner targets turn amber and animation
continues. The 15-pin cable has no separate touch interrupt or reset.

1. Tap the four corner targets. Each lights up after a hit in its 96 × 96
   region. Look for `corners=f` in the log.
2. Drag a finger across the surface. The two bottom numbers show the first
   contact's X and Y. The 481 × 801 coordinate range includes 480 and 800,
   which map to the last pixel. The `edges` counter tracks these samples.
3. Add fingers one at a time. Rings follow contact IDs. The five top dots
   show current contacts in white and the previous peak in mint. After
   release, check `contacts=0`, equal down/up totals and `peak`. The
   `io` and `invalid` counters separate bus failures from malformed samples.

## What changes between steps

| Profile | LP in HFP and HBP | Video mode | HS TX EoTp | Pixel clock | Nominal D0 rate |
| --- | --- | --- | --- | --- | --- |
| `baseline` | Off | Non-burst sync events | On | 33.60 MHz | 806.4 Mbit/s |
| `horizontal_lp` | Allowed | Non-burst sync events | On | 33.60 MHz | 806.4 Mbit/s |
| `burst` | Allowed | Burst with sync pulses | On | 33.60 MHz | 806.4 Mbit/s |
| `no_eotp` | Allowed | Burst with sync pulses | Off | 33.60 MHz | 806.4 Mbit/s |
| `candidate` | Allowed | Burst with sync pulses | Off | 33.15 MHz | 795.6 Mbit/s |
| `video_lp` | Allowed | Burst with sync pulses | Off | 33.15 MHz | 795.6 Mbit/s |

Only `video_lp` also permits low-power transitions in VSA, VBP, VFP and
VACT. The name `candidate` is retained to identify the horizontal-only
33.15 MHz comparison in the original UART records.

Porches are listed as front porch / sync width / back porch.
At 33.60 MHz, H = 48/32/80 and V = 3/10/62 give 640 × 875 total.
At 33.15 MHz, H = 20/10/140 and V = 4/4/42 give 650 × 850 total.
Both target 60 Hz. DPI and the D-PHY share an APLL reference with 24
bits per pixel on D0.

[ESP-IDF DPI setup](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_lcd/dsi/esp_lcd_panel_dpi.c#L280-L296)
sets several low-power controls together. The test starts with
`disable_lp = 1`, then uses the
[host controls](https://github.com/espressif/esp-idf/blob/v5.5.4/components/hal/esp32p4/include/hal/mipi_dsi_host_ll.h#L229-L239)
after DPI construction to select horizontal and vertical video LP
separately. Command LP stays disabled.
Check the UART readback after initialization. For `video_lp` expect
`mode=2 LP HFP/HBP=1/1 TX EoTp=0 ACK=0 auto_clk=0` and
`LP VSA/VBP/VFP/VACT=1/1/1/1`.
A set bit permits a transition. Measuring the waveform requires a probe.

## Hardware observations, 2026-12-17

The test ran on a Rev1.2 board with ESP32-P4 v3.1, 32 MiB PSRAM,
ESP-IDF v6.1.1 and the 35H on J3. Only the application was replaced
after verifying a private backup. The original bootloader and partition
table remained in place. Each run started with a board reset.

| Test | UART sample | Operator observation |
| --- | --- | --- |
| `candidate` | 130 s, APLL 33,150,024 Hz, 299 then 300 completions per 5 s | The cross flickered. |
| `video_lp` | 125 s, same APLL and counts, vertical LP read back as 1/1/1/1 | Steady cross without blackouts or bars. |
| `video_lp` after RESET | 55 s, same mode and counts | UART only. |
| Interactive `video_lp` | GT911 at 0x5d, all four corner regions reached | Smooth animation, finger tracking and five simultaneous rings. |

The first single-contact test discarded 11 samples near the edge. The
multi-contact version accepts the inclusive endpoints. In its first
119,999,924 µs it recorded 7,200 bridge VSYNCs, 7,200 DMA completions and
7,200 buffer submissions. No underruns appeared in the UART log.
The controller reported a peak of five contacts,
52 press/release pairs and 11 endpoint samples with zero I²C or report
errors. The interactive image SHA-256 was
`b05f164d197fabf172a793a0c5cd803ab181c550c1e060a32ff488a23c4ac195`.

These are host-side rates and separate visual observations. The tests did
not isolate which vertical LP bit matters, measure optical refresh or
cover a cold power cycle. The four 33.6 MHz profiles were build-tested
only in this session.

After testing, the original application bytes were restored over
0x10000–0x4bfff. The device digest matched the private backup over
0x00000–0x10ffff, including the bootloader, partition table, settings
and entire factory slot. UART confirmed the original application and
network service startup. No phone or sensor was attached for this check.

## Reuse in a USB or Ethernet gateway

- Start with the `video_lp` settings in [profile.h](main/profile.h) and
  the order of operations in [display_test.c](main/display_test.c).
  Keep the DPI and D-PHY clocks on the same APLL. Check its availability
  before configuring other peripherals. The test owns LDO3, the APLL and
  DSI host 0 for its lifetime. Verify the low-level APIs against the
  application's ESP-IDF version. The board test used v6.1.1 and the
  pre-existing gateway image reported v6.0.2.
- Enable PSRAM first. One RGB888 buffer consumes 1,152,000 bytes. The
  motion test uses 3,456,000 bytes for three buffers. Active pixels alone
  require 69,120,000 bytes/s of display reads at 60 Hz. Budget additional
  traffic for rendering, cache writeback, Ethernet and USB DMA.
- Reuse the board's I²C bus if one exists. Poll in a task and keep the
  frame callback short. The example uses its own task notification and
  [touch_report.c](main/touch_report.c) decodes contact IDs independently
  of the I²C driver. Keep display work off the packet forwarding path.
- Compare forwarding with the display disabled and enabled under the
  same sustained sensor traffic. Record packet loss, queue high-water
  marks, frame timings, underruns, touch responsiveness and free memory.
  This fixture had only the display attached. Concurrent gateway operation
  remains untested.

## Bench comparison and recovery

1. Before replacing an application, save and verify the current image,
   partition layout and settings privately. Confirm the application fits
   the intended partition. Keep a working recovery path through UART.
2. With the same cable, supply and SDK, observe each profile for at least
   120 seconds. Record the board revision, profile, reported APLL, mode
   readback and host counts. Record visible blackouts, colored bands and
   changes in brightness separately. About 300 host frame completions in
   five seconds can coexist with a visibly unstable panel.
3. Repeat the best profile after reset and after removing and restoring
   power. Record each observation and duration in the issue.
4. To reproduce the earlier display settings select `baseline`. To return
   the board to its previous purpose, restore the saved application over
   the changed range, verify the flash contents and check its startup log.
