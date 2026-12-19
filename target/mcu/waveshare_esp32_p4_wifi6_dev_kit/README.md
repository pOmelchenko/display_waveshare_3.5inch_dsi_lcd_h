# Waveshare 3.5inch DSI LCD (H) on ESP32-P4

Start with the [motion and touch example](examples/README.md#motion-and-touch)
to check the picture and GT911 together. Use the [static cross](examples/README.md#static-cross)
to check the video link alone. Both examples use the stock ESP-IDF display driver.

This standalone ESP-IDF project targets the ESP32-P4-WIFI6-DEV-KIT Rev1.2
with ESP32-P4 v3.1, PSRAM and 16 MiB DIO flash. Connect the
[35H](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29) to J3 with
the 15-to-15-pin DSI cable for Raspberry Pi 4 while power is disconnected.
Use the separate UART connector for logs at 115200 baud.

## Build an example

Activate ESP-IDF v5.5.4 or v6.1.1 and run from this directory.
Each command builds an application without flashing the board.

```sh
idf.py -B build-motion -DWS35H_INTERACTIVE=ON -DWS35H_EXPERIMENT=OFF build
idf.py -B build-video-lp -DWS35H_INTERACTIVE=OFF -DWS35H_EXPERIMENT=OFF build
```

A fresh `idf.py build` selects the static cross and `video_lp`. The operator
saw a steady image with this profile on the Rev1.2 fixture. Use a separate
build directory for each application and profile. CMake caches both choices.
See [how to check the examples](examples/README.md) and
[bench recovery](#bench-comparison-and-recovery) before replacing an application.

| Directory | Contents |
| --- | --- |
| [examples/](examples/README.md) | [Static cross](examples/static_cross.c) and [motion with touch](examples/motion_touch.c), each with its own `app_main` |
| [main/](main/) | Shared DSI setup, profile selection, drawing and GT911 support |
| [research/](research/README.md) | Optional v6.1.1 test firmware, UART console, driver adaptations and capture tools for ICN6211, ULPS and touch wake |

The [power investigation](../../../docs/research/power-management/README.md) is ongoing. The examples keep video
running and do not load the research console or issue bridge reads.

## DSI profiles

[Issue #4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4)
tracks visible flicker on this board. Every profile uses 480 × 800 RGB888,
VC0, one data lane (D0), continuous HS clock, no frame ACK and internal
LDO3 at 2.5 V for the MIPI PHY. The examples send no panel DCS commands
and leave the backlight alone. To compare profiles, keep the same SDK
and set `-DWS35H_PROFILE` in a fresh directory, for example

```sh
idf.py -B build-baseline -DWS35H_PROFILE=baseline build
```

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
  the order of operations in [display.c](main/display.c).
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
