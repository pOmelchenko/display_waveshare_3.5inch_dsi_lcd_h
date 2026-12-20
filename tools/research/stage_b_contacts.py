"""Reproduce the eight 35H follow-up measurements from local Rigol RG03 files.

Run with Python 3 and NumPy. No connection to the display is needed.
"""

import argparse
import csv
import hashlib
import io
from pathlib import Path
import re
import struct

import numpy as np


ROOT = Path(__file__).resolve().parents[2]
TABLES = ROOT / "docs/research/power-management/stage-b"
FILES = {
    "reset-en-repeat": "reset-en-scl/reset_en_repeat0",
    "reset-en-scl": "reset-en-scl/reser_en_scl0",
    "hold-minute": "hold-minute/nuvoton_hold_600",
    "hold-return-force": "hold-return-force/hold_return_force0",
    "contact-bounce": "hold-three/contact_bounce0",
    "hold-three": "hold-three/hold_three0",
    "backlight-ab": "backlight-ab/backlight_ab0",
    "dark-hold-repeat": "after-dark/repeat/dark_hold_repeat0",
}


def read_scope(path):
    with path.open("rb") as stream:
        digest = hashlib.file_digest(stream, "sha256").hexdigest()
    if digest != path.with_suffix(".sha256").read_text().split()[0]:
        raise ValueError(f"{path.name}: checksum mismatch")
    channels = []
    with path.open("rb") as stream:
        if struct.unpack("<4sIII", stream.read(16)) != (b"RG03", path.stat().st_size, 0, 4):
            raise ValueError(f"{path.name}: expected four RG03 channels")
        for i in range(1, 5):
            header = stream.read(156)
            n = struct.unpack_from("<I", header, 12)[0]
            dt = struct.unpack_from("<d", header, 32)[0]
            if (header[112:115] != f"CH{i}".encode() or not 0 < n <= 10_000_000
                    or struct.unpack_from("<I", header, 148)[0] != 4 * n
                    or not 0 < dt < 1e-4):
                raise ValueError(f"{path.name}: unexpected CH{i} layout")
            if channels and (dt != interval or n != len(channels[0])):
                raise ValueError("Channel time bases differ")
            interval = dt
            samples = np.fromfile(stream, "<f4", n)
            if len(samples) != n or not np.isfinite(samples).all():
                raise ValueError(f"{path.name}: missing or invalid samples")
            channels.append(samples)
        if stream.read(1):
            raise ValueError("Unexpected trailing data")
    return digest, interval, channels


def crossings(high):
    return np.flatnonzero(high[1:] != high[:-1]) + 1


def en_intervals(en):
    """First sample below 1 V until the next sample at or above 2 V."""
    low, high = en < 1, en >= 2
    falls = np.flatnonzero(low[1:] & ~low[:-1]) + 1
    rises = np.flatnonzero(high[1:] & ~high[:-1]) + 1
    if not high[0] or not high[-1]:
        raise ValueError("EN pulse crosses a window boundary")
    end = 0
    for start in falls:
        if start > end:
            end = rises[np.searchsorted(rises, start)]
            yield start, end


def decode(sda, scl, threshold):
    """Validate the observed three-byte writes, ignoring lone bus releases."""
    data, clock = sda >= threshold, scl >= threshold
    edges = crossings(data)
    rises = np.flatnonzero(clock[1:] & ~clock[:-1]) + 1
    transfers = []
    start = None
    for edge in edges[clock[edges] & clock[edges - 1]]:
        if not data[edge]:
            if start is not None:
                raise ValueError("Unexpected repeated START")
            start = edge
        elif start is not None:
            left, right = np.searchsorted(rises, [start, edge])
            sample = rises[left:right]
            if len(sample) != 28:
                raise ValueError("Expected 27 bits plus the pre-STOP clock")
            bits = data[sample[:27]].reshape(3, 9)
            address, reg, value = np.packbits(bits[:, :8], axis=1).ravel()
            if address != 0x58 or bits[:, 8].any():
                raise ValueError("Unexpected address or missing ACK")
            transfers.append((start, sample[26], edge, f"{reg:02X}", f"{value:02X}"))
            start = None
    if start is not None:
        raise ValueError("Incomplete write")
    return transfers


