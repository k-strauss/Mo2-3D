"""Tests des garde-fous de sécurité et des mesures de performance."""
import tempfile
import unittest
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

from mo2_engine.hardening import (
    EngineLimits, FrameMetrics, clamp_delta_time, inspect_zip_archive,
    resolve_safe_path, validate_scene_budget,
)
from mo2_engine.models import Scene, GameObject


class HardeningTests(unittest.TestCase):
    def test_project_path_rejects_traversal_and_external_symlink(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "project"
            root.mkdir()
            outside = Path(temp) / "outside.txt"
            outside.write_text("secret", encoding="utf-8")
            with self.assertRaises(ValueError):
                resolve_safe_path(root, "../outside.txt")
            link = root / "escape.txt"
            try:
                link.symlink_to(outside)
            except (OSError, NotImplementedError):
                self.skipTest("Les liens symboliques ne sont pas disponibles ici.")
            with self.assertRaises(ValueError):
                resolve_safe_path(root, "escape.txt")

    def test_path_rejects_cross_platform_separators_and_drive_prefixes(self):
        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(ValueError):
                resolve_safe_path(temp, r"..\\outside.txt")
            with self.assertRaises(ValueError):
                resolve_safe_path(temp, "C:/outside.txt")

    def test_asset_size_limit(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "large.bin").write_bytes(b"12345")
            limits = EngineLimits(max_asset_bytes=4)
            with self.assertRaises(ValueError):
                resolve_safe_path(root, "large.bin", limits=limits)

    def test_zip_rejects_path_traversal(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "bad.zip"
            with ZipFile(path, "w") as archive:
                archive.writestr("../outside.txt", "bad")
            with self.assertRaises(ValueError):
                inspect_zip_archive(path)

    def test_zip_rejects_excessive_compression_ratio(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "bomb.zip"
            with ZipFile(path, "w", compression=ZIP_DEFLATED) as archive:
                archive.writestr("repeat.txt", "A" * 10000)
            with self.assertRaises(ValueError):
                inspect_zip_archive(path, limits=EngineLimits(max_compression_ratio=2))

    def test_zip_accepts_normal_project_archive(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "good.zip"
            with ZipFile(path, "w") as archive:
                archive.writestr("Scenes/Main.mo2scene", "{}")
            self.assertEqual(inspect_zip_archive(path), ["Scenes/Main.mo2scene"])

    def test_runtime_delta_is_validated_and_clamped(self):
        self.assertEqual(clamp_delta_time(0.5), 0.25)
        self.assertEqual(clamp_delta_time(0.1), 0.1)
        for value in (-1, float("nan"), float("inf")):
            with self.assertRaises(ValueError):
                clamp_delta_time(value)

    def test_scene_object_budget(self):
        scene = Scene(objects=[GameObject(), GameObject()])
        self.assertEqual(validate_scene_budget(scene, limits=EngineLimits(max_scene_objects=2)), 2)
        with self.assertRaises(ValueError):
            validate_scene_budget(scene, limits=EngineLimits(max_scene_objects=1))

    def test_engine_session_applies_runtime_guardrails(self):
        from mo2_engine import EngineSession
        engine = EngineSession()
        engine.step_runtime(2.0)  # grand delta plafonné au seuil de sécurité
        self.assertEqual(engine.frame_metrics.snapshot()["samples"], 1)
        with self.assertRaises(ValueError):
            engine.step_runtime(-0.1)
        with self.assertRaises(ValueError):
            engine.step_physics(float("nan"))

    def test_frame_metrics_are_bounded_and_report_percentile(self):
        metrics = FrameMetrics(history=3, budget_ms=10)
        for value in (5, 15, 7, 20):
            metrics.record(value)
        snapshot = metrics.snapshot()
        self.assertEqual(snapshot["samples"], 3)
        self.assertEqual(snapshot["average_ms"], 14)
        self.assertEqual(snapshot["p95_ms"], 20)
        self.assertEqual(snapshot["over_budget"], 2)
        metrics.reset()
        self.assertEqual(metrics.snapshot()["samples"], 0)


if __name__ == "__main__":
    unittest.main()
