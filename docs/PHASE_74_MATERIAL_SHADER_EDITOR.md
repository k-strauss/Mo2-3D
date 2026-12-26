# Phase 74 — Éditeur de matériaux et shaders

## Ajouts
- `mo2::editor::MaterialDocument` : document natif portant un nom, un `PbrMaterial`, des liaisons de textures et une source shader facultative.
- Modification contrôlée des paramètres PBR avec validation par `is_valid_material`.
- Liaison de textures par identifiants opaques du backend.
- Calcul des caractéristiques PBR et d'une clé de variante via `make_pbr_shader_features` et `pbr_shader_feature_mask`.
- Gestion d'une source personnalisée par étape Vertex, Fragment ou Compute.
- Validation locale élémentaire des accolades et chaînes, état modifié et compteur de révision, marquage comme sauvegardé.

## Limites importantes
- Aucun panneau graphique ni aperçu rendu n'est ajouté dans cette phase.
- La validation des shaders est structurelle seulement : elle ne vérifie ni la syntaxe GLSL/HLSL/MSL, ni les types, ni les entrées/sorties, ni la compilation GPU.
- Aucun compilateur shader, hot reload, sérialiseur de matériau, importeur de textures ou binding GPU n'est implémenté ici.
- Les identifiants de textures sont des handles opaques ; leur existence doit être vérifiée par le backend appelant.
