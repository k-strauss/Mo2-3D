import tempfile
import unittest
from pathlib import Path

from mo2_engine.editor_tools import (
    AssetIndex, EditorPreferences, SceneHistory, apply_transform_delta, validate_scene,
)
from mo2_engine.models import Component, GameObject, Scene


class EditorToolsTests(unittest.TestCase):
    def make_scene(self):
        scene = Scene(name="Test")
        obj = GameObject(label="Cube")
        obj.add_component(Component("Transform", {"position": {"x": 0, "y": 0, "z": 0}}))
        scene.add_object(obj)
        return scene, obj

    def test_history_undo_redo_and_branch(self):
        scene, obj = self.make_scene()
        history = SceneHistory(limit=3)
        history.reset(scene)
        obj.label = "Sphere"
        self.assertTrue(history.commit(scene))
        self.assertTrue(history.undo(scene))
        self.assertEqual(scene.objects[0].label, "Cube")
        self.assertTrue(history.redo(scene))
        self.assertEqual(scene.objects[0].label, "Sphere")
        scene.objects[0].label = "Capsule"
        history.commit(scene)
        self.assertFalse(history.can_redo)

    def test_history_limit(self):
        scene, _ = self.make_scene()
        history = SceneHistory(limit=2)
        history.reset(scene)
        for label in ("A", "B", "C"):
            scene.objects[0].label = label
            history.commit(scene)
        self.assertFalse(history.can_undo is False)
        self.assertTrue(history.undo(scene))
        self.assertEqual(scene.objects[0].label, "B")

    def test_transform_delta(self):
        values = {"position": {"x": 1, "y": 2, "z": 3}}
        apply_transform_delta(values, "move", "x", 4)
        apply_transform_delta(values, "rotate", "z", 90)
        apply_transform_delta(values, "scale", "y", 0.5)
        self.assertEqual(values["position"]["x"], 5)
        self.assertEqual(values["rotation"]["z"], 90)
        self.assertEqual(values["size"]["y"], 0.5)

    def test_scene_validation(self):
        scene, obj = self.make_scene()
        self.assertEqual(validate_scene(scene), [])
        obj.add_component(Component("Transform"))
        self.assertTrue(any("plusieurs composants Transform" in p for p in validate_scene(scene)))

    def test_asset_index_and_filter(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "hero.obj").write_text("o Hero", encoding="utf-8")
            (root / "music.ogg").write_bytes(b"audio")
            (root / "meta.mo2asset").write_text("{}", encoding="utf-8")
            index = AssetIndex(root)
            self.assertEqual(len(index.scan()), 2)
            self.assertEqual(index.scan("hero", "Models")[0].name, "hero.obj")

    def test_preferences_roundtrip(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "settings" / "editor.json"
            prefs = EditorPreferences(path)
            prefs.values["snap_enabled"] = True
            prefs.save()
            loaded = EditorPreferences(path)
            self.assertTrue(loaded.load()["snap_enabled"])


if __name__ == "__main__":
    unittest.main()
