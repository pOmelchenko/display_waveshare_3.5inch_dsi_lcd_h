"""Check public evidence without private oscilloscope or UART data."""

import csv
from pathlib import Path
import unittest


TABLES = Path(__file__).resolve().parents[1] / "docs/research/power-management/stage-b"


def rows(name):
    with (TABLES / f"{name}.csv").open() as source:
        return list(csv.DictReader(source))


class StageB(unittest.TestCase):
    def test_decoded_and_timing_only_captures(self):
        captures = rows("captures")
        bursts = rows("bursts")
        self.assertEqual(len(captures), 31)
        self.assertEqual(len({row["bin_sha256"] for row in captures}), 31)
        self.assertEqual(len({row["capture"] for row in captures}), 31)
        self.assertEqual(len(bursts), 117)
        self.assertEqual(sum(int(row["writes"] or 0) for row in captures), 1119)
        sequences = rows("sequences")
        for row in captures:
            groups = [g for g in bursts if g["capture"] == row["capture"]]
            if row["sample_rate_hz"] == "100000":
                self.assertFalse(groups)
                self.assertEqual((row["writes"], row["acks"], row["bursts"]), ("", "", ""))
                continue
            self.assertEqual(len(groups), int(row["bursts"]))
            count = 0
            for ordinal, group in enumerate(groups, 1):
                self.assertEqual(int(group["ordinal"]), ordinal)
                self.assertEqual(int(group["first_write"]), count + 1)
                size = sum(r["sequence"] == group["sequence"] for r in sequences)
                self.assertGreater(size, 0)
                count += size
            self.assertEqual(count, int(row["writes"]))
            self.assertEqual(3 * count, int(row["acks"]))

    def test_ch3_and_en_use_the_same_scope_clock(self):
        windows = rows("contact-windows")
        pulses = rows("contact-en")
        self.assertEqual(len(windows), 8)
        self.assertEqual(len(pulses), 20)
        delays = []
        for row in windows:
            low, end = int(row["low_start_us"]), int(row["low_end_us"])
            self.assertEqual(end - low, int(row["low_us"]))
            for channel in ("sda", "scl", "en"):
                self.assertGreater(float(row[f"min_{channel}_v"]), 3)
            released = row["last_release_us"]
            after = []
            for pulse in pulses:
                if pulse["capture"] != row["capture"]:
                    continue
                fall, rise = int(pulse["fall_us"]), int(pulse["rise_us"])
                self.assertEqual(rise - fall, int(pulse["low_us"]))
                self.assertTrue(rise <= low or end <= fall)
                if released and fall >= int(released):
                    self.assertEqual(fall - int(released), int(pulse["from_release_us"]))
                    after.append(int(pulse["from_release_us"]))
                else:
                    self.assertEqual(pulse["from_release_us"], "")
            if released:
                self.assertTrue(after)
                delays.append(min(after))
        self.assertEqual((len(delays), min(delays), max(delays)), (7, 3019790, 3021380))

    def test_passive_pauses_and_recovery(self):
        samples = rows("contact-host")
        self.assertEqual(len(samples), 8)
        for sample in samples:
            self.assertEqual(int(sample["restart_us"]) - int(sample["frame_us"]),
                             int(sample["pause_us"]))
            self.assertGreater(int(sample["poll_delta"]), 0)
            for key in ("dsi_errors", "i2c_errors", "underruns"):
                self.assertEqual(sample[key], "0")
            for rate in ("vsync_hz", "dma_hz"):
                self.assertAlmostEqual(float(sample[rate]), 60, delta=0.5)
        pauses = [int(s["pause_us"]) for s in samples if s["capture"] == "hold-three"]
        self.assertEqual(pauses, [5004258, 5006609, 5009942])

    def test_late_bist_samples_exclude_requests_and_errors(self):
        attempts = rows("dark-readback")
        errors = [r for r in attempts if r["result"] == "error"]
        self.assertEqual(len(errors), 5)
        self.assertTrue(all(not r["value_hex"] for r in errors))
        for trial, expected in (("open", ["49"] * 2), ("unverified", ["49"] * 2),
                                ("dark-hold-repeat", ["41"] * 3)):
            late = [r["value_hex"] for r in attempts if r["trial"] == trial
                    and r["command"] == "route inspect" and r["operation"] == "read"
                    and r["register_hex"] == "2A" and r["result"] == "ok"]
            self.assertEqual(late, expected)


if __name__ == "__main__":
    unittest.main()
