"""Système d'interface utilisateur 2D indépendant du backend graphique."""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any
from uuid import uuid4


def _id() -> str:
    return uuid4().hex


@dataclass
class UIRect:
    x: float = 0.0
    y: float = 0.0
    width: float = 100.0
    height: float = 40.0

    def contains(self, x: float, y: float) -> bool:
        return self.width > 0 and self.height > 0 and self.x <= x <= self.x + self.width and self.y <= y <= self.y + self.height


@dataclass
class UIElement:
    """Élément d'interface sérialisable : bouton, texte, image, slider, etc."""
    kind: str = "panel"
    name: str = "Element"
    id: str = field(default_factory=_id)
    rect: UIRect = field(default_factory=UIRect)
    anchor_min: tuple[float, float] = (0.0, 0.0)
    anchor_max: tuple[float, float] = (0.0, 0.0)
    pivot: tuple[float, float] = (0.0, 0.0)
    preferred_size: tuple[float, float] = (100.0, 40.0)
    text: str = ""
    image: str = ""
    visible: bool = True
    interactable: bool = True
    enabled: bool = True
    value: float | bool | str = 0.0
    minimum: float = 0.0
    maximum: float = 1.0
    children: list["UIElement"] = field(default_factory=list)
    layout: dict[str, Any] = field(default_factory=dict)
    style: dict[str, Any] = field(default_factory=dict)

    KINDS = {"canvas", "panel", "button", "label", "image", "slider", "toggle", "progress", "input"}

    def __post_init__(self) -> None:
        if self.kind not in self.KINDS:
            raise ValueError(f"Type d'élément UI inconnu : {self.kind}")
        if not self.name.strip() or not self.id.strip():
            raise ValueError("Un élément UI doit avoir un nom et un identifiant.")
        if self.maximum < self.minimum:
            raise ValueError("La valeur maximale doit être supérieure ou égale à la minimale.")
        if not all(isinstance(child, UIElement) for child in self.children):
            raise TypeError("Les enfants UI doivent être des UIElement.")

    def add(self, child: "UIElement") -> "UIElement":
        if child is self or any(item.id == child.id for item in self.children):
            raise ValueError("Enfant UI invalide ou déjà présent.")
        self.children.append(child)
        return child

    def to_dict(self) -> dict[str, Any]:
        return {
            "kind": self.kind, "name": self.name, "id": self.id,
            "rect": vars(self.rect), "anchor_min": list(self.anchor_min),
            "anchor_max": list(self.anchor_max), "pivot": list(self.pivot),
            "preferred_size": list(self.preferred_size), "text": self.text,
            "image": self.image, "visible": self.visible,
            "interactable": self.interactable, "enabled": self.enabled,
            "value": self.value, "minimum": self.minimum, "maximum": self.maximum,
            "children": [child.to_dict() for child in self.children],
            "layout": self.layout, "style": self.style,
        }

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "UIElement":
        if not isinstance(data, dict):
            raise TypeError("Un élément UI doit être un objet.")
        return cls(
            kind=data.get("kind", "panel"), name=data.get("name", "Element"),
            id=data.get("id", _id()), rect=UIRect(**data.get("rect", {})),
            anchor_min=tuple(data.get("anchor_min", (0, 0))),
            anchor_max=tuple(data.get("anchor_max", (0, 0))),
            pivot=tuple(data.get("pivot", (0, 0))),
            preferred_size=tuple(data.get("preferred_size", (100, 40))),
            text=data.get("text", ""), image=data.get("image", ""),
            visible=bool(data.get("visible", True)),
            interactable=bool(data.get("interactable", True)),
            enabled=bool(data.get("enabled", True)), value=data.get("value", 0.0),
            minimum=float(data.get("minimum", 0)), maximum=float(data.get("maximum", 1)),
            children=[cls.from_dict(item) for item in data.get("children", [])],
            layout=dict(data.get("layout", {})), style=dict(data.get("style", {})),
        )


