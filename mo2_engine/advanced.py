"""Audio, éclairage, matériaux et particules pour Mo2-3D."""
from __future__ import annotations

import math
import random
from pathlib import Path
from typing import Any

from .models import Component, GameObject, Scene


def _ensure(obj: GameObject, kind: str, defaults: dict[str, Any]) -> Component:
    component = obj.get_component(kind)
    if component is None:
        component = obj.add_component(Component(kind, dict(defaults)))
    return component


def ensure_audio_source(obj: GameObject) -> Component:
    return _ensure(obj, "AudioSource", {
        "asset_path": "", "volume": 1.0, "loop": False,
        "autoplay": False, "spatial": False, "enabled": True,
    })


def ensure_light(obj: GameObject) -> Component:
    return _ensure(obj, "Light", {
        "kind": "point", "color": "#fff0c2", "intensity": 1.0,
        "range": 250.0, "enabled": True, "shadows": False,
    })


def ensure_material(obj: GameObject) -> Component:
    return _ensure(obj, "Material", {
        "base_color": "#6b9bd2", "texture_path": "",
        "metallic": 0.0, "roughness": 0.7, "emissive": 0.0,
        "opacity": 1.0,
    })


def ensure_particle_emitter(obj: GameObject) -> Component:
    return _ensure(obj, "ParticleEmitter", {
        "enabled": True, "rate": 20.0, "lifetime": 1.5,
        "speed": 45.0, "size": 4.0, "color": "#ff9b38",
        "spread": 35.0, "max_particles": 300,
    })


class AudioSystem:
    """Lecture audio optionnelle via pygame.mixer, avec échec gracieux sans périphérique."""

    def __init__(self) -> None:
        self._sounds: dict[str, Any] = {}
        self._channels: dict[str, Any] = {}
        self.available = False

    def _mixer(self):
        try:
            import pygame
            if not pygame.mixer.get_init():
                pygame.mixer.init()
            self.available = True
            return pygame.mixer
        except Exception:
            self.available = False
            return None

    def play(self, object_id: str, asset_path: str | Path, *, volume: float = 1.0,
             loop: bool = False) -> bool:
        mixer = self._mixer()
        path = str(Path(asset_path))
        if mixer is None or not Path(path).is_file():
            return False
        try:
            sound = self._sounds.get(path)
            if sound is None:
                sound = mixer.Sound(path)
                self._sounds[path] = sound
            sound.set_volume(max(0.0, min(1.0, float(volume))))
            channel = sound.play(loops=-1 if loop else 0)
            if channel is None:
                return False
            self._channels[object_id] = channel
            return True
        except Exception:
            return False

    def pause(self, object_id: str) -> None:
        channel = self._channels.get(object_id)
        if channel is not None:
            channel.pause()

    def resume(self, object_id: str) -> None:
        channel = self._channels.get(object_id)
        if channel is not None:
            channel.unpause()

    def stop(self, object_id: str) -> None:
        channel = self._channels.pop(object_id, None)
        if channel is not None:
            channel.stop()

    def set_volume(self, object_id: str, volume: float) -> None:
        channel = self._channels.get(object_id)
        if channel is not None:
            channel.set_volume(max(0.0, min(1.0, float(volume))))


class LightingSystem:
    """Éclairage d'aperçu diffus + lumières ponctuelles et directionnelles simples."""

    def ambient(self, scene: Scene) -> float:
        try:
            return max(0.0, min(1.0, float(scene.settings.get("ambient_light", 0.35))))
        except (TypeError, ValueError):
            return 0.35

    def lights(self, scene: Scene) -> list[tuple[GameObject, dict[str, Any]]]:
        result = []
        for obj in scene.objects:
            component = obj.get_component("Light")
            if obj.active and component and component.enabled and component.properties.get("enabled", True):
                result.append((obj, component.properties))
        return result

    def intensity_at(self, scene: Scene, target: GameObject) -> float:
        transform = target.get_component("Transform")
        target_pos = (transform.properties.get("position", {}) if transform else {})
        ambient = self.ambient(scene)
        total = ambient
        for light_obj, props in self.lights(scene):
            if props.get("kind", "point") == "directional":
                total += max(0.0, float(props.get("intensity", 1.0))) * 0.35
                continue
            light_transform = light_obj.get_component("Transform")
            light_pos = light_transform.properties.get("position", {}) if light_transform else {}
            distance = math.sqrt(sum(
                (float(target_pos.get(axis, 0.0)) - float(light_pos.get(axis, 0.0))) ** 2
                for axis in ("x", "y", "z")
            ))
            radius = max(0.001, float(props.get("range", 250.0)))
            attenuation = max(0.0, 1.0 - distance / radius)
            total += max(0.0, float(props.get("intensity", 1.0))) * attenuation * attenuation
        return max(0.08, min(1.8, total))


class ParticleSystem:
    """Émetteur particulaire léger, à état runtime non sérialisé."""

    def __init__(self, seed: int | None = None) -> None:
        self._random = random.Random(seed)
        self._particles: dict[str, list[dict[str, float]]] = {}
        self._carry: dict[str, float] = {}

    def update(self, scene: Scene, delta_time: float) -> None:
        dt = max(0.0, min(float(delta_time), 0.25))
        active_ids = set()
        for obj in scene.objects:
            component = obj.get_component("ParticleEmitter")
            if not obj.active or component is None:
                continue
            active_ids.add(obj.id)
            props = component.properties
            particles = self._particles.setdefault(obj.id, [])
            lifetime = max(0.01, float(props.get("lifetime", 1.5)))
            rate = max(0.0, float(props.get("rate", 20.0)))
            limit = max(1, min(5000, int(props.get("max_particles", 300))))
            emitting = component.enabled and bool(props.get("enabled", True))
            if emitting:
                self._carry[obj.id] = min(
                    float(limit), self._carry.get(obj.id, 0.0) + rate * dt
                )
                count = min(int(self._carry[obj.id]), max(0, limit - len(particles)))
                self._carry[obj.id] -= count
            else:
                count = 0
            for _ in range(count):
                angle = self._random.uniform(-math.pi, math.pi)
                speed = max(0.0, float(props.get("speed", 45.0)))
                spread = math.radians(max(0.0, min(180.0, float(props.get("spread", 35.0)))))
                angle = self._random.uniform(-spread, spread) if spread else angle
                particles.append({
                    "x": self._random.uniform(-2.0, 2.0),
                    "y": self._random.uniform(-2.0, 2.0),
                    "vx": math.sin(angle) * speed,
                    "vy": -abs(math.cos(angle) * speed),
                    "age": 0.0, "life": lifetime,
                })
            for particle in particles:
                particle["age"] += dt
                particle["x"] += particle["vx"] * dt
                particle["y"] += particle["vy"] * dt
                particle["vy"] += 35.0 * dt
            particles[:] = [p for p in particles if p["age"] < p["life"]]
        for object_id in list(self._particles):
            if object_id not in active_ids and not scene.find_object(object_id):
                self._particles.pop(object_id, None)
                self._carry.pop(object_id, None)

    def particles_for(self, object_id: str) -> list[dict[str, float]]:
        return list(self._particles.get(object_id, ()))

    def count(self) -> int:
        return sum(len(items) for items in self._particles.values())
