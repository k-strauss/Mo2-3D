"""Modèles de données neutres pour les scènes et les objets Mo2-3D.

Ce module ne dépend ni de Pygame ni d'un moteur graphique : il définit
uniquement les données partagées par l'éditeur, l'interpréteur et le moteur.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any
from uuid import uuid4


SCENE_FORMAT_VERSION = 1


def _new_id() -> str:
    return uuid4().hex


@dataclass
class Component:
    """Composant générique attaché à un objet de scène."""

    type: str
    properties: dict[str, Any] = field(default_factory=dict)
    enabled: bool = True

    def __post_init__(self) -> None:
        if not isinstance(self.type, str) or not self.type.strip():
            raise ValueError("Le type d'un composant doit être un texte non vide.")
        if not isinstance(self.properties, dict):
            raise TypeError("Les propriétés d'un composant doivent former un dictionnaire.")

    def to_dict(self) -> dict[str, Any]:
        return {
            "type": self.type,
            "enabled": self.enabled,
            "properties": self.properties,
        }

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "Component":
        if not isinstance(data, dict):
            raise TypeError("Un composant doit être représenté par un objet JSON.")
        return cls(
            type=data["type"],
            enabled=bool(data.get("enabled", True)),
            properties=dict(data.get("properties", {})),
        )


@dataclass
class GameObject:
    """Objet de scène. Son identifiant interne est indépendant du langage."""

    label: str = "Objet"
    id: str = field(default_factory=_new_id)
    active: bool = True
    components: list[Component] = field(default_factory=list)

    def __post_init__(self) -> None:
        if not isinstance(self.label, str) or not self.label.strip():
            raise ValueError("Le libellé d'un objet doit être un texte non vide.")
        if not isinstance(self.id, str) or not self.id.strip():
            raise ValueError("L'identifiant d'un objet doit être un texte non vide.")
        if not all(isinstance(item, Component) for item in self.components):
            raise TypeError("La liste components ne peut contenir que des Component.")

    def add_component(self, component: Component) -> Component:
        if not isinstance(component, Component):
            raise TypeError("Un objet ne peut recevoir qu'un Component.")
        self.components.append(component)
        return component

    def get_components(self, component_type: str) -> list[Component]:
        return [item for item in self.components if item.type == component_type]

    def get_component(self, component_type: str) -> Component | None:
        return next((item for item in self.components if item.type == component_type), None)

    def remove_component(self, component: Component) -> None:
        self.components.remove(component)

    def to_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "label": self.label,
            "active": self.active,
            "components": [item.to_dict() for item in self.components],
        }

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "GameObject":
        if not isinstance(data, dict):
            raise TypeError("Un objet de scène doit être représenté par un objet JSON.")
        return cls(
            id=data["id"],
            label=data.get("label", "Objet"),
            active=bool(data.get("active", True)),
            components=[Component.from_dict(item) for item in data.get("components", [])],
        )


@dataclass
class Scene:
    """Scène sauvegardable contenant des objets et des réglages."""

    name: str = "Main"
    id: str = field(default_factory=_new_id)
    objects: list[GameObject] = field(default_factory=list)
    settings: dict[str, Any] = field(default_factory=dict)

    def __post_init__(self) -> None:
        if not isinstance(self.name, str) or not self.name.strip():
            raise ValueError("Le nom d'une scène doit être un texte non vide.")
        if not isinstance(self.settings, dict):
            raise TypeError("Les réglages d'une scène doivent former un dictionnaire.")
        if not all(isinstance(item, GameObject) for item in self.objects):
            raise TypeError("Une scène ne peut contenir que des GameObject.")
        ids = [item.id for item in self.objects]
        if len(ids) != len(set(ids)):
            raise ValueError("Une scène ne peut pas contenir deux objets avec le même identifiant.")

    def add_object(self, game_object: GameObject) -> GameObject:
        if not isinstance(game_object, GameObject):
            raise TypeError("Une scène ne peut recevoir qu'un GameObject.")
        if any(item.id == game_object.id for item in self.objects):
            raise ValueError(f"L'objet {game_object.id} existe déjà dans cette scène.")
        self.objects.append(game_object)
        return game_object

    def remove_object(self, object_id: str) -> GameObject:
        for index, item in enumerate(self.objects):
            if item.id == object_id:
                return self.objects.pop(index)
        raise KeyError(f"Aucun objet avec l'identifiant {object_id}.")

    def find_object(self, object_id: str) -> GameObject | None:
        return next((item for item in self.objects if item.id == object_id), None)

    def to_dict(self) -> dict[str, Any]:
        return {
            "format": "mo2scene",
            "format_version": SCENE_FORMAT_VERSION,
            "id": self.id,
            "name": self.name,
            "settings": self.settings,
            "objects": [item.to_dict() for item in self.objects],
        }

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "Scene":
        if not isinstance(data, dict) or data.get("format") != "mo2scene":
            raise ValueError("Le fichier ne contient pas une scène Mo2-3D valide.")
        version = data.get("format_version")
        if version != SCENE_FORMAT_VERSION:
            raise ValueError(f"Version de scène non prise en charge : {version!r}.")
        return cls(
            id=data["id"],
            name=data.get("name", "Main"),
            settings=dict(data.get("settings", {})),
            objects=[GameObject.from_dict(item) for item in data.get("objects", [])],
        )
