"""Gestionnaire d'extensions Python pour Mo2-3D Engine (API 1)."""
from __future__ import annotations
from dataclasses import dataclass, field
import importlib.util
import json
import logging
from pathlib import Path
import re
import sys
from types import ModuleType
from typing import Any, Callable

PLUGIN_API_VERSION = 1
MANIFEST_NAME = "plugin.json"
_ID_RE = re.compile(r"^[a-zA-Z0-9][a-zA-Z0-9_.-]{1,63}$")

class PluginError(RuntimeError):
    """Erreur de découverte, validation ou cycle de vie d'une extension."""

@dataclass(frozen=True)
class PluginManifest:
    id: str
    name: str
    version: str
    api_version: int
    entry_point: str
    dependencies: dict[str, str] = field(default_factory=dict)
    enabled: bool = True
    root: Path = field(default_factory=Path, compare=False)

@dataclass(frozen=True)
class PluginInfo:
    id: str
    name: str
    version: str
    path: str
    enabled: bool

class PluginContext:
    """API contrôlée fournie à une extension pendant son cycle de vie."""
    def __init__(self, manager: "PluginManager", manifest: PluginManifest):
        self._manager = manager
        self.plugin_id = manifest.id
        self.plugin_dir = manifest.root
        self.data_dir = manager.data_dir / manifest.id
        self.data_dir.mkdir(parents=True, exist_ok=True)
        self.logger = logging.getLogger(f"mo2.plugin.{manifest.id}")

    def register_command(self, name: str, callback: Callable[..., Any]) -> None:
        self._manager._register(self.plugin_id, "command", name, callback)

    def register_component_type(self, name: str, factory: Callable[..., Any] | None = None) -> None:
        self._manager._register(self.plugin_id, "component", name, factory)

    def on_event(self, event_name: str, callback: Callable[..., Any]) -> None:
        self._manager._register(self.plugin_id, "event", event_name, callback)

    def emit_event(self, event_name: str, payload: Any = None) -> None:
        self._manager.dispatch_event(event_name, payload)

@dataclass
class _Loaded:
    manifest: PluginManifest
    module: ModuleType
    instance: Any
    context: PluginContext
    enabled: bool = False

