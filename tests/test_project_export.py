"""Tests de validation et d'export de projets (phase 9)."""
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile

from mo2_engine import Project, Scene, GameObject, Component
from mo2_engine.export import export_project, validate_project


class ProjectExportTests(unittest.TestCase):
    def test_valid_project_exports_project_scene_and_assets(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "Game"
            project = Project.create(root, "Game")
            asset = root / "Assets" / "Textures" / "hero.png"
            asset.parent.mkdir(parents=True, exist_ok=True)
            asset.write_bytes(b"fake-image")
            scene = Scene(objects=[
                GameObject(label="Hero", components=[
                    Component("Sprite", {"asset_path": "Assets/Textures/hero.png"})
                ])
            ])
            project.save_scene(scene)
            self.assertEqual(validate_project(project), [])
            destination = Path(temp) / "Game-export.zip"
            exported = export_project(project, destination)
            self.assertTrue(exported.is_file())
            self.assertEqual(exported.name, destination.name)
            with ZipFile(destination) as archive:
                names = set(archive.namelist())
            self.assertIn("Game.mo2proj", names)
            self.assertIn("Scenes/Main.mo2scene", names)
            self.assertIn("Assets/Textures/hero.png", names)
            self.assertFalse(any("Builds/" in name for name in names))

    def test_validation_reports_missing_asset(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Project.create(temp, "Game")
            project.save_scene(Scene(objects=[
                GameObject(components=[
                    Component("Sprite", {"asset_path": "Assets/absent.png"})
                ])
            ]))
            errors = validate_project(project)
            self.assertTrue(any("Ressource introuvable" in error for error in errors))
            with self.assertRaises(ValueError):
                export_project(project, Path(temp) / "invalid.zip")

    def test_validation_reports_missing_default_scene(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Project.create(temp, "Game")
            project.scene_path().unlink()
            self.assertTrue(any("Scène principale introuvable" in error
                                for error in validate_project(project)))

    def test_export_skips_external_symlink(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "Game"
            project = Project.create(root, "Game")
            outside = Path(temp) / "private.txt"
            outside.write_text("private", encoding="utf-8")
            link = root / "Assets" / "Textures" / "outside.txt"
            try:
                link.symlink_to(outside)
            except (OSError, NotImplementedError):
                self.skipTest("Les liens symboliques ne sont pas disponibles ici.")
            destination = Path(temp) / "Game-safe.zip"
            export_project(project, destination)
            with ZipFile(destination) as archive:
                self.assertNotIn("Assets/Textures/outside.txt", archive.namelist())

    def test_export_requires_zip_extension(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Project.create(temp, "Game")
            with self.assertRaises(ValueError):
                export_project(project, Path(temp) / "Game.tar")


if __name__ == "__main__":
    unittest.main()
