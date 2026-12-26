# Phase 76 — Éditeur d'animation natif

## Ajouts

- Ajout de `mo2::editor::AnimationDocument`, modèle de document qui regroupe un squelette et ses clips d'animation.
- Gestion de la sélection, de l'ajout, du renommage et de la suppression des clips, avec refus des noms vides ou en doublon.
- Modification de la durée en ticks, de la fréquence ticks/seconde et du mode boucle.
- Édition des clés de translation, rotation et échelle par os.
- Insertion des clés dans l'ordre chronologique ; une clé insérée au même instant remplace la valeur existante.
- Normalisation des quaternions de rotation avant stockage.
- Suppression de clés avec nettoyage des pistes devenues vides.
- Validation des os, temps, valeurs et clips à l'aide des validations du système d'animation existant.
- Suivi de l'état modifié et du compteur de révision, avec `mark_saved()`.
- Ajout de la cible CTest `mo2_animation_document_tests`.

## Fichiers

- `native/include/mo2/editor/animation_document.hpp`
- `native/src/animation_document.cpp`
- `native/tests/animation_document_tests.cpp`
- `native/CMakeLists.txt` : enregistrement de la source et du test.
- `README.md` : résumé de la phase 76.

## Limites

Il s'agit du modèle d'édition C++ et de ses opérations de données, pas encore d'une interface graphique de timeline. Pas encore de courbes Bézier, d'édition par glisser-déposer, de lecture/aperçu intégré à l'éditeur, d'édition de poses par gizmo, de retargeting, d'undo/redo, ni de sérialisation dédiée. Les clips continuent d'utiliser le système d'animation squelettique existant.
