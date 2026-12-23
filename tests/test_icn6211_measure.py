import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
MCU = ROOT / "target/mcu/waveshare_esp32_p4_wifi6_dev_kit"
sys.path.insert(0, str(MCU / "research/tools"))
import analyze
import measure


def dump(name):
    """Expand the successful reads in a 35H dump, indexed by hex start address."""
    path = ROOT / "tests/fixtures/icn6211" / f"{name}.json"
    blocks = json.loads(path.read_text(encoding="utf-8"))
    return [{"address": int(start, 16) + i, "value": byte, "status": "ok"}
            for start, data in blocks.items() for i, byte in enumerate(bytes.fromhex(data))]


class TraceTests(unittest.TestCase):
    def test_reference(self):
        addresses = [*range(4), *range(0x08, 0x15), *range(0x20, 0x33), 0x80, 0x81, 0x86, 0x8a]
        for name, expected in [
            ("configured", (480, 800, 1, 20, 10, 140, 4, 4, 42)),
            ("transient", (1024, 600, 4, 84, 100, 56, 4, 4, 20)),
            ("bist", (480, 800, 1, 20, 10, 140, 4, 4, 42)),
        ]:
            with self.subTest(dump=name):
                rows = dump(name)
                self.assertEqual(sorted(r["address"] for r in rows), addresses)
                decoded = analyze.decode(rows, len(addresses))
                self.assertEqual((decoded["id"], decoded["version"]), ("c16211", 0xff))
                keys = ("width", "height", "lanes", "hfp", "hsa", "hbp", "vfp", "vsa", "vbp")
                self.assertEqual(tuple(decoded[k] for k in keys), expected)
                self.assertIn(f"CONFIG_{expected[0]}X{expected[1]}", decoded["flags"])
                self.assertEqual("CONFIG_INCOMPLETE" in decoded["flags"], name == "transient")
                self.assertIn("BIST_COLOR_BARS" if name == "bist" else "BIST_DISABLED",
                              decoded["flags"])
                self.assertEqual(decoded["bist_mode"], 4 if name == "bist" else 0)
                self.assertEqual((decoded["h"], decoded["v"], decoded["de"]), (0, 0, 1))

    def test_guards_and_partial(self):
        spliced = dump("transient")
        for row in spliced:
            if row["address"] == 0x20:
                row["value"] = 0xe0
        self.assertIn("INCONSISTENT_SAMPLE", analyze.decode(spliced)["flags"])
        rows = dump("configured")
        self.assertIn("INCONSISTENT_SAMPLE", analyze.decode(rows + [dict(rows[0], value=0)])["flags"])
        for row in rows:
            if row["address"] == 0x86:
                row["value"] = 0x2b
        self.assertIn("INCONSISTENT_SAMPLE", analyze.decode(rows)["flags"])
        self.assertEqual(analyze.decode(rows[:1])["flags"], "UNKNOWN")
        self.assertIn("INCOMPLETE_SAMPLE", analyze.decode(rows[:1], 6)["flags"])
        self.assertIn("BIST_COLOR_BARS", analyze.decode([dict(rows[0], address=42, value=73)])["flags"])

    def test_export_and_comparison(self):
        head = ("TRACE profile=bist mode=lp11 color=red order=reverse guards=0 interval=100 width=1 "
                "origin=50 end=500 frame=50 phy_at=10 phy=153d groups=5 rows=5 errors=1 absent=1 missed=0")
        meta = dict(session="x", experiment="test", trace=1)
        lines = [head, "R 1 1 2 2a 1 1 0 0 153d ff", "R 2 3 4 2a 2 0 0 2 153d 0",
                 "R 3 5 6 2a 3 0 40 0 153d 0", "R 4 7 8 2a 1 49 0 0 153d 1",
                 "R 5 9 a 9 1 0 0 0 153d 0"]
        events = list(measure.parse_export(lines, meta))
        self.assertEqual([x["value"] for x in events[1:]], [1, None, None, 73, 0])
        self.assertEqual(events[2]["status"], "no_reply")
        self.assertEqual(events[1]["start_us"], 51)
        self.assertEqual(analyze.decode(events[2:4])["flags"], "READ_ERROR")
        with self.assertRaises(ValueError):
            list(measure.parse_export(lines[:-1], meta))
        samples, changes, counts = analyze.analyze(events[0], events[1:])
        self.assertEqual(counts["toggles"], 1)
        self.assertEqual(counts["invalid"], 2)
        self.assertEqual(changes[0]["next_start"], 7)
        with tempfile.TemporaryDirectory() as td:
            raw = Path(td) / "raw.jsonl"
            out = Path(td) / "results"
            raw.write_text("".join(json.dumps(e) + "\n" for e in events))
            analyze.report([raw, raw], out)
            self.assertEqual((out / "001-samples.csv").read_bytes(), (out / "002-samples.csv").read_bytes())
            self.assertIn("bist_gen", (out / "001.svg").read_text())
            self.assertIn("002.svg", (out / "report.md").read_text())

    def test_clock_and_recurrence(self):
        for byte, label in ((0x90, "external"), (0x92, "MIPI"), (0x93, "internal"), (0, "?")):
            decoded = analyze.decode([{"address": 0x56, "status": "ok", "value": byte}])
            self.assertEqual(decoded["source"], label)
        timestamps = [dict(field="bist_gen", new=v, next_start=t)
                      for v, t in [(1, 123), (0, 200), (1, 500)]]
        self.assertEqual(analyze.intervals(timestamps)[2]["recurrence_us"], 377)

    def test_boot_selection(self):
        banner = ["BOOT mode profile delay_ms", "START lp11 full 125 phy_at=100 idf=v6.1.1"]
        self.assertEqual(measure.confirm_start(banner, "lp11 full 125"), "v6.1.1")
        with self.assertRaises(RuntimeError):
            measure.confirm_start(banner, "lp11 full 0")
        for which in ("cold", "warm"):
            runs = list(measure.scenarios(which))
            self.assertEqual(len(runs), 18)
            self.assertEqual([int(selection.split()[-1]) for _, selection, _ in runs], measure.DELAYS)
        for name, _, commands in measure.scenarios("loss"):
            if name in ("A3-ulps", "A3-phy_off", "A3-black"):
                self.assertFalse(any("profile" in cmd for cmd in commands))

    def test_cancel_uart(self):
        class UART:
            def write(self, payload):
                self.sent = payload

        b = measure.Board.__new__(measure.Board)
        b.uart = UART()
        b.pending = b"TRACE cancelled=1\nDONE diag trace 10000\n"
        import io
        b.log = io.StringIO()
        self.assertEqual(b.command("diag trace 10000", cancel=0), ["TRACE cancelled=1"])
        self.assertEqual(b.uart.sent, b"diag stop\n")
