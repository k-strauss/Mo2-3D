"""Adaptateur de données entre les dictionnaires de l'interpréteur et le moteur."""
from __future__ import annotations

from copy import deepcopy
from typing import Any

from .models import Component, GameObject


def game_object_from_interpreter(data: dict[str, Any], *, fallback_label: str = "Objet importé") -> GameObject:
    """Convertit un objet interprété sans modifier son dictionnaire d'origine.

    Le nom interne de l'éditeur (label) n'ajoute jamais de procédé name= au langage.
    Les données d'origine sont conservées dans le composant Mo2DSource.
    """
    if not isinstance(data, dict):
        raise TypeError("L'objet de l'interpréteur doit être un dictionnaire.")
    label = data.get("name") or fallback_label
    position = {
        "x": data.get("px", 0),
        "y": data.get("py", 0),
        "z": data.get("pz", 0),
    }
    size = {
        "x": data.get("x", 1),
        "y": data.get("y", 1),
        "z": data.get("z", 1),
    }
    rotation = {
        "x": data.get("rotationX", 0),
        "y": data.get("rotationY", 0),
        "z": data.get("rotationZ", data.get("rotation", 0)),
    }
    obj = GameObject(label=str(label))
    obj.add_component(Component("Transform", {
        "position": position,
        "rotation": rotation,
        "size": size,
    }))
    obj.add_component(Component("Mo2DSource", {
        "family": data.get("famille", data.get("fonction", "unknown")),
        "properties": deepcopy(data),
    }))
    return obj


def interpreter_data_from_game_object(game_object: GameObject) -> dict[str, Any]:
    """Récupère les données Mo2-3D d'origine sans inventer de propriété name."""
    source = game_object.get_component("Mo2DSource")
    if source is None:
        return {}
    properties = source.properties.get("properties", {})
    if not isinstance(properties, dict):
        return {}
    return deepcopy(properties)
