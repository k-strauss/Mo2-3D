# Phase 60 — Tests avancés de physique et d'animation

## Objectif

Ajouter une suite native C++20 de régression qui vérifie ensemble les principaux contrats déjà présents en physique et animation. Cette phase renforce la validation ; elle ne prétend pas ajouter un nouveau solveur physique ni un nouveau moteur d'animation.

## Couverture

### Physique
- Collision entre un corps statique et un corps dynamique.
- Ordre et identité des entités du contact.
- Accès au corps enregistré.
- Rejet d'un delta temporel NaN.
- Mode 2D et remise à zéro de la coordonnée Z.

### Animation
- Validation d'un squelette hiérarchique et d'un clip.
- Échantillonnage d'une translation animée.
- Déformation CPU du maillage.
- Construction et validation d'une palette destinée au skinning GPU.
- Résolution FABRIK d'une chaîne atteignable et conservation des longueurs.
- Application d'une blend shape sans modifier le maillage source.

## Intégration

La cible CTest `mo2_advanced_physics_animation_tests` lie `Mo2::NativeCore`. Elle utilise les options de compilation C++20, les avertissements configurés du projet et conserve les assertions actives même en configuration Release.

## Limites

- Ces tests ne remplacent pas des tests de performance, fuzzing, tests multi-thread ou validation sur GPU réel.
- Le skinning GPU reste une préparation de palette et un shader, sans upload ni draw call réel.
- Le solveur FABRIK reste un calcul de positions, sans conversion automatique en rotations du squelette.
- La suite vérifie les fonctionnalités existantes et ne les intègre pas encore toutes dans le runtime.
