"""Tests des animations et comportements du moteur Mo2-3D."""
import unittest

from mo2_engine.models import Component, GameObject, Scene
from mo2_engine.animation import AnimationSystem, ensure_animator
from mo2_engine.physics import CollisionEvent
from mo2_engine.behaviors import BehaviorSystem, ensure_behavior


def make_object(name="Objet"):
    obj = GameObject(label=name)
    obj.add_component(Component("Transform", {
        "position": {"x": 0.0, "y": 0.0, "z": 0.0},
        "rotation": {"x": 0.0, "y": 0.0, "z": 0.0},
        "size": {"x": 10.0, "y": 10.0, "z": 10.0},
    }))
    return obj


class AnimationSystemTests(unittest.TestCase):
    def test_interpolates_position_between_keyframes(self):
        obj = make_object()
        animator = ensure_animator(obj)
        animator.properties["clips"]["move"] = {
            "duration": 2.0, "loop": False,
            "tracks": [{"path": "position.x", "keys": [
                {"time": 0.0, "value": 0.0}, {"time": 2.0, "value": 100.0}
            ]}]
        }
        system = AnimationSystem()
        system.play(obj, "move")
        system.update(Scene(objects=[obj]), 1.0)
        self.assertAlmostEqual(obj.get_component("Transform").properties["position"]["x"], 50.0)

    def test_non_looping_animation_stops_at_last_keyframe(self):
        obj = make_object()
        animator = ensure_animator(obj)
        animator.properties["clips"]["turn"] = {
            "duration": 1.0, "loop": False,
            "tracks": [{"path": "rotation.z", "keys": [
                {"time": 0.0, "value": 0.0}, {"time": 1.0, "value": 90.0}
            ]}]
        }
        system = AnimationSystem()
        system.play(obj, "turn")
        system.update(Scene(objects=[obj]), 1.5)
        self.assertEqual(obj.get_component("Transform").properties["rotation"]["z"], 90.0)
        self.assertIsNone(animator.properties["playing"])

    def test_unknown_animation_path_is_ignored(self):
        obj = make_object()
        animator = ensure_animator(obj)
        animator.properties["clips"]["bad"] = {
            "duration": 1.0, "tracks": [{"path": "__import__", "keys": [
                {"time": 0.0, "value": 1}, {"time": 1.0, "value": 2}
            ]}]
        }
        system = AnimationSystem()
        system.play(obj, "bad")
        system.update(Scene(objects=[obj]), 0.5)
        self.assertEqual(obj.get_component("Transform").properties["position"]["x"], 0.0)


class BehaviorSystemTests(unittest.TestCase):
    def test_move_behavior_uses_velocity_and_delta_time(self):
        obj = make_object()
        ensure_behavior(obj).properties["on_update"] = [{
            "type": "move", "velocity": {"x": 10.0, "y": -2.0, "z": 0.0}
        }]
        BehaviorSystem().update(Scene(objects=[obj]), 0.5)
        position = obj.get_component("Transform").properties["position"]
        self.assertAlmostEqual(position["x"], 5.0)
        self.assertAlmostEqual(position["y"], -1.0)

    def test_rotate_behavior_updates_rotation(self):
        obj = make_object()
        ensure_behavior(obj).properties["on_update"] = [{"type": "rotate", "speed": 90.0}]
        BehaviorSystem().update(Scene(objects=[obj]), 0.5)
        self.assertAlmostEqual(obj.get_component("Transform").properties["rotation"]["z"], 45.0)

    def test_follow_behavior_moves_towards_target(self):
        follower, target = make_object("Suiveur"), make_object("Cible")
        target.get_component("Transform").properties["position"]["x"] = 10.0
        ensure_behavior(follower).properties["on_update"] = [{
            "type": "follow", "target_id": target.id, "speed": 4.0
        }]
        BehaviorSystem().update(Scene(objects=[follower, target]), 1.0)
        self.assertAlmostEqual(follower.get_component("Transform").properties["position"]["x"], 4.0)

    def test_collision_event_runs_collision_actions(self):
        first, second = make_object("A"), make_object("B")
        ensure_behavior(first).properties["on_collision"] = [{
            "type": "move", "velocity": {"x": 2.0, "y": 0.0, "z": 0.0}
        }]
        event = CollisionEvent(first.id, second.id, (1.0, 0.0, 0.0), 0.5)
        BehaviorSystem().update(Scene(objects=[first, second]), 0.5, [event])
        self.assertAlmostEqual(first.get_component("Transform").properties["position"]["x"], 1.0)

    def test_start_actions_run_once(self):
        obj = make_object()
        ensure_behavior(obj).properties["on_start"] = [{"type": "set_active", "value": False}]
        system = BehaviorSystem()
        scene = Scene(objects=[obj])
        system.update(scene, 0.1)
        system.update(scene, 0.1)
        self.assertFalse(obj.active)


if __name__ == "__main__":
    unittest.main()
