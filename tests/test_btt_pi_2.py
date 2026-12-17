"""Exercise the BTT Pi 2 Armbian switch on disposable boot files."""
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

SOURCE = Path(__file__).resolve().parents[1] / "target/sbc/btt_pi_2/install.py"
SPEC = importlib.util.spec_from_file_location("btt_install", SOURCE)
btt = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(btt)

ENV = b"# display\nfdtfile=rockchip/rk3566-bigtreetech-cb2.dtb\nconsole=display\noverlays=dsi\nother=keep\n"
ACTIVE = ENV.replace(b"overlays=dsi\n", b"overlays=\nuser_overlays=waveshare-35h\n")


class ArmbianTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.boot = Path(work.name)
        self.env = self.boot / "armbianEnv.txt"
        self.env.write_bytes(ENV)
        (self.boot / "boot.scr").write_bytes(b"user_overlays overlay-user/")
        self.backup = self.boot / "armbianEnv.before-35h.bak"
        self.overlay = self.boot / "overlay-user/waveshare-35h.dtbo"
        mock = patch.object(btt, "build", return_value=b"compiled")
        self.addCleanup(mock.stop)
        self.build = mock.start()

    def test_check_repeat_install_and_restore(self):
        btt.prepare(self.boot, "check")
        self.assertFalse(self.backup.exists())
        self.assertFalse(self.overlay.exists())
        self.assertEqual(self.env.read_bytes(), ENV)
        btt.prepare(self.boot, "install")
        self.assertEqual(self.overlay.read_bytes(), b"compiled")
        self.assertEqual(self.backup.read_bytes(), ENV)
        self.assertEqual(self.env.read_bytes(), ACTIVE)
        with patch.object(btt, "write") as write:
            btt.prepare(self.boot, "install")
            write.assert_not_called()
        self.build.reset_mock()
        btt.prepare(self.boot, "restore")
        self.build.assert_not_called()
        self.assertEqual(self.env.read_bytes(), ENV)

    def test_preserve_line_endings_and_use_existing_empty_slot(self):
        data = ENV.replace(b"overlays=dsi\n", b"overlays=\nuser_overlays=\n")
        self.assertEqual(btt.configure(data.replace(b"\n", b"\r\n")), ACTIVE.replace(b"\n", b"\r\n"))

    def test_reject_other_boards_conflicts_and_duplicates(self):
        for bad in (ENV.replace(b"cb2", b"other"), ENV.replace(b"=dsi", b"=dsi imx219"),
                    ENV + b"overlays=\n", ENV + b"user_overlays=custom\n"):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                btt.configure(bad)

    def test_changes_after_install_are_never_discarded(self):
        btt.prepare(self.boot, "install")
        modified = ACTIVE + b"more=yes\n"
        self.env.write_bytes(modified)
        for action in ("install", "restore"):
            with self.assertRaises(ValueError):
                btt.prepare(self.boot, action)
            self.assertEqual(self.env.read_bytes(), modified)
            self.assertEqual(self.backup.read_bytes(), ENV)

    def test_refuse_foreign_overlay_before_switch(self):
        self.overlay.parent.mkdir()
        self.overlay.write_bytes(b"other")
        with self.assertRaises(ValueError):
            btt.prepare(self.boot, "install")
        self.assertEqual(self.overlay.read_bytes(), b"other")
        self.assertEqual(self.env.read_bytes(), ENV)
        self.assertFalse(self.backup.exists())

    def test_failed_switch_restores_original(self):
        write = btt.write

        def fail_after_replace(path, data):
            write(path, data)
            if path == self.env and data == ACTIVE:
                raise OSError("readback failure")

        with patch.object(btt, "write", side_effect=fail_after_replace), self.assertRaises(OSError):
            btt.prepare(self.boot, "install")
        self.assertEqual(self.env.read_bytes(), ENV)
        self.assertEqual(self.backup.read_bytes(), ENV)
