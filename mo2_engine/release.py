"""Contrôles statiques de préparation d'une distribution Mo2-3D."""
from __future__ import annotations

from pathlib import Path
from typing import Any

from .version import ENGINE_VERSION, LANGUAGE_VERSION, RELEASE_CHANNEL

REQUIRED_FILES = (
    "interpreteur.py",
    "mo2_compiler.py",
    "mo2_editor.py",
    "requirements.txt",
    "CMakeLists.txt",
    "native/CMakeLists.txt",
    "native/src/scene.cpp",
    "native/src/opengl_renderer.cpp",
    "mo2_engine/engine.py",
    "mo2_engine/compiler.py",
    "mo2_engine/csharp.py",
    "mo2_engine/plugins.py",
    "mo2_engine/network.py",
    "mo2_engine/hardening.py",
    "integrations/csharp/Mo2.Host/Mo2.Host.csproj",
    ".github/workflows/build.yml",
    ".github/workflows/multiplatform.yml",
)


def check_release_readiness(root: str | Path) -> dict[str, Any]:
    """Vérifie les fichiers indispensables ; ne compile pas et ne lance pas les tests."""
    base = Path(root).resolve()
    missing = [item for item in REQUIRED_FILES if not (base / item).is_file()]
    docs = base / "docs"
    for number in range(1, 31):
        if not any(docs.glob(f"PHASE_{number}_*.md")):
            missing.append(f"docs/PHASE_{number}_*.md")
    return {
        "engine_version": ENGINE_VERSION,
        "language_version": LANGUAGE_VERSION,
        "release_channel": RELEASE_CHANNEL,
        "ready_for_final_build": not missing,
        "missing_files": missing,
        "checks_performed": [
            "presence des fichiers principaux",
            "presence de la documentation des phases 1 a 30",
            "presence des workflows de compilation",
        ],
        "checks_not_performed": [
            "compilation C++ et C#",
            "execution des tests",
            "validation sur Windows, Linux et macOS",
            "signature et notarisation des distributions",
        ],
    }
