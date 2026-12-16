"""Tests du pipeline d'import de ressources."""
import json
import tempfile
import unittest
from pathlib import Path

from mo2_engine.assets import classify_asset, import_asset, load_obj_mesh, validate_asset
from mo2_engine.project import Project


class AssetPipelineTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.project = Project.create(self.root / "project", "TestAssets")
        self.source = self.root / "triangle.obj"
        self.source.write_text(
            "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n",
            encoding="utf-8",
        )

    def tearDown(self):
        self.temp.cleanup()

    def test_classifies_and_reads_obj_mesh(self):
        self.assertEqual(classify_asset(self.source), "model3d")
        mesh = load_obj_mesh(self.source)
        self.assertEqual(len(mesh["vertices"]), 3)
        self.assertEqual(mesh["faces"], [(0, 1, 2)])
        self.assertEqual(validate_asset(self.source)["extension"], ".obj")

    def test_import_copies_obj_and_writes_manifest(self):
        metadata = import_asset(self.project, self.source)
        imported = self.project.resolve_asset(metadata["path"])
        manifest = imported.with_suffix(imported.suffix + ".mo2asset")
        self.assertTrue(imported.is_file())
        self.assertTrue(manifest.is_file())
        saved = json.loads(manifest.read_text(encoding="utf-8"))
        self.assertEqual(saved["kind"], "model3d")
        self.assertEqual(saved["path"], metadata["path"])

    def test_imported_image_metadata_contains_spritesheet_settings(self):
        image = self.root / "dummy.png"
        image.write_bytes(b"not decoded by asset core")
        metadata = import_asset(
            self.project, image, sprite_columns=4, sprite_rows=2, sprite_fps=15
        )
        self.assertEqual(metadata["spritesheet"], {
            "columns": 4, "rows": 2, "frame_count": 8, "fps": 15,
        })

    def test_rejects_obj_with_invalid_face_indices(self):
        invalid = self.root / "invalid.obj"
        invalid.write_text("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 9\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "hors limites"):
            validate_asset(invalid)


if __name__ == "__main__":
    unittest.main()
