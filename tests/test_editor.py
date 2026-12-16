"""Tests de l'éditeur visuel Mo2-3D."""
import os
import unittest

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

try:
    from PySide6.QtWidgets import QApplication
    from PySide6.QtGui import QPixmap
    from mo2_engine.editor import Mo2EditorWindow, SceneViewport
    from mo2_engine.models import Component, GameObject, Scene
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


if __name__ == "__main__":
    unittest.main()
