from .advanced import AudioSystem, LightingSystem, ParticleSystem, ensure_audio_source, ensure_light, ensure_material, ensure_particle_emitter
"""Fondations indépendantes de l'éditeur Mo2-3D Engine."""

from .engine import EngineSession, apply_csharp_commands
from .csharp import CSharpRuntime, CSharpRuntimeError
from .models import Component, GameObject, Scene
from .project import Project
from .scene import SceneManager
from .physics import CollisionEvent, PhysicsWorld, ensure_physics_components
from .animation import AnimationSystem, ensure_animator
from .behaviors import BehaviorSystem, ensure_behavior
from .ui import UIElement, UIEvent, UIDocument, UIRect, UISystem
from .network import MultiplayerSession, NetworkClient, NetworkError, NetworkEvent, NetworkServer
from .plugins import PluginContext, PluginError, PluginInfo, PluginManager, PluginManifest
from .diagnostics import Breakpoint, Debugger, Profiler
from .export import export_project, validate_project
from .hardening import EngineLimits, FrameMetrics, clamp_delta_time, inspect_zip_archive, resolve_safe_path, validate_scene_budget
from .compiler import CompileError, compile_file, compile_source, execute_bytecode, load_bytecode
from .release import check_release_readiness
from .version import ENGINE_VERSION, LANGUAGE_VERSION, RELEASE_CHANNEL

__all__ = [
    "AudioSystem",
    "LightingSystem",
    "ParticleSystem",
    "ensure_audio_source",
    "ensure_light",
    "ensure_material",
    "ensure_particle_emitter",
    "AnimationSystem",
    "BehaviorSystem",
    "Component",
    "CollisionEvent",
    "EngineSession",
    "CSharpRuntime",
    "CSharpRuntimeError",
    "apply_csharp_commands",
    "GameObject",
    "PhysicsWorld",
    "Project",
    "Scene",
    "SceneManager",
    "ensure_physics_components",
    "ensure_animator",
    "ensure_behavior",
    "UIElement",
    "UIEvent",
    "UIDocument",
    "UIRect",
    "UISystem",
    "MultiplayerSession",
    "NetworkClient",
    "NetworkError",
    "NetworkEvent",
    "NetworkServer",
    "PluginContext",
    "PluginError",
    "PluginInfo",
    "PluginManager",
    "PluginManifest",
    "Breakpoint",
    "Debugger",
    "Profiler",
    "export_project",
    "validate_project",
    "EngineLimits",
    "FrameMetrics",
    "clamp_delta_time",
    "inspect_zip_archive",
    "resolve_safe_path",
    "validate_scene_budget",
    "CompileError",
    "compile_file",
    "compile_source",
    "execute_bytecode",
    "load_bytecode",
    "check_release_readiness",
    "ENGINE_VERSION",
    "LANGUAGE_VERSION",
    "RELEASE_CHANNEL",
]
