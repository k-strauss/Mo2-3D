# Phase 72 — Viewport 3D natif de l'éditeur

## Objectif

Ajouter au noyau de l'éditeur natif une représentation cohérente de la vue 3D, en réutilisant la caméra, la scène et les transformations mondiales déjà présentes.

## Ajouts

- `mo2::editor::EditorViewport` : dimensions, caméra, couleur d'effacement et sélection d'entité.
- Redimensionnement avec mise à jour du ratio de la caméra ; les dimensions nulles ou négatives sont refusées.
- Validation des quatre canaux de la couleur d'effacement (valeurs finies entre 0 et 1).
- Création d'un rayon depuis un point écran pour préparer la sélection par picking.
- `build_frame(const Scene&)` produit une liste déterministe des entités actives, leurs matrices monde et MVP, ainsi que l'état de sélection.
- Les matrices monde réutilisent la hiérarchie de scène : les transformations parentes sont prises en compte.
- Cible CTest `mo2_editor_viewport_tests`.

## Limites explicites

Cette étape prépare les données de rendu mais ne crée pas une fenêtre, un widget Qt, une grille, des gizmos de déplacement/rotation/échelle ou un système de picking par collision. Elle ne crée pas de maillages GPU et n'appelle pas directement OpenGL/Vulkan/DirectX 12/Metal. Le backend et l'interface graphique seront raccordés dans les phases suivantes.

La construction de la liste des entités parcourt les identifiants de scène ; pour une scène avec des identifiants très clairsemés, une API d'itération dédiée dans `Scene` sera préférable.
