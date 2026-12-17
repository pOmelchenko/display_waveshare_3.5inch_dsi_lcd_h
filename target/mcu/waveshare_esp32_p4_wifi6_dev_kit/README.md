# Waveshare 3.5inch DSI LCD (H) on ESP32-P4

This standalone ESP-IDF project targets the ESP32-P4-WIFI6-DEV-KIT Rev1.2
with ESP32-P4 v3.1, PSRAM and 16 MiB DIO flash. Connect the
[35H](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29) to J3 with
the 15-to-15-pin DSI cable for Raspberry Pi 4 while power is disconnected.
Use the separate UART connector for logs at 115200 baud.

[Issue #4](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/4)
tracks visible flicker on this board. A static green field with a 16-pixel
white cross makes interruptions easy to spot. Every profile uses 480 × 800
RGB888, VC0, one data lane (D0), continuous HS clock, no frame ACK and
internal LDO3 at 2.5 V for the MIPI PHY. The test sends no panel DCS
commands and does not configure the GT911 or adjust the backlight.

## Build without a board

Activate ESP-IDF v5.5.4 or v6.1.1 and run the following in this directory.

```sh
idf.py -B build-candidate -DWS35H_PROFILE=candidate build
idf.py -B build-baseline -DWS35H_PROFILE=baseline build
```

A fresh build defaults to `candidate`. CMake caches the selection per
build directory. Use a distinct directory per profile to keep the images
side by side. The two SDK versions use different clock, burst mode and
frame callback APIs. Keep the SDK fixed during each comparison.

## What changes between steps

| Profile | LP in HFP and HBP | Video mode | HS TX EoTp | Pixel clock | Nominal D0 rate |
| --- | --- | --- | --- | --- | --- |
| `baseline` | Off | Non-burst sync events | On | 33.60 MHz | 806.4 Mbit/s |
| `horizontal_lp` | Allowed | Non-burst sync events | On | 33.60 MHz | 806.4 Mbit/s |
| `burst` | Allowed | Burst with sync pulses | On | 33.60 MHz | 806.4 Mbit/s |
| `no_eotp` | Allowed | Burst with sync pulses | Off | 33.60 MHz | 806.4 Mbit/s |
| `candidate` | Allowed | Burst with sync pulses | Off | 33.15 MHz | 795.6 Mbit/s |

Porches are listed as front porch / sync width / back porch.
At 33.60 MHz, H = 48/32/80 and V = 3/10/62 give 640 × 875 total.
At 33.15 MHz, H = 20/10/140 and V = 4/4/42 give 650 × 850 total.
Both target 60 Hz. DPI and the D-PHY share an APLL reference with 24
bits per pixel on D0.

[ESP-IDF DPI setup](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_lcd/dsi/esp_lcd_panel_dpi.c#L280-L296)
sets several low-power controls together. The test starts with
`disable_lp = 1`, then uses the
[host controls](https://github.com/espressif/esp-idf/blob/v5.5.4/components/hal/esp32p4/include/hal/mipi_dsi_host_ll.h#L229-L239)
after DPI construction to permit low-power transitions only in horizontal
porches where time permits. Vertical and command LP stay disabled.
Check the UART readback after initialization. For `candidate` expect
`mode=2 LP HFP/HBP=1/1 TX EoTp=0 ACK=0 auto_clk=0`.
A set bit permits a transition. Measuring the waveform requires a probe.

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
