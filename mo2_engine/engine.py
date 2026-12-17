"""Point d'entrée logique du futur moteur Mo2-3D Engine."""
from __future__ import annotations

from pathlib import Path
import logging
from time import perf_counter

from .csharp import CSharpRuntime, CSharpRuntimeError
from .models import Component

from .bridge import game_object_from_interpreter
from .models import GameObject, Scene
from .project import Project
from .scene import SceneManager
from .physics import PhysicsWorld
from .animation import AnimationSystem
from .behaviors import BehaviorSystem
from .advanced import AudioSystem, LightingSystem, ParticleSystem
from .ui import UIDocument, UISystem
from .network import MultiplayerSession
from .plugins import PluginManager
from .diagnostics import Debugger, Profiler
from .hardening import EngineLimits, FrameMetrics, clamp_delta_time, validate_scene_budget
from .version import ENGINE_VERSION


class EngineSession:
    """Session moteur créée même lorsqu'aucun projet ni code n'est chargé.

    La phase 1 prépare les données et le cycle de vie. Aucun rendu graphique
    n'est démarré ici : il sera ajouté avec l'éditeur lors de la phase 2/3.
    """

    def __init__(self) -> None:
        self.project: Project | None = None
        self.scenes = SceneManager(Scene(name="Main"))
        self.running = False
        self.csharp_runtime: CSharpRuntime | None = None
        self.physics = PhysicsWorld()
        self.animations = AnimationSystem()
        self.behaviors = BehaviorSystem()
        self.audio = AudioSystem()
        self.lighting = LightingSystem()
        self.particles = ParticleSystem()
        self.ui = UISystem()
        self.multiplayer = MultiplayerSession()
        self.plugins = PluginManager()
        self.debugger = Debugger()
        self.profiler = Profiler()
        self.limits = EngineLimits()
        self.frame_metrics = FrameMetrics()

    @property
    def active_scene(self) -> Scene:
        return self.scenes.active_scene

    def start(self) -> dict:
        """Marque la session comme active et renvoie son état de démarrage."""
        self.running = True
        return self.status_report()

    def status_report(self) -> dict:
        """Retourne un instantané JSON-compatible de l'état des systèmes moteur."""
        return {
            "engine_version": ENGINE_VERSION,
            "running": self.running,
            "project": self.project.name if self.project is not None else None,
            "active_scene": self.active_scene.name,
            "scene_count": len(self.scenes.scenes),
            "object_count": len(self.active_scene.objects),
            "csharp_running": bool(self.csharp_runtime and self.csharp_runtime.running),
            "loaded_plugins": [item.id for item in self.plugins.loaded_plugins()],
            "network_hosting": self.multiplayer.server is not None,
            "network_connected": self.multiplayer.client is not None,
            "frame_metrics": self.frame_metrics.snapshot(),
        }

    def close(self) -> None:
        """Arrête les runtimes externes, plugins et connexions réseau."""
        errors = []
        for cleanup in (self.stop_csharp_runtime, self.close_plugins, self.close_multiplayer):
            try:
                cleanup()
            except Exception as exc:
                errors.append(exc)
        self.running = False
        if errors:
            details = "; ".join(str(error) for error in errors)
            raise RuntimeError(f"Fermeture de la session avec erreurs : {details}") from errors[0]

    def __enter__(self):
        self.start()
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.close()
        return False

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
        self.stop_csharp_runtime()
        self.plugins.close()
        project = Project.load(project_file)
        scene = project.load_scene()
        self.project = project
        self.scenes = SceneManager(scene)
        self.plugins.search_paths = [project.root / "Plugins"]
        self.plugins.discover()
        return project

    def load_plugins(self):
        """Charge explicitement les plugins activés du projet ouvert."""
        if self.project is None:
            raise RuntimeError("Aucun projet ouvert pour charger les plugins.")
        self.plugins.search_paths = [self.project.root / "Plugins"]
        self.plugins.discover()
        return self.plugins.load_all()

    def close_plugins(self) -> None:
        self.plugins.unload_all()

    def create_empty_scene(self, name: str = "Main") -> Scene:
        return self.scenes.create_scene(name)

    def add_object(self, game_object: GameObject) -> GameObject:
        return self.scenes.add_object(game_object)

    def import_interpreter_object(self, data: dict) -> GameObject:
        game_object = game_object_from_interpreter(data)
        return self.add_object(game_object)

    def step_physics(self, delta_time: float):
        """Fait avancer la simulation physique avec les limites de stabilité."""
        delta_time = clamp_delta_time(delta_time, limits=self.limits)
        validate_scene_budget(self.active_scene, limits=self.limits)
        return self.physics.step(self.active_scene, delta_time)

    def step_runtime(self, delta_time: float):
        """Avance les systèmes Python et les scripts C# attachés, si non suspendus."""
        if not self.debugger.before_frame():
            return []
        delta_time = clamp_delta_time(delta_time, limits=self.limits)
        validate_scene_budget(self.active_scene, limits=self.limits)
        frame_started = perf_counter()
        self.profiler.begin_frame()
        try:
            with self.profiler.measure("physics"):
                collisions = self.physics.step(self.active_scene, delta_time)
            with self.profiler.measure("plugins"):
                self.plugins.dispatch_event("game.update", {"delta_time": delta_time, "collisions": collisions})
            with self.profiler.measure("animations"):
                self.animations.update(self.active_scene, delta_time)
            with self.profiler.measure("behaviors"):
                self.behaviors.update(self.active_scene, delta_time, collisions)
            with self.profiler.measure("particles"):
                self.particles.update(self.active_scene, delta_time)
            with self.profiler.measure("ui"):
                self.ui.update(delta_time)
            if self.csharp_runtime is not None and self.csharp_runtime.running:
                with self.profiler.measure("csharp"):
                    commands = self.csharp_runtime.update(delta_time, objects=self._csharp_scene_snapshot())
                    apply_csharp_commands(self.active_scene, commands)
            return collisions
        finally:
            self.profiler.end_frame()
            self.frame_metrics.record((perf_counter() - frame_started) * 1000.0)
            self.debugger.after_frame()


    def _csharp_scene_snapshot(self) -> list[dict]:
        return [obj.to_dict() for obj in self.active_scene.objects]

    def attach_csharp_runtime(self, *, host_dll: str | Path, script_dll: str | Path,
                              dotnet: str = "dotnet") -> None:
        """Démarre un script .NET 8 et applique ses commandes de démarrage."""
        self.stop_csharp_runtime()
        runtime = CSharpRuntime(host_dll=host_dll, script_dll=script_dll, dotnet=dotnet)
        commands = runtime.start(objects=self._csharp_scene_snapshot())
        self.csharp_runtime = runtime
        apply_csharp_commands(self.active_scene, commands)

    def stop_csharp_runtime(self) -> None:
        if self.csharp_runtime is not None:
            runtime, self.csharp_runtime = self.csharp_runtime, None
            if runtime.running:
                commands = runtime.stop(objects=self._csharp_scene_snapshot())
                apply_csharp_commands(self.active_scene, commands)

    def host_multiplayer(self, host: str = "0.0.0.0", port: int = 0, *, max_clients: int = 16,
                         auth_token: str | None = None):
        """Démarre une session hôte ; le jeton est facultatif et le jeu valide les entrées."""
        return self.multiplayer.host(host, port, max_clients=max_clients, auth_token=auth_token)

    def join_multiplayer(self, host: str, port: int, *, timeout: float = 5.0,
                         auth_token: str | None = None) -> None:
        self.multiplayer.join(host, port, timeout=timeout, auth_token=auth_token)

    def publish_multiplayer_state(self) -> int:
        """Diffuse un instantané de scène minimal depuis l'hôte."""
        state = {"scene": self.active_scene.name,
                 "objects": [obj.to_dict() for obj in self.active_scene.objects]}
        return self.multiplayer.publish_state(state)

    def poll_network_events(self, limit: int = 100):
        return self.multiplayer.poll_events(limit)

    def close_multiplayer(self) -> None:
        self.multiplayer.close()

    def add_ui_document(self, document: UIDocument) -> None:
        """Enregistre un document d'interface dans la session de jeu."""
        self.ui.add_document(document)

    def remove_ui_document(self, name: str) -> bool:
        return self.ui.remove_document(name)

    def play_animation(self, object_id: str, clip_name: str, *, loop: bool | None = None) -> None:
        obj = self.active_scene.find_object(object_id)
        if obj is None:
            raise KeyError(f"Objet introuvable : {object_id}")
        self.animations.play(obj, clip_name, loop=loop)

    def save_active_scene(self) -> Path:
        if self.project is None:
            raise RuntimeError("Aucun projet n'est ouvert : impossible de sauvegarder la scène.")
        return self.project.save_scene(self.active_scene, self.project.default_scene)


