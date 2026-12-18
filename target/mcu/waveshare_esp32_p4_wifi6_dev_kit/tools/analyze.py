#!/usr/bin/env python3
"""Offline analysis of timed, sequential register groups using only the standard library."""
import argparse
import csv
import json
from itertools import groupby
from pathlib import Path


def decode(rows, width=None):
    """Report fields independently. Never carry a register across sample boundaries."""
    values, flags, result = {}, [], {}
    bad = inconsistent = False
    for row in rows:
        a, b = row["address"], row["value"]
        if row["status"] != "ok":
            bad = True
            continue
        if a in values and values[a] != b:
            inconsistent = True
        values[a] = b
    if bad:
        flags.append("READ_ERROR")
    if width and len(rows) != width:
        flags.append("INCOMPLETE_SAMPLE")
    if all(r in values for r in (0, 1, 2)):
        result["id"] = "".join(f"{values[i]:02x}" for i in range(3))
        inconsistent |= result["id"] != "c16211"
    for r, key in [(3, "version"), (9, "finish"), (16, "sys0"), (17, "sys1"), (20, "sys4"),
                   (0x56, "pll6"), (0x7a, "cfg_pw"), (0x27, "vfp"), (0x28, "vsa"), (0x29, "vbp")]:
        if r in values:
            result[key] = values[r]
    if 0x56 in values:
        result["source"] = {0x90: "external", 0x92: "MIPI", 0x93: "internal"}.get(values[0x56], "?")
    if 0x7a in values:
        result["interface"] = {0xc1: "DSI", 0x3e: "I2C"}.get(values[0x7a], "?")
    if 0x86 in values:
        result["lanes"] = 1 + (values[0x86] & 3)
    if 0x2a in values:
        b = values[0x2a]
        result.update(bist_gen=(b >> 3) & 1, bist_mode=b >> 4, h=(b >> 2) & 1, v=(b >> 1) & 1, de=b & 1)
    if 0x26 in values:
        for i, key in enumerate(("hfp", "hsa", "hbp")):
            if 0x23 + i in values:
                result[key] = values[0x23 + i] + (((values[0x26] >> (4 - i * 2)) & 3) << 8)
    expected = None
    if all(i in values for i in (0x20, 0x21, 0x22)):
        result["width"] = values[0x20] + ((values[0x22] & 15) << 8)
        result["height"] = values[0x21] + ((values[0x22] >> 4) << 8)
        expected = {(480, 800): 1, (1024, 600): 4}.get((result["width"], result["height"]))
        if not expected:
            # A byte-wise splice of both reference geometries is especially easy
            # to mistake for a third resolution (e.g. e0 58 24 -> 1248 x 600).
            inconsistent |= (values[0x20] in (0xe0, 0) and values[0x21] in (0x20, 0x58)
                             and values[0x22] in (0x31, 0x24))
        if expected and "lanes" in result:
            # Consistency with the two reference tuples only, not a lane requirement.
            inconsistent |= result["lanes"] != expected
    if inconsistent:
        flags.append("INCONSISTENT_SAMPLE")
    if not flags:
        if result.get("finish") == 0:
            flags.append("CONFIG_INCOMPLETE")
        if "width" in result and "lanes" in result and expected:
            flags.append(f"CONFIG_{result['width']}X{result['height']}")
        if result.get("bist_gen") == 0:
            flags.append("BIST_DISABLED")
        elif result.get("bist_gen") and result["bist_mode"] == 4:
            flags.append("BIST_COLOR_BARS")
    result["flags"] = "|".join(flags or ["UNKNOWN"])
    return result


def group_rows(events):
    for group, parts in groupby(events, key=lambda x: x["group"]):
        rows = list(parts)
        yield group, rows


def traces(path):
    with path.open() as stream:
        for _, lines in groupby(map(json.loads, stream), lambda x: (x["session"], x["experiment"], x["trace"])):
            head = next(lines)
            rows = list(lines)
            if head["kind"] != "trace" or len(rows) != int(head["header"]["rows"]):
                raise ValueError(f"truncated trace in {path}")
            yield head, rows


