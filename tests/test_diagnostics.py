"""Tests du débogueur et du profiler Mo2-3D."""
from pathlib import Path
import tempfile
import time
import unittest
from mo2_engine.diagnostics import Debugger, Profiler

class DebuggerTests(unittest.TestCase):
    def test_breakpoint_stores_location_and_variables(self):
        debugger = Debugger()
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "game.mo2"
            debugger.add_breakpoint(source, 12)
            self.assertTrue(debugger.hit_breakpoint(source, 12, {"score": 42}))
            self.assertFalse(debugger.before_frame())
            self.assertEqual(debugger.last_line, 12)
            self.assertEqual(debugger.inspect_variables(), {"score": 42})
            debugger.resume()
            self.assertTrue(debugger.before_frame())

    def test_breakpoint_remove_and_invalid_line(self):
        debugger = Debugger()
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "main.mo2"
            debugger.add_breakpoint(source, 3)
            self.assertTrue(debugger.remove_breakpoint(source, 3))
            self.assertFalse(debugger.remove_breakpoint(source, 3))
            with self.assertRaises(ValueError):
                debugger.add_breakpoint(source, 0)

    def test_step_frame_pauses_after_one_frame(self):
        debugger = Debugger()
        debugger.request_pause()
        self.assertFalse(debugger.before_frame())
        debugger.step_frame()
        self.assertTrue(debugger.before_frame())
        debugger.after_frame()
        self.assertFalse(debugger.before_frame())
        self.assertEqual(debugger.frame_count, 1)

class ProfilerTests(unittest.TestCase):
    def test_measures_system_and_frame(self):
        profiler = Profiler()
        profiler.begin_frame()
        with profiler.measure("physics"):
            time.sleep(0.001)
        profiler.end_frame()
        snapshot = profiler.snapshot()
        self.assertEqual(snapshot["frames"], 1)
        self.assertGreater(snapshot["frame_ms"], 0)
        self.assertGreater(snapshot["systems"]["physics"]["last_ms"], 0)
        self.assertEqual(snapshot["systems"]["physics"]["calls"], 1)

    def test_reset_clears_samples(self):
        profiler = Profiler()
        profiler.begin_frame()
        with profiler.measure("render"):
            pass
        profiler.end_frame()
        profiler.reset()
        self.assertEqual(profiler.snapshot()["frames"], 0)
        self.assertEqual(profiler.snapshot()["systems"], {})

if __name__ == "__main__":
    unittest.main()
