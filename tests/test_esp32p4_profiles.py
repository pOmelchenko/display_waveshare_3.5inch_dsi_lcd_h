"""Check the C constants used by each ESP32-P4 firmware build on the host."""
from pathlib import Path
import subprocess
import tempfile
import unittest

MCU = Path(__file__).resolve().parents[1] / "target/mcu/waveshare_esp32_p4_wifi6_dev_kit"
MAIN = MCU / "main"
RESEARCH = MCU / "research"


class DisplayProfileTests(unittest.TestCase):
    def test_trace(self):
        with tempfile.TemporaryDirectory() as temp:
            executable = Path(temp) / "trace"
            subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", RESEARCH,
                            RESEARCH / "trace.c", Path(__file__).with_name("esp32p4_trace.c"),
                            "-o", executable], check=True)
            subprocess.run([executable], check=True)

    def test_icn_snapshots(self):
        with tempfile.TemporaryDirectory() as temp:
            executable = Path(temp) / "snapshots"
            subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", RESEARCH,
                            RESEARCH / "snapshot.c", Path(__file__).with_name("esp32p4_snapshot.c"),
                            "-o", executable], check=True)
            out = subprocess.check_output([executable], text=True)
            self.assertIn("00=no-reply->error", out)
            self.assertIn("c1 62 00 ID mismatch", out)
            self.assertIn("2a=01 BIST_GEN=0 MODE=0 H/V/DE=0/0/1", out)
            self.assertIn("2a=49 BIST_GEN=1 MODE=4 H/V/DE=0/0/1", out)
            self.assertIn("2a=01->49 changes=1", out)
            self.assertTrue(out.rstrip().endswith("changes=0"))

    def test_touch_reports(self):
        with tempfile.TemporaryDirectory() as temp:
            executable = Path(temp) / "touch"
            subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", MAIN,
                            "-DWS35H_PROFILE=WS35H_VIDEO_LP", MAIN / "touch_report.c",
                            Path(__file__).with_name("esp32p4_touch.c"), "-o", executable],
                           check=True)
            subprocess.run([executable], check=True)

    def test_comparison_steps(self):
        # Expected horizontal LP, burst, TX EoTp, timing family and vertical LP.
        cases = {
            "BASELINE": (0, 0, 1, 0, 0),
            "HORIZONTAL_LP": (1, 0, 1, 0, 0),
            "BURST": (1, 1, 1, 0, 0),
            "NO_EOTP": (1, 1, 0, 0, 0),
            "CANDIDATE": (1, 1, 0, 1, 0),
            "VIDEO_LP": (1, 1, 0, 1, 1),
        }
        for profile, (lp, burst, eotp, candidate, vertical_lp) in cases.items():
            timing = ((33150000, 20, 10, 140, 4, 4, 42) if candidate
                      else (33600000, 48, 32, 80, 3, 10, 62))
            checks = dict(zip(("DOT_CLOCK_HZ", "HFP", "HSA", "HBP", "VFP", "VSA", "VBP"), timing))
            checks.update(WIDTH=480, HEIGHT=800, HORIZONTAL_LP=lp, BURST=burst,
                          TX_EOTP=eotp, VERTICAL_LP=vertical_lp)
            program = '#include "profile.h"\n' + "".join(
                f'_Static_assert({key} == {value}, "{key}");\n' for key, value in checks.items()
            )
            with self.subTest(profile=profile):
                subprocess.run(["cc", "-std=c11", "-fsyntax-only", "-I", MAIN,
                                "-DWS35H_PROFILE=WS35H_" + profile, "-x", "c", "-"],
                               input=program, text=True, check=True)
