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
Use the [J10 to J1 pin table](../../reference/hardware.md#host-connection).
The AC005 wiring still needs an independent continuity check.

GPIO80 switches panel power through U14. Waveshare specifies 180 mA at
3.3 V. Leave J10's 1.8 V and LED± contacts disconnected. The 15-pin link
carries neither INT nor RESET. Goodix polls I²C13 at address `0x5d`.
The vendor overlay also contains a `0x14` variant. The tested board returned
`39 31 31 00` at register `0x8140` on `0x5d` and error `-6` on `0x14`.
Use evtest once the driver owns the controller.

## Install and recover

Keep a working SSH or serial console available. From the repository root,
set `sbc` to the board's SSH destination and copy the complete
[Q6A package](../../../target/sbc/radxa_dragon_q6a/README.md).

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

Use [the 33.15 MHz timing](../../reference/timings.md#host-settings).
On MSM, `VIDEO_NO_HFP` and `VIDEO_NO_HBP` select horizontal LP.
Keep HSA unchanged and the clock continuous. The module sends no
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
tap once, and repeat the status command. Expect
`GT911 tap: DPMS Off -> On, DSI enabled and active` and a visible login
screen. To stop the service run `sudo systemctl disable --now q6a-35h-touch-wake.service`.
The TFT50 service can start again when booting its original profile.

**Run only one wake service.** The physical test on 7.0.11-7 used
functions from the [TFT50 helper](https://github.com/pOmelchenko/display_btt_pi_tft50/blob/cddc4c79299c8f20ba54a07862932d057f1f7eed/target/sbc/radxa_dragon_q6a/greeter-touch-wake.py).
The standalone helper passed simulated input and on-board discovery.
Repeat the tap test after installing it and again after reboot.

## Hardware record, 2026-12-17

| Check | Result and limit |
| --- | --- |
| HFP/HBP LP, warm reboot | Login screen visible. All 1,257 exported slow-motion frames retained the image with slight brightness variation. The clip's 41.9 s duration cannot establish elapsed wall time or backlight frequency. |
| Separate VT, 480 flips per phase | 59.998 / 59.927 / 59.998 fps at 33.15 / 37.95 / 33.15 MHz, no measured gaps. Scanout counters alone miss visible flicker. |
| Kernel and installer | Both variants built for `6.18.2-3-qcom`. Only `7.0.11-7-qcom` has physical HLP evidence. Repeated installation on a copied DTB preserved three cameras and resolved both DSI endpoints on lane 0. Physical install and rollback remain open. |

The source was adapted from the [original display package](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/tree/434a29036e07325eb012b0263b774350797f4680).
The packaged module rebuilt on Q6A for 7.0.11-7 and the compiled overlay
matched the tested files byte for byte. SHA-256 values follow.

| File | SHA-256 |
| --- | --- |
| 7.0.11-7 base DTB | `647d22e8f8aa5789b65339b7b80412c355a6bfbb6723e2023f6564df55252549` |
| panel-ws35h-hlp.ko | `230baf04563445e58d5580f97e688a4268a5619eeec1be8a2d83d61a3497f992` |
| q6a-waveshare-35h-hlp.dtbo | `66333454ed601c7fd93c3304d8357ff7762c05165f75f9d23ca6c8090381be12` |

For [#2](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/2), record revisions, FPC orientation, source,
kernel and entry. Compare a warm reboot with a full board and panel
power cycle. Observe a fixed pattern for at least 60 s of wall time
each. Count blank frames, stripes and brightness changes separately,
test all four corners and confirm recovery via the original entry.

## Colored bars with DSI off, 2026-12-18

The [J10 validation](https://github.com/pOmelchenko/radxa_dragon_q6a/blob/d33ce6d052220013ccf4aba8c253f9c6163c0243/docs/reference/validation/j10-wake-2026-12-18.md#visible-stripes-while-blanked)
found unlit bars in reflected light after GDM blanked. This differs
from flicker during active scanout. The [J10 service](https://github.com/pOmelchenko/radxa_dragon_q6a/tree/9fa45c6934e4516ea8740f3ef4780ab1b547bfa1/tools/target/linux/j10-wake)
was armed with Goodix polling at 17 ms. Boot type was unknown.

- DRM reported `Off` and `disabled`. DSI active time stayed at 312851 ms
  while suspended time increased by 214827 ms. A separate PHY check
  reported `suspended`. Two 26 s CRTC-off controls also left the host
  suspended, with incomplete optical coverage.
- One tap restored GDM. The service sampled active DSI and GDM at
  +0.20 s. Backlight power and timing were unmeasured. I²C13 saw no
  response at `0x2c` or `0x2d` before or after the tap.
- The [HLP driver](../../../target/sbc/radxa_dragon_q6a/panel-ws35h-hlp.c)
  enables 3.3 V at probe and sends no display-off sequence.
  Both GT911 supplies share that [rail](../../../target/sbc/radxa_dragon_q6a/q6a-waveshare-35h-hlp.dts).
  Switching GPIO80 off would remove touch power too.

The [local BIST write](../../research/power-management/ICN6211_STAGE_B.md#the-local-write-that-enables-bist)
was measured on ESP32-P4. Q6A bridge state remains unverified. For
[#9](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/9), repeat blank and wake without bridge polling.
Inspect the image under side light and record backlight, touch and host
state independently on every cycle.

## Earlier modes and bridge diagnostics

The original 33.6 MHz trials share a separate module and overlay. Select
`--sync-event` for **(auto)**, `--sync-pulse` for **(sync-pulse)** or
`--burst` for **(burst)**. The latter two include HSE. All three flickered.
Increasing the pixel clock alone to 37.95 MHz still left visible flicker.
38 MHz failed clock enable with `-22` despite passing DRM TEST_ONLY.
See [comparison data](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/blob/bb0349dba63676b358e0a61da60664e8ab11cce4/docs/guides/sbc/radxa_dragon_q6a.md#earlier-modes-and-bridge-diagnostics).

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

- [Original Q6A board integration](https://github.com/pOmelchenko/radxa_dragon_q6a/pull/2)
- [Earlier wiring, measurements, vendor provenance and kernel links](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/blob/434a29036e07325eb012b0263b774350797f4680/docs/guides/sbc/radxa_dragon_q6a.md)
- [Radxa AC005](https://radxa.com/products/accessories/fpc-cable-ac005/) and [Q6A V1.21 schematic, sheets 6 and 31](https://github.com/pOmelchenko/radxa_dragon_q6a/blob/025dce5f15c1bcffed1d3b4cfa24ce6f895c3146/docs/vendor/radxa-q6a-schematic-v1.21.pdf)
- [Waveshare 35H](https://www.waveshare.com/wiki/3.5inch_DSI_LCD_%28H%29) and [vendor overlay](https://files.waveshare.com/wiki/common/Waveshare_35DSI.dtbo), SHA-256 `ae09deaccceb80ced72519977fedc6d7becbd548a3043538c147ad40633b4611`
- [Radxa MSM DSI host](https://github.com/radxa/kernel/blob/a50eb5b71984bd82b49cd5d31b1e2eb5505c6512/drivers/gpu/drm/msm/dsi/dsi_host.c) and [Goodix driver](https://github.com/radxa/kernel/blob/a50eb5b71984bd82b49cd5d31b1e2eb5505c6512/drivers/input/touchscreen/goodix.c)
- Radxa kernel releases [6.18.2-3](https://github.com/radxa-pkg/linux-qcom/releases/tag/6.18.2-3) and [7.0.11-7](https://github.com/radxa-pkg/linux-qcom/releases/tag/7.0.11-7)
