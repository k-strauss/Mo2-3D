"""Physique déterministe légère pour les scènes Mo2-3D.

Ce module fournit une simulation AABB sans dépendance graphique : gravité,
intégration de vitesse, frottement, restitution et résolution de contacts.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Any

from .models import Component, GameObject, Scene


@dataclass(frozen=True)
class CollisionEvent:
    object_a: str
    object_b: str
    normal: tuple[float, float, float]
    penetration: float


def _vector(properties: dict[str, Any], key: str, defaults: dict[str, float]) -> dict[str, float]:
    value = properties.get(key, {})
    if not isinstance(value, dict):
        value = {}
    return {axis: float(value.get(axis, defaults[axis])) for axis in ("x", "y", "z")}


def ensure_physics_components(obj: GameObject) -> tuple[Component, Component]:
    """Ajoute les composants Rigidbody et BoxCollider s'ils sont absents."""
    body = obj.get_component("Rigidbody")
    if body is None:
        body = obj.add_component(Component("Rigidbody", {
            "mass": 1.0, "use_gravity": True, "is_static": False,
            "linear_velocity": {"x": 0.0, "y": 0.0, "z": 0.0},
            "friction": 0.15, "restitution": 0.0, "drag": 0.0,
        }))
    collider = obj.get_component("BoxCollider")
    if collider is None:
        collider = obj.add_component(Component("BoxCollider", {
            "enabled": True, "is_trigger": False,
            "size": {"x": 1.0, "y": 1.0, "z": 1.0},
            "offset": {"x": 0.0, "y": 0.0, "z": 0.0},
        }))
    return body, collider


