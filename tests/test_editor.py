"""Tests de l'éditeur visuel Mo2-3D."""
import os
import tempfile
import unittest
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

try:
    from PySide6.QtWidgets import QApplication, QTreeWidgetItem
    from PySide6.QtCore import Qt, QPoint
    from PySide6.QtTest import QTest
    from PySide6.QtGui import QPixmap, QImage
    from mo2_engine.editor import Mo2EditorWindow, SceneViewport
    from mo2_engine.models import Component, GameObject, Scene
    from mo2_engine.assets import import_asset
    QT_AVAILABLE = True
except ImportError:
    QT_AVAILABLE = False


@unittest.skipUnless(QT_AVAILABLE, "PySide6 n'est pas installé")
class EditorWindowTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.app = QApplication.instance() or QApplication([])

    def test_editor_starts_with_empty_scene_and_expected_panels(self):
        window = Mo2EditorWindow()
        self.assertEqual(window.session.active_scene.name, "Main")
        self.assertEqual(window.session.active_scene.objects, [])
        self.assertIsNotNone(window.viewport)
        self.assertIsNotNone(window.hierarchy_dock)
        self.assertIsNotNone(window.inspector_dock)
        self.assertIsNotNone(window.project_dock)
        self.assertIsNotNone(window.console_dock)
        self.assertIsNotNone(window.tools_dock)
        self.assertIsNotNone(window.action_import_assets)
        window.close()

    def test_add_object_updates_hierarchy_and_inspector(self):
        window = Mo2EditorWindow()
        window.add_object()
        self.assertEqual(len(window.session.active_scene.objects), 1)
        self.assertEqual(window.session.active_scene.objects[0].label, "Objet 1")
        self.assertEqual(window.hierarchy.topLevelItem(0).childCount(), 1)
        self.assertEqual(window.inspector_title.text(), "Objet 1")
        window.close()

    def test_viewport_renders_objects_in_both_modes(self):
        viewport = SceneViewport()
        obj = GameObject(label="Cube")
        obj.add_component(Component("Transform", {
            "position": {"x": 20, "y": -10, "z": 0},
            "rotation": {"x": 0, "y": 0, "z": 0},
            "size": {"x": 80, "y": 60, "z": 40},
        }))
        scene = Scene(name="Test", objects=[obj])
        viewport.resize(640, 480)
        viewport.set_scene(scene)
        viewport.set_mode("2D")
        self.assertEqual(viewport._data(obj)["w"], 80.0)
        self.assertEqual(viewport._data(obj)["h"], 60.0)
        self.assertEqual(viewport.mode, "2D")
        viewport.set_mode("3D")
        self.assertEqual(viewport.mode, "3D")
        image = QPixmap(viewport.size())
        viewport.render(image)
        self.assertFalse(image.isNull())

    def test_transform_tools_move_object_and_update_inspector_values(self):
        window = Mo2EditorWindow()
        window.resize(1100, 700)
        window.show()
        window.add_object()
        window.viewport.resize(600, 400)
        window.set_tool("move")
        QTest.mousePress(window.viewport, Qt.MouseButton.LeftButton, pos=QPoint(300, 200))
        QTest.mouseMove(window.viewport, QPoint(320, 215), 20)
        QTest.mouseRelease(window.viewport, Qt.MouseButton.LeftButton, pos=QPoint(320, 215))
        transform = window.session.active_scene.objects[0].get_component("Transform")
        self.assertAlmostEqual(transform.properties["position"]["x"], 20.0, delta=2.0)
        self.assertAlmostEqual(transform.properties["position"]["y"], 15.0, delta=2.0)
        self.assertEqual(window.viewport.active_tool, "move")
        window.set_tool("rotate")
        self.assertEqual(window.viewport.active_tool, "rotate")
        window.set_tool("scale")
        self.assertEqual(window.viewport.active_tool, "scale")
        window.close()

    def test_sprite_and_model_components_are_read_by_viewport(self):
        obj = GameObject(label="Hero")
        obj.add_component(Component("SpriteRenderer", {
            "asset_path": "Assets/Images/hero.png",
            "columns": 4, "rows": 2, "fps": 12,
        }))
        obj.add_component(Component("ModelRenderer", {"asset_path": "Assets/Models/cube.obj"}))
        data = SceneViewport._data(obj)
        self.assertEqual(data["sprite"]["columns"], 4)
        self.assertEqual(data["model"]["asset_path"], "Assets/Models/cube.obj")



    def test_imported_assets_create_sprite_and_model_objects(self):
        with tempfile.TemporaryDirectory() as directory:
            window = Mo2EditorWindow()
            window.session.create_project(directory, "ImportTest")

            obj_file = Path(directory) / "triangle.obj"
            obj_file.write_text(
                "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n",
                encoding="utf-8",
            )
            model_data = import_asset(window.session.project, obj_file)
            model_item = QTreeWidgetItem(["triangle.obj"])
            model_item.setData(0, Qt.ItemDataRole.UserRole, model_data["path"])
            window._project_item_activated(model_item, 0)
            model_object = window.session.active_scene.objects[-1]
            self.assertIsNotNone(model_object.get_component("ModelRenderer"))
            self.assertEqual(
                model_object.get_component("ModelRenderer").properties["asset_path"],
                model_data["path"],
            )

            image_file = Path(directory) / "hero.png"
            image = QImage(8, 8, QImage.Format.Format_ARGB32)
            image.fill(0xFF44AA77)
            self.assertTrue(image.save(str(image_file)))
            sprite_data = import_asset(
                window.session.project, image_file,
                sprite_columns=2, sprite_rows=2, sprite_fps=10,
            )
            sprite_item = QTreeWidgetItem(["hero.png"])
            sprite_item.setData(0, Qt.ItemDataRole.UserRole, sprite_data["path"])
            window._project_item_activated(sprite_item, 0)
            sprite_object = window.session.active_scene.objects[-1]
            sprite = sprite_object.get_component("SpriteRenderer")
            self.assertIsNotNone(sprite)
            self.assertEqual(sprite.properties["columns"], 2)
            self.assertEqual(sprite.properties["rows"], 2)
            self.assertEqual(sprite.properties["fps"], 10)
            window.close()

if __name__ == "__main__":
    unittest.main()
