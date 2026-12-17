#!/usr/bin/env python3
"""Prepare or restore the Waveshare 35H console on BTT Pi 2 (CB2 Armbian)."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

SOURCE = Path(__file__).with_name("waveshare-35h.dts")
DTB = "rockchip/rk3566-bigtreetech-cb2.dtb"
NAME = "waveshare-35h"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def configure(original):
    """Replace the stock DSI selection and preserve all other bytes."""
    lines = original.splitlines(keepends=True)
    fields = {}
    for i, line in enumerate(lines):
        key, sep, value = line.rstrip(b"\r\n").partition(b"=")
        if sep and key.strip() in (b"fdtfile", b"overlays", b"user_overlays"):
            require(key == key.strip() and key not in fields, f"Ambiguous boot setting {key!r}")
            fields[key] = (i, value)
    require(fields.get(b"fdtfile", (None, None))[1] == DTB.encode(), "Expected the CB2 base DTB")
    require(b"overlays" in fields, "Missing overlays setting")
    i, overlays = fields[b"overlays"]
    require(overlays.strip() in (b"dsi", b""), "Expected only the stock dsi overlay or an empty list")
    ending = lines[i][len(lines[i].rstrip(b"\r\n")):]
    lines[i] = b"overlays=" + ending
    selection = b"user_overlays=" + NAME.encode()
    if b"user_overlays" in fields:
        j, existing = fields[b"user_overlays"]
        require(not existing.strip(), "Existing user overlays require manual review")
        lines[j] = selection + lines[j][len(lines[j].rstrip(b"\r\n")):]
    else:
        lines.insert(i + 1, (b"" if ending else b"\n") + selection + ending)
    return b"".join(lines)


def build(base, work):
    overlay = work / (NAME + ".dtbo")
    merged = work / "merged.dtb"
    subprocess.run(["dtc", "-@", "-I", "dts", "-O", "dtb", "-o", overlay, SOURCE], check=True)
    subprocess.run(["fdtoverlay", "-i", base, "-o", merged, overlay], check=True)

    def get(node, key, kind="s"):
        return subprocess.check_output(["fdtget", "-t", kind, merged, node, key], text=True).strip()

    def node(symbol):
        return get("/__symbols__", symbol)

    def cells(path, values):
        for key, value in values.items():
            require(get(path, key, "u") == str(value), f"Unexpected {key} at {path}")

    require("bigtreetech,cb2" in get("/", "compatible").split(), "Wrong CB2 device tree")
    for key in "gpu vop vop_mmu display_subsystem dsi1 dsi1_panel dsi1_in_vp1 video_phy1 i2c2".split():
        require(get(node(key), "status") == "okay", f"{key} disabled")
    panel = node("dsi1_panel")
    require(panel == "/dsi@fe070000/panel@0" and get(panel, "compatible") == "simple-panel-dsi",
            "Wrong panel on DSI1")
    cells(panel, {"dsi,format": 0, "dsi,lanes": 1, "dsi,flags": 0x803, "reg": 0})
    timings = panel + "/display-timings"
    cells(timings, {"native-mode": get(timings + "/timing0", "phandle", "u")})
    cells(timings + "/timing0", {"clock-frequency": 33150000, "hactive": 480, "hfront-porch": 20,
                                 "hsync-len": 10, "hback-porch": 140, "vactive": 800,
                                 "vfront-porch": 4, "vsync-len": 4, "vback-porch": 42})
    for src, dst in (("dsi1_out_panel", "panel_in_dsi1"), ("panel_in_dsi1", "dsi1_out_panel")):
        cells(node(src), {"remote-endpoint": get(node(dst), "phandle", "u")})
    cells(node("i2c2"), {"clock-frequency": 100000})
    touch = node("i2c2") + "/touchscreen@5d"
    require(get(touch, "compatible") == "goodix,gt911" and get(touch, "status") == "okay",
            "Missing GT911 on I2C2")
    cells(touch, {"reg": 0x5d})
    return overlay.read_bytes()


def write(path, data):
    with tempfile.NamedTemporaryFile(dir=path.parent, prefix=".35h-", delete=False) as out:
        tmp = Path(out.name)
        try:
            out.write(data)
            out.flush()
            os.fsync(out.fileno())
            require(tmp.read_bytes() == data, "Temporary file verification failed")
            os.replace(tmp, path)
        finally:
            tmp.unlink(missing_ok=True)
    require(path.read_bytes() == data, f"Readback failed for {path}")


def switch(env, before, after):
    require(env.read_bytes() == before, "Boot settings changed during preparation")
    try:
        write(env, after)
    except BaseException:
        if env.read_bytes() != before:
            write(env, before)
        raise


def prepare(boot, action):
    env = boot / "armbianEnv.txt"
    backup = boot / "armbianEnv.before-35h.bak"
    overlay = boot / "overlay-user" / (NAME + ".dtbo")
    for path in (env, backup, overlay.parent, overlay):
        require(not path.is_symlink(), f"Unexpected symlink at {path}")
    current = env.read_bytes()
    if action == "restore":
        original = backup.read_bytes()
        require(current == configure(original), "Refusing to overwrite changed boot settings")
        switch(env, current, original)
        print("Restored the original Armbian settings for the next boot.")
        return

    original = backup.read_bytes() if backup.exists() else current
    updated = configure(original)
    require(current in (original, updated), "Existing backup does not match the boot settings")
    script = (boot / "boot.scr").read_bytes()
    require(b"user_overlays" in script and b"overlay-user/" in script, "Missing user overlay support")
    with tempfile.TemporaryDirectory() as work:
        payload = build(boot / "dtb" / DTB, Path(work))
    if overlay.exists():
        require(overlay.read_bytes() == payload, f"Another overlay already exists at {overlay}")
    if action == "check":
        print("Verified CB2 DSI1, 480x800 at 33.15 MHz and GT911. No boot files changed.")
        return
    if not backup.exists():
        write(backup, original)
    require(backup.read_bytes() == original, "Backup verification failed")
    overlay.parent.mkdir(exist_ok=True)
    if not overlay.exists():
        write(overlay, payload)
    require(overlay.read_bytes() == payload, "Overlay verification failed")
    if current != updated:
        switch(env, current, updated)
    print(f"Verified user_overlays={NAME} for the next boot. Backup: {backup}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    for name in ("check", "install", "restore"):
        mode.add_argument("--" + name, dest="action", action="store_const", const=name)
    args = parser.parse_args()
    boot = Path("/boot")
    board = Path("/proc/device-tree/compatible").read_bytes().split(b"\0")
    require(board[:2] == [b"bigtreetech,cb2", b"rockchip,rk3566"] and boot.is_mount(),
            "Expected BTT Pi 2 / CB2 with /boot mounted")
    if args.action == "check":
        prepare(boot, args.action)
        return
    import fcntl
    require(os.geteuid() == 0, "Run with sudo")
    with open("/run/lock/waveshare-35h.lock", "a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        prepare(boot, args.action)
        os.sync()


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(f"35H setup failed: {error}")