def analyze(head, rows):
    samples, transitions = [], []
    counts = dict(toggles=0, transient=0, returns=0, invalid=0, clock_changes=0, finish_changes=0)
    previous = {}
    width = int(head["header"]["width"])
    for group, parts in group_rows(rows):
        result = decode(parts, width)
        flags = result["flags"]
        valid = not any(k in flags for k in ("READ_ERROR", "INCONSISTENT", "INCOMPLETE_SAMPLE"))
        start, end = parts[0]["offset_us"], parts[-1]["end_us"] - head["origin_us"]
        samples.append(dict(group=group, start=start, end=end, phy=parts[-1]["phy_status"],
                            no_reply=sum(p["status"] == "no_reply" for p in parts),
                            errors=sum(p["status"] != "ok" for p in parts),
                            dsi=int(any(p["st0"] or p["st1"] for p in parts)), **result))
        if not valid:
            counts["invalid"] += 1
            continue
        counts["transient"] += int("CONFIG_1024X600" in flags)
        for key in ("finish", "bist_gen", "bist_mode", "pll6", "lanes", "width", "height",
                    "sys0", "sys1", "sys4", "hfp", "hsa", "hbp", "vbp", "cfg_pw"):
            if key not in result:
                continue
            value = result[key]
            if key in previous and previous[key][0] != value:
                old, last_start, last_end, first = previous[key]
                if key == "width" and old == 1024 and "CONFIG_480X800" in flags:
                    counts["returns"] += 1
                for field, counter in [("finish", "finish_changes"), ("bist_gen", "toggles"),
                                       ("pll6", "clock_changes")]:
                    if key == field:
                        counts[counter] += 1
                transitions.append(dict(field=key, old=old, new=value, last_start=last_start,
                                        last_end=last_end, next_start=start, next_end=end,
                                        span_start=first, observed_span_us=last_end - first))
            first = previous[key][3] if key in previous and previous[key][0] == value else start
            previous[key] = (value, start, end, first)
    return samples, transitions, counts


def intervals(transitions):
    # A gap can contain unobserved edges. Do not synthesize a constant state.
    previous = {}
    out = []
    for edge in transitions:
        key = edge["field"], edge["new"]
        stamp = edge["next_start"]
        out.append(dict(edge, recurrence_us=stamp - previous[key] if key in previous else None))
        previous[key] = stamp
    return out


def write_csv(path, rows):
    with path.open("w", newline="") as stream:
        if rows:
            writer = csv.DictWriter(stream, fieldnames=list(dict.fromkeys(k for row in rows for k in row)))
            writer.writeheader()
            writer.writerows(rows)


def plot(path, samples, length):
    fields = ("bist_gen", "bist_mode", "finish", "sys0", "sys1", "sys4", "width", "height",
              "lanes", "pll6", "errors", "dsi", "phy")
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1060" height="790">',
           '<rect width="100%" height="100%" fill="white"/>',
           '<g fill="#203044" font-family="monospace" font-size="12">']
    for i, key in enumerate(fields):
        y = 55 + i * 55
        vals = [s[key] for s in samples if key in s]
        if not vals:
            continue
        lo, hi = min(vals), max(vals)
        svg.append(f'<text x="8" y="{y-15}">{key} {lo}..{hi}</text>')
        svg.append(f'<path d="M170 {y}h860" stroke="#dee5ef"/>')
        for s in samples:
            if key not in s:
                continue
            x = 170 + 860 * s["start"] / max(1, length)
            v = y - 32 * (s[key] - lo) / max(1, hi - lo)
            color = "#c94230" if s["errors"] or "INCONSISTENT" in s["flags"] else "#11678c"
            svg.append(f'<circle cx="{x:.2f}" cy="{v:.1f}" r="1.7" fill="{color}"/>')
    for i in range(6):
        svg.append(f'<text x="{160+i*170}" y="755">{length*i/5000:.1f}</text>')
    svg.append('<text x="10" y="755">elapsed ms</text><text x="170" y="778">'
               'Sequential groups at first read. Red marks errors or mismatches.</text></g></svg>')
    path.write_text("\n".join(svg))


def report(paths, out):
    if any((p / ".git").exists() for p in out.resolve().parents):
        raise SystemExit("Keep analysis outside a Git working tree")
    out.mkdir(parents=True, exist_ok=False, mode=0o700)
    lines = ["# ICN6211 series comparison", "",
             "Times in µs relative to trace origin. Invalid groups are excluded from transitions.",
             "Counts describe observations across gaps. Multiple hidden transitions are possible.", "",
             "|Trace|Experiment|Mode|Profile|Period|Groups|Invalid|No reply|Error|Missed|BIST edges|1024 groups|Returns|PLL changes|Finish changes|Cancelled|Overflow|",
             "|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    index = 0
    for path in paths:
        for head, rows in traces(path):
            index += 1
            samples, events, counts = analyze(head, rows)
            stem = f"{index:03d}"
            write_csv(out / (stem + "-reads.csv"), rows)
            write_csv(out / (stem + "-samples.csv"), samples)
            write_csv(out / (stem + "-changes.csv"), intervals(events))
            header = head["header"]
            plot(out / (stem + ".svg"), samples, int(header["end"]) - head["origin_us"])
            (out / (stem + "-metadata.json")).write_text(json.dumps(head, indent=2))
            metrics = [f"[{stem}]({stem}.svg)", head["experiment"], head["mode"], head["profile"],
                       head["interval_us"], len(samples), counts["invalid"], header["absent"],
                       header["errors"], header["missed"], counts["toggles"], counts["transient"],
                       counts["returns"], counts["clock_changes"], counts["finish_changes"],
                       header.get("cancelled", "?"), header.get("overflow", "?")]
            # A passive control has no opportunities to see a register change.
            if not rows:
                metrics[10:15] = ["—"] * 5
            lines.append("|" + "|".join(map(str, metrics)) + "|")
    (out / "report.md").write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="+", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    report(args.paths, args.out)