def burst_rows(name, tx, dt, templates):
    groups = []
    for item in tx:
        if not groups or (item[0] - groups[-1][-1][2]) * dt > 0.010:
            groups.append([])
        groups[-1].append(item)

    def us(sample):
        return round((sample - tx[0][0]) * dt * 1e6, 3)

    index = 1
    for number, group in enumerate(groups, 1):
        payload = [item[3:] for item in group]
        label = next((key for key, pairs in templates.items() if pairs == payload), None)
        if label is None:
            raise ValueError(f"{name}: unrecognized write sequence")
        ack = {item[3]: us(item[1]) for item in group}
        yield [name, number, label, index, us(group[0][0]), us(group[-1][2]),
               ack.get("2A", ""), ack.get("56", "")]
        index += len(group)


def measure(name, path, templates, tables):
    digest, dt, (sda, scl, contact, en) = read_scope(path)
    rate = round(1 / dt)
    n = len(contact)
    if rate != (500_000 if name.startswith("reset-en-") else 100_000):
        raise ValueError(f"{name}: unexpected sample rate")
    # Work in sample indices. Use nominal microseconds for the contact table.
    step = round(1e6 / rate)
    high = contact >= 1.5
    edges = crossings(high)
    bounds = np.r_[0, edges, n]
    a, b = max(((x, y) for x, y in zip(bounds, bounds[1:]) if not high[x]),
               key=lambda span: span[1] - span[0])
    release = edges[-1] if high[-1] else None
    minima = [round(float(v[a:b].min()), 4) for v in (sda, scl, en)]
    tables["contact-windows"].append([
        name, len(edges), a * step, b * step, (b - a) * step,
        release * step if release is not None else "",
        round(float(np.median(contact[a:b])), 4), *minima,
    ])
    for i, (start, end) in enumerate(en_intervals(en), 1):
        lag = (start - release) * step if release is not None and start >= release else ""
        tables["contact-en"].append([name, i, start * step, end * step, (end - start) * step, lag])

    # At 100 kSa/s only retain SDA edge clusters, never infer byte values.
    counts = ["", "", "", "", ""]
    if rate == 100_000:
        events = crossings(sda >= 1.5)
        for group in np.split(events, np.flatnonzero(np.diff(events) * step > 10_000) + 1):
            if len(group) > 1:
                tables["contact-sda"].append([name, group[0] * step, group[-1] * step, len(group)])
    else:
        tx = decode(sda, scl, 1.5)
        for level in (1.2, 1.7, 2.0):
            other = decode(sda, scl, level)
            if [x[3:] for x in tx] != [x[3:] for x in other]:
                raise ValueError(f"{name}: inconsistent decode")
        rows = list(burst_rows(name, tx, dt, templates))
        tables["bursts"].extend(rows)
        duration = round((n - tx[0][0]) * dt, 6) if tx else ""
        delay = round((tx[0][0] - release) * dt * 1000, 3) if tx and release is not None else ""
        counts = [len(tx), 3 * len(tx), len(rows), duration, delay]
    tables["captures"].append([name, round(n * dt, 5), rate, *counts, digest])


