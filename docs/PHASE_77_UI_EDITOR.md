# Phase 77 — Modèle natif d'édition d'interface utilisateur

## Ajouts

- `mo2::editor::UiDocument` et un canvas racine de 1920×1080.
- Widgets Panel, Label, Button, Image et ProgressBar avec identifiants stables, nom, texte, rectangle, couleur, ancrage, visibilité et activation.
- Création, suppression récursive et reparentage avec protection contre les cycles.
- Layout par conteneur : Absolute, Horizontal ou Vertical, avec espacement configuré.
- Sélection d'un élément, suivi des modifications et compteur de révision.
- Validation des dimensions, couleurs, ancres, types et espacements.
- Tests natifs dédiés enregistrés dans CTest.

## Limites connues

Cette phase ajoute le modèle de document et ses opérations, pas une interface graphique visible. Les layouts Horizontal/Vertical sont des métadonnées : aucun moteur de calcul de disposition ne positionne encore automatiquement les enfants. Il n'y a pas de rendu, d'événements souris/clavier, de liaison aux widgets runtime, de sérialisation, d'undo/redo ni de système de thèmes.
