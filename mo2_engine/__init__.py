"""Fondations indépendantes de l'éditeur Mo2-3D Engine."""

from .engine import EngineSession
from .models import Component, GameObject, Scene
from .project import Project
from .scene import SceneManager
from .physics import CollisionEvent, PhysicsWorld, ensure_physics_components
from .animation import AnimationSystem, ensure_animator
from .behaviors import BehaviorSystem, ensure_behavior

__all__ = [
    "AnimationSystem",
    "BehaviorSystem",
    "Component",
    "CollisionEvent",
    "EngineSession",
    "GameObject",
    "PhysicsWorld",
    "Project",
    "Scene",
    "SceneManager",
    "ensure_physics_components",
    "ensure_animator",
    "ensure_behavior",
]
