"""Outils professionnels indépendants de l'interface Qt : historique, ressources et validation."""
from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .models import Scene


class SceneHistory:
    """Historique undo/redo par instantanés sérialisables d'une scène."""

    def __init__(self, limit: int = 100) -> None:
        if limit < 2:
            raise ValueError("La limite d'historique doit être au moins égale à 2.")
        self.limit = limit
        self._states: list[dict[str, Any]] = []
        self._cursor = -1

    @property
    def can_undo(self) -> bool:
        return self._cursor > 0

    @property
    def can_redo(self) -> bool:
        return 0 <= self._cursor < len(self._states) - 1

    def reset(self, scene: Scene) -> None:
        self._states = [scene.to_dict()]
        self._cursor = 0

    def commit(self, scene: Scene) -> bool:
        state = scene.to_dict()
        if not self._states:
            self.reset(scene)
            return True
        if state == self._states[self._cursor]:
            return False
        del self._states[self._cursor + 1:]
        self._states.append(state)
        if len(self._states) > self.limit:
            self._states.pop(0)
        self._cursor = len(self._states) - 1
        return True

    def undo(self, scene: Scene) -> bool:
        if not self.can_undo:
            return False
        self._cursor -= 1
        self._restore(scene, self._states[self._cursor])
        return True

    def redo(self, scene: Scene) -> bool:
        if not self.can_redo:
            return False
        self._cursor += 1
        self._restore(scene, self._states[self._cursor])
        return True

    @staticmethod
    def _restore(target: Scene, state: dict[str, Any]) -> None:
        restored = Scene.from_dict(state)
        target.name = restored.name
        target.objects = restored.objects
        target.settings = restored.settings


@dataclass(frozen=True)
class AssetEntry:
    path: str
    name: str
    extension: str
    category: str
    size_bytes: int


class AssetIndex:
    """Index récursif des fichiers d'un dossier de ressources."""

    CATEGORIES = {
        ".png": "Images", ".jpg": "Images", ".jpeg": "Images",
        ".bmp": "Images", ".gif": "Images", ".webp": "Images",
        ".obj": "Models", ".fbx": "Models", ".gltf": "Models", ".glb": "Models",
        ".wav": "Audio", ".ogg": "Audio", ".mp3": "Audio",
    }

    def __init__(self, root: str | Path) -> None:
        self.root = Path(root)

    def scan(self, query: str = "", category: str | None = None) -> list[AssetEntry]:
        if not self.root.exists() or not self.root.is_dir():
            return []
        needle = query.casefold().strip()
        entries = []
        for path in self.root.rglob("*"):
            if not path.is_file() or path.name.endswith(".mo2asset"):
                continue
            extension = path.suffix.casefold()
            kind = "Textures" if "textures" in {part.casefold() for part in path.parts} else self.CATEGORIES.get(extension, "Other")
            if category and kind != category:
                continue
            if needle and needle not in path.name.casefold():
                continue
            try:
                relative = path.relative_to(self.root).as_posix()
                size = path.stat().st_size
            except OSError:
                continue
            entries.append(AssetEntry(relative, path.name, extension, kind, size))
        return sorted(entries, key=lambda item: (item.category, item.name.casefold(), item.path))


def validate_scene(scene: Scene) -> list[str]:
    """Retourne les problèmes structurels sans modifier la scène."""
    problems: list[str] = []
    ids: set[str] = set()
    for index, obj in enumerate(scene.objects):
        prefix = f"Objet {index + 1} ({obj.label})"
        if obj.id in ids:
            problems.append(f"{prefix} : identifiant dupliqué.")
        ids.add(obj.id)
        if not obj.label.strip():
            problems.append(f"{prefix} : nom vide.")
        transforms = obj.get_components("Transform")
        if len(transforms) > 1:
            problems.append(f"{prefix} : plusieurs composants Transform.")
        for component in obj.components:
            if not isinstance(component.properties, dict):
                problems.append(f"{prefix} : propriétés invalides pour {component.type}.")
    return problems


def apply_transform_delta(
    transform: dict[str, Any], tool: str, axis: str, delta: float
) -> dict[str, Any]:
    """Applique un déplacement/une rotation/une échelle sur un axe."""
    groups = {"move": "position", "rotate": "rotation", "scale": "size"}
    if tool not in groups or axis not in {"x", "y", "z"}:
        raise ValueError("Outil ou axe de transformation invalide.")
    if not isinstance(delta, (int, float)):
        raise TypeError("Le delta doit être numérique.")
    group = groups[tool]
    values = transform.setdefault(group, {"x": 0.0, "y": 0.0, "z": 0.0})
    values[axis] = float(values.get(axis, 0.0)) + float(delta)
    return transform


class EditorPreferences:
    """Préférences utilisateur locales, séparées des fichiers du projet."""

    DEFAULTS = {"theme": "dark", "viewport_mode": "3D", "grid_visible": True,
                "snap_enabled": False, "move_snap": 1.0, "rotate_snap": 15.0,
                "scale_snap": 0.1}

    def __init__(self, path: str | Path) -> None:
        self.path = Path(path)
        self.values = dict(self.DEFAULTS)

    def load(self) -> dict[str, Any]:
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
        except (OSError, ValueError, TypeError):
            return dict(self.values)
        if isinstance(data, dict):
            self.values.update({key: value for key, value in data.items()
                                if key in self.DEFAULTS})
        return dict(self.values)

    def save(self) -> None:
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.path.write_text(json.dumps(self.values, ensure_ascii=False, indent=2) + "\n",
                             encoding="utf-8")