class PluginManager:
    """Découvre et gère des plugins Python déclarés par plugin.json.

    Les extensions Python sont du code arbitraire exécuté dans le processus hôte :
    seules les extensions de confiance doivent être chargées.
    """
    def __init__(self, search_paths: list[str | Path] | None = None,
                 data_dir: str | Path | None = None, logger=None):
        self.search_paths = [Path(p).resolve() for p in (search_paths or [])]
        self.data_dir = Path(data_dir or Path.home() / ".mo2-3d" / "plugin-data").resolve()
        self.logger = logger or logging.getLogger("mo2.plugins")
        self._manifests: dict[str, PluginManifest] = {}
        self._loaded: dict[str, _Loaded] = {}
        self._registrations: dict[str, dict[str, dict[str, Any]]] = {
            "command": {}, "component": {}, "event": {}
        }
        self.discovery_errors: list[str] = []

    @staticmethod
    def read_manifest(path: str | Path) -> PluginManifest:
        manifest_path = Path(path).resolve()
        if manifest_path.is_dir():
            manifest_path = manifest_path / MANIFEST_NAME
        root = manifest_path.parent
        try:
            raw = json.loads(manifest_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            raise PluginError(f"Manifest illisible {manifest_path}: {exc}") from exc
        if not isinstance(raw, dict):
            raise PluginError("Le manifeste doit contenir un objet JSON.")
        plugin_id, name, version = raw.get("id"), raw.get("name"), raw.get("version")
        if not isinstance(plugin_id, str) or not _ID_RE.fullmatch(plugin_id):
            raise PluginError("Identifiant de plugin invalide (2 à 64 caractères).")
        if not isinstance(name, str) or not name.strip():
            raise PluginError(f"Nom manquant pour le plugin {plugin_id}.")
        if not isinstance(version, str) or not version.strip():
            raise PluginError(f"Version manquante pour le plugin {plugin_id}.")
        api = raw.get("api_version", PLUGIN_API_VERSION)
        if api != PLUGIN_API_VERSION:
            raise PluginError(f"API plugin non compatible pour {plugin_id}: {api!r}.")
        entry = raw.get("entry_point", "plugin.py")
        if not isinstance(entry, str) or not entry.strip():
            raise PluginError(f"Point d'entrée invalide pour {plugin_id}.")
        entry_path = (root / entry).resolve()
        if root != entry_path and root not in entry_path.parents:
            raise PluginError("Le point d'entrée doit rester dans le dossier du plugin.")
        dependencies = raw.get("dependencies", {})
        if not isinstance(dependencies, dict) or any(
            not isinstance(k, str) or not isinstance(v, str) for k, v in dependencies.items()
        ):
            raise PluginError(f"Dépendances invalides pour {plugin_id}.")
        enabled = raw.get("enabled", True)
        if not isinstance(enabled, bool):
            raise PluginError(f"Le champ enabled doit être booléen pour {plugin_id}.")
        return PluginManifest(plugin_id, name.strip(), version.strip(), api, entry,
                              dict(dependencies), enabled, root)

    def add_search_path(self, path: str | Path) -> None:
        resolved = Path(path).resolve()
        if resolved not in self.search_paths:
            self.search_paths.append(resolved)

    def discover(self, paths: list[str | Path] | None = None) -> list[PluginManifest]:
        self.discovery_errors.clear()
        roots = [Path(p).resolve() for p in paths] if paths is not None else self.search_paths
        found: dict[str, PluginManifest] = {}
        for base in roots:
            if not base.is_dir():
                continue
            candidates = [base / MANIFEST_NAME]
            candidates.extend(sorted(base.glob(f"*/{MANIFEST_NAME}")))
            for candidate in candidates:
                if not candidate.is_file():
                    continue
                try:
                    manifest = self.read_manifest(candidate)
                    if manifest.id in found:
                        raise PluginError(f"Identifiant dupliqué pendant la découverte : {manifest.id}")
                    found[manifest.id] = manifest
                except PluginError as exc:
                    self.discovery_errors.append(str(exc))
        self._manifests = found
        return sorted(found.values(), key=lambda item: item.id)

    def _register(self, owner: str, kind: str, name: str, value: Any) -> None:
        if not isinstance(name, str) or not name.strip() or len(name) > 128:
            raise PluginError("Le nom d'une contribution doit contenir de 1 à 128 caractères.")
        bucket = self._registrations[kind]
        if name in bucket:
            raise PluginError(f"Contribution {kind} déjà enregistrée : {name}")
        bucket[name] = {"owner": owner, "value": value}

    def _remove_registrations(self, owner: str) -> None:
        for bucket in self._registrations.values():
            for name in [key for key, item in bucket.items() if item["owner"] == owner]:
                del bucket[name]

    def _load_one(self, manifest: PluginManifest, stack: list[str]) -> None:
        plugin_id = manifest.id
        if plugin_id in self._loaded:
            return
        if plugin_id in stack:
            raise PluginError("Cycle de dépendances détecté : " + " -> ".join(stack + [plugin_id]))
        for dependency_id, required_version in manifest.dependencies.items():
            dependency = self._manifests.get(dependency_id)
            if dependency is None:
                raise PluginError(f"{plugin_id} dépend du plugin absent {dependency_id}.")
            if required_version not in {"", "*", dependency.version}:
                raise PluginError(f"{plugin_id} exige {dependency_id} {required_version}, version trouvée {dependency.version}.")
            self._load_one(dependency, stack + [plugin_id])
        entry_path = (manifest.root / manifest.entry_point).resolve()
        if not entry_path.is_file():
            raise PluginError(f"Point d'entrée introuvable pour {plugin_id}: {entry_path}")
        module_name = "_mo2_plugin_" + re.sub(r"[^a-zA-Z0-9_]", "_", plugin_id)
        spec = importlib.util.spec_from_file_location(module_name, entry_path)
        if spec is None or spec.loader is None:
            raise PluginError(f"Impossible de préparer le module du plugin {plugin_id}.")
        module = importlib.util.module_from_spec(spec)
        sys.modules[module_name] = module
        context = PluginContext(self, manifest)
        try:
            spec.loader.exec_module(module)
            factory = getattr(module, "create_plugin", None)
            plugin_class = getattr(module, "Plugin", None)
            instance = factory(context) if callable(factory) else (plugin_class() if plugin_class else module)
            loaded = _Loaded(manifest, module, instance, context)
            self._loaded[plugin_id] = loaded
            callback = getattr(instance, "on_load", None)
            if callable(callback):
                callback(context)
            self.enable(plugin_id)
        except Exception as exc:
            self._remove_registrations(plugin_id)
            self._loaded.pop(plugin_id, None)
            sys.modules.pop(module_name, None)
            raise PluginError(f"Échec du chargement de {plugin_id}: {exc}") from exc

    def load(self, plugin_id: str) -> PluginInfo:
        if plugin_id not in self._manifests:
            self.discover()
        manifest = self._manifests.get(plugin_id)
        if manifest is None:
            raise PluginError(f"Plugin inconnu : {plugin_id}")
        self._load_one(manifest, [])
        return self.get(plugin_id)

    def load_all(self) -> list[PluginInfo]:
        if not self._manifests:
            self.discover()
        loaded = []
        for manifest in sorted(self._manifests.values(), key=lambda item: item.id):
            if manifest.enabled:
                loaded.append(self.load(manifest.id))
        return loaded

    def enable(self, plugin_id: str) -> None:
        loaded = self._loaded.get(plugin_id)
        if loaded is None:
            raise PluginError(f"Plugin non chargé : {plugin_id}")
        if loaded.enabled:
            return
        callback = getattr(loaded.instance, "on_enable", None)
        if callable(callback):
            callback()
        loaded.enabled = True

    def disable(self, plugin_id: str) -> None:
        loaded = self._loaded.get(plugin_id)
        if loaded is None:
            raise PluginError(f"Plugin non chargé : {plugin_id}")
        if not loaded.enabled:
            return
        callback = getattr(loaded.instance, "on_disable", None)
        try:
            if callable(callback):
                callback()
        finally:
            loaded.enabled = False

    def unload(self, plugin_id: str) -> None:
        loaded = self._loaded.get(plugin_id)
        if loaded is None:
            raise PluginError(f"Plugin non chargé : {plugin_id}")
        dependents = [item.manifest.id for item in self._loaded.values()
                      if plugin_id in item.manifest.dependencies and item.manifest.id != plugin_id]
        if dependents:
            raise PluginError(f"Impossible de décharger {plugin_id} : utilisé par {', '.join(sorted(dependents))}.")
        error = None
        try:
            if loaded.enabled:
                self.disable(plugin_id)
            callback = getattr(loaded.instance, "on_unload", None)
            if callable(callback):
                callback()
        except Exception as exc:
            error = exc
        finally:
            self._remove_registrations(plugin_id)
            self._loaded.pop(plugin_id, None)
            sys.modules.pop(loaded.module.__name__, None)
        if error:
            raise PluginError(f"Erreur pendant le déchargement de {plugin_id}: {error}") from error

    def unload_all(self) -> None:
        errors = []
        while self._loaded:
            leaves = [plugin_id for plugin_id, item in self._loaded.items()
                      if not any(plugin_id in other.manifest.dependencies
                                 for other_id, other in self._loaded.items() if other_id != plugin_id)]
            for plugin_id in reversed(leaves or list(self._loaded)):
                try:
                    self.unload(plugin_id)
                except PluginError as exc:
                    errors.append(str(exc))
                    loaded = self._loaded.pop(plugin_id, None)
                    if loaded:
                        self._remove_registrations(plugin_id)
                        sys.modules.pop(loaded.module.__name__, None)
        if errors:
            self.logger.error("; ".join(errors))

    def dispatch_event(self, event_name: str, payload: Any = None) -> list[Any]:
        # Chaque événement correspond à une contribution (propriétaire + callback).
        item = self._registrations["event"].get(event_name)
        if item is None:
            return []
        loaded = self._loaded.get(item["owner"])
        if loaded is None or not loaded.enabled:
            return []
        return [item["value"](payload)]

    def execute_command(self, name: str, *args, **kwargs) -> Any:
        item = self._registrations["command"].get(name)
        if item is None:
            raise PluginError(f"Commande de plugin inconnue : {name}")
        loaded = self._loaded.get(item["owner"])
        if loaded is None or not loaded.enabled:
            raise PluginError(f"Le plugin de la commande {name} n'est pas actif.")
        return item["value"](*args, **kwargs)

    def registered_components(self) -> list[str]:
        return sorted(self._registrations["component"])

    def commands(self) -> list[str]:
        return sorted(self._registrations["command"])

    def get(self, plugin_id: str) -> PluginInfo:
        loaded = self._loaded.get(plugin_id)
        if loaded is None:
            raise PluginError(f"Plugin non chargé : {plugin_id}")
        manifest = loaded.manifest
        return PluginInfo(manifest.id, manifest.name, manifest.version, str(manifest.root), loaded.enabled)

    def loaded_plugins(self) -> list[PluginInfo]:
        return [self.get(plugin_id) for plugin_id in sorted(self._loaded)]

    def close(self) -> None:
        self.unload_all()