def apply_csharp_commands(scene: Scene, commands: list[dict], *, logger=None) -> None:
    """Applique uniquement les opérations de scène autorisées par le SDK C#."""
    log = logger or logging.getLogger("mo2.csharp").info
    for command in commands:
        if not isinstance(command, dict):
            raise CSharpRuntimeError("Commande C# invalide : un objet JSON était attendu.")
        kind = command.get("type")
        if kind == "log":
            log(str(command.get("message", "")))
        elif kind == "set_property":
            object_id, prop = command.get("object_id"), command.get("property")
            if not isinstance(object_id, str) or not isinstance(prop, str) or not prop:
                raise CSharpRuntimeError("set_property exige object_id et property.")
            obj = scene.find_object(object_id)
            if obj is None:
                continue
            component = obj.get_component("CSharpProperties")
            if component is None:
                component = obj.add_component(Component("CSharpProperties"))
            component.properties[prop] = command.get("value")
        elif kind == "spawn":
            name = command.get("name")
            if not isinstance(name, str) or not name.strip():
                raise CSharpRuntimeError("spawn exige un nom non vide.")
            scene.add_object(GameObject(label=name))
        elif kind == "destroy":
            object_id = command.get("object_id")
            if not isinstance(object_id, str):
                raise CSharpRuntimeError("destroy exige object_id.")
            if scene.find_object(object_id) is not None:
                scene.remove_object(object_id)
        else:
            raise CSharpRuntimeError(f"Commande C# non autorisée ou inconnue : {kind!r}.")