def host_tables(archive):
    """Keep host timestamps independent of scope time, including on retries."""
    host = [["capture", "trial", "frame_us", "restart_us", "pause_us", "dma_hz", "vsync_hz",
             "rate_window_us", "poll_delta", "down_up_before", "down_up_after",
             "dsi_errors", "i2c_errors", "underruns"]]
    uart = {
        "reset-en-scl": ("reset_release.uart", ["release"]),
        "hold-minute": ("hold_minute.uart", ["minute"]),
        "hold-return-force": ("hold_through_return.uart", [None, "return"]),
        "hold-three": ("hold_three.uart", ["1", "2", "3"]),
        "backlight-ab": ("backlight_ab.uart", ["A", "B"]),
    }

    def fields(block):
        return dict(re.findall(r"(\w+)=(\S+)", block))

    for name, (log, labels) in uart.items():
        folder = (archive / "2026-12-19-stage-B" / FILES[name]).parent
        parts = (folder / log).read_text().split("> diag loss video_stop ")
        for i, (part, label) in enumerate(zip(parts[1:], labels, strict=True)):
            if label is None:  # Prior run without this scope file.
                continue
            before = fields(parts[i].rsplit("> status\n", 1)[1])
            done = fields(part.split("DONE diag loss")[0])
            if (done["mode"], done["profile"], done["rows"]) != ("video_stop", "passive", "0"):
                raise ValueError(f"{name}: unexpected diagnostic traffic or mode")
            after = [fields(block.split("DONE status")[0]) for block in part.split("> status\n")[1:]]
            first = after[0]
            last = after[-1] if name == "hold-return-force" else after[1]
            window = int(last["t"]) - int(first["t"])
            rates = [round((int(last[k]) - int(first[k])) * 1e6 / window, 3) for k in ("dma", "vsync")]
            pause = int(done["restart"]) - int(done["frame"])
            host.append([name, label, done["frame"], done["restart"], pause, *rates, window,
                         int(done["polls"]) - int(before["polls"]), before["up"], done["up"],
                         last["dsi_errors"], last["io"], last["underruns"]])

    readback = [["trial", "command", "index", "start_us", "end_us", "operation",
                 "register_hex", "result", "value_hex", "interrupts_hex"]]
    for folder, trial in (("auto", "open"), ("held", "unverified"), ("repeat", "dark-hold-repeat")):
        path = archive / "2026-12-20-stage-B/after-dark" / folder / "readback.csv"
        with path.open() as stream:
            for r in csv.DictReader(stream):
                value = r["value"].upper() if r["result"] == "ok" else ""
                readback.append([trial, r["command"], r["i"], r["start"], r["end"], r["op"],
                                 r["reg"].upper(), r["result"], value, r["st"].upper()])
    return {"contact-host": host, "dark-readback": readback}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path, default=ROOT / ".local")
    parser.add_argument("--write", action="store_true", help="refresh the follow-up rows")
    args = parser.parse_args()
    templates = {}
    with (TABLES / "sequences.csv").open() as source:
        for row in csv.DictReader(source):
            templates.setdefault(row["sequence"], []).append((row["register_hex"], row["value_hex"]))
    tables = {
        "contact-windows": [["capture", "ch3_edges", "low_start_us", "low_end_us", "low_us",
                             "last_release_us", "median_ch3_v", "min_sda_v", "min_scl_v", "min_en_v"]],
        "contact-en": [["capture", "pulse", "fall_us", "rise_us", "low_us", "from_release_us"]],
        "contact-sda": [["capture", "first_us", "last_us", "crossings"]],
    }
    for key in ("captures", "bursts"):
        with (TABLES / f"{key}.csv").open() as original:
            tables[key] = [row for row in csv.reader(original) if row[0] not in FILES]
    for name, stem in FILES.items():
        day = "20" if stem.startswith("after-dark/") else "19"
        path = args.archive / f"2026-12-{day}-stage-B" / f"{stem}.bin"
        measure(name, path, templates, tables)
    tables.update(host_tables(args.archive))
    for key, rows in tables.items():
        buffer = io.StringIO()
        csv.writer(buffer, lineterminator="\n").writerows(rows)
        target = TABLES / f"{key}.csv"
        if args.write:
            target.write_text(buffer.getvalue())
        elif target.read_text() != buffer.getvalue():
            raise SystemExit(f"Measurement mismatch in {target.name}")
    print(f"Processed {len(FILES)} scope files and {len(tables)} tables")


if __name__ == "__main__":
    main()
