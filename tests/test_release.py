"""Tests des fonctions de finalisation et du cycle de vie moteur."""
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from mo2_engine import EngineSession
from mo2_engine.release import check_release_readiness
from mo2_engine.version import ENGINE_VERSION, LANGUAGE_VERSION


class EngineReleaseTests(unittest.TestCase):
    def test_engine_version_metadata(self):
        self.assertEqual(ENGINE_VERSION, "2.0.0-dev")
        self.assertEqual(LANGUAGE_VERSION, "1.0.4")

    def test_engine_start_status_and_close(self):
        engine = EngineSession()
        status = engine.start()
        self.assertTrue(status["running"])
        self.assertEqual(status["engine_version"], ENGINE_VERSION)
        self.assertEqual(status["active_scene"], "Main")
        self.assertEqual(status["object_count"], 0)
        engine.close()
        self.assertFalse(engine.running)

    def test_engine_context_manager_closes_resources(self):
        with patch.object(EngineSession, "close_multiplayer") as close_network:
            with EngineSession() as engine:
                self.assertTrue(engine.running)
            close_network.assert_called_once()
            self.assertFalse(engine.running)

    def test_engine_close_attempts_all_cleanup_after_failure(self):
        engine = EngineSession()
        with patch.object(engine, "stop_csharp_runtime", side_effect=RuntimeError("csharp")), \
             patch.object(engine, "close_plugins") as close_plugins, \
             patch.object(engine, "close_multiplayer") as close_network:
            with self.assertRaises(RuntimeError):
                engine.close()
            close_plugins.assert_called_once()
            close_network.assert_called_once()
            self.assertFalse(engine.running)

    def test_release_readiness_reports_repository_files(self):
        root = Path(__file__).resolve().parents[1]
        report = check_release_readiness(root)
        self.assertIn("ready_for_final_build", report)
        self.assertEqual(report["engine_version"], ENGINE_VERSION)
        self.assertTrue(report["checks_not_performed"])

    def test_release_readiness_detects_missing_files(self):
        with tempfile.TemporaryDirectory() as temp:
            report = check_release_readiness(temp)
            self.assertFalse(report["ready_for_final_build"])
            self.assertIn("interpreteur.py", report["missing_files"])


if __name__ == "__main__":
    unittest.main()
