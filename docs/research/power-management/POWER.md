# 35H sleep and touch wake on ESP32-P4

[Issue #9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9) tested whether video could stop while GT911
remained usable. GT911 continued to report contacts. Unlit color bars still appeared.
This is the [original experiment](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/tree/d23b82dfdf70924c05ea11b7cb1dcd383d52cfc0/target/mcu/waveshare_esp32_p4_wifi6_dev_kit).
[Stage A](ICN6211_REINITIALIZATION.md) controls polling and
[Stage B](ICN6211_STAGE_B.md) adds local bus and EN measurements.

## Build and recovery

Select ESP-IDF **v6.1.1**, Rev1.2 kit, P4 v3.1, 16 MiB DIO, PSRAM, J3 and
the 15-pin cable. Attach the 35H with power removed. Use the UART connector
at 115200 baud. Run the build from the [ESP32-P4 project](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/README.md).
Follow the [current build instructions](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md#build).
The historical image used `-DWS35H_DELAY_MS=0` and automatic reads
after PHY setup and before video.

Keep a private recovery directory outside Git with restricted permissions.
Close monitors, identify the port, set PORT and save the absolute path to
the new application in APP. These commands assume this fixture's **verified**
unencrypted, unsigned, single factory layout. Stop on any error or mismatch.

```sh
umask 077
esptool -p "$PORT" flash-id
esptool -p "$PORT" get-security-info
esptool -p "$PORT" -b 460800 --after no-reset read-flash 0 0x1000000 original.bin
shasum -a 256 original.bin > original.sha256
esptool -p "$PORT" --after no-reset verify-flash 0 original.bin
dd if=original.bin of=table.bin bs=4096 skip=8 count=1
python "$IDF_PATH/components/partition_table/gen_esp32part.py" table.bin
esptool image-info "$APP"
```

Confirm the factory slot starts at 0x10000 and spans 1 MiB. Check the
bootloader and image compatibility, device identity and size before
writing. If UART is noisy, read consecutive 1 MiB chunks without booting
the application, concatenate by increasing address and verify the whole.
Save the largest sector-rounded extent across all trial images.

```sh
size=$(wc -c < "$APP")
test "$size" -gt 0 && test "$size" -le 1048576 || exit 1
dd if=original.bin of=restore.bin bs=4096 skip=16 count=$(((size+4095)/4096))
esptool -p "$PORT" -b 460800 write-flash 0x10000 "$APP"
python -m serial.tools.miniterm "$PORT" 115200
```

Reset once with the monitor open for the startup readings. After the run
close the monitor, verify identity again, restore only the modified sectors,
verify the full image before boot and check the previous application starts.

```sh
shasum -a 256 -c original.sha256
esptool -p "$PORT" -b 460800 --after no-reset write-flash 0x10000 restore.bin
esptool -p "$PORT" verify-flash 0 original.bin
```

Do not use a whole-project flash, chip erase, eFuse programming or writes
to the bridge, the panel or persistent touch settings. Keep raw logs private.

## Operating the experiment

See [UART controls](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md#manual-control) and
[boot and capture settings](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/README.md#boot-and-timed-capture).
The original build announced `35H experiment ready`. Use `READY` with
the current image. For a passive control, boot passive and leave automatic
snapshots off. Keep the GT911 supply connected.

### Ownership and sequencing

The CPU runs throughout. GT911 polling continues except during
transitions and synchronous output. A held press prevents idle sleep
and must end before a new wake. Wake timing starts at the first valid
report. The only touch writes beyond addressing acknowledge reports.

1. Skip one DMA rearm at transfer completion. Disable DPI at the
   following VSYNC within 120 ms. Enter command mode and verify D0
   Stop with HS requested. The [build-tree driver changes](../../../target/mcu/waveshare_esp32_p4_wifi6_dev_kit/research/experiment.cmake)
   check both SDK hashes and bound the two startup waits at 200 ms.
2. Clear the HS request. Require both Stop bits, PLL lock, TX direction
   and command idle. Request D0 (bit 2), check active-low status, then
   add CLK (bit 0). Both ULPSACTIVENOT bits must be zero with host and
   PHY powered, reset released and CLK enabled. Polls time out at 20 ms.
   PHY shutdown is a separate control. LDO3 and the module stay powered.
3. No transactions in ULPS. Clear requests, wait 100 µs, assert CLK
   exit then D0 exit 1500 µs later. After another 1500 µs clear both.
   Wait 1100 µs and check lock, Stop and both activeNot bits high.
   On timeout pulse the local PHY digital reset and retest. A persistent
   fault leaves telemetry and touch active until P4 reset.
4. Cycle host PWR_UP, force HS, reset the DPI bridge and restart DMA.
   Require three new completions and VSYNCs within 150 ms, submit the
   interactive frame and check progress again. Host `ok` includes
   reset-assisted recovery. Inspect `resets`, `fail` and errors separately.

The timing and lane order are experimental. The
[P4 TRM v1.0, chapter 44](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf)
specifies idle entry and control/status fields without an exact wake
algorithm. See [v6.1.1 rev3 registers](https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32p4/register/hw_ver3/soc/mipi_dsi_host_struct.h)
and [host LL](https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hal_lcd/esp32p4/include/hal/mipi_dsi_host_ll.h).
The [IDF read helper](https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hal_lcd/mipi_dsi_hal.c)
switches to command mode and has unbounded waits. No safe BTA window
was qualified during video. Use `video stop` then `dump` for a separate
post-recovery sample and record the interruption.

## Bench record, 2026-12-18

Warm resets on the Rev1.2 J3 fixture, P4 v3.1, 32 MiB PSRAM, ESP-IDF
v6.1.1, 35H SKU 33087, video_lp, APLL 33,150,024 Hz, zero added delay.
The tested sources are [49ba463](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/commit/49ba4633b524ae5f6efa029299c87a64b9d8540a).
The 254624-byte application was built before committing (version
`c017867-dirty`), SHA-256
`7f5951566a5c9fdf36daa4037c9391b7d22942e40e29d3d70f1e18a777fc805c`.
GT911 identified at 0x5d (481×801). Address-only probes of 0x2c, 0x2d
and 0x45 returned ESP_ERR_NOT_FOUND. A private bus remains possible.

### Visual and host observations

The operator used reflected light. No LED power or module current was
measured. The finger sweep reported contacts without I²C failures in
all five controls. Only separate new presses establish touch wake.

| Mode | Backlight and screen | Touch and recovery |
| --- | --- | --- |
| baseline | Lit, steady interactive dial, no bars | Rings followed touch |
| black | Lit black, no bars or cross | Contact present, DMA continued, motion resumed |
| video_stop | Dark at first inspection. Bars without visible light on repeat with automatic reads disabled. No retained cross | Press/release observed, DMA and VSYNC resumed |
| lp11 | Initially appeared dark. On repeat, flicker then bars, no retained cross | Contact count changed, both counters resumed |
| ulps | Bars visible without backlight before and after a tap with touch wake disabled | Both activeNot bits zero, host recovered via PHY reset |
| phy_off | Bars without backlight, no cross | Contact present, host recovered after PHY restart |
| touch_wake | ULPS dwell, then lit dial at the correct position with normal colors | Two operator-confirmed wakes without visible shift or flicker |

Individual post-wake flicker checks remain open for black, video_stop,
lp11 and phy_off.

### Measured register snapshots

The [40-byte captures](../../reference/icn6211.md#reference-dumps) include
the configured, transient and BIST maps. The first ID byte needed a
retry. Before ULPS, `14/2A=83/01`. After reset-assisted recovery and
before video restart, both touch wakes showed `43/49`. No reads ran in ULPS.

During repeated LP-11 dumps, `83/01 → 43/49` fell between groups that
started about 110 and 130 ms after the **first stopped snapshot**. At
330 ms `2E/2F` read `40/40` and at 360 ms `14/2A` read `04/01`.
Another burst caught 1024 × 600 with four lanes. The next 480 × 800
observation followed 60 ms later. Groups could mix states. The boot
included 10 read errors and three unanswered attempts, with P4 masks
up to `0xf43/0x2`.

### Exit and endurance

With control 5 and PHY_RSTZ F, both activeNot bits and lock read zero.
PHY status stayed `0x1500` through CLK exit, combined exit and release.
The digital PHY reset recovered lock and Stop. A DPI-only reset left
the dial shifted and purple despite healthy counters. Cycling host
PWR_UP restored position and color.

| Trial | Host result | Limits |
| --- | --- | --- |
| Snapshots on, `touch wake on`, `autosleep 3` | Two wakes, 159488 and 159481 µs. Press/release counts advanced 12/12 → 14/14 | One wake per contact. Hold time unmeasured. |
| `cycle ulps 100` with snapshots, touch wake and autosleep off | **100/100 entries, 0/100 native exits, 100/100 reset-assisted recoveries** | Entry 9970–19986 µs after marker, wake 129652–149652 µs. No per-cycle optical recording. |
| After the batch | 1620 completions and VSYNCs in 26999998 µs (60 Hz) | Operator verified centered motion, color and touch. |

No observed watchdog resets, hangs, new DSI or I²C errors, malformed
reports or underruns in the batch. All 200 boundary samples reported
free/minimum/largest heap sizes 30686667/30654636/29884416 bytes.
This checks for drift over the sample. Restoring 63 sectors at 0x10000
passed full 16 MiB verification before the previous application started.
