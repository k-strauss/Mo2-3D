"""Point d'entrée logique du futur moteur Mo2-3D Engine."""
from __future__ import annotations

from pathlib import Path

from .bridge import game_object_from_interpreter
from .models import GameObject, Scene
from .project import Project
from .scene import SceneManager
from .physics import PhysicsWorld
from .animation import AnimationSystem
from .behaviors import BehaviorSystem
from .advanced import AudioSystem, LightingSystem, ParticleSystem


class EngineSession:
    """Session moteur créée même lorsqu'aucun projet ni code n'est chargé.

    La phase 1 prépare les données et le cycle de vie. Aucun rendu graphique
    n'est démarré ici : il sera ajouté avec l'éditeur lors de la phase 2/3.
    """

    def __init__(self) -> None:
        self.project: Project | None = None
        self.scenes = SceneManager(Scene(name="Main"))
        self.running = False
        self.physics = PhysicsWorld()
        self.animations = AnimationSystem()
        self.behaviors = BehaviorSystem()
        self.audio = AudioSystem()
        self.lighting = LightingSystem()
        self.particles = ParticleSystem()

    @property
    def active_scene(self) -> Scene:
        return self.scenes.active_scene

    def create_project(
        self,
        directory: str | Path,
        name: str,
        *,
        width: int = 1280,
        height: int = 720,
        mode: str = "3d",
    ) -> Project:
        project = Project.create(directory, name, width=width, height=height, mode=mode)
        self.open_project(project.project_file)
        return project

    def open_project(self, project_file: str | Path) -> Project:
        project = Project.load(project_file)
        scene = project.load_scene()
        self.project = project
        self.scenes = SceneManager(scene)
        return project

    def create_empty_scene(self, name: str = "Main") -> Scene:
        return self.scenes.create_scene(name)

    def add_object(self, game_object: GameObject) -> GameObject:
        return self.scenes.add_object(game_object)

    def import_interpreter_object(self, data: dict) -> GameObject:
        game_object = game_object_from_interpreter(data)
        return self.add_object(game_object)

    def step_physics(self, delta_time: float):
        """Fait avancer la simulation physique de la scène active."""
        return self.physics.step(self.active_scene, delta_time)

    def step_runtime(self, delta_time: float):
        """Avance les animations, la physique puis les comportements."""
        collisions = self.physics.step(self.active_scene, delta_time)
        self.animations.update(self.active_scene, delta_time)
        self.behaviors.update(self.active_scene, delta_time, collisions)
        self.particles.update(self.active_scene, delta_time)
        return collisions

    def play_animation(self, object_id: str, clip_name: str, *, loop: bool | None = None) -> None:
        obj = self.active_scene.find_object(object_id)
        if obj is None:
            raise KeyError(f"Objet introuvable : {object_id}")
        self.animations.play(obj, clip_name, loop=loop)

    def save_active_scene(self) -> Path:
        if self.project is None:
            raise RuntimeError("Aucun projet n'est ouvert : impossible de sauvegarder la scène.")
        return self.project.save_scene(self.active_scene, self.project.default_scene)
