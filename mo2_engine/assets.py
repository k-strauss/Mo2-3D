"""Importation et lecture des ressources de projets Mo2-3D."""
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


def validate_asset(path: str | Path) -> dict:
    source = Path(path)
    if not source.is_file():
        raise FileNotFoundError(f"Fichier introuvable : {source}")
    kind = classify_asset(source)
    size = source.stat().st_size
    if size == 0:
        raise ValueError("Le fichier de ressource est vide.")
    suffix = source.suffix.lower()
    if suffix == ".obj":
        load_obj_mesh(source)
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
        if magic != b"glTF" or version != 2 or declared_length != size:
            raise ValueError("Fichier GLB invalide (signature, version ou taille).")
    elif suffix == ".fbx":
        header = source.read_bytes()[:27]
        prefix = source.read_bytes()[:256].lstrip()
        if not (header.startswith(b"Kaydara FBX Binary") or prefix.startswith(b"; FBX")):
            raise ValueError("Signature FBX non reconnue.")
    return {"kind": kind, "extension": suffix, "size": size}


def load_obj_mesh(path: str | Path) -> dict:
    """Lit les sommets et faces OBJ (indices positifs ou négatifs)."""
    source = Path(path)
    vertices: list[tuple[float, float, float]] = []
    faces: list[tuple[int, ...]] = []
    for line_number, raw in enumerate(source.read_text(encoding="utf-8-sig", errors="replace").splitlines(), 1):
        line = raw.partition("#")[0].strip()
        if not line:
            continue
        parts = line.split()
        if parts[0] == "v":
            if len(parts) < 4:
                raise ValueError(f"Sommet OBJ incomplet à la ligne {line_number}.")
            try:
                vertices.append((float(parts[1]), float(parts[2]), float(parts[3])))
            except ValueError as error:
                raise ValueError(f"Sommet OBJ invalide à la ligne {line_number}.") from error
        elif parts[0] == "f":
            if len(parts) < 4:
                raise ValueError(f"Face OBJ invalide à la ligne {line_number}.")
            indices = []
            for token in parts[1:]:
                try:
                    raw_index = int(token.split("/", 1)[0])
                except ValueError as error:
                    raise ValueError(f"Indice de face OBJ invalide à la ligne {line_number}.") from error
                index = raw_index - 1 if raw_index > 0 else len(vertices) + raw_index
                if index < 0 or index >= len(vertices):
                    raise ValueError(f"Indice de sommet OBJ hors limites à la ligne {line_number}.")
                indices.append(index)
            faces.append(tuple(indices))
    if not vertices or not faces:
        raise ValueError("Le fichier OBJ doit contenir au moins un sommet et une face.")
    return {"vertices": vertices, "faces": faces}


def import_asset(project, source_path: str | Path, *, sprite_columns: int = 1,
                 sprite_rows: int = 1, sprite_fps: int = 12) -> dict:
    """Valide et copie une ressource dans Assets avec un manifeste .mo2asset."""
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
