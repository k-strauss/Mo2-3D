"""Pipeline d'import des ressources du projet Mo2-3D (phase 4)."""
from __future__ import annotations

import json
import shutil
import struct
from pathlib import Path

IMAGE_EXTENSIONS = {".png", ".jpg", ".jpeg", ".bmp", ".gif"}
MODEL_EXTENSIONS = {".obj", ".glb", ".gltf", ".fbx"}
AUDIO_EXTENSIONS = {".wav", ".ogg", ".mp3"}
SUPPORTED_EXTENSIONS = IMAGE_EXTENSIONS | MODEL_EXTENSIONS | AUDIO_EXTENSIONS


def classify_asset(path: str | Path) -> str:
    extension = Path(path).suffix.lower()
    if extension in IMAGE_EXTENSIONS:
        return "image"
    if extension in MODEL_EXTENSIONS:
        return "model3d"
    if extension in AUDIO_EXTENSIONS:
        return "audio"
    raise ValueError(f"Format de ressource non pris en charge : {extension or '(sans extension)'}")


def validate_asset(path: str | Path, kind: str | None = None) -> dict:
    source = Path(path)
    if not source.is_file():
        raise FileNotFoundError(f"Fichier introuvable : {source}")
    kind = kind or classify_asset(source)
    if source.stat().st_size == 0:
        raise ValueError("Le fichier de ressource est vide.")
    if kind == "model3d":
        suffix = source.suffix.lower()
        if suffix == ".obj":
            content = source.read_text(encoding="utf-8-sig", errors="replace")
            if not any(line.lstrip().startswith(("v ", "v\t")) for line in content.splitlines()):
                raise ValueError("Le fichier OBJ ne contient aucun sommet 'v'.")
            if not any(line.lstrip().startswith(("f ", "f\t")) for line in content.splitlines()):
                raise ValueError("Le fichier OBJ ne contient aucune face 'f'.")
        elif suffix == ".gltf":
            data = json.loads(source.read_text(encoding="utf-8"))
            if not isinstance(data, dict) or not isinstance(data.get("asset"), dict):
                raise ValueError("Fichier glTF invalide : bloc asset absent.")
            if not str(data["asset"].get("version", "")).startswith("2"):
                raise ValueError("Seule la version glTF 2.x est prise en charge.")
        elif suffix == ".glb":
            header = source.read_bytes()[:12]
            if len(header) != 12:
                raise ValueError("En-tête GLB incomplet.")
            magic, version, declared_length = struct.unpack("<4sII", header)
            if magic != b"glTF" or version != 2 or declared_length != source.stat().st_size:
                raise ValueError("Fichier GLB invalide (signature, version ou taille).")
        elif suffix == ".fbx":
            header = source.read_bytes()[:27]
            if not (header.startswith(b"Kaydara FBX Binary") or
                    source.read_bytes()[:256].lstrip().startswith(b"; FBX")):
                raise ValueError("Signature FBX non reconnue.")
    return {"kind": kind, "extension": source.suffix.lower(), "size": source.stat().st_size}


def import_asset(project, source_path: str | Path, *, sprite_columns: int = 1,
                 sprite_rows: int = 1, sprite_fps: int = 12) -> dict:
    """Copie une ressource dans Assets et écrit un manifeste .mo2asset."""
    source = Path(source_path).resolve()
    info = validate_asset(source)
    if sprite_columns < 1 or sprite_rows < 1 or sprite_fps < 1:
        raise ValueError("Les colonnes, lignes et FPS de spritesheet doivent être positifs.")
    folder = {"image": "Images", "model3d": "Models", "audio": "Audio"}[info["kind"]]
    destination_dir = project.resolve_asset(f"Assets/{folder}")
    destination_dir.mkdir(parents=True, exist_ok=True)
    destination = destination_dir / source.name
    if destination.exists():
        stem, suffix, index = source.stem, source.suffix, 1
        while destination.exists():
            destination = destination_dir / f"{stem}_{index}{suffix}"
            index += 1
    shutil.copy2(source, destination)
    relative = destination.relative_to(project.root).as_posix()
    metadata = {
        "format": "mo2asset", "version": 1, "name": destination.stem,
        "source_name": source.name, "path": relative, **info,
    }
    if info["kind"] == "image":
        metadata["spritesheet"] = {
            "columns": int(sprite_columns), "rows": int(sprite_rows),
            "frame_count": int(sprite_columns * sprite_rows), "fps": int(sprite_fps),
        }
    manifest = destination.with_suffix(destination.suffix + ".mo2asset")
    manifest.write_text(json.dumps(metadata, ensure_ascii=False, indent=2) + "\n",
                        encoding="utf-8")
    return metadata
