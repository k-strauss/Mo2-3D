"""Garde-fous de sécurité et mesures de stabilité pour Mo2-3D Engine."""
from __future__ import annotations

import math
import os
import stat
import time
from collections import deque
from dataclasses import dataclass
from pathlib import Path, PurePosixPath
from zipfile import BadZipFile, ZipFile


@dataclass(frozen=True)
class EngineLimits:
    """Limites par défaut configurables pour protéger les projets et l'exécution."""
    max_delta_time: float = 0.25
    max_scene_objects: int = 100_000
    max_asset_bytes: int = 256 * 1024 * 1024
    max_archive_entries: int = 50_000
    max_archive_uncompressed_bytes: int = 2 * 1024 * 1024 * 1024
    max_compression_ratio: float = 200.0
    max_path_length: int = 4096
    frame_history: int = 240


DEFAULT_LIMITS = EngineLimits()


def resolve_safe_path(root: str | Path, relative_path: str, *,
                      must_exist: bool = False,
                      limits: EngineLimits = DEFAULT_LIMITS) -> Path:
    """Résout un chemin de projet en interdisant les sorties et liens symboliques externes."""
    if not isinstance(relative_path, str) or not relative_path.strip():
        raise ValueError("Le chemin de ressource doit être un texte non vide.")
    if len(relative_path) > limits.max_path_length:
        raise ValueError("Le chemin de ressource dépasse la longueur autorisée.")
    if "\\\\" in relative_path or "\\x00" in relative_path or (
            len(relative_path) >= 2 and relative_path[1] == ":"):
        raise ValueError("Le chemin de ressource contient un séparateur ou préfixe interdit.")
    candidate = Path(relative_path)
    if candidate.is_absolute() or ".." in candidate.parts:
        raise ValueError("Le chemin doit rester à l'intérieur du dossier du projet.")
    base = Path(root).resolve()
    resolved = (base / candidate).resolve()
    if resolved != base and base not in resolved.parents:
        raise ValueError("Le chemin de ressource sort du dossier du projet.")
    if must_exist and not resolved.is_file():
        raise FileNotFoundError(f"Ressource introuvable : {relative_path}")
    if resolved.exists() and resolved.is_file() and resolved.stat().st_size > limits.max_asset_bytes:
        raise ValueError("La ressource dépasse la taille maximale autorisée.")
    return resolved


def clamp_delta_time(delta_time: float, *,
                     limits: EngineLimits = DEFAULT_LIMITS) -> float:
    """Refuse les durées invalides et borne les grands sauts de simulation."""
    try:
        value = float(delta_time)
    except (TypeError, ValueError) as exc:
        raise ValueError("delta_time doit être un nombre fini et positif.") from exc
    if not math.isfinite(value) or value < 0:
        raise ValueError("delta_time doit être un nombre fini et positif.")
    return min(value, limits.max_delta_time)


def validate_scene_budget(scene, *, limits: EngineLimits = DEFAULT_LIMITS) -> int:
    """Vérifie le nombre d'objets d'une scène avant de lancer les systèmes."""
    objects = getattr(scene, "objects", None)
    if not isinstance(objects, list):
        raise ValueError("La scène possède une collection d'objets invalide.")
    count = len(objects)
    if count > limits.max_scene_objects:
        raise ValueError(
            f"La scène contient {count} objets ; limite : {limits.max_scene_objects}."
        )
    return count


def inspect_zip_archive(path: str | Path, *,
                        limits: EngineLimits = DEFAULT_LIMITS) -> list[str]:
    """Contrôle une archive ZIP contre traversal, liens, doublons et bombes de décompression."""
    names: list[str] = []
    seen: set[str] = set()
    total_size = 0
    try:
        with ZipFile(path, "r") as archive:
            entries = archive.infolist()
            if len(entries) > limits.max_archive_entries:
                raise ValueError("L'archive contient trop d'entrées.")
            for entry in entries:
                raw_name = entry.filename
                if not raw_name or len(raw_name) > limits.max_path_length:
                    raise ValueError("Nom de fichier ZIP vide ou trop long.")
                if "\\" in raw_name or raw_name.startswith(("/", "\\")):
                    raise ValueError(f"Chemin ZIP non sûr : {raw_name}")
                pure = PurePosixPath(raw_name)
                if pure.is_absolute() or ".." in pure.parts or (pure.parts and ":" in pure.parts[0]):
                    raise ValueError(f"Chemin ZIP non sûr : {raw_name}")
                normalized = raw_name.rstrip("/").casefold()
                if normalized and normalized in seen:
                    raise ValueError(f"Entrée ZIP en double : {raw_name}")
                if normalized:
                    seen.add(normalized)
                mode = (entry.external_attr >> 16) & 0xFFFF
                if stat.S_ISLNK(mode):
                    raise ValueError(f"Lien symbolique interdit dans l'archive : {raw_name}")
                if entry.flag_bits & 0x1:
                    raise ValueError("Les entrées ZIP chiffrées ne sont pas acceptées.")
                if entry.file_size < 0 or entry.compress_size < 0:
                    raise ValueError("Taille d'entrée ZIP invalide.")
                total_size += entry.file_size
                if total_size > limits.max_archive_uncompressed_bytes:
                    raise ValueError("Taille totale décompressée de l'archive trop importante.")
                if entry.file_size and entry.compress_size == 0:
                    raise ValueError(f"Ratio de compression suspect : {raw_name}")
                if entry.compress_size:
                    ratio = entry.file_size / entry.compress_size
                    if ratio > limits.max_compression_ratio:
                        raise ValueError(f"Ratio de compression excessif : {raw_name}")
                names.append(raw_name)
    except BadZipFile as exc:
        raise ValueError(f"Archive ZIP invalide : {exc}") from exc
    return names


class FrameMetrics:
    """Mesures CPU bornées : moyenne, maximum, percentile et dépassements de budget."""
    def __init__(self, *, history: int = DEFAULT_LIMITS.frame_history,
                 budget_ms: float = 16.67):
        if history < 1 or not math.isfinite(budget_ms) or budget_ms <= 0:
            raise ValueError("Historique ou budget de frame invalide.")
        self._samples: deque[float] = deque(maxlen=history)
        self.budget_ms = float(budget_ms)
        self.over_budget = 0

    def record(self, frame_ms: float) -> None:
        value = float(frame_ms)
        if not math.isfinite(value) or value < 0:
            raise ValueError("La durée de frame doit être finie et positive.")
        self._samples.append(value)
        if value > self.budget_ms:
            self.over_budget += 1

    def snapshot(self) -> dict[str, float | int]:
        if not self._samples:
            return {"samples": 0, "average_ms": 0.0, "max_ms": 0.0,
                    "p95_ms": 0.0, "over_budget": self.over_budget}
        ordered = sorted(self._samples)
        index = max(0, math.ceil(len(ordered) * 0.95) - 1)
        return {
            "samples": len(ordered),
            "average_ms": sum(ordered) / len(ordered),
            "max_ms": max(ordered),
            "p95_ms": ordered[index],
            "over_budget": self.over_budget,
        }

    def reset(self) -> None:
        self._samples.clear()
        self.over_budget = 0
