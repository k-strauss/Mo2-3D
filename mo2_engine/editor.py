"""Éditeur visuel intégré Mo2-3D Engine — phases 2 à 8."""
from __future__ import annotations

import json
import sys
import time
from pathlib import Path

from PySide6.QtCore import Qt, QTimer, QRectF
from PySide6.QtGui import QAction, QColor, QPainter, QPen, QImage, QPolygonF
from PySide6.QtWidgets import (
    QApplication, QDockWidget, QFileDialog, QFormLayout, QHBoxLayout, QInputDialog, QCheckBox,
    QLabel, QLineEdit, QMainWindow, QMessageBox, QPushButton, QTreeWidget, QDoubleSpinBox,
    QTreeWidgetItem, QTextEdit, QToolBar, QVBoxLayout, QWidget,
)

from .engine import EngineSession
from .models import Component, GameObject
from .project import Project
from .assets import IMAGE_EXTENSIONS, import_asset, load_obj_mesh
from .physics import ensure_physics_components
from .animation import ensure_animator
from .behaviors import ensure_behavior
from .advanced_ui import AdvancedPanel
from .export import export_project, validate_project
from .editor_tools import SceneHistory


class SceneViewport(QWidget):
    """Vue de scène 2D/3D avec rendu des objets de la scène active."""
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumSize(420, 300)
        self.setObjectName("sceneViewport")
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self.mode = "3D"
        self.scene = None
        self.zoom = 1.0
        self.project_root = None
        self._image_cache = {}
        self._mesh_cache = {}
        self._sprite_started = {}
        self.active_tool = 'select'
        self.editor = None
        self._drag_state = None
        self._ui_pointer_active = False
        self._animation_timer = QTimer(self)
        self._animation_timer.setInterval(33)
        self._animation_timer.timeout.connect(self.update)
        self._animation_timer.start()

    def set_scene(self, scene):
        self.scene = scene
        self.update()

    def set_project_root(self, root):
        self.project_root = Path(root) if root else None
        self._image_cache.clear()
        self._mesh_cache.clear()
        self.update()

    def set_mode(self, mode: str):
        self.mode = mode.upper()
        self.update()

    @staticmethod
    def _data(obj):
        transform = obj.get_component("Transform")
        source = obj.get_component("Mo2DSource")
        sprite = obj.get_component("SpriteRenderer")
        model = obj.get_component("ModelRenderer")
        material = obj.get_component("Material")
        light = obj.get_component("Light")
        emitter = obj.get_component("ParticleEmitter")
        sprite_props = sprite.properties if sprite else {}
        model_props = model.properties if model else {}
        material_props = material.properties if material else {}
        light_props = light.properties if light else {}
        emitter_props = emitter.properties if emitter else {}
        props = source.properties.get("properties", {}) if source else {}
        props = props if isinstance(props, dict) else {}
        pos = transform.properties.get("position", {}) if transform else {}
        size = transform.properties.get("size", {}) if transform else {}
        def num(value, default):
            try: return float(value)
            except (TypeError, ValueError): return float(default)
        return {
            "x": num(props.get("px", pos.get("x", 0)), 0),
            "y": num(props.get("py", pos.get("y", 0)), 0),
            "z": num(props.get("pz", pos.get("z", 0)), 0),
            "w": max(1, num(props.get("x", size.get("x", 80)), 80)),
            "h": max(1, num(props.get("y", size.get("y", 60)), 60)),
            "d": max(1, num(props.get("z", size.get("z", 60)), 60)),
            "shape": str(props.get("fonction", props.get("famille", "cube"))).lower(),
            "visible": bool(props.get("visible", True)),
            "rotation": num(props.get("rotationZ", props.get("rotation", (transform.properties.get("rotation", {}) if transform else {}).get("z", 0))), 0),
            "color": props.get("couleur", props.get("color", material_props.get("base_color", model_props.get("material", {}).get("base_color", "#6b9bd2")))),
            "sprite": sprite_props,
            "model": model_props,
            "material": material_props,
            "light": light_props,
            "emitter": emitter_props,
        }

    @staticmethod
    def _color(value):
        if isinstance(value, (tuple, list)) and len(value) >= 3:
            try: return QColor(*(max(0, min(255, int(v))) for v in value[:3]))
            except (TypeError, ValueError): pass
        color = QColor(str(value))
        return color if color.isValid() else QColor("#6b9bd2")

    def _lit_color(self, color, obj):
        if not self.scene or not self.editor:
            return color
        lights = self.editor.session.lighting.lights(self.scene)
        if not lights:
            return color
        factor = self.editor.session.lighting.intensity_at(self.scene, obj)
        return QColor(min(255, int(color.red() * factor)),
                      min(255, int(color.green() * factor)),
                      min(255, int(color.blue() * factor)), color.alpha())

    def _draw_effects(self, painter, objects):
        if not self.editor:
            return
        from PySide6.QtCore import QPointF
        for obj in objects:
            data = self._data(obj)
            center = self._object_screen_center(obj)
            light = data.get("light", {})
            if light and light.get("enabled", True):
                painter.save()
                painter.setPen(QPen(QColor(light.get("color", "#fff0c2")), 2))
                painter.setBrush(Qt.BrushStyle.NoBrush)
                radius = max(8, min(80, float(light.get("range", 250)) * self.zoom * 0.15))
                painter.drawEllipse(center, radius, radius)
                painter.setBrush(QColor(light.get("color", "#fff0c2")))
                painter.drawEllipse(center, 5, 5)
                painter.restore()
            emitter = obj.get_component("ParticleEmitter")
            if emitter and emitter.enabled:
                props = data.get("emitter", {})
                base = QColor(props.get("color", "#ff9b38"))
                for particle in self.editor.session.particles.particles_for(obj.id):
                    alpha = max(0, min(255, int(255 * (1 - particle["age"] / max(0.01, particle["life"])))))
                    color = QColor(base)
                    color.setAlpha(alpha)
                    diameter = max(1.0, float(props.get("size", 4.0)) * (1 - particle["age"] / particle["life"]))
                    painter.setPen(Qt.PenStyle.NoPen)
                    painter.setBrush(color)
                    painter.drawEllipse(QPointF(center.x() + particle["x"] * self.zoom,
                                                center.y() + particle["y"] * self.zoom),
                                        diameter, diameter)

    def _draw_obj_mesh(self, painter, obj, data):
        from PySide6.QtCore import QPointF
        path = self.project_root / data["model"]["asset_path"]
        key = str(path)
        mesh = self._mesh_cache.get(key)
        if mesh is None:
            try:
                mesh = load_obj_mesh(path)
            except (OSError, ValueError):
                return
            self._mesh_cache[key] = mesh
        vertices = mesh["vertices"]
        mins = [min(v[i] for v in vertices) for i in range(3)]
        maxs = [max(v[i] for v in vertices) for i in range(3)]
        center = [(mins[i] + maxs[i]) / 2 for i in range(3)]
        extent = max(maxs[i] - mins[i] for i in range(3)) or 1.0
        scale = 100.0 * self.zoom / extent
        import math
        angle = math.radians(data["rotation"])
        cx, cy = self.width() / 2, self.height() / 2
        projected = []
        for vertex in vertices:
            x, y, z = [(vertex[i] - center[i]) * scale for i in range(3)]
            xr = x * math.cos(angle) - y * math.sin(angle)
            yr = x * math.sin(angle) + y * math.cos(angle)
            factor = 500 / max(120, 500 + data["z"] + z)
            projected.append(QPointF(cx + (data["x"] + xr + z * .35) * factor,
                                     cy + (data["y"] + yr - z * .22) * factor))
        base = self._lit_color(self._color(data["color"]), obj)
        for face in mesh["faces"]:
            painter.setPen(QPen(QColor("#17202a"), 1))
            painter.setBrush(base)
            painter.drawPolygon(QPolygonF([projected[index] for index in face]))
        painter.setPen(QColor("#e8edf4"))
        painter.drawText(int(cx + data["x"]), int(cy + data["y"] - 65), obj.label)

    def paintEvent(self, event):
        from PySide6.QtCore import QPointF, QRectF
        from PySide6.QtGui import QPolygonF
        import math
        painter = QPainter(self)
        painter.setRenderHint(QPainter.RenderHint.Antialiasing)
        painter.fillRect(self.rect(), QColor("#20252d"))
        step = max(12, int(24 * self.zoom))
        painter.setPen(QPen(QColor("#303945"), 1))
        for x in range(0, self.width(), step): painter.drawLine(x, 0, x, self.height())
        for y in range(0, self.height(), step): painter.drawLine(0, y, self.width(), y)
        cx, cy = self.width() // 2, self.height() // 2
        painter.setPen(QPen(QColor("#a94f55"), 2)); painter.drawLine(cx, 0, cx, self.height())
        painter.setPen(QPen(QColor("#55a879"), 2)); painter.drawLine(0, cy, self.width(), cy)
        objects = [o for o in self.scene.objects if o.active] if self.scene else []
        if self.mode == "2D":
            for obj in objects:
                d = self._data(obj)
                if not d["visible"]: continue
                w, h = d["w"] * self.zoom, d["h"] * self.zoom
                x, y = cx + d["x"] * self.zoom - w/2, cy + d["y"] * self.zoom - h/2
                painter.save(); painter.translate(x+w/2, y+h/2); painter.rotate(d["rotation"])
                color = self._lit_color(self._color(d["color"]), obj); painter.setPen(QPen(color.lighter(145), 2)); painter.setBrush(color)
                rect = QRectF(-w/2, -h/2, w, h)
                if d["sprite"].get("asset_path") and self.project_root:
                    asset_file = self.project_root / d["sprite"]["asset_path"]
                    key = str(asset_file)
                    image = self._image_cache.get(key)
                    if image is None:
                        image = QImage(key)
                        self._image_cache[key] = image
                    if not image.isNull():
                        columns = max(1, int(d["sprite"].get("columns", 1)))
                        rows = max(1, int(d["sprite"].get("rows", 1)))
                        fps = max(1, int(d["sprite"].get("fps", 12)))
                        total = columns * rows
                        import time
                        started = self._sprite_started.setdefault(obj.id, time.monotonic())
                        current_frame = int(max(0.0, time.monotonic() - started) * fps)
                        frame = int(d["sprite"].get("frame", current_frame))
                        frame = frame % total if d["sprite"].get("loop", True) else min(total - 1, frame)
                        frame_w, frame_h = image.width() // columns, image.height() // rows
                        if frame_w > 0 and frame_h > 0:
                            source_rect = QRectF((frame % columns) * frame_w, (frame // columns) * frame_h, frame_w, frame_h)
                            painter.drawImage(rect, image, source_rect)
                        else:
                            painter.drawRoundedRect(rect, 3, 3)
                    else:
                        painter.drawRoundedRect(rect, 3, 3)
                elif d["material"].get("texture_path") and self.project_root:
                    texture_path = self.project_root / d["material"]["texture_path"]
                    texture_key = str(texture_path)
                    texture = self._image_cache.get(texture_key)
                    if texture is None:
                        texture = QImage(texture_key)
                        self._image_cache[texture_key] = texture
                    if not texture.isNull():
                        painter.drawImage(rect, texture)
                    else:
                        painter.drawRoundedRect(rect, 3, 3)
                elif "circle" in d["shape"] or "oval" in d["shape"]: painter.drawEllipse(rect)
                elif "triangle" in d["shape"]:
                    painter.drawPolygon(QPolygonF([QPointF(0,-h/2), QPointF(w/2,h/2), QPointF(-w/2,h/2)]))
                else: painter.drawRoundedRect(rect, 3, 3)
                painter.restore(); painter.setPen(QColor("#e8edf4")); painter.drawText(int(x), int(y-5), obj.label)
        else:
            for obj in sorted(objects, key=lambda o: self._data(o)["z"], reverse=True):
                d = self._data(obj)
                if not d["visible"]: continue
                model_path = d["model"].get("asset_path")
                if model_path and str(model_path).lower().endswith(".obj") and self.project_root:
                    self._draw_obj_mesh(painter, obj, d)
                    continue
                w,h,z = d["w"]*self.zoom/2, d["h"]*self.zoom/2, d["d"]*self.zoom/2
                vertices=[(-w,-h,-z),(w,-h,-z),(w,h,-z),(-w,h,-z),(-w,-h,z),(w,-h,z),(w,h,z),(-w,h,z)]
                angle=math.radians(d["rotation"])
                def project(v):
                    x,y,zz=v; xr=x*math.cos(angle)-y*math.sin(angle); yr=x*math.sin(angle)+y*math.cos(angle)
                    factor=500/max(120,500+d["z"]+zz)
                    return QPointF(cx+(d["x"]+xr+zz*.35)*factor, cy+(d["y"]+yr-zz*.22)*factor)
                points=[project(v) for v in vertices]; base=self._lit_color(self._color(d["color"]), obj)
                faces=[((0,1,2,3),78),((4,5,6,7),112),((0,1,5,4),95),((1,2,6,5),68),((2,3,7,6),62),((3,0,4,7),84)]
                for indices,light in faces:
                    painter.setPen(QPen(QColor("#17202a"),1)); painter.setBrush(base.lighter(light))
                    painter.drawPolygon(QPolygonF([points[i] for i in indices]))
                painter.setPen(QColor("#e8edf4")); painter.drawText(points[0]+QPointF(0,-8),obj.label)
        self._draw_effects(painter, objects)
        selected = self.scene.find_object(self.editor.selected_object_id) if self.scene and self.editor and self.editor.selected_object_id else None
        if selected and selected.active:
            self._draw_gizmo(painter, selected)
        painter.setPen(QColor("#e4e9f0")); painter.drawText(18,28,f"VUE SCÈNE · {self.mode} · {self.active_tool.upper()}")
        painter.setPen(QColor("#aab4c2")); painter.drawText(18,self.height()-18,f"{len(self.scene.objects) if self.scene else 0} objet(s) · rendu aperçu")
        self._draw_ui_overlay(painter)
        painter.end()

    def _draw_ui_overlay(self, painter):
        if not self.editor:
            return
        ui = self.editor.session.ui
        rects = ui.layout(max(1, self.width()), max(1, self.height()))

        def draw(element):
            if not element.visible:
                return
            rect = rects.get(element.id)
            if rect is not None:
                from PySide6.QtCore import QRectF
                from PySide6.QtGui import QFont
                area = QRectF(rect.x, rect.y, rect.width, rect.height)
                style = element.style
                background = style.get("background")
                if background is None and element.kind in {"panel", "button", "input"}:
                    background = {"panel": "#202b3a", "button": "#3269a8", "input": "#111923"}.get(element.kind)
                if background:
                    painter.setBrush(QColor(background))
                    painter.setPen(QPen(QColor(style.get("border", "#8294aa")), 1))
                    painter.drawRoundedRect(area, float(style.get("radius", 5)), float(style.get("radius", 5)))
                if element.kind == "image" and element.image and self.project_root:
                    key = str(self.project_root / element.image)
                    image = self._image_cache.get(key)
                    if image is None:
                        image = QImage(key)
                        self._image_cache[key] = image
                    if not image.isNull():
                        painter.drawImage(area, image)
                elif element.kind in {"label", "button", "input"}:
                    painter.setPen(QColor(style.get("color", "#f3f6fb")))
                    painter.setFont(QFont(style.get("font", "Arial"), int(style.get("font_size", 12))))
                    painter.drawText(area.adjusted(8, 2, -8, -2),
                                     Qt.AlignmentFlag.AlignVCenter | Qt.AlignmentFlag.AlignLeft,
                                     element.text)
                elif element.kind in {"slider", "progress"}:
                    painter.setPen(Qt.PenStyle.NoPen)
                    painter.setBrush(QColor(style.get("track", "#536273")))
                    painter.drawRoundedRect(area, 4, 4)
                    span = max(0.0, element.maximum - element.minimum)
                    ratio = 0.0 if span == 0 else min(1.0, max(0.0, (float(element.value) - element.minimum) / span))
                    fill = QRectF(rect.x, rect.y, rect.width * ratio, rect.height)
                    painter.setBrush(QColor(style.get("fill", "#4b9be8")))
                    painter.drawRoundedRect(fill, 4, 4)
                    if element.kind == "slider":
                        painter.setBrush(QColor("#f5f7fa"))
                        painter.drawEllipse(rect.x + rect.width * ratio - 6, rect.y + rect.height / 2 - 6, 12, 12)
                elif element.kind == "toggle":
                    painter.setPen(QPen(QColor("#dce4ef"), 1))
                    painter.setBrush(QColor("#4b9be8") if element.value else QColor("#536273"))
                    painter.drawRoundedRect(area, 5, 5)
                    painter.setPen(QColor("#ffffff"))
                    painter.drawText(area, Qt.AlignmentFlag.AlignCenter, "✓" if element.value else "")
            for child in element.children:
                draw(child)

        for document in ui.documents:
            for element in document.root.children:
                draw(element)

    def _object_screen_center(self, obj):
        from PySide6.QtCore import QPointF
        d = self._data(obj)
        return QPointF(self.width()/2 + d["x"]*self.zoom, self.height()/2 + d["y"]*self.zoom)

    def _draw_gizmo(self, painter, obj):
        from PySide6.QtCore import QPointF
        center = self._object_screen_center(obj)
        painter.save()
        painter.setBrush(Qt.BrushStyle.NoBrush)
        painter.setPen(QPen(QColor("#f4f6fa"), 1, Qt.PenStyle.DashLine))
        painter.drawEllipse(center, 12, 12)
        if self.active_tool == "select":
            painter.drawRect(center.x()-8, center.y()-8, 16, 16)
        elif self.active_tool == "move":
            for end, color in ((QPointF(center.x()+66,center.y()),"#ef5555"),(QPointF(center.x(),center.y()-66),"#55c878"),(QPointF(center.x()+42,center.y()-42),"#5599ee")):
                painter.setPen(QPen(QColor(color), 3)); painter.drawLine(center,end)
                painter.setBrush(QColor(color)); painter.drawEllipse(end,5,5)
        elif self.active_tool == "rotate":
            painter.setPen(QPen(QColor("#e8b44d"), 3)); painter.drawEllipse(center, 42, 42)
        elif self.active_tool == "scale":
            painter.setPen(QPen(QColor("#55c878"), 3)); painter.drawLine(center,QPointF(center.x()+58,center.y()))
            painter.drawLine(center,QPointF(center.x(),center.y()-58))
            painter.setBrush(QColor("#55c878")); painter.drawRect(center.x()+52,center.y()-6,12,12)
            painter.drawRect(center.x()-6,center.y()-64,12,12)
        painter.restore()

    def _hit_test(self, point):
        if not self.scene: return None
        for obj in reversed(self.scene.objects):
            if not obj.active or not self._data(obj)["visible"]: continue
            center=self._object_screen_center(obj); d=self._data(obj)
            if abs(point.x()-center.x()) <= max(10,d["w"]*self.zoom/2) and abs(point.y()-center.y()) <= max(10,d["h"]*self.zoom/2):
                return obj
        return None

    def mousePressEvent(self, event):
        if event.button() != Qt.MouseButton.LeftButton: return super().mousePressEvent(event)
        point=event.position()
        if self.editor and self.editor.session.ui.pointer_down(point.x(), point.y()):
            self._ui_pointer_active = True
            self.update()
            event.accept()
            return
        obj=self._hit_test(point)
        if self.editor: self.editor.select_object(obj.id if obj else None)
        if obj and self.active_tool != "select":
            center=self._object_screen_center(obj)
            import math
            self._drag_state={"id":obj.id,"start":point,"center":center,"start_angle":math.atan2(point.y()-center.y(),point.x()-center.x()),"tool":self.active_tool}
        else: self._drag_state=None
        event.accept()

    def mouseMoveEvent(self, event):
        if self._ui_pointer_active and self.editor:
            point = event.position()
            self.editor.session.ui.pointer_move(point.x(), point.y())
            self.update()
            event.accept()
            return
        if not self._drag_state or not self.scene: return super().mouseMoveEvent(event)
        obj=self.scene.find_object(self._drag_state["id"])
        if obj is None: return
        import math
        state=self._drag_state; point=event.position()
        dx,dy=point.x()-state["start"].x(),point.y()-state["start"].y()
        transform=obj.get_component("Transform")
        if transform is None:
            transform=obj.add_component(Component("Transform",{"position":{"x":0,"y":0,"z":0},"rotation":{"x":0,"y":0,"z":0},"size":{"x":80,"y":60,"z":60}}))
        position=transform.properties.setdefault("position",{"x":0,"y":0,"z":0})
        rotation=transform.properties.setdefault("rotation",{"x":0,"y":0,"z":0})
        size=transform.properties.setdefault("size",{"x":80,"y":60,"z":60})
        if state["tool"] == "move":
            position["x"]=float(position.get("x",0))+dx/self.zoom
            position["y"]=float(position.get("y",0))+dy/self.zoom
        elif state["tool"] == "rotate":
            angle=math.atan2(point.y()-state["center"].y(),point.x()-state["center"].x())
            rotation["z"]=float(rotation.get("z",0))+math.degrees(angle-state["start_angle"])
            state["start_angle"]=angle
        elif state["tool"] == "scale":
            size["x"]=max(1.0,float(size.get("x",80))+dx/self.zoom)
            size["y"]=max(1.0,float(size.get("y",60))+dy/self.zoom)
        state["start"]=point; self.update(); event.accept()

    def mouseReleaseEvent(self, event):
        if self._ui_pointer_active and self.editor:
            point = event.position()
            self.editor.session.ui.pointer_up(point.x(), point.y())
            self._ui_pointer_active = False
            self.update()
            event.accept()
            return
        if self._drag_state and self.editor:
            self.editor.refresh_inspector(); self.editor.log("Transformation appliquée à l'objet sélectionné.")
        self._drag_state=None
        super().mouseReleaseEvent(event)


class Mo2EditorWindow(QMainWindow):
    """Fenêtre intégrée de l'éditeur Mo2-3D Engine."""

    def __init__(self, session: EngineSession | None = None):
        super().__init__()
        self.session = session or EngineSession()
        self.selected_object_id: str | None = None
        self.history = SceneHistory(limit=100)
        self.history.reset(self.session.active_scene)
        self.setWindowTitle("Mo2-3D Engine")
        self.resize(1440, 900)
        self.setMinimumSize(980, 640)
        self.physics_timer = QTimer(self)
        self.physics_timer.setInterval(16)
        self.physics_timer.timeout.connect(self._physics_tick)
        self.runtime_timer = QTimer(self)
        self.runtime_timer.setInterval(16)
        self.runtime_timer.timeout.connect(self._runtime_tick)
        self.diagnostics_timer = QTimer(self)
        self.diagnostics_timer.setInterval(500)
        self.diagnostics_timer.timeout.connect(self._refresh_diagnostics)
        self.diagnostics_timer.start()
        self._build_actions()
        self._build_center()
        self._build_docks()
        self._build_toolbar()
        self._build_menus()
        self._apply_theme()
        self.refresh_all()
        self.log("Mo2-3D Engine prêt — scène vide créée automatiquement.")
        self.statusBar().showMessage("Aucun projet ouvert · Scène Main")

    def _build_actions(self):
        self.action_new_project = QAction("Nouveau projet…", self)
        self.action_new_project.triggered.connect(self.new_project)
        self.action_open_project = QAction("Ouvrir un projet…", self)
        self.action_open_project.triggered.connect(self.open_project)
        self.action_save = QAction("Enregistrer", self)
        self.action_save.setShortcut("Ctrl+S")
        self.action_save.triggered.connect(self.save_project)
        self.action_new_object = QAction("Créer un objet", self)
        self.action_new_object.setShortcut("Ctrl+Shift+N")
        self.action_new_object.triggered.connect(self.add_object)
        self.action_undo = QAction("Annuler", self)
        self.action_undo.setShortcut("Ctrl+Z")
        self.action_undo.triggered.connect(self.undo)
        self.action_redo = QAction("Rétablir", self)
        self.action_redo.setShortcut("Ctrl+Y")
        self.action_redo.triggered.connect(self.redo)
        self.action_duplicate_object = QAction("Dupliquer l'objet sélectionné", self)
        self.action_duplicate_object.setShortcut("Ctrl+D")
        self.action_duplicate_object.triggered.connect(self.duplicate_object)
        self.action_delete_object = QAction("Supprimer l'objet sélectionné", self)
        self.action_delete_object.setShortcut("Delete")
        self.action_delete_object.triggered.connect(self.delete_object)
        self.action_import_assets = QAction("Importer des ressources…", self)
        self.action_import_assets.triggered.connect(self.import_assets)
        self.action_export_project = QAction("Exporter le projet…", self)
        self.action_export_project.triggered.connect(self.export_current_project)
        self.action_exit = QAction("Quitter", self)
        self.action_load_plugins = QAction("Charger les extensions du projet", self)
        self.action_load_plugins.triggered.connect(self.load_project_plugins)
        self.action_list_plugins = QAction("Afficher les extensions chargées", self)
        self.action_list_plugins.triggered.connect(self.show_loaded_plugins)
        self.action_close_plugins = QAction("Décharger les extensions", self)
        self.action_close_plugins.triggered.connect(self.close_project_plugins)
        self.action_exit.triggered.connect(self.close)
        self.action_undo.setEnabled(False)
        self.action_redo.setEnabled(False)

    def _build_center(self):
        self.viewport = SceneViewport(self)
        self.viewport.editor = self
        self.setCentralWidget(self.viewport)

    def _make_dock(self, title: str, widget: QWidget, area) -> QDockWidget:
        dock = QDockWidget(title, self)
        dock.setObjectName("dock_" + title.lower().replace(" ", "_"))
        dock.setWidget(widget)
        dock.setFeatures(
            QDockWidget.DockWidgetFeature.DockWidgetMovable
            | QDockWidget.DockWidgetFeature.DockWidgetFloatable
            | QDockWidget.DockWidgetFeature.DockWidgetClosable
        )
        self.addDockWidget(area, dock)
        return dock

    def _build_docks(self):
        self.hierarchy = QTreeWidget()
        self.hierarchy.setHeaderLabels(["Hiérarchie"])
        self.hierarchy.itemSelectionChanged.connect(self._selection_changed)
        self.hierarchy_dock = self._make_dock(
            "Hiérarchie", self.hierarchy, Qt.DockWidgetArea.LeftDockWidgetArea
        )

        self.inspector = QWidget()
        self.inspector_layout = QVBoxLayout(self.inspector)
        self.inspector_title = QLabel("Aucun objet sélectionné")
        self.inspector_title.setStyleSheet("font-size: 15px; font-weight: 600;")
        self.inspector_form = QFormLayout()
        self.inspector_layout.addWidget(self.inspector_title)
        self.inspector_layout.addLayout(self.inspector_form)
        self.inspector_layout.addStretch(1)
        self.inspector_dock = self._make_dock(
            "Inspecteur", self.inspector, Qt.DockWidgetArea.RightDockWidgetArea
        )

        self.project_tree = QTreeWidget()
        self.project_tree.setHeaderLabels(["Projet"])
        self.project_tree.itemDoubleClicked.connect(self._project_item_activated)
        self.project_dock = self._make_dock(
            "Projet", self.project_tree, Qt.DockWidgetArea.BottomDockWidgetArea
        )

        self.console = QTextEdit()
        self.console.setReadOnly(True)
        self.console_dock = self._make_dock(
            "Console", self.console, Qt.DockWidgetArea.BottomDockWidgetArea
        )
        self.diagnostics_dock = self._make_dock(
            "Débogueur · Profiler", self._make_diagnostics_panel(), Qt.DockWidgetArea.BottomDockWidgetArea
        )
        self.tabifyDockWidget(self.project_dock, self.console_dock)
        self.project_dock.raise_()

        self.tools_dock = self._make_dock(
            "Outils", self._make_tools_panel(), Qt.DockWidgetArea.LeftDockWidgetArea
        )
        self.physics_dock = self._make_dock(
            "Physique", self._make_physics_panel(), Qt.DockWidgetArea.RightDockWidgetArea
        )
        self.animation_dock = self._make_dock(
            "Animations", self._make_animation_panel(), Qt.DockWidgetArea.BottomDockWidgetArea
        )
        self.behavior_dock = self._make_dock(
            "Comportements", self._make_behavior_panel(), Qt.DockWidgetArea.LeftDockWidgetArea
        )
        self.advanced_dock = self._make_dock(
            "Audio · Lumières · Matériaux · Particules",
            AdvancedPanel(self), Qt.DockWidgetArea.BottomDockWidgetArea
        )
        self.tabifyDockWidget(self.project_dock, self.animation_dock)
        self.tabifyDockWidget(self.project_dock, self.advanced_dock)
        self.tabifyDockWidget(self.hierarchy_dock, self.behavior_dock)
        self.tabifyDockWidget(self.hierarchy_dock, self.tools_dock)
        self.hierarchy_dock.raise_()

    def _make_diagnostics_panel(self):
        panel = QWidget()
        layout = QVBoxLayout(panel)
        controls = QHBoxLayout()
        pause = QPushButton("⏸ Pause")
        pause.clicked.connect(lambda: self._set_debug_pause(True))
        resume = QPushButton("▶ Continuer")
        resume.clicked.connect(lambda: self._set_debug_pause(False))
        step = QPushButton("Pas-à-pas")
        step.clicked.connect(self._debug_step_frame)
        controls.addWidget(pause)
        controls.addWidget(resume)
        controls.addWidget(step)
        layout.addLayout(controls)
        self.debug_status = QLabel("Débogueur prêt · exécution autorisée")
        self.debug_status.setWordWrap(True)
        layout.addWidget(self.debug_status)
        breakpoint_row = QHBoxLayout()
        self.breakpoint_input = QLineEdit()
        self.breakpoint_input.setPlaceholderText("Chemin/jeu.mo2:ligne")
        breakpoint_row.addWidget(self.breakpoint_input)
        add_breakpoint = QPushButton("Ajouter le point d'arrêt")
        add_breakpoint.clicked.connect(self._add_debug_breakpoint)
        breakpoint_row.addWidget(add_breakpoint)
        layout.addLayout(breakpoint_row)
        self.diagnostics_output = QTextEdit()
        self.diagnostics_output.setReadOnly(True)
        self.diagnostics_output.setMinimumHeight(130)
        layout.addWidget(self.diagnostics_output)
        return panel

    def _set_debug_pause(self, paused):
        if paused:
            self.session.debugger.request_pause("Pause demandée depuis l'éditeur")
        else:
            self.session.debugger.resume()
        self._refresh_diagnostics()

    def _debug_step_frame(self):
        self.session.debugger.step_frame()
        if not self.runtime_timer.isActive():
            self.session.step_runtime(1.0 / 60.0)
            self.viewport.set_scene(self.session.active_scene)
        self._refresh_diagnostics()

    def _add_debug_breakpoint(self):
        value = self.breakpoint_input.text().strip()
        try:
            source, line_text = value.rsplit(":", 1)
            item = self.session.debugger.add_breakpoint(source, int(line_text))
            self.log(f"Point d'arrêt ajouté : {item.source}:{item.line}")
            self.breakpoint_input.clear()
            self._refresh_diagnostics()
        except (ValueError, OSError) as error:
            QMessageBox.warning(self, "Point d'arrêt invalide",
                                "Saisis un chemin de fichier suivi de :numéro_de_ligne.\\n" + str(error))

    def _refresh_diagnostics(self):
        if not hasattr(self, "diagnostics_output"):
            return
        debugger = self.session.debugger
        snapshot = self.session.profiler.snapshot()
        state = "EN PAUSE" if debugger.paused else "EN EXÉCUTION"
        reason = f" — {debugger.pause_reason}" if debugger.pause_reason else ""
        self.debug_status.setText(f"{state}{reason} · frame {debugger.frame_count} · "
                                  f"{len(debugger.breakpoints)} point(s) d'arrêt")
        lines = [
            f"FPS moyen estimé : {snapshot['fps']:.1f}",
            f"Frame actuelle : {snapshot['frame_ms']:.3f} ms",
            f"Frame moyenne : {snapshot['average_frame_ms']:.3f} ms",
            f"Frame maximum : {snapshot['max_frame_ms']:.3f} ms",
            "",
            "Temps par système (dernier / moyenne / maximum) :",
        ]
        for name, stats in snapshot["systems"].items():
            lines.append(f"• {name}: {stats['last_ms']:.3f} / "
                         f"{stats['average_ms']:.3f} / {stats['max_ms']:.3f} ms "
                         f"({stats['calls']} appels)")
        if "memory_current_mb" in snapshot:
            lines.extend(["", f"Mémoire Python : {snapshot['memory_current_mb']:.1f} Mo "
                           f"(pic {snapshot['memory_peak_mb']:.1f} Mo)"])
        if debugger.last_source:
            lines.extend(["", f"Dernier point d'arrêt : {debugger.last_source}:{debugger.last_line}",
                          f"Variables : {debugger.inspect_variables()}"])
        self.diagnostics_output.setPlainText("\\n".join(lines))

    def _make_tools_panel(self):
        panel = QWidget()
        layout = QVBoxLayout(panel)
        self.tool_buttons = {}
        for label, tool, shortcut in (("Sélection","select","Q"),("Déplacement","move","W"),("Rotation","rotate","E"),("Échelle","scale","R")):
            button=QPushButton(f"{label}  [{shortcut}]"); button.setCheckable(True); button.setChecked(tool=="select")
            button.clicked.connect(lambda checked,value=tool:self.set_tool(value)); self.tool_buttons[tool]=button; layout.addWidget(button)
        layout.addStretch(1)
        note=QLabel("Clique un objet puis manipule son gizmo. Les valeurs sont aussi modifiables dans l'inspecteur.")
        note.setWordWrap(True); note.setStyleSheet("color: #9aa6b5;"); layout.addWidget(note)
        return panel


    def _make_physics_panel(self):
        panel = QWidget()
        layout = QVBoxLayout(panel)
        self.physics_toggle = QPushButton("▶ Démarrer la simulation")
        self.physics_toggle.setCheckable(True)
        self.physics_toggle.toggled.connect(self._toggle_physics)
        layout.addWidget(self.physics_toggle)
        gravity_form = QFormLayout()
        self.gravity_fields = {}
        for axis, value in (("x", 0.0), ("y", 9.81), ("z", 0.0)):
            field = QDoubleSpinBox()
            field.setRange(-10000, 10000)
            field.setDecimals(2)
            field.setValue(value)
            field.valueChanged.connect(self._update_gravity)
            self.gravity_fields[axis] = field
            gravity_form.addRow(f"Gravité {axis.upper()}", field)
        layout.addLayout(gravity_form)
        self.physics_status = QLabel("Simulation arrêtée")
        self.physics_status.setWordWrap(True)
        self.physics_status.setStyleSheet("color: #9aa6b5;")
        layout.addWidget(self.physics_status)
        layout.addStretch(1)
        return panel

    def _update_gravity(self, _value=None):
        self.session.physics.gravity = tuple(
            self.gravity_fields[axis].value() for axis in ("x", "y", "z")
        )

    def _toggle_physics(self, enabled):
        if enabled:
            self._update_gravity()
            self.physics_timer.start()
            self.physics_toggle.setText("■ Arrêter la simulation")
            self.physics_status.setText("Simulation active · gravité et collisions en temps réel")
            self.log("Simulation physique démarrée.")
        else:
            self.physics_timer.stop()
            self.physics_toggle.setText("▶ Démarrer la simulation")
            self.physics_status.setText("Simulation arrêtée")
            self.log("Simulation physique arrêtée.")

    def _physics_tick(self):
        events = self.session.step_physics(1.0 / 60.0)
        self.viewport.set_scene(self.session.active_scene)
        if events:
            self.physics_status.setText(f"Simulation active · {len(events)} contact(s) détecté(s)")
        else:
            self.physics_status.setText("Simulation active · aucun contact")

    def _selected_object(self):
        return next((obj for obj in self.session.active_scene.objects
                     if obj.id == self.selected_object_id), None)

    def _make_animation_panel(self):
        panel = QWidget()
        layout = QVBoxLayout(panel)
        self.animation_info = QLabel("Sélectionne un objet pour créer une animation.")
        self.animation_info.setWordWrap(True)
        layout.addWidget(self.animation_info)
        create = QPushButton("＋ Créer une animation de déplacement")
        create.clicked.connect(self.create_sample_animation)
        layout.addWidget(create)
        play = QPushButton("▶ Lire l'animation sélectionnée")
        play.clicked.connect(self.play_selected_animation)
        layout.addWidget(play)
        stop = QPushButton("■ Arrêter l'animation")
        stop.clicked.connect(self.stop_selected_animation)
        layout.addWidget(stop)
        layout.addStretch(1)
        return panel

    def create_sample_animation(self):
        obj = self._selected_object()
        if obj is None:
            self.log("Sélectionne un objet avant de créer une animation.")
            return
        transform = obj.get_component("Transform")
        if transform is None:
            transform = obj.add_component(Component("Transform", {
                "position": {"x": 0.0, "y": 0.0, "z": 0.0},
                "rotation": {"x": 0.0, "y": 0.0, "z": 0.0},
                "size": {"x": 1.0, "y": 1.0, "z": 1.0},
            }))
        x = float(transform.properties.setdefault("position", {}).get("x", 0.0))
        animator = ensure_animator(obj)
        animator.properties.setdefault("clips", {})["Déplacement"] = {
            "duration": 1.0, "loop": True,
            "tracks": [{"path": "position.x", "keys": [
                {"time": 0.0, "value": x}, {"time": 1.0, "value": x + 100.0}
            ]}]
        }
        self.animation_info.setText("Animation « Déplacement » : position X sur 1 seconde.")
        self.log(f"Animation créée pour {obj.label}.")

    def play_selected_animation(self):
        obj = self._selected_object()
        if obj is None:
            self.log("Sélectionne un objet avant de lire une animation.")
            return
        animator = ensure_animator(obj)
        clips = animator.properties.setdefault("clips", {})
        if not clips:
            self.create_sample_animation()
            clips = animator.properties.setdefault("clips", {})
        name = next(iter(clips))
        try:
            self.session.animations.play(obj, name)
            self.animation_info.setText(f"Animation en lecture : {name}")
            self.log(f"Lecture de l'animation {name} sur {obj.label}.")
        except (KeyError, ValueError) as error:
            self.log(f"Animation impossible : {error}")

    def stop_selected_animation(self):
        obj = self._selected_object()
        if obj is not None:
            self.session.animations.stop(obj)
            self.animation_info.setText("Animation arrêtée.")
            self.log(f"Animation arrêtée : {obj.label}.")

    def _make_behavior_panel(self):
        panel = QWidget()
        layout = QVBoxLayout(panel)
        note = QLabel("Ajoute des actions simples à l'objet sélectionné.")
        note.setWordWrap(True)
        layout.addWidget(note)
        move = QPushButton("＋ Déplacement automatique")
        move.clicked.connect(lambda: self.add_behavior_action({
            "type": "move", "velocity": {"x": 40.0, "y": 0.0, "z": 0.0}
        }))
        layout.addWidget(move)
        rotate = QPushButton("＋ Rotation automatique")
        rotate.clicked.connect(lambda: self.add_behavior_action({
            "type": "rotate", "speed": 90.0
        }))
        layout.addWidget(rotate)
        self.behavior_info = QLabel("Aucun comportement ajouté.")
        self.behavior_info.setWordWrap(True)
        layout.addWidget(self.behavior_info)
        layout.addStretch(1)
        return panel

    def add_behavior_action(self, action):
        obj = self._selected_object()
        if obj is None:
            self.log("Sélectionne un objet avant d'ajouter un comportement.")
            return
        behavior = ensure_behavior(obj)
        actions = behavior.properties.setdefault("on_update", [])
        actions.append(action)
        self.behavior_info.setText(f"{len(actions)} action(s) active(s) sur {obj.label}.")
        self.log(f"Comportement ajouté à {obj.label} : {action['type']}.")

    def _toggle_runtime(self, enabled):
        if enabled:
            if self.physics_timer.isActive():
                self.physics_toggle.setChecked(False)
            self.runtime_timer.start()
            self.play_button.setText("■ Arrêter")
            self.log("Aperçu des animations et comportements démarré.")
        else:
            self.runtime_timer.stop()
            self.play_button.setText("▶ Jouer")
            self.log("Aperçu arrêté.")

    def _runtime_tick(self):
        self.session.step_runtime(1.0 / 60.0)
        self.viewport.set_scene(self.session.active_scene)
        self._refresh_diagnostics()

    def _build_toolbar(self):
        toolbar = QToolBar("Principal", self)
        toolbar.setMovable(False)
        self.addToolBar(toolbar)
        for action in (self.action_new_project, self.action_open_project,
                       self.action_save, self.action_new_object, self.action_import_assets):
            toolbar.addAction(action)
        toolbar.addSeparator()
        for label in ("2D", "3D"):
            button = QPushButton(label)
            button.setCheckable(True)
            button.setChecked(label == "3D")
            button.clicked.connect(lambda checked, value=label:
                                    self._set_view_mode(value, checked))
            toolbar.addWidget(button)
        toolbar.addSeparator()
        self.play_button = QPushButton("▶ Jouer")
        self.play_button.setCheckable(True)
        self.play_button.setToolTip("Démarrer ou arrêter l'aperçu des animations et comportements.")
        self.play_button.toggled.connect(self._toggle_runtime)
        toolbar.addWidget(self.play_button)

    def _build_menus(self):
        file_menu = self.menuBar().addMenu("Fichier")
        for action in (self.action_new_project, self.action_open_project,
                       self.action_save, self.action_export_project, self.action_exit):
            file_menu.addAction(action)
        object_menu = self.menuBar().addMenu("Objet")
        object_menu.addAction(self.action_new_object)
        object_menu.addAction(self.action_duplicate_object)
        object_menu.addAction(self.action_delete_object)
        edit_menu = self.menuBar().addMenu("Édition")
        edit_menu.addAction(self.action_undo)
        edit_menu.addAction(self.action_redo)
        asset_menu = self.menuBar().addMenu("Ressources")
        asset_menu.addAction(self.action_import_assets)
        extensions_menu = self.menuBar().addMenu("Extensions")
        extensions_menu.addAction(self.action_load_plugins)
        extensions_menu.addAction(self.action_list_plugins)
        extensions_menu.addAction(self.action_close_plugins)
        view_menu = self.menuBar().addMenu("Fenêtre")
        for dock in (self.hierarchy_dock, self.tools_dock, self.physics_dock,
                     self.animation_dock, self.behavior_dock, self.advanced_dock,
                     self.inspector_dock, self.project_dock, self.console_dock,
                     self.diagnostics_dock):
            view_menu.addAction(dock.toggleViewAction())
        help_menu = self.menuBar().addMenu("Aide")
        about = QAction("À propos de Mo2-3D Engine", self)
        about.triggered.connect(lambda: QMessageBox.about(
            self, "À propos de Mo2-3D Engine",
            "Éditeur visuel Mo2-3D Engine.\nPhases 1 à 3 : structure, interface et aperçu de scène."
        ))
        help_menu.addAction(about)

    def _apply_theme(self):
        self.setStyleSheet("""
            QMainWindow, QWidget { background: #252a33; color: #e6eaf0; }
            QMenuBar, QMenu, QToolBar { background: #303743; color: #edf1f7; }
            QMenuBar::item:selected, QMenu::item:selected { background: #465365; }
            QDockWidget { color: #f0f3f8; font-weight: 600; }
            QDockWidget::title { background: #343c48; padding: 7px; }
            QTreeWidget, QTextEdit, QLineEdit {
                background: #1d222a; border: 1px solid #3a4350;
                selection-background-color: #42658a;
            }
            QPushButton {
                background: #3a4553; border: 1px solid #526071;
                border-radius: 4px; padding: 6px 10px;
            }
            QPushButton:hover { background: #4a596b; }
            QPushButton:disabled { color: #77818e; }
            QStatusBar { background: #303743; }
        """)

    def _set_view_mode(self, mode: str, checked: bool):
        if checked:
            self.viewport.set_mode(mode)

    def log(self, message: str):
        self.console.append(message)

    def refresh_hierarchy(self):
        self.hierarchy.clear()
        root = QTreeWidgetItem(["Scène : " + self.session.active_scene.name])
        self.hierarchy.addTopLevelItem(root)
        for obj in self.session.active_scene.objects:
            item = QTreeWidgetItem([obj.label])
            item.setData(0, Qt.ItemDataRole.UserRole, obj.id)
            root.addChild(item)
        root.setExpanded(True)

    def refresh_project(self):
        self.project_tree.clear()
        if self.session.project is None:
            self.project_tree.addTopLevelItem(QTreeWidgetItem(["Aucun projet ouvert"]))
            return
        project = self.session.project
        root = QTreeWidgetItem([project.name])
        self.project_tree.addTopLevelItem(root)
        for folder in ("Scenes", "Assets", "Scripts", "Builds", "Plugins"):
            folder_item = QTreeWidgetItem([folder])
            root.addChild(folder_item)
            if folder == "Assets":
                assets_root = project.resolve_asset("Assets")
                for category in ("Images", "Models", "Audio", "Textures"):
                    category_path = assets_root / category
                    category_item = QTreeWidgetItem([category])
                    folder_item.addChild(category_item)
                    if category_path.exists():
                        for asset_file in sorted(category_path.iterdir()):
                            if not asset_file.is_file() or asset_file.name.endswith(".mo2asset"):
                                continue
                            relative = asset_file.relative_to(project.root).as_posix()
                            asset_item = QTreeWidgetItem([asset_file.name])
                            asset_item.setToolTip(0, relative + " — double-clique pour créer un objet")
                            asset_item.setData(0, Qt.ItemDataRole.UserRole, relative)
                            category_item.addChild(asset_item)
                        category_item.setExpanded(True)
            folder_item.setExpanded(folder == "Assets")
        root.setExpanded(True)

    def load_project_plugins(self):
        if self.session.project is None:
            QMessageBox.information(self, "Aucun projet", "Crée ou ouvre d'abord un projet.")
            return
        try:
            loaded = self.session.load_plugins()
            self.log(f"{len(loaded)} extension(s) chargée(s).")
            QMessageBox.information(self, "Extensions", f"{len(loaded)} extension(s) chargée(s).")
        except Exception as error:
            QMessageBox.warning(self, "Erreur d'extension", str(error))
            self.log(f"Erreur de chargement des extensions : {error}")

    def show_loaded_plugins(self):
        plugins = self.session.plugins.loaded_plugins()
        if not plugins:
            message = "Aucune extension chargée."
        else:
            message = "\n".join(
                f"{item.name} ({item.id}) — v{item.version} — "
                f"{'active' if item.enabled else 'désactivée'}"
                for item in plugins
            )
        QMessageBox.information(self, "Extensions chargées", message)

    def close_project_plugins(self):
        self.session.close_plugins()
        self.log("Toutes les extensions du projet ont été déchargées.")

    def import_assets(self):
        if self.session.project is None:
            QMessageBox.information(self, "Aucun projet", "Crée ou ouvre d'abord un projet.")
            return
        filenames, _ = QFileDialog.getOpenFileNames(
            self, "Importer des ressources", "",
            "Ressources (*.png *.jpg *.jpeg *.bmp *.gif *.obj *.glb *.gltf *.fbx *.wav *.ogg *.mp3)"
        )
        if not filenames:
            return
        columns = rows = 1
        fps = 12
        if any(Path(name).suffix.lower() in IMAGE_EXTENSIONS for name in filenames):
            columns, ok = QInputDialog.getInt(self, "Spritesheet", "Colonnes :", 1, 1, 256)
            if not ok:
                return
            rows, ok = QInputDialog.getInt(self, "Spritesheet", "Lignes :", 1, 1, 256)
            if not ok:
                return
            fps, ok = QInputDialog.getInt(self, "Animation", "Images par seconde :", 12, 1, 240)
            if not ok:
                return
        imported, errors = [], []
        for filename in filenames:
            try:
                if Path(filename).suffix.lower() in IMAGE_EXTENSIONS and QImage(filename).isNull():
                    raise ValueError("Image illisible ou format invalide.")
                metadata = import_asset(
                    self.session.project, filename,
                    sprite_columns=columns, sprite_rows=rows, sprite_fps=fps
                )
                imported.append(metadata["path"])
            except Exception as error:
                errors.append(f"{Path(filename).name} : {error}")
        self.refresh_project()
        for relative in imported:
            self.log(f"Ressource importée : {relative}")
        if errors:
            QMessageBox.warning(self, "Import partiel", "\n".join(errors))
        if imported:
            self.statusBar().showMessage(f"{len(imported)} ressource(s) importée(s)")

    def _project_item_activated(self, item, column):
        relative = item.data(0, Qt.ItemDataRole.UserRole)
        if not relative or self.session.project is None:
            return
        try:
            asset_path = self.session.project.resolve_asset(relative)
            manifest_path = asset_path.with_suffix(asset_path.suffix + ".mo2asset")
            metadata = json.loads(manifest_path.read_text(encoding="utf-8"))
            kind = metadata["kind"]
            obj = GameObject(label=metadata.get("name", asset_path.stem))
            obj.add_component(Component("Transform", {
                "position": {"x": 0, "y": 0, "z": 0},
                "rotation": {"x": 0, "y": 0, "z": 0},
                "size": {"x": 80, "y": 80, "z": 60},
            }))
            if kind == "image":
                sheet = metadata.get("spritesheet", {})
                obj.add_component(Component("SpriteRenderer", {
                    "asset_path": relative,
                    "columns": sheet.get("columns", 1),
                    "rows": sheet.get("rows", 1),
                    "fps": sheet.get("fps", 12),
                    "loop": True,
                    "started_at": time.monotonic(),
                }))
            elif kind == "model3d":
                obj.add_component(Component("ModelRenderer", {
                    "asset_path": relative,
                    "material": {"base_color": "#6b9bd2", "texture": None},
                }))
            elif kind == "audio":
                obj.add_component(Component("AudioSource", {"asset_path": relative, "autoplay": False}))
            ensure_physics_components(obj)
            self.session.add_object(obj)
            self.selected_object_id = obj.id
            self.refresh_all()
            self.log(f"Objet créé depuis la ressource : {relative}")
        except Exception as error:
            QMessageBox.warning(self, "Ressource impossible à ouvrir", str(error))

    def set_tool(self, tool):
        if tool not in {"select","move","rotate","scale"}: return
        self.viewport.active_tool=tool
        for key,button in self.tool_buttons.items(): button.setChecked(key==tool)
        self.viewport.update(); self.statusBar().showMessage(f"Outil actif : {tool}")

    def select_object(self, object_id):
        self.selected_object_id=object_id; self.refresh_hierarchy()
        if object_id and self.hierarchy.topLevelItemCount():
            root=self.hierarchy.topLevelItem(0)
            for i in range(root.childCount()):
                item=root.child(i)
                if item.data(0,Qt.ItemDataRole.UserRole)==object_id:
                    self.hierarchy.setCurrentItem(item); break
        self.refresh_inspector(); self.viewport.update()

    def keyPressEvent(self,event):
        if self.editor:
            ui = self.editor.session.ui
            if event.key() == Qt.Key.Key_Backspace and ui.key_backspace():
                self.update(); event.accept(); return
            if event.text() and not (event.modifiers() & (Qt.KeyboardModifier.ControlModifier | Qt.KeyboardModifier.AltModifier)):
                if ui.text_input(event.text()):
                    self.update(); event.accept(); return
        shortcuts={Qt.Key.Key_Q:"select",Qt.Key.Key_W:"move",Qt.Key.Key_E:"rotate",Qt.Key.Key_R:"scale"}
        if event.key() in shortcuts: self.set_tool(shortcuts[event.key()]); event.accept(); return
        if event.key() == Qt.Key.Key_Delete:
            self.delete_object(); event.accept(); return
        super().keyPressEvent(event)

    def _set_transform_value(self,obj,group,axis,value):
        transform=obj.get_component("Transform")
        if transform is None:
            transform=obj.add_component(Component("Transform",{"position":{"x":0,"y":0,"z":0},"rotation":{"x":0,"y":0,"z":0},"size":{"x":80,"y":60,"z":60}}))
        defaults={"position":{"x":0,"y":0,"z":0},"rotation":{"x":0,"y":0,"z":0},"size":{"x":80,"y":60,"z":60}}
        transform.properties.setdefault(group,dict(defaults[group]))[axis]=float(value)
        self._record_history()
        self.viewport.update()

    def refresh_inspector(self):
        while self.inspector_form.rowCount():
            self.inspector_form.removeRow(0)
        obj = next((item for item in self.session.active_scene.objects
                    if item.id == self.selected_object_id), None)
        if obj is None:
            self.inspector_title.setText("Aucun objet sélectionné")
            return
        self.inspector_title.setText(obj.label)
        label_edit = QLineEdit(obj.label)
        label_edit.editingFinished.connect(
            lambda field=label_edit, target=obj: self._rename_object(target, field.text())
        )
        self.inspector_form.addRow("Nom dans l'éditeur", label_edit)
        self.inspector_form.addRow("Identifiant", QLabel(obj.id[:12]))
        self.inspector_form.addRow("Actif", QLabel("Oui" if obj.active else "Non"))
        transform=obj.get_component("Transform")
        if transform is None:
            transform=obj.add_component(Component("Transform",{"position":{"x":0,"y":0,"z":0},"rotation":{"x":0,"y":0,"z":0},"size":{"x":80,"y":60,"z":60}}))
        for group,title in (("position","Position"),("rotation","Rotation"),("size","Dimensions")):
            values=transform.properties.setdefault(group,{"x":0,"y":0,"z":0})
            for axis in ("x","y","z"):
                field=QDoubleSpinBox(); field.setRange(-1000000,1000000); field.setDecimals(2); field.setSingleStep(1); field.setValue(float(values.get(axis,0)))
                field.valueChanged.connect(lambda value,target=obj,section=group,coordinate=axis:self._set_transform_value(target,section,coordinate,value))
                self.inspector_form.addRow(f"{title} · {axis.upper()}",field)

        body, collider = ensure_physics_components(obj)
        body_props = body.properties
        for key, label, default in (
            ("mass", "Masse", 1.0), ("friction", "Frottement", 0.15),
            ("restitution", "Rebond", 0.0), ("drag", "Résistance", 0.0),
        ):
            field = QDoubleSpinBox()
            field.setRange(0.0, 100000.0)
            field.setDecimals(3)
            field.setValue(float(body_props.get(key, default)))
            field.valueChanged.connect(lambda value, props=body_props, name=key: props.__setitem__(name, value))
            self.inspector_form.addRow(f"Physique · {label}", field)
        for key, label in (("use_gravity", "Gravité active"), ("is_static", "Objet statique")):
            check = QCheckBox()
            check.setChecked(bool(body_props.get(key, key == "use_gravity")))
            check.toggled.connect(lambda value, props=body_props, name=key: props.__setitem__(name, value))
            self.inspector_form.addRow(label, check)
        for key, label in (("enabled", "Collision active"), ("is_trigger", "Déclencheur (sans blocage)")):
            check = QCheckBox()
            check.setChecked(bool(collider.properties.get(key, key == "enabled")))
            check.toggled.connect(lambda value, props=collider.properties, name=key: props.__setitem__(name, value))
            self.inspector_form.addRow(label, check)

        for component in obj.components:
            properties = ", ".join(component.properties.keys()) or "Aucune propriété"
            self.inspector_form.addRow(component.type, QLabel(properties))

    def _record_history(self):
        self.history.commit(self.session.active_scene)
        self.action_undo.setEnabled(self.history.can_undo)
        self.action_redo.setEnabled(self.history.can_redo)

    def undo(self):
        if self.history.undo(self.session.active_scene):
            self.selected_object_id = None if self.session.active_scene.find_object(self.selected_object_id or "") is None else self.selected_object_id
            self.refresh_all()
            self.action_undo.setEnabled(self.history.can_undo)
            self.action_redo.setEnabled(self.history.can_redo)
            self.log("Modification annulée.")

    def redo(self):
        if self.history.redo(self.session.active_scene):
            self.selected_object_id = None if self.session.active_scene.find_object(self.selected_object_id or "") is None else self.selected_object_id
            self.refresh_all()
            self.action_undo.setEnabled(self.history.can_undo)
            self.action_redo.setEnabled(self.history.can_redo)
            self.log("Modification rétablie.")

    def duplicate_object(self):
        source = self.session.active_scene.find_object(self.selected_object_id or "")
        if source is None:
            return
        duplicate = GameObject(label=f"{source.label} (copie)", active=source.active,
                               components=[Component.from_dict(item.to_dict()) for item in source.components])
        self.session.add_object(duplicate)
        self.selected_object_id = duplicate.id
        self._record_history()
        self.refresh_all()
        self.log(f"Objet dupliqué : {duplicate.label}")

    def delete_object(self):
        object_id = self.selected_object_id
        if not object_id:
            return
        try:
            removed = self.session.active_scene.remove_object(object_id)
        except KeyError:
            return
        self.selected_object_id = None
        self._record_history()
        self.refresh_all()
        self.log(f"Objet supprimé : {removed.label}")

    def _rename_object(self, obj: GameObject, value: str):
        if value.strip() and value.strip() != obj.label:
            obj.label = value.strip()
            self._record_history()
            self.refresh_hierarchy()
            self.refresh_inspector()
            self.log(f"Objet renommé : {obj.label}")

    def _selection_changed(self):
        items = self.hierarchy.selectedItems()
        self.selected_object_id = (
            items[0].data(0, Qt.ItemDataRole.UserRole) if items else None
        )
        self.refresh_inspector()

    def refresh_all(self):
        self.viewport.set_project_root(self.session.project.root if self.session.project else None)
        self.viewport.set_scene(self.session.active_scene)
        self.refresh_hierarchy()
        self.refresh_project()
        self.refresh_inspector()

    def add_object(self):
        index = len(self.session.active_scene.objects) + 1
        obj = GameObject(label=f"Objet {index}")
        obj.add_component(Component("Transform", {
            "position": {"x": 0, "y": 0, "z": 0},
            "rotation": {"x": 0, "y": 0, "z": 0},
            "size": {"x": 1, "y": 1, "z": 1},
        }))
        ensure_physics_components(obj)
        self.session.add_object(obj)
        self._record_history()
        self.viewport.set_scene(self.session.active_scene)
        self.selected_object_id = obj.id
        self.refresh_all()
        self.log(f"Objet créé : {obj.label}")

    def new_project(self):
        directory = QFileDialog.getExistingDirectory(self, "Dossier du nouveau projet")
        if not directory:
            return
        name, ok = self._ask_project_name()
        if not ok:
            return
        try:
            self.session.create_project(directory, name)
            self.history.reset(self.session.active_scene)
            self.action_undo.setEnabled(False)
            self.action_redo.setEnabled(False)
            self.selected_object_id = None
            self.refresh_all()
            self.statusBar().showMessage(f"Projet ouvert : {name}")
            self.log(f"Nouveau projet créé : {name}")
        except Exception as error:
            QMessageBox.critical(self, "Création impossible", str(error))

    def _ask_project_name(self):
        from PySide6.QtWidgets import QInputDialog
        return QInputDialog.getText(self, "Nouveau projet", "Nom du projet :",
                                    QLineEdit.EchoMode.Normal, "MonJeu")

    def open_project(self):
        filename, _ = QFileDialog.getOpenFileName(
            self, "Ouvrir un projet Mo2-3D", "", "Projet Mo2-3D (*.mo2proj)"
        )
        if not filename:
            return
        try:
            self.session.open_project(filename)
            self.history.reset(self.session.active_scene)
            self.selected_object_id = None
            self.refresh_all()
            self.statusBar().showMessage(f"Projet ouvert : {Path(filename).name}")
            self.log(f"Projet ouvert : {filename}")
        except Exception as error:
            QMessageBox.critical(self, "Ouverture impossible", str(error))

    def export_current_project(self):
        project = self.session.project
        if project is None:
            QMessageBox.information(self, "Aucun projet", "Crée ou ouvre d'abord un projet.")
            return
        filename, _ = QFileDialog.getSaveFileName(
            self, "Exporter le projet Mo2-3D",
            str(project.root.parent / f"{project.name}-export.zip"),
            "Archive ZIP (*.zip)",
        )
        if not filename:
            return
        if not filename.lower().endswith(".zip"):
            filename += ".zip"
        try:
            project.save()
            self.session.save_active_scene()
            problems = validate_project(project)
            if problems:
                QMessageBox.warning(
                    self, "Projet à corriger",
                    "L'export a été annulé :\\n\\n" + "\\n".join(f"• {item}" for item in problems),
                )
                self.log(f"Validation du projet : {len(problems)} problème(s).")
                return
            archive = export_project(project, filename)
            self.log(f"Projet exporté : {archive}")
            self.statusBar().showMessage(f"Export terminé : {archive.name}")
            QMessageBox.information(self, "Export terminé", f"Archive créée :\\n{archive}")
        except Exception as error:
            QMessageBox.critical(self, "Export impossible", str(error))
            self.log(f"Erreur d'export : {error}")

    def save_project(self):
        if self.session.project is None:
            QMessageBox.information(self, "Aucun projet", "Crée ou ouvre d'abord un projet.")
            return
        try:
            self.session.project.save()
            self.session.save_active_scene()
            self.log("Projet et scène enregistrés.")
            self.statusBar().showMessage("Projet enregistré")
        except Exception as error:
            QMessageBox.critical(self, "Enregistrement impossible", str(error))


def main(argv: list[str] | None = None) -> int:
    app = QApplication(argv if argv is not None else sys.argv)
    app.setApplicationName("Mo2-3D Engine")
    window = Mo2EditorWindow()
    window.show()
    return app.exec()


if __name__ == "__main__":
    raise SystemExit(main())