@dataclass
class UIDocument:
    name: str = "UI"
    root: UIElement = field(default_factory=lambda: UIElement(kind="canvas", name="Canvas"))
    reference_width: int = 1280
    reference_height: int = 720
    scale_mode: str = "scale_with_screen"

    def __post_init__(self) -> None:
        if self.reference_width <= 0 or self.reference_height <= 0:
            raise ValueError("La résolution de référence doit être positive.")
        if self.scale_mode not in {"constant", "scale_with_screen", "expand"}:
            raise ValueError("Mode de mise à l'échelle UI inconnu.")
        if self.root.kind != "canvas":
            raise ValueError("La racine d'un document UI doit être un canvas.")

    def to_dict(self) -> dict[str, Any]:
        return {"name": self.name, "reference_width": self.reference_width,
                "reference_height": self.reference_height, "scale_mode": self.scale_mode,
                "root": self.root.to_dict()}

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "UIDocument":
        return cls(name=data.get("name", "UI"), root=UIElement.from_dict(data["root"]),
                   reference_width=int(data.get("reference_width", 1280)),
                   reference_height=int(data.get("reference_height", 720)),
                   scale_mode=data.get("scale_mode", "scale_with_screen"))


@dataclass(frozen=True)
class UIEvent:
    type: str
    target_id: str
    value: Any = None


