"""Format de projet .mo2proj et sauvegarde des scènes .mo2scene."""
from __future__ import annotations

import json
import os
from pathlib import Path
from typing import Any

from .models import Scene

PROJECT_FORMAT_VERSION = 1
PROJECT_EXTENSION = ".mo2proj"


def _atomic_write(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(content, encoding="utf-8")
    os.replace(temporary, path)


def _safe_relative_path(value: str) -> Path:
    candidate = Path(value)
    if candidate.is_absolute() or ".." in candidate.parts:
        raise ValueError("Le chemin doit rester à l'intérieur du dossier du projet.")
    return candidate


class Project:
    """Projet Mo2-3D autonome, indépendant de la fenêtre d'édition."""

    def __init__(
        self,
        root: Path,
        name: str,
        settings: dict[str, Any],
        default_scene: str,
    ) -> None:
        self.root = Path(root).resolve()
        self.name = name
        self.settings = settings
        self.default_scene = str(_safe_relative_path(default_scene))
        self.project_file = self.root / f"{self.name}{PROJECT_EXTENSION}"

    @classmethod
    def create(
        cls,
        directory: str | Path,
        name: str,
        *,
        width: int = 1280,
        height: int = 720,
        mode: str = "3d",
    ) -> "Project":
        if not isinstance(name, str) or not name.strip():
            raise ValueError("Le nom du projet doit être un texte non vide.")
        if any(char in name for char in '<>:"/\\|?*'):
            raise ValueError("Le nom du projet contient un caractère interdit.")
        if width <= 0 or height <= 0:
            raise ValueError("La résolution du projet doit être positive.")
        if mode not in {"2d", "3d"}:
            raise ValueError("Le mode du projet doit être '2d' ou '3d'.")

        root = Path(directory).resolve()
        root.mkdir(parents=True, exist_ok=True)
        project_file = root / f"{name}{PROJECT_EXTENSION}"
        if project_file.exists():
            raise FileExistsError(f"Le projet existe déjà : {project_file}")

        for relative in (
            "Scenes",
            "Assets/Models",
            "Assets/Textures",
            "Assets/Audio",
            "Scripts",
            "Builds",
            "Plugins",
        ):
            (root / relative).mkdir(parents=True, exist_ok=True)

        project = cls(
            root,
            name,
            {"width": int(width), "height": int(height), "mode": mode},
            "Scenes/Main.mo2scene",
        )
        project.save_scene(Scene(name="Main"), project.default_scene)
        project.save()
        return project

    @classmethod
    def load(cls, project_file: str | Path) -> "Project":
        path = Path(project_file).resolve()
        data = json.loads(path.read_text(encoding="utf-8"))
        if not isinstance(data, dict) or data.get("format") != "mo2proj":
            raise ValueError("Ce fichier n'est pas un projet Mo2-3D.")
        version = data.get("format_version")
        if version != PROJECT_FORMAT_VERSION:
            raise ValueError(f"Version de projet non prise en charge : {version!r}.")
        name = data.get("name")
        if not isinstance(name, str) or not name.strip():
            raise ValueError("Le projet ne possède pas de nom valide.")
        project = cls(
            path.parent,
            name,
            dict(data.get("settings", {})),
            data.get("default_scene", "Scenes/Main.mo2scene"),
        )
        project.project_file = path
        return project

    def to_dict(self) -> dict[str, Any]:
        return {
            "format": "mo2proj",
            "format_version": PROJECT_FORMAT_VERSION,
            "name": self.name,
            "settings": self.settings,
            "default_scene": self.default_scene,
            "folders": ["Scenes", "Assets", "Scripts", "Builds", "Plugins"],
        }

    def save(self) -> None:
        _atomic_write(
            self.project_file,
            json.dumps(self.to_dict(), ensure_ascii=False, indent=2) + "\n",
        )

    def scene_path(self, relative_path: str | None = None) -> Path:
        relative = _safe_relative_path(relative_path or self.default_scene)
        result = (self.root / relative).resolve()
        if self.root != result and self.root not in result.parents:
            raise ValueError("Le chemin de scène sort du dossier du projet.")
        return result

    def save_scene(self, scene: Scene, relative_path: str | None = None) -> Path:
        if not isinstance(scene, Scene):
            raise TypeError("save_scene attend un objet Scene.")
        path = self.scene_path(relative_path)
        _atomic_write(path, json.dumps(scene.to_dict(), ensure_ascii=False, indent=2) + "\n")
        return path

    def load_scene(self, relative_path: str | None = None) -> Scene:
        path = self.scene_path(relative_path)
        return Scene.from_dict(json.loads(path.read_text(encoding="utf-8")))

    def resolve_asset(self, relative_path: str) -> Path:
        relative = _safe_relative_path(relative_path)
        result = (self.root / relative).resolve()
        if self.root != result and self.root not in result.parents:
            raise ValueError("Le chemin de ressource sort du dossier du projet.")
        return result
