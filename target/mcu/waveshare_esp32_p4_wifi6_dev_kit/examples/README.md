# ESP32-P4 display examples

Use the [J3 wiring and build instructions](../README.md#build-an-example)
in the parent project. Each example starts video with [display_start](../main/display.c)
and runs independently. The [six DSI profiles](../README.md#dsi-profiles)
work with either entry point. Use `video_lp` first.

## Static cross

[static_cross.c](static_cross.c) displays a green field with a centered
16-pixel white cross using one RGB888 buffer. It leaves I²C idle.
Check for flicker or bars and read the refresh count over UART every
five seconds. At 60 Hz expect roughly 300 completions. A stable counter
alone cannot verify the picture.

## Motion and touch

[motion_touch.c](motion_touch.c) cycles through three PSRAM frame buffers.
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
