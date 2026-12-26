# Phase 75 — Éditeur de terrain, végétation et environnement

## Ajouts

- Ajout de `mo2::editor::TerrainDocument`, modèle natif éditable qui regroupe un `TerrainData`, les réglages de végétation, d'eau et d'environnement.
- Modification de hauteurs individuelles avec validation des coordonnées et des valeurs finies.
- Pinceau de terrain avec trois modes :
  - `RaiseLower` : hausse progressive de la hauteur selon une atténuation radiale.
  - `Flatten` : rapproche les sommets de la hauteur cible avec une force pondérée.
  - `Smooth` : lisse à partir de la moyenne locale 3×3, calculée depuis une copie stable du terrain.
- Validation des paramètres du pinceau, de la position, du rayon et de la force.
- Échantillonnage de hauteur et génération d'un maillage CPU de prévisualisation en réutilisant le générateur de terrain existant.
- Suivi de l'état modifié et d'un compteur de révision ; `mark_saved()` réinitialise l'état modifié.
- Ajout de la cible CTest `mo2_terrain_document_tests`.

## Limites connues

Cette phase fournit le modèle de données et les opérations d'édition, pas une interface graphique. Il n'y a pas encore de fenêtre de sculpt, de rendu de prévisualisation GPU, d'import/export de heightmaps, de peinture de textures, de LOD, de streaming de terrain, ni d'annulation/rétablissement. Le mode `RaiseLower` ajoute une hauteur positive ; il n'expose pas encore un paramètre de creusement séparé.

## Fichiers

- `native/include/mo2/editor/terrain_document.hpp`
- `native/src/terrain_document.cpp`
- `native/tests/terrain_document_tests.cpp`
- `native/CMakeLists.txt` : enregistrement de la source et du test.
- `README.md` : résumé de la phase 75.
