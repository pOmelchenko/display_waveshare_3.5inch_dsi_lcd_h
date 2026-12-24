# 35H video timings

All tested hosts send 480 × 800 RGB888 on D0. Porch values below are
front porch / sync width / back porch, in pixels horizontally and lines
vertically. Frame rate is pixel clock divided by both totals.

| Use | Pixel clock | H porches | V porches | Total | Target |
| --- | ---: | --- | --- | --- | ---: |
| Working timing | 33.15 MHz | 20 / 10 / 140 | 4 / 4 / 42 | 650 × 850 | 60 Hz |
| Comparison | 33.60 MHz | 48 / 32 / 80 | 3 / 10 / 62 | 640 × 875 | 60 Hz |

## Host settings

| Host | Working selection | Lane rate |
| --- | --- | --- |
| [Q6A](../../target/sbc/radxa_dragon_q6a/panel-ws35h-hlp.c) | Burst, HFP/HBP LP, HSA unchanged, continuous clock, HSE and TX EoTp off | 795.6 Mbit/s from a 99.45 MHz byte clock |
| [BTT Pi 2](../../target/sbc/btt_pi_2/waveshare-35h.dts) | Rockchip `simple-panel-dsi` on DSI1, flags `0x803` | Host reported 912 Mbit/s |
| [ESP32-P4](../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/main/profile.h) | `video_lp`, burst with sync pulses, continuous clock, frame ACK and TX EoTp off | 795.6 Mbit/s nominal |

The Q6A MSM flags `VIDEO_NO_HFP` and `VIDEO_NO_HBP` map to horizontal
power-stop controls. The 33.15 MHz horizontal-only trial on ESP32-P4
still flickered. The steady P4 profile also permits LP in VSA, VBP, VFP
and VACT. These bits allow low-power intervals while streaming. To verify
ULPS, check the powered PHY separately on both lanes.

## ESP32-P4 comparison profiles

| Profile | LP in HFP and HBP | Video mode | HS TX EoTp | Pixel clock | Nominal D0 rate |
| --- | --- | --- | --- | --- | --- |
| `baseline` | Off | Non-burst sync events | On | 33.60 MHz | 806.4 Mbit/s |
| `horizontal_lp` | Allowed | Non-burst sync events | On | 33.60 MHz | 806.4 Mbit/s |
| `burst` | Allowed | Burst with sync pulses | On | 33.60 MHz | 806.4 Mbit/s |
| `no_eotp` | Allowed | Burst with sync pulses | Off | 33.60 MHz | 806.4 Mbit/s |
| `candidate` | Allowed | Burst with sync pulses | Off | 33.15 MHz | 795.6 Mbit/s |
| `video_lp` | Allowed | Burst with sync pulses | Off | 33.15 MHz | 795.6 Mbit/s |

Only `video_lp` permits the four vertical LP intervals. All profiles use
VC0 and share the APLL reference between DPI and the D-PHY. See the
[build options and UART checks](../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md#dsi-profiles).
The older Q6A trials use [their own mode flags](../../target/sbc/radxa_dragon_q6a/panel-waveshare-35h.c).
Check visible stability independently of frame counters.
