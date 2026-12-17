"""Validation et export portable des projets Mo2-3D."""
from __future__ import annotations

import os
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

from .project import Project
from .hardening import inspect_zip_archive, resolve_safe_path


_ASSET_KEYS = {"asset_path", "texture_path", "file_path", "source_path"}
_IGNORED_PARTS = {".git", "__pycache__", "Builds"}


def validate_project(project: Project) -> list[str]:
    """Retourne les problèmes bloquants d'un projet sans modifier ses fichiers."""
    errors: list[str] = []
    if not project.project_file.is_file():
        errors.append(f"Fichier projet introuvable : {project.project_file.name}")
    try:
        scene_path = project.scene_path()
        if not scene_path.is_file():
            errors.append(f"Scène principale introuvable : {project.default_scene}")
        else:
            project.load_scene()
    except (OSError, ValueError, KeyError, TypeError) as error:
        errors.append(f"Scène principale invalide : {error}")
        return errors

    def inspect(value, location: str) -> None:
        if isinstance(value, dict):
            for key, child in value.items():
                child_location = f"{location}.{key}" if location else str(key)
                if key in _ASSET_KEYS and isinstance(child, str) and child.strip():
                    try:
                        asset = project.resolve_asset(child)
                        if not asset.is_file():
                            errors.append(f"Ressource introuvable ({child_location}) : {child}")
                    except ValueError as error:
                        errors.append(f"Chemin de ressource invalide ({child_location}) : {error}")
                else:
                    inspect(child, child_location)
        elif isinstance(value, list):
            for index, child in enumerate(value):
                inspect(child, f"{location}[{index}]")

    try:
        inspect(project.load_scene().to_dict(), "scene")
    except (OSError, ValueError, KeyError, TypeError) as error:
        errors.append(f"Impossible de vérifier les ressources de la scène : {error}")
    return errors


def export_project(project: Project, destination: str | Path) -> Path:
    """Crée une archive ZIP portable contenant le projet et ses ressources."""
    problems = validate_project(project)
    if problems:
        raise ValueError("Le projet ne peut pas être exporté :\n- " + "\n- ".join(problems))

    target = Path(destination).resolve()
    if target.suffix.lower() != ".zip":
        raise ValueError("Le fichier d'export doit avoir l'extension .zip.")
    target.parent.mkdir(parents=True, exist_ok=True)
    temporary = target.with_name(target.name + ".tmp")
    try:
        with ZipFile(temporary, "w", compression=ZIP_DEFLATED) as archive:
            for path in sorted(project.root.rglob("*")):
                if path.is_symlink() or not path.is_file():
                    continue
                relative = path.relative_to(project.root)
                # Refuse les liens ou chemins résolus hors du projet.
                try:
                    safe_path = resolve_safe_path(project.root, relative.as_posix(), must_exist=True)
                except (ValueError, OSError):
                    continue
                if safe_path != path.resolve():
                    continue
                if any(part in _IGNORED_PARTS for part in relative.parts):
                    continue
                if path.suffix in {".pyc", ".tmp"} or path.resolve() == target:
                    continue
                archive.write(path, relative.as_posix())
        inspect_zip_archive(temporary)
        os.replace(temporary, target)
    finally:
        if temporary.exists():
            temporary.unlink()
    return target
