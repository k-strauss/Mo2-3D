"""Tests du système physique et des collisions Mo2-3D."""
import unittest

from mo2_engine.models import Component, GameObject, Scene
from mo2_engine.physics import PhysicsWorld, ensure_physics_components


def make_body(label, position, size=(1, 1, 1), *, static=False, gravity=True,
              velocity=None, restitution=0.0):
    obj = GameObject(label=label)
    obj.add_component(Component("Transform", {
        "position": dict(zip(("x", "y", "z"), position)),
        "rotation": {"x": 0, "y": 0, "z": 0},
        "size": dict(zip(("x", "y", "z"), size)),
    }))
    body, collider = ensure_physics_components(obj)
    body.properties.update({
        "is_static": static,
        "use_gravity": gravity,
        "mass": 1.0,
        "friction": 0.0,
        "restitution": restitution,
        "drag": 0.0,
        "linear_velocity": dict(zip(("x", "y", "z"), velocity or (0, 0, 0))),
    })
    return obj


class PhysicsWorldTests(unittest.TestCase):
    def test_gravity_accelerates_dynamic_body(self):
        obj = make_body("Joueur", (0, 0, 0))
        scene = Scene(objects=[obj])
        world = PhysicsWorld(gravity=(0, 10, 0))
        world.step(scene, 0.1)
        transform = obj.get_component("Transform").properties
        velocity = obj.get_component("Rigidbody").properties["linear_velocity"]
        self.assertGreater(velocity["y"], 0)
        self.assertGreater(transform["position"]["y"], 0)

    def test_static_body_does_not_move(self):
        obj = make_body("Sol", (0, 5, 0), static=True)
        scene = Scene(objects=[obj])
        PhysicsWorld(gravity=(0, 10, 0)).step(scene, 0.2)
        self.assertEqual(obj.get_component("Transform").properties["position"]["y"], 5)

    def test_collision_prevents_dynamic_body_from_crossing_static_floor(self):
        player = make_body("Joueur", (0, 0, 0), velocity=(0, 8, 0))
        floor = make_body("Sol", (0, 1, 0), size=(10, 1, 10), static=True, gravity=False)
        scene = Scene(objects=[player, floor])
        world = PhysicsWorld(gravity=(0, 0, 0))
        events = world.step(scene, 0.1)
        self.assertTrue(events)
        self.assertGreaterEqual(
            player.get_component("Transform").properties["position"]["y"], -0.001
        )
        self.assertLessEqual(
            player.get_component("Transform").properties["position"]["y"], 0.001
        )

    def test_restitution_bounces_from_static_surface(self):
        player = make_body("Balle", (0, 0, 0), velocity=(0, 8, 0), restitution=1.0)
        floor = make_body("Sol", (0, 1, 0), size=(10, 1, 10), static=True, gravity=False)
        world = PhysicsWorld(gravity=(0, 0, 0))
        world.step(Scene(objects=[player, floor]), 0.1)
        velocity = player.get_component("Rigidbody").properties["linear_velocity"]["y"]
        self.assertLess(velocity, 0)

    def test_trigger_reports_contact_without_blocking(self):
        a = make_body("A", (0, 0, 0))
        b = make_body("B", (0, 0, 0), static=True, gravity=False)
        b.get_component("BoxCollider").properties["is_trigger"] = True
        scene = Scene(objects=[a, b])
        events = PhysicsWorld(gravity=(0, 0, 0)).step(scene, 1 / 60)
        self.assertTrue(events)
        self.assertEqual(a.get_component("Transform").properties["position"]["x"], 0)

    def test_disabled_collider_does_not_report_contacts(self):
        a = make_body("A", (0, 0, 0))
        b = make_body("B", (0, 0, 0), static=True, gravity=False)
        b.get_component("BoxCollider").properties["enabled"] = False
        events = PhysicsWorld(gravity=(0, 0, 0)).step(Scene(objects=[a, b]), 1 / 60)
        self.assertEqual(events, [])


if __name__ == "__main__":
    unittest.main()
