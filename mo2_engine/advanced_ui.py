"""Panneau d’édition des fonctions avancées de Mo2-3D."""
from pathlib import Path
from PySide6.QtGui import QColor
from PySide6.QtWidgets import (QWidget, QVBoxLayout, QHBoxLayout, QFormLayout,
    QLabel, QPushButton, QDoubleSpinBox, QLineEdit, QFileDialog, QCheckBox)
from .advanced import (ensure_audio_source, ensure_light, ensure_material,
    ensure_particle_emitter)
from .assets import import_asset

class AdvancedPanel(QWidget):
    def __init__(self, editor):
        super().__init__(editor)
        self.editor = editor
        layout = QVBoxLayout(self)
        self.status = QLabel("Sélectionne un objet pour configurer ses composants.")
        self.status.setWordWrap(True)
        layout.addWidget(self.status)
        layout.addWidget(QLabel("AUDIO"))
        choose = QPushButton("Importer / associer un son…")
        choose.clicked.connect(self.choose_audio)
        layout.addWidget(choose)
        row = QHBoxLayout()
        for label, callback in (("▶ Lire", self.play_audio), ("Ⅱ Pause", self.pause_audio), ("■ Arrêter", self.stop_audio)):
            button = QPushButton(label); button.clicked.connect(callback); row.addWidget(button)
        layout.addLayout(row)
        self.volume = self.spin(0, 100, 80, 1)
        self.volume.valueChanged.connect(self.set_volume)
        layout.addWidget(QLabel("Volume (%)")); layout.addWidget(self.volume)
        self.loop = QCheckBox("Lecture en boucle")
        self.loop.toggled.connect(self.set_loop)
        layout.addWidget(self.loop)
        layout.addWidget(QLabel("ÉCLAIRAGE"))
        row = QHBoxLayout()
        point = QPushButton("＋ Lumière ponctuelle"); point.clicked.connect(lambda: self.add_component(ensure_light))
        directional = QPushButton("＋ Directionnelle"); directional.clicked.connect(self.add_directional)
        row.addWidget(point); row.addWidget(directional); layout.addLayout(row)
        self.ambient = self.spin(0, 1, 0.35, 0.05)
        self.ambient.valueChanged.connect(self.set_ambient)
        layout.addWidget(QLabel("Lumière ambiante")); layout.addWidget(self.ambient)
        self.light_intensity = self.spin(0, 20, 1, 0.1)
        self.light_range = self.spin(1, 5000, 250, 10)
        self.light_color = QLineEdit("#fff0c2")
        self.light_intensity.valueChanged.connect(lambda v: self.set_light("intensity", v))
        self.light_range.valueChanged.connect(lambda v: self.set_light("range", v))
        self.light_color.editingFinished.connect(self.set_light_color)
        form = QFormLayout()
        form.addRow("Intensité", self.light_intensity)
        form.addRow("Portée", self.light_range)
        form.addRow("Couleur", self.light_color)
        layout.addLayout(form)
        layout.addWidget(QLabel("MATÉRIAUX"))
        material = QPushButton("＋ Ajouter un matériau"); material.clicked.connect(lambda: self.add_component(ensure_material))
        layout.addWidget(material)
        self.color = QLineEdit("#6b9bd2"); self.color.editingFinished.connect(self.set_color)
        layout.addWidget(QLabel("Couleur de base")); layout.addWidget(self.color)
        self.metallic = self.spin(0, 1, 0, 0.05); self.roughness = self.spin(0, 1, 0.7, 0.05)
        self.metallic.valueChanged.connect(lambda v: self.set_material("metallic", v))
        self.roughness.valueChanged.connect(lambda v: self.set_material("roughness", v))
        form = QFormLayout(); form.addRow("Métal", self.metallic); form.addRow("Rugosité", self.roughness); layout.addLayout(form)
        texture = QPushButton("Choisir une texture…"); texture.clicked.connect(self.choose_texture); layout.addWidget(texture)
        layout.addWidget(QLabel("PARTICULES"))
        emitter = QPushButton("＋ Ajouter un émetteur"); emitter.clicked.connect(lambda: self.add_component(ensure_particle_emitter))
        layout.addWidget(emitter)
        self.rate = self.spin(0, 2000, 20, 1); self.life = self.spin(0.05, 60, 1.5, 0.1); self.size = self.spin(1, 100, 4, 1)
        self.rate.valueChanged.connect(lambda v: self.set_particle("rate", v))
        self.life.valueChanged.connect(lambda v: self.set_particle("lifetime", v))
        self.size.valueChanged.connect(lambda v: self.set_particle("size", v))
        self.particle_speed = self.spin(0, 2000, 45, 1)
        self.particle_color = QLineEdit("#ff9b38")
        self.particle_speed.valueChanged.connect(lambda v: self.set_particle("speed", v))
        self.particle_color.editingFinished.connect(self.set_particle_color)
        form = QFormLayout(); form.addRow("Particules / seconde", self.rate); form.addRow("Durée de vie (s)", self.life); form.addRow("Taille", self.size); form.addRow("Vitesse", self.particle_speed); form.addRow("Couleur", self.particle_color); layout.addLayout(form)
        layout.addStretch(1)

    @staticmethod
    def spin(minimum, maximum, value, step):
        field = QDoubleSpinBox(); field.setRange(minimum, maximum); field.setSingleStep(step); field.setValue(value); field.setDecimals(2); return field

    def selected(self):
        return self.editor._selected_object()

    def add_component(self, factory):
        obj = self.selected()
        if obj is None: self.status.setText("Sélectionne un objet."); return
        factory(obj); self.editor.refresh_inspector(); self.editor.viewport.update()

    def add_directional(self):
        obj = self.selected()
        if obj is None: self.status.setText("Sélectionne un objet."); return
        ensure_light(obj).properties["kind"] = "directional"
        self.editor.refresh_inspector(); self.editor.viewport.update()

    def set_ambient(self, value):
        self.editor.session.active_scene.settings["ambient_light"] = float(value)
        self.editor.viewport.update()

    def set_material(self, key, value):
        obj = self.selected()
        if obj: ensure_material(obj).properties[key] = float(value); self.editor.viewport.update()

    def set_color(self):
        obj = self.selected(); value = self.color.text().strip()
        if obj and QColor(value).isValid():
            ensure_material(obj).properties["base_color"] = value; self.editor.viewport.update()
        elif obj: self.status.setText("Couleur invalide : exemple #6b9bd2.")

    def set_particle(self, key, value):
        obj = self.selected()
        if obj: ensure_particle_emitter(obj).properties[key] = float(value)

    def set_particle_color(self):
        obj = self.selected(); value = self.particle_color.text().strip()
        if obj and QColor(value).isValid():
            ensure_particle_emitter(obj).properties["color"] = value
        elif obj: self.status.setText("Couleur de particule invalide.")

    def set_light(self, key, value):
        obj = self.selected()
        if obj: ensure_light(obj).properties[key] = float(value); self.editor.viewport.update()

    def set_light_color(self):
        obj = self.selected(); value = self.light_color.text().strip()
        if obj and QColor(value).isValid():
            ensure_light(obj).properties["color"] = value; self.editor.viewport.update()
        elif obj: self.status.setText("Couleur de lumière invalide.")

    def set_loop(self, value):
        obj = self.selected()
        if obj: ensure_audio_source(obj).properties["loop"] = bool(value)

    def choose_texture(self):
        obj = self.selected(); project = self.editor.session.project
        if obj is None or project is None: self.status.setText("Ouvre un projet et sélectionne un objet."); return
        path, _ = QFileDialog.getOpenFileName(self, "Texture", "", "Images (*.png *.jpg *.jpeg *.bmp)")
        if not path: return
        try:
            metadata = import_asset(project, path); ensure_material(obj).properties["texture_path"] = metadata["path"]
            self.editor.refresh_project_tree(); self.status.setText("Texture importée : " + metadata["path"])
        except (OSError, ValueError) as error: self.status.setText("Erreur texture : " + str(error))

    def choose_audio(self):
        obj = self.selected(); project = self.editor.session.project
        if obj is None or project is None: self.status.setText("Ouvre un projet et sélectionne un objet."); return
        path, _ = QFileDialog.getOpenFileName(self, "Son", "", "Audio (*.wav *.ogg *.mp3)")
        if not path: return
        try:
            metadata = import_asset(project, path); ensure_audio_source(obj).properties["asset_path"] = metadata["path"]
            self.editor.refresh_project_tree(); self.status.setText("Son associé : " + metadata["path"])
        except (OSError, ValueError) as error: self.status.setText("Erreur audio : " + str(error))

    def audio_path(self):
        obj = self.selected(); project = self.editor.session.project
        if obj is None or project is None: return None
        relative = ensure_audio_source(obj).properties.get("asset_path", "")
        return project.resolve_asset(relative) if relative else None

    def play_audio(self):
        obj = self.selected(); path = self.audio_path()
        if obj and path:
            props = ensure_audio_source(obj).properties
            ok = self.editor.session.audio.play(obj.id, path, volume=props.get("volume", .8), loop=props.get("loop", False))
            self.status.setText("Lecture démarrée." if ok else "Lecture impossible : vérifie le son et le périphérique.")
        else: self.status.setText("Aucun fichier audio associé.")

    def pause_audio(self):
        obj = self.selected()
        if obj: self.editor.session.audio.pause(obj.id)

    def stop_audio(self):
        obj = self.selected()
        if obj: self.editor.session.audio.stop(obj.id)

    def set_volume(self, value):
        obj = self.selected()
        if obj:
            volume = float(value) / 100; ensure_audio_source(obj).properties["volume"] = volume
            self.editor.session.audio.set_volume(obj.id, volume)
