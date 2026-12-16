"""Système d'animations à pistes et images clés pour Mo2-3D."""
from __future__ import annotations

from dataclasses import dataclass
from typing import Any

from .models import Component, GameObject, Scene


_ALLOWED_PATHS = {
    "position.x": ("Transform", "position", "x"),
    "position.y": ("Transform", "position", "y"),
    "position.z": ("Transform", "position", "z"),
    "rotation.x": ("Transform", "rotation", "x"),
    "rotation.y": ("Transform", "rotation", "y"),
    "rotation.z": ("Transform", "rotation", "z"),
    "size.x": ("Transform", "size", "x"),
    "size.y": ("Transform", "size", "y"),
    "size.z": ("Transform", "size", "z"),
    "frame": ("SpriteRenderer", None, "frame"),
}


@dataclass
class _Playback:
    clip: str
    elapsed: float = 0.0
    loop: bool = True


def ensure_animator(obj: GameObject) -> Component:
    component = obj.get_component("Animator")
    if component is None:
        component = obj.add_component(Component("Animator", {
            "clips": {}, "playing": None, "speed": 1.0, "enabled": True
        }))
    return component


class AnimationSystem:
    """Interpolation linéaire de pistes numériques stockées dans Animator.clips."""

    def __init__(self) -> None:
        self._playing: dict[str, _Playback] = {}

    @staticmethod
    def _read(obj: GameObject, path: str) -> float:
        component_type, group, key = _ALLOWED_PATHS[path]
        component = obj.get_component(component_type)
        if component is None:
            return 0.0
        if group is None:
            return float(component.properties.get(key, 0.0))
        return float(component.properties.get(group, {}).get(key, 0.0))

    @staticmethod
    def _write(obj: GameObject, path: str, value: float) -> None:
        component_type, group, key = _ALLOWED_PATHS[path]
        component = obj.get_component(component_type)
        if component is None:
            if component_type == "SpriteRenderer":
                component = obj.add_component(Component("SpriteRenderer", {"frame": 0}))
            else:
                component = obj.add_component(Component("Transform", {
                    "position": {"x": 0.0, "y": 0.0, "z": 0.0},
                    "rotation": {"x": 0.0, "y": 0.0, "z": 0.0},
                    "size": {"x": 1.0, "y": 1.0, "z": 1.0},
                }))
        if group is None:
            component.properties[key] = max(0, int(round(value))) if key == "frame" else float(value)
        else:
            component.properties.setdefault(group, {})[key] = float(value)

    def play(self, obj: GameObject, clip_name: str, *, loop: bool | None = None) -> None:
        animator = ensure_animator(obj)
        clips = animator.properties.get("clips", {})
        if clip_name not in clips:
            raise KeyError(f"Animation inconnue : {clip_name}")
        clip = clips[clip_name]
        self._playing[obj.id] = _Playback(
            clip_name, 0.0, bool(clip.get("loop", True) if loop is None else loop)
        )
        animator.properties["playing"] = clip_name

    def stop(self, obj: GameObject) -> None:
        self._playing.pop(obj.id, None)
        animator = obj.get_component("Animator")
        if animator:
            animator.properties["playing"] = None

    def update(self, scene: Scene, delta_time: float) -> None:
        dt = max(0.0, min(float(delta_time), 0.25))
        objects = {obj.id: obj for obj in scene.objects if obj.active}
        for object_id, playback in list(self._playing.items()):
            obj = objects.get(object_id)
            if obj is None:
                self._playing.pop(object_id, None)
                continue
            animator = ensure_animator(obj)
            if not animator.enabled or not animator.properties.get("enabled", True):
                continue
            clip = animator.properties.get("clips", {}).get(playback.clip)
            if not isinstance(clip, dict):
                self.stop(obj)
                continue
            duration = max(0.0, float(clip.get("duration", 0.0)))
            speed = max(0.0, float(animator.properties.get("speed", 1.0)))
            playback.elapsed += dt * speed
            if duration > 0 and playback.elapsed >= duration:
                if playback.loop:
                    playback.elapsed %= duration
                else:
                    playback.elapsed = duration
            for track in clip.get("tracks", []):
                path = track.get("path")
                if path not in _ALLOWED_PATHS:
                    continue
                keys = sorted(track.get("keys", []), key=lambda item: float(item.get("time", 0)))
                if not keys:
                    continue
                if playback.elapsed <= float(keys[0].get("time", 0)):
                    value = float(keys[0]["value"])
                elif playback.elapsed >= float(keys[-1].get("time", 0)):
                    value = float(keys[-1]["value"])
                else:
                    value = float(keys[0]["value"])
                    for left, right in zip(keys, keys[1:]):
                        t0, t1 = float(left["time"]), float(right["time"])
                        if t0 <= playback.elapsed <= t1:
                            ratio = 0.0 if t1 <= t0 else (playback.elapsed - t0) / (t1 - t0)
                            value = float(left["value"]) + (float(right["value"]) - float(left["value"])) * ratio
                            break
                self._write(obj, path, value)
            if duration <= 0 or (not playback.loop and playback.elapsed >= duration):
                self.stop(obj)