class UISystem:
    """Layout responsive et interactions pointeur/clavier pour les documents UI."""

    def __init__(self) -> None:
        self.documents: list[UIDocument] = []
        self._rects: dict[str, UIRect] = {}
        self._pressed_id: str | None = None
        self._focused_id: str | None = None
        self._events: list[UIEvent] = []
        self.viewport = (1280, 720)

    def add_document(self, document: UIDocument) -> None:
        if any(item.name == document.name for item in self.documents):
            raise ValueError(f"Document UI déjà enregistré : {document.name}")
        self.documents.append(document)
        self.layout(*self.viewport)

    def remove_document(self, name: str) -> bool:
        for index, document in enumerate(self.documents):
            if document.name == name:
                del self.documents[index]
                self.layout(*self.viewport)
                return True
        return False

    def find_element(self, element_id: str) -> UIElement | None:
        def walk(node):
            if node.id == element_id:
                return node
            for child in node.children:
                found = walk(child)
                if found is not None:
                    return found
            return None
        for document in self.documents:
            found = walk(document.root)
            if found is not None:
                return found
        return None

    def layout(self, width: int, height: int) -> dict[str, UIRect]:
        if width <= 0 or height <= 0:
            raise ValueError("La taille du viewport doit être positive.")
        self.viewport = (int(width), int(height))
        self._rects.clear()
        for document in self.documents:
            sx, sy = width / document.reference_width, height / document.reference_height
            if document.scale_mode == "constant":
                sx = sy = 1.0
            elif document.scale_mode == "expand":
                sx = sy = max(sx, sy)
            self._layout_children(document.root, UIRect(0, 0, width, height), sx, sy)
        return dict(self._rects)

    def _layout_children(self, parent: UIElement, parent_rect: UIRect, sx: float, sy: float) -> None:
        children = [child for child in parent.children if child.visible]
        direction = parent.layout.get("direction")
        if direction in {"horizontal", "vertical"}:
            padding = float(parent.layout.get("padding", 0))
            spacing = float(parent.layout.get("spacing", 0))
            cursor = parent_rect.x + padding if direction == "horizontal" else parent_rect.y + padding
            for child in children:
                w, h = child.preferred_size[0] * sx, child.preferred_size[1] * sy
                if direction == "horizontal":
                    rect = UIRect(cursor, parent_rect.y + padding, w, max(0, parent_rect.height - 2 * padding))
                    cursor += w + spacing
                else:
                    rect = UIRect(parent_rect.x + padding, cursor, max(0, parent_rect.width - 2 * padding), h)
                    cursor += h + spacing
                self._rects[child.id] = rect
                self._layout_children(child, rect, sx, sy)
            return
        for child in children:
            amin, amax, pivot = child.anchor_min, child.anchor_max, child.pivot
            left = parent_rect.x + parent_rect.width * amin[0] + child.rect.x * sx
            top = parent_rect.y + parent_rect.height * amin[1] + child.rect.y * sy
            right = parent_rect.x + parent_rect.width * amax[0] + (child.rect.x + child.rect.width) * sx
            bottom = parent_rect.y + parent_rect.height * amax[1] + (child.rect.y + child.rect.height) * sy
            w, h = right - left, bottom - top
            rect = UIRect(left - w * pivot[0], top - h * pivot[1], w, h)
            self._rects[child.id] = rect
            self._layout_children(child, rect, sx, sy)

    def _hit_test(self, x: float, y: float) -> UIElement | None:
        def walk(node):
            for child in reversed(node.children):
                if not child.visible or not child.enabled:
                    continue
                found = walk(child)
                rect = self._rects.get(child.id)
                if found is not None:
                    return found
                if rect and rect.contains(x, y) and child.kind in {"button", "slider", "toggle", "input"} and child.interactable:
                    return child
            return None
        for document in reversed(self.documents):
            found = walk(document.root)
            if found is not None:
                return found
        return None

    def pointer_down(self, x: float, y: float) -> bool:
        target = self._hit_test(x, y)
        self._pressed_id = target.id if target else None
        if target and target.kind == "input":
            self._focused_id = target.id
            self._events.append(UIEvent("focus", target.id))
        elif target is None:
            self._focused_id = None
        if target and target.kind == "slider":
            self._set_slider(target, x)
        return target is not None

    def pointer_move(self, x: float, y: float) -> bool:
        target = self.find_element(self._pressed_id) if self._pressed_id else None
        if target and target.kind == "slider":
            self._set_slider(target, x)
            return True
        return False

    def pointer_up(self, x: float, y: float) -> bool:
        pressed = self.find_element(self._pressed_id) if self._pressed_id else None
        released = self._hit_test(x, y)
        self._pressed_id = None
        if pressed is None or released is None or pressed.id != released.id:
            return False
        if pressed.kind == "button":
            self._events.append(UIEvent("click", pressed.id))
        elif pressed.kind == "toggle":
            pressed.value = not bool(pressed.value)
            self._events.append(UIEvent("change", pressed.id, pressed.value))
        elif pressed.kind == "slider":
            self._set_slider(pressed, x)
        elif pressed.kind == "input":
            self._focused_id = pressed.id
        return True

    def _set_slider(self, element: UIElement, x: float) -> None:
        rect = self._rects[element.id]
        ratio = 0.0 if rect.width <= 0 else min(1.0, max(0.0, (x - rect.x) / rect.width))
        value = element.minimum + ratio * (element.maximum - element.minimum)
        if value != element.value:
            element.value = value
            self._events.append(UIEvent("change", element.id, value))

    def text_input(self, text: str) -> bool:
        target = self.find_element(self._focused_id) if self._focused_id else None
        if target is None or target.kind != "input" or not target.enabled or not target.interactable:
            return False
        target.text += text
        self._events.append(UIEvent("change", target.id, target.text))
        return True

    def key_backspace(self) -> bool:
        target = self.find_element(self._focused_id) if self._focused_id else None
        if target is None or target.kind != "input" or not target.text:
            return False
        target.text = target.text[:-1]
        self._events.append(UIEvent("change", target.id, target.text))
        return True

    def drain_events(self) -> list[UIEvent]:
        events, self._events = self._events, []
        return events

    def update(self, delta_time: float) -> None:
        # Réserve le point d'entrée commun pour les transitions UI animées futures.
        _ = max(0.0, float(delta_time))
