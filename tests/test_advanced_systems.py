"""Tests des systèmes avancés audio, lumière, matériaux et particules."""
import unittest

from mo2_engine.advanced import (
    AudioSystem, LightingSystem, ParticleSystem,
    ensure_audio_source, ensure_light, ensure_material, ensure_particle_emitter,
)
from mo2_engine.models import Component, GameObject, Scene


def make_object(name, position=(0, 0, 0)):
    obj = GameObject(label=name)
    obj.add_component(Component("Transform", {
        "position": {"x": position[0], "y": position[1], "z": position[2]},
        "rotation": {"x": 0, "y": 0, "z": 0},
        "size": {"x": 10, "y": 10, "z": 10},
    }))
    return obj


class AdvancedComponentTests(unittest.TestCase):
    def test_audio_source_defaults_and_scene_serialization(self):
        obj = make_object("Musique")
        source = ensure_audio_source(obj)
        self.assertEqual(source.properties["volume"], 1.0)
        self.assertFalse(source.properties["loop"])
        restored = GameObject.from_dict(obj.to_dict())
        self.assertEqual(restored.get_component("AudioSource").properties["asset_path"], "")

    def test_material_defaults(self):
        material = ensure_material(make_object("Mur"))
        self.assertEqual(material.properties["base_color"], "#6b9bd2")
        self.assertEqual(material.properties["roughness"], 0.7)
        self.assertEqual(material.properties["metallic"], 0.0)

    def test_light_intensity_decreases_with_distance(self):
        lamp = make_object("Lampe", (0, 0, 0))
        ensure_light(lamp).properties.update({"range": 100, "intensity": 1})
        near = make_object("Proche", (10, 0, 0))
        far = make_object("Loin", (90, 0, 0))
        scene = Scene(objects=[lamp, near, far], settings={"ambient_light": 0.1})
        lighting = LightingSystem()
        self.assertGreater(lighting.intensity_at(scene, near), lighting.intensity_at(scene, far))

    def test_directional_light_affects_scene(self):
        lamp = make_object("Soleil")
        ensure_light(lamp).properties["kind"] = "directional"
        target = make_object("Cible", (500, 300, 100))
        scene = Scene(objects=[lamp, target], settings={"ambient_light": 0.1})
        self.assertGreater(LightingSystem().intensity_at(scene, target), 0.1)

    def test_particles_spawn_and_expire(self):
        obj = make_object("Étincelles")
        emitter = ensure_particle_emitter(obj)
        emitter.properties.update({"rate": 20, "lifetime": 0.2, "max_particles": 10})
        system = ParticleSystem(seed=1)
        scene = Scene(objects=[obj])
        system.update(scene, 0.1)
        self.assertEqual(system.count(), 2)
        system.update(scene, 0.2)
        self.assertEqual(system.count(), 0)

    def test_particle_limit_is_respected(self):
        obj = make_object("Pluie")
        ensure_particle_emitter(obj).properties.update({"rate": 10000, "max_particles": 5})
        system = ParticleSystem(seed=2)
        system.update(Scene(objects=[obj]), 0.1)
        self.assertLessEqual(system.count(), 5)


if __name__ == "__main__":
    unittest.main()
