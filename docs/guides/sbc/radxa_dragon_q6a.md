# Waveshare 3.5inch DSI LCD (H) on Radxa Dragon Q6A

Use the **33.15 MHz horizontal LP** entry for SKU 33087. The panel ran on
RadxaOS (Ubuntu 24.04.5 LTS), kernel `7.0.11-7-qcom`, with a Radxa AC005 on
J10. The observation window and remaining cold-start checks are recorded
[below](#hardware-record-2026-12-17) and in
[issue #2](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/2).

## Connection

Power the board off and disconnect power before changing the FPC. Use
J10 (39 contacts, 0.3 mm pitch) through the adapter to the 15-pin Raspberry
Pi DISPLAY connector. The Q6A's own 15-pin connectors are camera ports.
Check contact orientation, numbering and continuity before applying power.
The table gives the required connections from the Q6A V1.21 schematic.
An independent continuity check of the actual AC005 is still outstanding.

| Waveshare pin | Signal | Q6A J10 |
| --- | --- | --- |
| 1, 4, 7, 10, 13 | GND | Common ground, e.g. 6, 9, 12, 15, 28 |
| 2, 3 | D1−, D1+ | 10, 11 (unused by this one-lane profile) |
| 5, 6 | CLK−, CLK+ | 13, 14 |
| 8, 9 | D0−, D0+ | 7, 8 |
| 11, 12 | SCL, SDA | 27, 26 (TP_SCL, TP_SDA, 3.3 V side of U8) |
| 14, 15 | 3.3 V | e.g. 30 and 31, both VCC_3V3_LCD |

GPIO80 switches panel power through U14. Waveshare specifies 180 mA at
3.3 V. Leave J10's 1.8 V and LED± contacts disconnected. The 15-pin link
carries neither INT nor RESET. Goodix polls I²C13 at address `0x5d`.
The vendor overlay also contains a `0x14` variant. The tested board returned
`39 31 31 00` at register `0x8140` on `0x5d` and error `-6` on `0x14`.
Use evtest once the driver owns the controller.

## Install and recover

Keep a working SSH or serial console available. From the repository root,
set `sbc` to the board's SSH destination and copy the complete
[Q6A package](../../../target/sbc/radxa_dragon_q6a/).

```sh
sbc=radxa@radxa-dragon-q6a.local
ssh "$sbc" 'mkdir -p ~/waveshare-35h' &&
  scp -r target/sbc/radxa_dragon_q6a/. "$sbc:waveshare-35h/" &&
  ssh -t "$sbc" 'sudo python3 ~/waveshare-35h/install.py'
```

The installer uses APT for missing tools and matching kernel headers. It
reads `/boot/efi/loader/entries/<entry-token>-<uname -r>.conf` (default token
`RadxaOS`). To keep the cameras from another stock entry, pass its absolute
path with `--entry`. Check the printed source before selecting the trial.
The installer preserves camera overlay order and kernel options, omits
known competing display overlays from the copy, and rejects other declared
DSI/GPIO80 conflicts. It checks vermagic, the OF alias and the merged
device tree, installs the module in the running kernel's `updates/`
directory and refreshes the module index.

The new entry is `waveshare-35h-hlp-<uname -r>.conf`. Choose **Waveshare
35H (33.15 MHz, burst, HFP/HBP LP)** in embloader over UART at the next boot.
The installer leaves `loader.conf` and the source entry intact and never
reboots. To roll back, select the original entry and reconnect its display
with power disconnected. Repeat installation for each new kernel.

For prebuilt files use `--prebuilt DIR` with `DIR/q6a-waveshare-35h-hlp.dtbo`
and `DIR/<uname -r>/panel-ws35h-hlp.ko`. Verify the archive checksums first.
For earlier archives with `panel-waveshare-35h.ko` and
`q6a-waveshare-35h.dtbo`, select one of the legacy options below.

## Check the active profile

```sh
cat /sys/class/drm/card*-DSI-*/{status,modes,enabled,dpms}
sudo journalctl -b -k --no-pager | grep -Ei 'DSI video:|Goodix-TS|ae94000'
cat /sys/bus/i2c/devices/13-005d/input/input*/poll
sudo evtest /dev/input/by-path/platform-a94000.i2c-event
```

While awake expect `connected`, `480x800`, `enabled`, `On`, a log reporting
`burst, HFP/HBP LP, HSE off, EoTp off, 1 lane, RGB888, pclk 33150 kHz`
and a polling interval of 17 ms. Check press, position and release in all
four corners. Install the `evtest` package if needed.

The horizontal totals are 480 + 20 + 10 + 140 = 650 pixels. The vertical
totals are 800 + 4 + 4 + 42 = 850 lines. This gives 60 Hz. Keep the clock
lane continuous. On this MSM host the `VIDEO_NO_HFP` and `VIDEO_NO_HBP`
flags select low-power intervals in the front and back porches. HSA is
unchanged. The module uses burst video without HSE or EoTp and sends no
panel-specific DCS initialization.

## Tap to wake at GDM

This optional service handles a blanked Wayland login screen while the
board is running. It leaves authentication to GDM and does not wake a
suspended board or manage a logged-in desktop. On Q6A the panel regulator
stays enabled and the GT911 remains available while DSI sleeps.

After booting the Waveshare profile, install the service on the board.

```sh
cd ~/waveshare-35h
sudo sh install-touch-wake.sh
systemctl show q6a-35h-touch-wake.service -p ActiveState -p UnitFileState -p StatusText
```

The script installs a standalone Python helper and unit. If the previous
TFT50 service is installed, a drop-in skips it on Waveshare boots only.
Its files and enablement are preserved. The new service checks the GT911
on I²C13 and reads its input events only while waiting at the blanked
greeter. On a tap it rechecks the active session, requests Mutter display
power as the GDM user and checks DPMS, connector and DSI runtime state.

Let the login screen blank naturally. Wait for `Armed` in `StatusText`,
tap once, and repeat the status command. Expect `GT911 tap: DPMS Off ->
On, DSI enabled and active` and a visible login screen. To stop the
service run `sudo systemctl disable --now q6a-35h-touch-wake.service`.
The TFT50 service can start again when booting its original profile.

On 2026-12-17 one physical tap restored the visible login screen on the
running 7.0.11-7 fixture. The unit reported the transition above, zero
restarts and autostart enabled. That deployment reused the GDM functions
from the [TFT50 helper](https://github.com/pOmelchenko/display_btt_pi_tft50/blob/cddc4c79299c8f20ba54a07862932d057f1f7eed/target/sbc/radxa_dragon_q6a/greeter-touch-wake.py).
This package includes those functions directly. The standalone helper
passed simulated input tests and device discovery on the board. Repeat
the physical test after installation and again after reboot to verify
startup and subsequent blank/wake cycles.

## Hardware record, 2026-12-17

The same AC005 previously worked with a BTT Pi TFT50. Two 35H units showed
the picture / color bars / black cycle on Q6A. The failure persisted at
33.15 MHz in burst mode with HSE and EoTp off. Increasing the pixel clock
to 37.95 MHz alone also left the test circle blinking. A 38 MHz attempt
failed at clock enable with `-22` despite passing DRM TEST_ONLY. Exclude
that run from visual comparisons.

After a warm reboot with HFP/HBP LP enabled, the operator saw the login
screen. In a 41.9 s exported slow-motion clip all 1,257 frames retained
the image without the earlier dropouts or colored bars. A small periodic
brightness variation remained in the recording. The export does not
establish a physical backlight frequency or a 41.9 s real-time interval.

On a separate VT, 480 page flips per phase measured 59.998, 59.927 and
59.998 fps at 33.15, 37.95 and 33.15 MHz respectively, with zero measured
gaps. The original timing and framebuffer were restored. Scanout timing
and visible panel stability are separate observations.

The source was adapted from the [original display package](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/tree/434a29036e07325eb012b0263b774350797f4680).
The packaged module rebuilt on Q6A for 7.0.11-7 and the compiled overlay
matched the tested files byte for byte. SHA-256 values follow.

| File | SHA-256 |
| --- | --- |
| 7.0.11-7 base DTB | `647d22e8f8aa5789b65339b7b80412c355a6bfbb6723e2023f6564df55252549` |
| panel-ws35h-hlp.ko | `230baf04563445e58d5580f97e688a4268a5619eeec1be8a2d83d61a3497f992` |
| q6a-waveshare-35h-hlp.dtbo | `66333454ed601c7fd93c3304d8357ff7762c05165f75f9d23ca6c8090381be12` |

Both module variants also built for `6.18.2-3-qcom`. Only 7.0.11-7 has
physical HLP evidence. Isolated installation and repeat installation used
a copy of its DTB with AR0234 on CAM2, AR0234 on CAM3 at 100 kHz and IMX296
on CAM1. Both DSI endpoints resolved to each other on lane 0 after merging.
The package installer has not undergone a fresh full boot and rollback trial.

For the next run record the exact board and panel revisions, cable
orientation, source commit, kernel and boot entry. For a cold start,
shut down Linux and remove power from both board and panel before
powering them back on. For a warm restart, reboot with power connected.
After each start, observe the same static pattern for at least 60 seconds
of wall time. Count blank frames, stripes and brightness
changes separately. Repeat the four-corner input test, record its duration
and failures, and boot the original entry to confirm recovery. Leave #2
open until the repeated trials and recovery are documented.

## Colored bars with DSI off, 2026-12-18

**One tap restored the login screen, but the panel failed the visual
blanking check.** After the GDM Wayland greeter blanked, the operator
saw broad vertical color bars in reflected light. The backlight appeared
off. LED power was not measured. The
[Q6A J10 record](https://github.com/pOmelchenko/radxa_dragon_q6a/blob/d33ce6d052220013ccf4aba8c253f9c6163c0243/docs/reference/validation/j10-wake-2026-12-18.md#visible-stripes-while-blanked)
also describes these stripes. They appeared after video stopped. The
flicker in [issue #2](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/2)
occurred during active video.

The 35H ran on Q6A J10 through AC005 with the 480 × 800 horizontal LP
profile and kernel `7.0.11-7-qcom`. The installed HLP module matched the
[recorded hash](#hardware-record-2026-12-17). The boot type was unknown.
The board's [J10 service](https://github.com/pOmelchenko/radxa_dragon_q6a/tree/9fa45c6934e4516ea8740f3ef4780ab1b547bfa1/tools/target/linux/j10-wake)
was armed and Goodix polling was set to 17 ms. Use only one wake service.

### Host state and recovery

At 10:51:24 and 10:54:59 UTC, DRM reported `Off` and `disabled`. The DSI
host's active time stayed at 312851 ms while suspended time increased
from 2928496 to 3143323 ms. This argues against repeated host wakeups.
A separate check found the 7 nm DSI PHY `suspended`.

At 11:01 UTC a test on a spare virtual console used a solid XRGB8888
buffer in the same HLP mode. A green marker preceded 15 s of black video,
26 s with the CRTC disabled, 5 s of gray video and another 26 s disabled.
Both disabled intervals had no framebuffer or active mode.
The host stayed suspended with active time fixed at 357975 ms and
363035 ms respectively. The test restored the original console buffer
and timing, then returned to GDM. Visual observation was incomplete,
so this run cannot establish what the panel showed during each interval.

On the next GDM blank a single tap changed the bars to black, then
restored the login screen. The J10 service sampled DSI on and GDM active
at +0.20 s with zero restarts. The backlight transition was not timed.
Single-byte current-address reads on I²C13 (`i2ctransfer -y 13 r1@0x2c`
and `r1@0x2d`) found no device at either address before or after the tap.
These reads cannot exclude a private control bus on the module.

### Panel power and a possible source of the bars

The [HLP driver](../../../target/sbc/radxa_dragon_q6a/panel-ws35h-hlp.c)
enables the 3.3 V rail at probe and sends no display-off sequence.
The [overlay](../../../target/sbc/radxa_dragon_q6a/q6a-waveshare-35h-hlp.dts)
connects both GT911 supplies to the same rail. It remained enabled with
three consumers. Switching GPIO80 off would also stop touch. The
[35H FAQ](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29#FAQ)
lists backlight adjustment as unsupported.

On a separate ESP32-P4 rig, the [Stage B capture](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/blob/4df88afaacf2cd98affa82916e772a2b174098e4/docs/research/power-management/ICN6211_STAGE_B.md#the-local-write-that-enables-bist)
showed a local I²C write of `0x49` to ICN6211 register `0x2a` after video
stopped. The [Linux bridge driver](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/bridge/chipone-icn6211.c#L52-L57)
defines bit 3 as the built-in self-test (BIST) generator enable. The same
register controls sync and DE polarity. Avoid blind writes. BIST could
explain the Q6A bars. The Q6A tests did not establish the register
value, the trigger or which device selected the pattern.

For the next check, let GDM blank the screen several times without
polling the bridge. Inspect the panel in reflected light throughout each
blank, including the first. Record the pattern, backlight and host state
separately. Verify that one tap restores a stable image each time.

## Earlier modes and bridge diagnostics

The original 33.6 MHz trials share a separate module and overlay. Select
`--sync-event` for **(auto)**, `--sync-pulse` for **(sync-pulse)** or
`--burst` for **(burst)**. The latter two include HSE. All three flickered.
The sync-pulse failure also appeared on a text console. The pixel and byte
clocks were 33.6 and 100.8 MHz. A 15 s sample had zero underruns and frame
timeouts. Two 8 s encoder CRC samples on CRTC 0 each had 478 frames with
constant CRC per text pattern (`0x6dae8bb1`, `0x98f98508`). HDMI also
worked at 3840 × 2160 at 30 Hz during DSI flicker.

The [optional probe](../../../target/sbc/radxa_dragon_q6a/bridge-probe/)
targets only the legacy `waveshare,35h-dsi` driver. The board markings
include Chipone ICN6211 and Nuvoton N76E003AT20. The bridge did not answer
on I²C13 at `0x2c` or `0x2d`. For a legacy trial run
`sudo sh ~/waveshare-35h/bridge-probe/probe.sh --wait-active` and wake the
screen at the prompt. It builds and unloads a temporary module. The first
read on a sleeping host failed with `-22`. Later active LP and HS diagnostic
reads returned zero bytes for register `0x00` and logged an invalid response.
No bridge ID was confirmed. Errors from those reads alone cannot explain
the original flicker.

## References

- [Earlier wiring, measurements, vendor provenance and kernel links](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/blob/434a29036e07325eb012b0263b774350797f4680/docs/guides/sbc/radxa_dragon_q6a.md)
- [Radxa AC005](https://radxa.com/products/accessories/fpc-cable-ac005/) and [Q6A V1.21 schematic, sheets 6 and 31](https://github.com/pOmelchenko/radxa_dragon_q6a/blob/025dce5f15c1bcffed1d3b4cfa24ce6f895c3146/docs/vendor/radxa-q6a-schematic-v1.21.pdf)
- [Waveshare 35H](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29) and [vendor overlay](https://files.waveshare.com/wiki/common/Waveshare_35DSI.dtbo), SHA-256 `ae09deaccceb80ced72519977fedc6d7becbd548a3043538c147ad40633b4611`
- [Radxa MSM DSI host](https://github.com/radxa/kernel/blob/a50eb5b71984bd82b49cd5d31b1e2eb5505c6512/drivers/gpu/drm/msm/dsi/dsi_host.c) and [Goodix driver](https://github.com/radxa/kernel/blob/a50eb5b71984bd82b49cd5d31b1e2eb5505c6512/drivers/input/touchscreen/goodix.c)
- Radxa kernel releases [6.18.2-3](https://github.com/radxa-pkg/linux-qcom/releases/tag/6.18.2-3) and [7.0.11-7](https://github.com/radxa-pkg/linux-qcom/releases/tag/7.0.11-7)