class PhysicsWorld:
    """Simulation AABB en unités de scène, avec gravité sur l'axe Y."""

    def __init__(self, gravity: tuple[float, float, float] = (0.0, 9.81, 0.0),
                 *, max_substep: float = 1.0 / 60.0) -> None:
        self.gravity = tuple(float(v) for v in gravity)
        self.max_substep = max(1e-4, float(max_substep))
        self.last_collisions: list[CollisionEvent] = []

    @staticmethod
    def _body(obj: GameObject) -> Component | None:
        body = obj.get_component("Rigidbody")
        return body if body and body.enabled else None

    @staticmethod
    def _collider(obj: GameObject) -> Component | None:
        collider = obj.get_component("BoxCollider")
        return collider if collider and collider.enabled and collider.properties.get("enabled", True) else None

    @staticmethod
    def _transform(obj: GameObject) -> Component:
        transform = obj.get_component("Transform")
        if transform is None:
            transform = obj.add_component(Component("Transform", {
                "position": {"x": 0.0, "y": 0.0, "z": 0.0},
                "rotation": {"x": 0.0, "y": 0.0, "z": 0.0},
                "size": {"x": 1.0, "y": 1.0, "z": 1.0},
            }))
        return transform

    def _bounds(self, obj: GameObject) -> tuple[list[float], list[float]]:
        transform = self._transform(obj).properties
        position = _vector(transform, "position", {"x": 0.0, "y": 0.0, "z": 0.0})
        size = _vector(transform, "size", {"x": 1.0, "y": 1.0, "z": 1.0})
        collider = self._collider(obj)
        cp = collider.properties if collider else {}
        offset = _vector(cp, "offset", {"x": 0.0, "y": 0.0, "z": 0.0})
        csize = _vector(cp, "size", size)
        # Par défaut, le collider suit les dimensions du Transform.
        if collider is None or "size" not in cp:
            csize = size
        center = [position[a] + offset[a] for a in ("x", "y", "z")]
        half = [max(0.001, abs(csize[a])) / 2 for a in ("x", "y", "z")]
        return ([center[i] - half[i] for i in range(3)],
                [center[i] + half[i] for i in range(3)])

    @staticmethod
    def _overlap(a_min: list[float], a_max: list[float],
                 b_min: list[float], b_max: list[float]):
        overlaps = [min(a_max[i], b_max[i]) - max(a_min[i], b_min[i]) for i in range(3)]
        if any(value <= 0 for value in overlaps):
            return None
        axis = min(range(3), key=lambda i: overlaps[i])
        return axis, overlaps[axis]

    def _resolve(self, a: GameObject, b: GameObject, overlap) -> CollisionEvent:
        axis, depth = overlap
        amin, amax = self._bounds(a)
        bmin, bmax = self._bounds(b)
        ac = (amin[axis] + amax[axis]) / 2
        bc = (bmin[axis] + bmax[axis]) / 2
        sign = -1.0 if ac < bc else 1.0
        ba, bb = self._body(a), self._body(b)
        pa = self._transform(a).properties["position"]
        pb = self._transform(b).properties["position"]
        static_a = ba is None or ba.properties.get("is_static", False)
        static_b = bb is None or bb.properties.get("is_static", False)
        inv_a = 0.0 if static_a else 1.0 / max(1e-6, float(ba.properties.get("mass", 1.0)))
        inv_b = 0.0 if static_b else 1.0 / max(1e-6, float(bb.properties.get("mass", 1.0)))
        total = inv_a + inv_b
        if total > 0:
            axes = ("x", "y", "z")
            if inv_a:
                pa[axes[axis]] = float(pa.get(axes[axis], 0.0)) + sign * depth * inv_a / total
            if inv_b:
                pb[axes[axis]] = float(pb.get(axes[axis], 0.0)) - sign * depth * inv_b / total
            va = ba.properties.setdefault("linear_velocity", {"x": 0.0, "y": 0.0, "z": 0.0}) if ba else {}
            vb = bb.properties.setdefault("linear_velocity", {"x": 0.0, "y": 0.0, "z": 0.0}) if bb else {}
            av, bv = float(va.get(axes[axis], 0.0)), float(vb.get(axes[axis], 0.0))
            relative = (av - bv) * sign
            if relative > 0:
                restitution = min(float(ba.properties.get("restitution", 0.0)) if ba else 0.0,
                                  float(bb.properties.get("restitution", 0.0)) if bb else 0.0)
                impulse = (1.0 + max(0.0, min(1.0, restitution))) * relative / total
                if inv_a: va[axes[axis]] = av - sign * impulse * inv_a
                if inv_b: vb[axes[axis]] = bv + sign * impulse * inv_b
                friction = max(float(ba.properties.get("friction", 0.0)) if ba else 0.0,
                               float(bb.properties.get("friction", 0.0)) if bb else 0.0)
                for other in range(3):
                    if other == axis: continue
                    key = axes[other]
                    if inv_a: va[key] = float(va.get(key, 0.0)) * max(0.0, 1.0 - friction * 0.1)
                    if inv_b: vb[key] = float(vb.get(key, 0.0)) * max(0.0, 1.0 - friction * 0.1)
        normal = [0.0, 0.0, 0.0]
        normal[axis] = sign
        return CollisionEvent(a.id, b.id, tuple(normal), depth)

    def step(self, scene: Scene, delta_time: float) -> list[CollisionEvent]:
        """Avance la scène ; découpe le temps pour stabiliser les contacts."""
        remaining = max(0.0, min(float(delta_time), 0.25))
        events: list[CollisionEvent] = []
        while remaining > 1e-9:
            dt = min(remaining, self.max_substep)
            remaining -= dt
            objects = [obj for obj in scene.objects if obj.active]
            for obj in objects:
                body = self._body(obj)
                if body is None or body.properties.get("is_static", False):
                    continue
                props = body.properties
                velocity = props.setdefault("linear_velocity", {"x": 0.0, "y": 0.0, "z": 0.0})
                if props.get("use_gravity", True):
                    for i, axis in enumerate(("x", "y", "z")):
                        velocity[axis] = float(velocity.get(axis, 0.0)) + self.gravity[i] * dt
                drag = max(0.0, float(props.get("drag", 0.0)))
                damping = max(0.0, 1.0 - drag * dt)
                transform = self._transform(obj).properties
                position = transform.setdefault("position", {"x": 0.0, "y": 0.0, "z": 0.0})
                for axis in ("x", "y", "z"):
                    velocity[axis] = float(velocity.get(axis, 0.0)) * damping
                    position[axis] = float(position.get(axis, 0.0)) + velocity[axis] * dt
            for i, a in enumerate(objects):
                if self._collider(a) is None: continue
                for b in objects[i + 1:]:
                    if self._collider(b) is None: continue
                    ca, cb = self._collider(a), self._collider(b)
                    overlap = self._overlap(*self._bounds(a), *self._bounds(b))
                    if overlap is None: continue
                    if ca.properties.get("is_trigger") or cb.properties.get("is_trigger"):
                        axis, depth = overlap
                        normal = [0.0, 0.0, 0.0]; normal[axis] = 1.0
                        events.append(CollisionEvent(a.id, b.id, tuple(normal), depth))
                    else:
                        events.append(self._resolve(a, b, overlap))
        self.last_collisions = events
        return events
