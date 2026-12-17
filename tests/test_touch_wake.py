"""Exercise the greeter path without reading a real event node or changing DPMS."""
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

SOURCE = Path(__file__).resolve().parents[1] / "target/sbc/radxa_dragon_q6a/q6a-35h-touch-wake.py"
SPEC = importlib.util.spec_from_file_location("wake", SOURCE)
wake = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(wake)


def event(kind, code, value):
    return wake.INPUT_EVENT.pack(0, 0, kind, code, value)


class TouchWakeTests(unittest.TestCase):
    def test_motion_and_lift_are_not_taps(self):
        self.assertFalse(wake.touch_pressed(event(3, 53, 12) + event(3, 57, -1) + event(1, 330, 0)))
        self.assertTrue(wake.released(event(1, 330, 0)))

    def test_non_greeter_is_ignored(self):
        for details in ("Class=user\nType=wayland", "Class=greeter\nType=x11"):
            with patch.object(wake, "command", side_effect=["c2", details]):
                self.assertIsNone(wake.greeter())

    def simulate(self, press, current, state="Off"):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            dpms = folder / "dpms"
            dpms.write_text(state)
            sensor = folder / "sensor"
            sensor.write_bytes(press + event(1, 330, 0))
            (folder / "enabled").write_text("enabled")
            (folder / "runtime_status").write_text("active")
            with patch.object(wake, "goodix", return_value=sensor), \
                    patch.object(wake, "link", folder / "runtime_status"), \
                    patch.object(wake, "greeter", return_value=current), \
                    patch.object(wake, "wake_display", side_effect=lambda user: dpms.write_text("On")) as request, \
                    patch.object(wake, "report") as status:
                wake.wait_tap(dpms, "gdm")
                return request, status

    def test_touch_and_tracking_id_each_wake_once(self):
        for press in (event(1, 330, 1), event(3, 57, 0)):
            request, status = self.simulate(press, "gdm")
            request.assert_called_once_with("gdm")
            self.assertIn("DSI enabled and active", status.call_args.args[0])

    def test_external_wake_or_session_change_cancels_request(self):
        for user, state in ((None, "Off"), ("gdm", "On")):
            request, _ = self.simulate(event(1, 330, 1), user, state)
            request.assert_not_called()
