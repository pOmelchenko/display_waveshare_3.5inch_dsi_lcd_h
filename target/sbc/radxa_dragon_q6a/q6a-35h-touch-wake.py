#!/usr/bin/python3
"""Waveshare GT911 wake for the Q6A GDM greeter. No input grabbing or injection."""
import os
from pathlib import Path
import pwd
import select
import socket
import struct
import subprocess
import time

touch = Path("/dev/input/by-path/platform-a94000.i2c-event")
sensor = Path("/sys/bus/i2c/devices/13-005d")
link = Path("/sys/bus/platform/devices/ae94000.dsi/power/runtime_status")

INPUT_EVENT = struct.Struct("@llHHi")
DISPLAY = "org.gnome.Mutter.DisplayConfig"
DISPLAY_PATH = "/org/gnome/Mutter/DisplayConfig"


def command(*args, **identity):
    return subprocess.check_output(args, timeout=6, text=True, **identity).strip()


def greeter():
    session = command("/usr/bin/loginctl", "show-seat", "seat0", "-p", "ActiveSession", "--value")
    if not session:
        return None
    fields = dict(line.split("=", 1) for line in command(
        "/usr/bin/loginctl", "show-session", session, "-p", "Class", "-p", "Type", "-p", "User"
    ).splitlines())
    if fields["Class"] != "greeter" or fields["Type"] != "wayland":
        return None
    user = pwd.getpwuid(int(fields["User"]))
    return user if user.pw_name == "gdm" else None


def greeter_bus(user):
    for pid in Path("/proc").iterdir():
        if not pid.name.isdecimal():
            continue
        try:
            if pid.stat().st_uid != user.pw_uid or (pid / "comm").read_text().strip() != "gnome-shell":
                continue
            for entry in (pid / "environ").read_bytes().split(b"\0"):
                if entry.startswith(b"DBUS_SESSION_BUS_ADDRESS=unix:"):
                    return entry.split(b"=", 1)[1].decode()
        except (FileNotFoundError, ProcessLookupError, PermissionError):
            continue
    raise RuntimeError("The active GDM shell has no local session bus")


def wake_display(user):
    command(
        "/usr/bin/gdbus", "call", "--address", greeter_bus(user), "--timeout", "4",
        "--dest", DISPLAY, "--object-path", DISPLAY_PATH, "--method",
        "org.freedesktop.DBus.Properties.Set", DISPLAY, "PowerSaveMode", "<int32 0>",
        user=user.pw_uid, group=user.pw_gid, extra_groups=[],
    )


def panel_state():
    displays = [path for path in Path("/sys/class/drm").glob("card*-DSI-*")
                if (path / "status").read_text().strip() == "connected"]
    if len(displays) != 1:
        raise RuntimeError("Expected one connected DSI panel")
    return displays[0] / "dpms"


def touch_pressed(data):
    for _, _, kind, code, value in INPUT_EVENT.iter_unpack(data):
        if (kind == 1 and code == 330 and value == 1) or (kind == 3 and code == 57 and value >= 0):
            return True
    return False


def goodix():
    event = Path("/sys/class/input") / touch.resolve(strict=True).name
    if (event.resolve(strict=True).parents[2] != sensor.resolve(strict=True)
            or b"goodix,gt911" not in (sensor / "of_node/compatible").read_bytes().split(b"\0")
            or (event / "device/name").read_text().strip() != "Goodix Capacitive TouchScreen"
            or (event / "dev").read_text().strip() != "13:" + str(os.minor(touch.stat().st_rdev))
            or os.major(touch.stat().st_rdev) != 13):
        raise RuntimeError("Expected the GT911 touchscreen at I2C13 address 0x5d")
    return touch


def report(msg):
    print(msg, flush=True)
    addr = os.getenv("NOTIFY_SOCKET")
    if addr:
        with socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM) as sock:
            if addr.startswith("@"):
                addr = "\0" + addr[1:]
            sock.sendto(("STATUS=" + msg).encode(), addr)


def awake(dpms):
    return (dpms.read_text().strip() == "On"
            and (dpms.parent / "enabled").read_text().strip() == "enabled"
            and link.read_text().strip() == "active")


def released(data):
    return any(kind == 1 and code == 330 and value == 0
               for _, _, kind, code, value in INPUT_EVENT.iter_unpack(data))


def wait_tap(dpms, user):
    with open(goodix(), "rb", buffering=0) as ev:
        report("Armed: Goodix GT911, GDM, DPMS Off")
        while dpms.read_text().strip() == "Off":
            if not select.select([ev], [], [], 0.5)[0]:
                continue
            data = ev.read(64 * INPUT_EVENT.size)
            if not data:
                raise RuntimeError("GT911 disconnected")
            if not touch_pressed(data):
                continue
            # Let a normal tap finish before the greeter starts handling input.
            limit = time.monotonic() + 0.6
            while not released(data):
                left = limit - time.monotonic()
                if left <= 0 or not select.select([ev], [], [], left)[0]:
                    break
                data = ev.read(64 * INPUT_EVENT.size)
                if not data:
                    raise RuntimeError("GT911 disconnected")
            break
        else:
            report("Display resumed without a GT911 tap")
            return
    if greeter() != user or dpms.read_text().strip() != "Off":
        report("Tap detected, GDM session or display state already changed")
        return
    report("GT911 tap detected at GDM, requesting display power")
    wake_display(user)
    for _ in range(50):
        if awake(dpms):
            report("GT911 tap: DPMS Off -> On, DSI enabled and active")
            return
        time.sleep(0.1)
    report("GT911 tap detected but DSI did not come on within 5 seconds")


def watch():
    goodix()
    dpms = panel_state()
    report("Goodix GT911 ready, waiting for GDM display blanking")
    while True:
        if dpms.read_text().strip() == "Off":
            user = greeter()
            if user:
                wait_tap(dpms, user)
            else:
                time.sleep(2)
        time.sleep(0.25)


if __name__ == "__main__":
    watch()
