# Waveshare 3.5inch DSI LCD (H) on BTT Pi 2

The tested BTT Pi 2 boots the BigTreeTech CB2 device tree for RK3566.
Use the universal DSI socket with I²C2. Disconnect board power before
connecting the panel. Keep access by SSH or serial console for recovery.
The Pad5 I²C1 connection and the BTT TFT50 display use different profiles.
See the [connector reference](../../reference/hardware.md#host-connection)
and [host timings](../../reference/timings.md#host-settings). The Rockchip
host reported 912 Mbit/s with `simple-panel-dsi` flags `0x803`.

## Prepare the console

Copy [the BTT Pi 2 package](../../../target/sbc/btt_pi_2/README.md) to the board. It
contains the overlay source and installer. On the board, from that directory,
install any missing tools, check the merged tree, and select the profile.

```sh
sudo apt-get install python3 device-tree-compiler
sudo python3 -I install.py --check
sudo python3 -I install.py --install
```

The check leaves boot files unchanged. Installation expects a mounted
`/boot`, the CB2 DTB and Armbian user overlay support. The tested starting
point used `overlays=dsi` and `console=display`. The installer accepts that
single stock overlay or an empty list, with no other user overlays. It
stops on other selections so you can review DSI and I²C2 conflicts,
including camera overlays. It preserves the console choice and all
unrelated boot settings.

The script backs up `/boot/armbianEnv.txt` as
`/boot/armbianEnv.before-35h.bak`, installs
`/boot/overlay-user/waveshare-35h.dtbo`, then switches these two settings.

```ini
overlays=
user_overlays=waveshare-35h
```

Reboot when ready. The script never reboots automatically. Leave the stock
`rk3566-dsi.dtbo` intact. The Armbian boot script loads kernel overlays
before user overlays, so enabling both can configure the same panel twice.

## Check and recover

```sh
uname -r
grep -E '^(fdtfile|console|overlays|user_overlays)=' /boot/armbianEnv.txt
cat /sys/class/drm/card*-DSI-*/status /sys/class/drm/card*-DSI-*/modes
cat /sys/class/graphics/fb0/name /sys/class/graphics/fb0/virtual_size
ls -l /sys/bus/i2c/devices/2-005d/driver
sudo journalctl -b -k --no-pager | grep -Ei 'dsi|goodix'
```

Look for a stable, legible console. Expect `connected`, `480x800`,
`rockchipdrmfb`, `480,800` and a Goodix device on I²C2. Use `sudo evtest`
to check taps and lifts in all four corners separately. This package
uses the kernel's Rockchip panel driver and leaves desktop and login
services alone.

For [issue #6](https://github.com/pOmelchenko/display_waveshare_3.5inch_dsi_lcd_h/issues/6),
record the board and panel revisions, wiring, source commit, kernel and
boot settings. Observe the same console for at least 60 seconds after a
warm reboot and again after a cold start. For the cold start, shut down
Linux and remove power from both board and panel before powering them
back on. Record blackouts, colored bands and brightness changes separately.
Log corner presses and releases, test duration and any failures. Confirm
that the original setup boots after rollback.

To restore the saved settings run `sudo python3 -I install.py --restore`
and reboot. The script checks that the current settings still match the
change made from the backup. If they differ, review the differences before
editing. For offline recovery mount the boot partition elsewhere and
restore the saved `armbianEnv.txt` after preserving any intervening changes.
An unselected file under `overlay-user/` is harmless.

## Hardware record, 2026-12-17

The second 35H displayed a stable text console after a BTT Pi 2 reboot
on Armbian 26.8.3 trixie, kernel `6.1.115-btt-rockchip64`. DRM reported
DSI connected, enabled and on. Linux enumerated the Goodix touchscreen.
No timed visual run, physical touch test, GDM wake, cold-start sequence or
physical rollback was recorded on this board.

The packaged installer reproduced the tested DTBO and boot settings
byte for byte on a copy of the boot files. A second installation and
restoration of the original configuration passed on that copy.
The hardware run used the same DTS and a fixture-specific installer.
The packaged version builds from source and checks the board and settings
without requiring a private boot configuration.

| Test input or result | SHA-256 |
| --- | --- |
| `rk3566-bigtreetech-cb2.dtb` | `2c616ea0d0ed172dd4086745cd615315de0ce2bc66f363c0cbcc77fc6c941f24` |
| `boot.scr` | `fa71ccff7fc71dd9ca55f2372da9ac4d91ea44e90f379f31687987846e332a44` |
| `waveshare-35h.dtbo` | `04d81a6fce9e838d2496f53551de3eb59b1c9d2b4be09f47a77a7de043113180` |
