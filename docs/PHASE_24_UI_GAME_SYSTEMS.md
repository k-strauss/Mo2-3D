# Phase 24 — Interface utilisateur et systèmes de jeu

## Fonctionnalités

Le module `mo2_engine.ui` fournit un système d'interface 2D indépendant de Qt/Pygame :

- Documents UI avec canvas racine et résolution de référence.
- Éléments sérialisables : panel, button, label, image, slider, toggle, progress et input.
- RectTransform simplifié : position, taille, anchors min/max et pivot.
- Mise à l'échelle `constant`, `scale_with_screen` et `expand`.
- Groupes de disposition horizontaux/verticaux avec espacement et padding.
- Hit testing, clic de bouton, bascule toggle, déplacement de slider.
- Champ texte avec focus, saisie et retour arrière.
- File d'événements UI : `click`, `change`, `focus`.
- Enregistrement et retrait des documents dans `EngineSession`, mise à jour à chaque frame.

## Exemple Python

```python
from mo2_engine import EngineSession, UIElement, UIDocument, UIRect

session = EngineSession()
canvas = UIElement(kind="canvas", name="HUD")
play = canvas.add(UIElement(
    kind="button", name="Play", text="Jouer",
    rect=UIRect(40, 40, 180, 56),
))
session.add_ui_document(UIDocument(name="MainMenu", root=canvas))
session.ui.layout(1920, 1080)
session.ui.pointer_down(80, 60)
session.ui.pointer_up(80, 60)
for event in session.ui.drain_events():
    if event.type == "click" and event.target_id == play.id:
        print("Démarrer la partie")
```

## Limites de cette phase

Le viewport Qt de l'éditeur affiche maintenant un aperçu des panels, boutons, textes, images, sliders, toggles et barres de progression. Les clics, déplacements de slider et saisies dans les champs sont relayés au système UI. Le rendu natif GPU du jeu, les polices avancées, les animations/transitions, les thèmes complets, la navigation manette/clavier entre contrôles et l'éditeur visuel de HUD seront approfondis dans les phases suivantes. Les événements sont récupérés par polling via `drain_events()`. Les images utilisent un chemin d'asset et attendent un backend de rendu.

## Tests

`tests/test_ui.py` couvre la sérialisation, les anchors responsives, les layouts, les boutons, toggles, sliders, champs texte et l'intégration à la boucle de session.
