"""Tests unitaires des fondations Mo2-3D Engine (phase 1)."""
import json
import tempfile
import unittest
from pathlib import Path

from mo2_engine import Component, EngineSession, GameObject, Project, Scene, SceneManager
from mo2_engine.bridge import (
    game_object_from_interpreter,
    interpreter_data_from_game_object,
)


class SceneModelTests(unittest.TestCase):
    def test_empty_scene_and_object_lifecycle(self):
        scene = Scene()
        self.assertEqual(scene.objects, [])
        obj = GameObject(label="Joueur")
        scene.add_object(obj)
        self.assertIs(scene.find_object(obj.id), obj)
        self.assertIs(scene.remove_object(obj.id), obj)
        self.assertEqual(scene.objects, [])

    def test_component_storage_and_scene_roundtrip(self):
        scene = Scene(name="Niveau")
        obj = GameObject(label="Cube")
        obj.add_component(Component("Rigidbody", {"gravity": True, "mass": 2}))
        scene.add_object(obj)
        restored = Scene.from_dict(scene.to_dict())
        self.assertEqual(restored.name, "Niveau")
        self.assertEqual(restored.objects[0].label, "Cube")
        self.assertEqual(restored.objects[0].get_component("Rigidbody").properties["mass"], 2)

    def test_duplicate_object_id_is_rejected(self):
        scene = Scene()
        obj = GameObject()
        scene.add_object(obj)
        with self.assertRaises(ValueError):
            scene.add_object(obj)

    def test_scene_manager_keeps_one_scene(self):
        manager = SceneManager()
        with self.assertRaises(ValueError):
            manager.remove_scene(manager.active_scene.id)
        second = manager.create_scene("Niveau2")
        self.assertIs(manager.active_scene, second)
        manager.set_active_scene(manager.scenes[0].id)
        self.assertEqual(manager.active_scene.name, "Main")


class ProjectTests(unittest.TestCase):
    def test_create_save_and_reopen_project(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Project.create(Path(temp) / "MonJeu", "MonJeu", mode="3d")
            self.assertTrue(project.project_file.exists())
            self.assertTrue((project.root / "Assets" / "Models").is_dir())
            loaded = Project.load(project.project_file)
            self.assertEqual(loaded.name, "MonJeu")
            self.assertEqual(loaded.settings["mode"], "3d")
            self.assertEqual(loaded.load_scene().name, "Main")

    def test_project_scene_roundtrip(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Project.create(temp, "Test")
            scene = Scene(name="TestScene", objects=[GameObject(label="Sol")])
            project.save_scene(scene, "Scenes/Test.mo2scene")
            self.assertEqual(project.load_scene("Scenes/Test.mo2scene").objects[0].label, "Sol")

    def test_project_rejects_path_traversal(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Project.create(temp, "Test")
            with self.assertRaises(ValueError):
                project.resolve_asset("../secret.txt")
            with self.assertRaises(ValueError):
                project.scene_path("../../outside.mo2scene")

    def test_project_rejects_unknown_format_version(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Project.create(temp, "Test")
            data = json.loads(project.project_file.read_text(encoding="utf-8"))
            data["format_version"] = 999
            project.project_file.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaises(ValueError):
                Project.load(project.project_file)


class InterpreterBridgeTests(unittest.TestCase):
    def test_bridge_preserves_source_without_adding_language_name(self):
        source = {
            "famille": "personnage2d",
            "px": 12,
            "py": 34,
            "x": 64,
            "y": 80,
            "gravity": 0.5,
        }
        obj = game_object_from_interpreter(source)
        restored = interpreter_data_from_game_object(obj)
        self.assertEqual(restored, source)
        self.assertNotIn("name", restored)
        transform = obj.get_component("Transform")
        self.assertEqual(transform.properties["position"], {"x": 12, "y": 34, "z": 0})

    def test_engine_starts_with_an_empty_scene_without_project(self):
        engine = EngineSession()
        self.assertIsNone(engine.project)
        self.assertEqual(engine.active_scene.name, "Main")
        self.assertEqual(engine.active_scene.objects, [])
        obj = engine.import_interpreter_object({"famille": "personnage3d", "px": 1})
        self.assertIn(obj, engine.active_scene.objects)


if __name__ == "__main__":
    unittest.main()
