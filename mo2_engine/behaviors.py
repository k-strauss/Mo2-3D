"""Comportements sûrs et déclaratifs pour les objets Mo2-3D.

Les actions sont des données JSON : aucun code arbitraire n'est exécuté.
"""
from __future__ import annotations

import math
from typing import Any

from .models import Component, GameObject, Scene


def ensure_behavior(obj: GameObject) -> Component:
    component = obj.get_component("Behavior")
    if component is None:
        component = obj.add_component(Component("Behavior", {
            "enabled": True,
            "on_start": [],
            "on_update": [],
            "on_collision": [],
        }))
    return component


class BehaviorSystem:
    """Exécute les actions déclaratives on_start, on_update et on_collision."""

    def __init__(self) -> None:
        self._started: set[str] = set()

    @staticmethod
    def _transform(obj: GameObject) -> dict[str, Any]:
        component = obj.get_component("Transform")
        if component is None:
            component = obj.add_component(Component("Transform", {
                "position": {"x": 0.0, "y": 0.0, "z": 0.0},
                "rotation": {"x": 0.0, "y": 0.0, "z": 0.0},
                "size": {"x": 1.0, "y": 1.0, "z": 1.0},
            }))
        return component.properties

    def _run_actions(self, obj: GameObject, actions: list[dict[str, Any]],
                     objects: dict[str, GameObject], dt: float) -> None:
        transform = self._transform(obj)
        for action in actions:
            kind = action.get("type")
            if kind == "move":
                velocity = action.get("velocity", {})
                position = transform.setdefault("position", {})
                for axis in ("x", "y", "z"):
                    position[axis] = float(position.get(axis, 0.0)) + float(velocity.get(axis, 0.0)) * dt
            elif kind == "rotate":
                rotation = transform.setdefault("rotation", {})
                rotation["z"] = float(rotation.get("z", 0.0)) + float(action.get("speed", 0.0)) * dt
            elif kind == "follow":
                target = objects.get(str(action.get("target_id", "")))
                if target is None or target.id == obj.id:
                    continue
                target_position = self._transform(target).get("position", {})
                position = transform.setdefault("position", {})
                speed = max(0.0, float(action.get("speed", 1.0)))
                delta = [float(target_position.get(axis, 0.0)) - float(position.get(axis, 0.0)) for axis in ("x", "y", "z")]
                distance = math.sqrt(sum(value * value for value in delta))
                if distance > 1e-9:
                    step = min(distance, speed * dt)
                    for axis, value in zip(("x", "y", "z"), delta):
                        position[axis] = float(position.get(axis, 0.0)) + value / distance * step
            elif kind == "set_active":
                obj.active = bool(action.get("value", True))
            elif kind == "set_visible":
                renderer = obj.get_component("SpriteRenderer") or obj.get_component("ModelRenderer")
                if renderer:
                    renderer.properties["visible"] = bool(action.get("value", True))

    def update(self, scene: Scene, delta_time: float, collisions=()) -> None:
        dt = max(0.0, min(float(delta_time), 0.25))
        objects = {obj.id: obj for obj in scene.objects}
        for obj in scene.objects:
            if not obj.active:
                continue
            component = obj.get_component("Behavior")
            if component is None or not component.enabled or not component.properties.get("enabled", True):
                continue
            props = component.properties
            if obj.id not in self._started:
                self._started.add(obj.id)
                self._run_actions(obj, props.get("on_start", []), objects, 0.0)
            self._run_actions(obj, props.get("on_update", []), objects, dt)
        for collision in collisions:
            for object_id, other_id in ((collision.object_a, collision.object_b),
                                        (collision.object_b, collision.object_a)):
                obj = objects.get(object_id)
                if obj is None or not obj.active:
                    continue
                component = obj.get_component("Behavior")
                if component and component.enabled and component.properties.get("enabled", True):
                    actions = component.properties.get("on_collision", [])
                    for action in actions:
                        action = dict(action)
                        action.setdefault("other_id", other_id)
                        self._run_actions(obj, [action], objects, dt)
