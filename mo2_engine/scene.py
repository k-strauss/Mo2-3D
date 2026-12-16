"""Gestion des scènes en mémoire."""
from __future__ import annotations

from .models import GameObject, Scene


class SceneManager:
    """Gère les scènes et la scène actuellement éditée."""

    def __init__(self, initial_scene: Scene | None = None) -> None:
        first_scene = initial_scene or Scene()
        self._scenes: list[Scene] = [first_scene]
        self._active_scene_id = first_scene.id

    @property
    def scenes(self) -> tuple[Scene, ...]:
        return tuple(self._scenes)

    @property
    def active_scene(self) -> Scene:
        scene = self.get_scene(self._active_scene_id)
        if scene is None:  # garde-fou contre un état interne incohérent
            raise RuntimeError("La scène active n'existe plus.")
        return scene

    def get_scene(self, scene_id: str) -> Scene | None:
        return next((scene for scene in self._scenes if scene.id == scene_id), None)

    def create_scene(self, name: str) -> Scene:
        if any(scene.name == name for scene in self._scenes):
            raise ValueError(f"Une scène nommée {name!r} existe déjà.")
        scene = Scene(name=name)
        self._scenes.append(scene)
        self._active_scene_id = scene.id
        return scene

    def set_active_scene(self, scene_id: str) -> Scene:
        scene = self.get_scene(scene_id)
        if scene is None:
            raise KeyError(f"Scène inconnue : {scene_id}.")
        self._active_scene_id = scene.id
        return scene

    def add_object(self, game_object: GameObject, scene_id: str | None = None) -> GameObject:
        target = self.get_scene(scene_id) if scene_id else self.active_scene
        if target is None:
            raise KeyError(f"Scène inconnue : {scene_id}.")
        return target.add_object(game_object)

    def remove_scene(self, scene_id: str) -> Scene:
        if len(self._scenes) == 1:
            raise ValueError("Le projet doit conserver au moins une scène.")
        scene = self.get_scene(scene_id)
        if scene is None:
            raise KeyError(f"Scène inconnue : {scene_id}.")
        self._scenes.remove(scene)
        if self._active_scene_id == scene_id:
            self._active_scene_id = self._scenes[0].id
        return scene
