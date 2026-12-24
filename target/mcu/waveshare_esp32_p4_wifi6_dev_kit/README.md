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

Compare the [six profile settings and porch values](../../../docs/reference/timings.md#esp32-p4-comparison-profiles)
under the same SDK, using a fresh build directory per profile.
[Issue #4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4) tracks visible flicker.
The examples leave the backlight alone and send no panel DCS commands.

```sh
idf.py -B build-baseline -DWS35H_PROFILE=baseline build
```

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

The multi-contact test accepted inclusive endpoints. In 119,999,924 µs
it recorded 7,200 VSYNCs, DMA completions and submissions each, 52
press/release pairs and 11 endpoint samples. No underruns, I²C or report
errors were logged. Interactive image SHA-256
`b05f164d197fabf172a793a0c5cd803ab181c550c1e060a32ff488a23c4ac195`.

These are host-side rates and separate visual observations. The tests did
not isolate which vertical LP bit matters, measure optical refresh or
cover a cold power cycle. The four 33.6 MHz profiles were build-tested
only in this session.

## Resource requirements

- [Display setup](main/display.c) and [profile selection](main/profile.h)
  reserve DSI host 0, LDO3 at 2.5 V and a common APLL for DPI and D-PHY.
- Enable PSRAM first. RGB888 requires 1,152,000 bytes per buffer,
  3,456,000 for the motion test. Budget 69,120,000 bytes/s at 60 Hz
  for active pixel reads alone, plus rendering and cache traffic.
- Reuse the board's [I²C bus](../../../docs/reference/hardware.md) if present.
  Poll GT911 in a task and keep frame callbacks short.
  [Contact decoding](main/touch_report.c) is independent of the bus driver.

## Bench comparison and recovery

Check [backup, partition limits and restoration](../../../docs/research/power-management/POWER.md#build-and-recovery)
before flashing. For a controlled pause or touch wake use the
[separate bench firmware](research/README.md).

Use the same SDK, cable and supply for at least 120 seconds per profile.
Record APLL, UART flags, frame counts, blanking, bands and brightness
separately. Repeat after reset and after a complete power cycle.
Report durations and board revision in [#4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4).
Restore the previous application, verify the flash and check its startup.
