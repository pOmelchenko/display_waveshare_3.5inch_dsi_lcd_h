# ESP32-P4 bench firmware for the 35H

Use this application to stop video, compare PHY states and collect
ICN6211 register traces. The [research overview](../../../../docs/research/power-management/README.md)
summarizes the cross-platform findings. For continuous video and touch, build the
[standalone examples](../examples/README.md).

## Build

Activate ESP-IDF **v6.1.1**. From the [parent project](../README.md),
use a separate build directory and the `video_lp` profile.

```sh
idf.py -B build-a -DWS35H_EXPERIMENT=ON -DWS35H_PROFILE=video_lp -DWS35H_BOOT_WINDOW_MS=500 build
```

`WS35H_EXPERIMENT=ON` selects [startup.c](startup.c) even if an old
cache has `WS35H_INTERACTIVE=ON`. Only this build includes the
[bench sources](firmware.cmake) and [driver adaptations](experiment.cmake).
The latter check both SDK source hashes and edit copies in the build tree.
See [backup and recovery](../../../../docs/research/power-management/POWER.md#build-and-recovery) before flashing.

## Compare passive and sampled pauses

At 115200 baud wait for `READY`. With no boot selection, the application
starts video with no automatic DSI reads. It polls GT911 and checks the
external I²C addresses 0x2C, 0x2D and 0x45. The bridge interface is read-only.
Start each trial with the dial moving. Send one command at a time and
wait for video to return after each `diag loss`.

```text
status
diag profile passive
diag loss lp11 4000
diag profile bist
diag loss lp11 4000 1700
diag summary
diag export
```

The first pause is a control. The second schedules one group of reads
1.7 seconds into the same four-second pause. Reads can affect the receiver.
Save the export before starting another capture. Use `diag stop` to
interrupt acquisition. The bench firmware excludes reads in ULPS and
with the PHY off.

- [Power and touch wake](../../../../docs/research/power-management/POWER.md#operating-the-experiment) covers
  `sleep`, `wake`, `autosleep` and `cycle`. Its startup behavior describes
  the earlier test image.
- [Stage A](../../../../docs/research/power-management/ICN6211_REINITIALIZATION.md#reproduce) covers current boot
  options, the UART protocol, [capture](tools/measure.py) and
  [analysis](tools/analyze.py). Keep raw sessions outside Git.
- [Stage B](../../../../docs/research/power-management/ICN6211_STAGE_B.md) compares local I²C and EN with host
  activity. Its temporary BIST write trials used separate bench images.
