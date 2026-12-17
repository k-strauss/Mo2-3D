"""Tests du système d'interface utilisateur de Mo2-3D."""
import unittest

from mo2_engine.engine import EngineSession
from mo2_engine.ui import UIElement, UIDocument, UISystem


class UISystemTests(unittest.TestCase):
    def make_system(self):
        canvas = UIElement(kind="canvas", name="Canvas")
        button = canvas.add(UIElement(kind="button", name="Start", text="Jouer",
                                      rect=__import__("mo2_engine.ui", fromlist=["UIRect"]).UIRect(20, 20, 160, 50)))
        toggle = canvas.add(UIElement(kind="toggle", name="Music", value=False,
                                      rect=__import__("mo2_engine.ui", fromlist=["UIRect"]).UIRect(20, 90, 160, 40)))
        slider = canvas.add(UIElement(kind="slider", name="Volume", value=0.5,
                                      minimum=0, maximum=1,
                                      rect=__import__("mo2_engine.ui", fromlist=["UIRect"]).UIRect(20, 150, 200, 30)))
        field = canvas.add(UIElement(kind="input", name="PlayerName", text="",
                                     rect=__import__("mo2_engine.ui", fromlist=["UIRect"]).UIRect(20, 200, 200, 40)))
        document = UIDocument(root=canvas)
        system = UISystem()
        system.add_document(document)
        return system, document, button, toggle, slider, field

    def test_button_click_emits_event(self):
        system, _, button, *_ = self.make_system()
        self.assertTrue(system.pointer_down(40, 40))
        self.assertTrue(system.pointer_up(40, 40))
        events = system.drain_events()
        self.assertEqual([(event.type, event.target_id) for event in events],
                         [("click", button.id)])

    def test_toggle_changes_boolean_value(self):
        system, _, _, toggle, *_ = self.make_system()
        system.pointer_down(30, 100)
        system.pointer_up(30, 100)
        self.assertTrue(toggle.value)
        self.assertEqual(system.drain_events()[-1].value, True)

    def test_slider_drag_updates_clamped_value(self):
        system, _, _, _, slider, *_ = self.make_system()
        system.pointer_down(120, 160)
        system.pointer_move(220, 160)
        system.pointer_up(220, 160)
        self.assertEqual(slider.value, 1.0)
        self.assertTrue(any(event.type == "change" and event.target_id == slider.id
                            for event in system.drain_events()))

    def test_input_focus_and_backspace(self):
        system, _, _, _, _, field = self.make_system()
        self.assertTrue(system.pointer_down(30, 210))
        self.assertTrue(system.text_input("Kayron"))
        self.assertTrue(system.key_backspace())
        self.assertEqual(field.text, "Kayro")

    def test_responsive_anchor_layout(self):
        root = UIElement(kind="canvas", name="Canvas")
        child = root.add(UIElement(kind="panel", name="Stretch",
                                   anchor_min=(0.1, 0.1), anchor_max=(0.9, 0.9),
                                   rect=__import__("mo2_engine.ui", fromlist=["UIRect"]).UIRect(0, 0, 0, 0)))
        system = UISystem()
        system.add_document(UIDocument(root=root))
        rect = system.layout(1000, 500)[child.id]
        self.assertAlmostEqual(rect.x, 100)
        self.assertAlmostEqual(rect.y, 50)
        self.assertAlmostEqual(rect.width, 800)
        self.assertAlmostEqual(rect.height, 400)

    def test_vertical_layout_group(self):
        root = UIElement(kind="canvas", name="Canvas",
                         layout={"direction": "vertical", "padding": 10, "spacing": 5})
        first = root.add(UIElement(kind="label", name="One", preferred_size=(100, 20)))
        second = root.add(UIElement(kind="button", name="Two", preferred_size=(100, 30)))
        system = UISystem()
        system.add_document(UIDocument(root=root))
        rects = system.layout(400, 300)
        self.assertEqual(rects[first.id].y, 10)
        self.assertEqual(rects[second.id].y, 35)

    def test_document_round_trip(self):
        _, document, *_ = self.make_system()
        restored = UIDocument.from_dict(document.to_dict())
        self.assertEqual(restored.name, document.name)
        self.assertEqual(restored.root.children[0].text, "Jouer")

    def test_engine_session_updates_ui_system(self):
        session = EngineSession()
        document = UIDocument()
        session.add_ui_document(document)
        session.step_runtime(1 / 60)
        self.assertEqual(session.ui.documents, [document])
        self.assertTrue(session.remove_ui_document(document.name))


if __name__ == "__main__":
    unittest.main()
