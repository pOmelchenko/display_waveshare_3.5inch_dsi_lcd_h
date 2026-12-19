#!/usr/bin/env python3
"""Read-only 35H Stage A UART runner. Keep session directories outside Git."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import time
import uuid

DELAYS = [0, 10, 25, 50, 75, 100, 125, 150, 200, 250, 300, 350, 400, 500, 750, 1000, 2000, 5000]
DWELLS = [50, 100, 125, 150, 200, 250, 300, 350, 400, 500, 750, 1000, 2000, 5000,
          10000, 30000, 60000, 300000]


def parse_export(lines, meta):
    header, *payload = lines
    if not header.startswith("TRACE "):
        raise ValueError("missing trace")
    fields = dict(pair.split("=") for pair in header.split()[1:])
    if len(payload) != int(fields["rows"]):
        raise ValueError("incomplete export")
    origin = int(fields["origin"])
    mode = fields["mode"]
    base = dict(meta, phy_mode={"lp11": "LP11", "ulps": "ULPS", "phy_off": "off"}.get(mode, "HS"),
                video_mode="continuous" if mode in {"video", "black"} else "stopped",
                profile=fields["profile"], mode=mode, order=fields["order"],
                interval_us=int(fields["interval"]), frame=fields["color"], origin_us=origin,
                frame_us=int(fields["frame"]), phy_at_us=int(fields["phy_at"]))
    yield dict(base, kind="trace", header=fields)
    previous = 0
    for line in payload:
        prefix, *data = line.split()
        group, start, end, reg, code, value, st0, st1, phy, touch = (int(x, 16) for x in data)
        if (prefix != "R" or min(group, start, end, reg, value, st0, st1, phy, touch) < 0 or
                start < previous or end < start or reg > 0xb8 or origin + end > int(fields["end"]) or
                code not in (1, 2, 3) or value > 255 or not 1 <= group <= int(fields["groups"])):
            raise ValueError("invalid row " + line)
        previous = end
        yield dict(base, kind="read", group=group, start_us=origin + start, end_us=origin + end,
                   offset_us=start, duration_us=end - start, address=reg,
                   status={1: "ok", 2: "no_reply", 3: "error"}[code],
                   value=value if code == 1 else None, st0=st0, st1=st1, phy_status=phy,
                   gt911_contacts=touch if touch != 255 else None)


class Board:
    def __init__(self, port, log):
        import serial
        self.log = log
        self.uart = serial.Serial(None, 115200, timeout=0.1, write_timeout=1)
        self.uart.dtr = self.uart.rts = False
        self.uart.port = port
        self.uart.open()
        self.pending = b""

    def send(self, line):
        if not line.isascii() or not line.isprintable() or not 0 < len(line) < 64:
            raise ValueError(line)
        self.log.write(f"> {line}\n")
        self.uart.write((line + "\n").encode())

    def wait(self, target, timeout, boot=None, cancel=None):
        started = time.monotonic()
        result = []
        while time.monotonic() - started < timeout:
            if cancel is not None and time.monotonic() - started >= cancel:
                self.send("diag stop")
                cancel = None
            if b"\n" not in self.pending:
                self.pending += self.uart.read(self.uart.in_waiting or 1)
                continue
            raw, self.pending = self.pending.split(b"\n", 1)
            line = raw.decode(errors="replace").strip()
            self.log.write(line + "\n")
            if line.startswith(("FAULT", "REJECTED", "Guru Meditation", "abort()", "assert failed")):
                raise RuntimeError(line)
            if line.startswith("BOOT ") and boot:
                self.send("@" + boot)
            if line == target:
                return result
            if (line.startswith(("Need ", "Wake first", "diag help |")) and
                    target not in ("DONE help", "DONE diff")):
                raise RuntimeError(line)
            result.append(line)
        raise TimeoutError(target)

    def start(self, selection, reset):
        if reset:
            self.uart.rts = True
            time.sleep(.15)
            self.uart.rts = False
        lines = self.wait("READY", 15, None if selection == "video passive 0" else selection)
        return confirm_start(lines, selection)

    def command(self, cmd, cancel=None):
        self.send(cmd)
        match = re.match(r"diag (?:loss \w+ |trace |sample )(\d+)", cmd)
        timeout = 1600 if cmd in {"diag export", "diag changes"} else 10 + (
            int(match[1]) / 1000 if match else 0)
        try:
            return self.wait("DONE " + cmd, timeout, cancel=cancel)
        except (KeyboardInterrupt, TimeoutError):
            if match:
                self.send("diag stop")
                self.wait("DONE " + cmd, 5)
            raise


def scenarios(which):
    if which in ("warm", "cold"):
        for ms in DELAYS:
            yield f"A1-{which}-{ms}", f"lp11 full {ms}", ["diag export"]
    elif which == "no_video":
        for mode in ("lp11", "video_stop"):
            yield f"A2-{mode}", mode + " passive 0", [
                "status", "diag profile identity", "diag sample", "diag export",
                "diag profile combined", "diag interval 20000", "diag trace 5000", "diag export",
                "diag profile full", "diag sample", "diag export", "status", "wake", "status"]
    elif which == "loss":
        for mode in ("lp11", "video_stop", "black", "ulps", "phy_off"):
            commands = []
            for color in ("red", "green", "blue", "white", "black", "cross"):
                commands += ["diag frame " + color, f"diag loss {mode} 500", "diag export"]
            if mode in ("lp11", "video_stop"):
                commands += ["diag profile combined", f"diag loss {mode} 500 125", "diag export"]
                for interval in (20000, 1000):
                    commands += [f"diag interval {interval}", f"diag loss {mode} 500", "diag export"]
            yield f"A3-{mode}", "video passive 0", commands
    elif which == "dwell":
        commands = ["diag profile combined"]
        for ms in DWELLS:
            commands += [f"diag loss lp11 {ms} {ms - 35}", "diag export"]
        yield "A3-dwell", "video passive 0", commands
    elif which == "periodicity":
        for ms, interval in ((1000, 2000), (5000, 17000), (30000, 43000),
                             (60000, 73000), (300000, 100000)):
            yield f"A4-{ms}", "video passive 0", [
                "diag profile combined", f"diag interval {interval}",
                f"diag loss lp11 {ms}", "diag export", "status"]
    elif which == "recovery":
        for order in ("forward", "reverse"):
            commands = ["diag order " + order]
            for name, interval in (("geometry", 1000), ("bist", 1000), ("reset", 3000), ("full", 10000)):
                commands += ["diag profile " + name, f"diag interval {interval}",
                             "diag loss lp11 2500", "diag export"]
            yield "A5-" + order, "video passive 0", commands


def observe_power_cycle(port, log, selection, timeout=300):
    """Arm after verified baseline, then accept only a fresh boot prompt.

    Some USB drivers keep the pathname during loss. An operator must also
    confirm full power removal. A banner alone is never evidence of this.
    """
    import serial
    board = Board(port, log)
    try:
        # Opening a UART can pulse reset. Get that boot out of the way.
        board.start("video passive 0", True)
        board.command("status")
        print("Armed. Remove all power, wait 10 seconds, then reconnect.", flush=True)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                lines = board.wait("READY", deadline - time.monotonic(), selection)
            except (OSError, serial.SerialException):
                board.uart.close()
                while time.monotonic() < deadline:
                    time.sleep(.05)
                    try:
                        board = Board(port, log)
                        break
                    except (OSError, serial.SerialException):
                        continue
                continue
            if not any(x.startswith("BOOT ") for x in lines):
                raise RuntimeError("missed boot prompt")
            return board, confirm_start(lines, selection)
        raise TimeoutError("no new boot")
    except BaseException:
        board.uart.close()
        raise


def confirm_start(lines, selection):
    banner = next((x for x in lines if x.startswith("START ")), "")
    if not banner.startswith("START " + selection + " "):
        raise RuntimeError("unconfirmed boot selection " + banner)
    return banner.split("idf=")[-1]


def run(args):
    import serial.tools.list_ports
    ports = [p.device for p in serial.tools.list_ports.comports() if p.vid is not None]
    if not args.port:
        if len(ports) != 1:
            raise SystemExit("Select --port from " + str(ports))
        args.port = ports[0]
    os.umask(0o077)
    if any((p / ".git").exists() for p in args.out.resolve().parents):
        raise SystemExit("Keep captures outside a Git working tree")
    args.out.mkdir(parents=True, exist_ok=False)
    base = dict(session=uuid.uuid4().hex, commit=args.commit,
                firmware_sha256=hashlib.sha256(args.firmware.read_bytes()).hexdigest())
    if not re.fullmatch("[0-9a-f]{40}", args.commit):
        raise ValueError("supply the full firmware source commit")
    runs = scenarios(args.scenario) if args.scenario else [(args.name, args.boot, args.commands)]
    with (args.out / "uart.log").open("w", buffering=1) as log, (args.out / "raw.jsonl").open("w") as raw:
        for i, (name, selection, commands) in enumerate(runs):
            if i < args.skip:
                continue
            if args.limit and i >= args.skip + args.limit:
                break
            print(name, selection, flush=True)
            cold = args.scenario == "cold"
            if cold:
                board, idf = observe_power_cycle(args.port, log, selection)
            else:
                board = Board(args.port, log)
            try:
                if not cold:
                    idf = board.start(selection, True)
                for j, command in enumerate(commands):
                    cancel = args.cancel if command.startswith(("diag loss ", "diag trace ")) else None
                    lines = board.command(command, cancel)
                    if command == "diag export":
                        meta = dict(base, experiment=name, trace=j, idf=idf, boot=selection)
                        events = list(parse_export(lines, meta))
                        for event in events:
                            raw.write(json.dumps(event) + "\n")
                        raw.flush()
                        print(lines[0], flush=True)
            finally:
                board.uart.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--firmware", type=Path, required=True)
    parser.add_argument("--scenario", choices=["cold", "warm", "no_video", "loss", "dwell",
                                                "periodicity", "recovery"])
    parser.add_argument("--name", default="manual")
    parser.add_argument("--boot", default="video passive 0")
    parser.add_argument("--skip", type=int, default=0)
    parser.add_argument("--limit", type=int, default=0)
    parser.add_argument("--cancel", type=float, help="send diag stop after this many seconds")
    parser.add_argument("commands", nargs="*")
    run(parser.parse_args())


if __name__ == "__main__":
    main()
