# Phase 54 — Véhicules et simulation de tissus

## Véhicules
- `VehicleSettings`, `VehicleInput` et `VehicleState`.
- Mise à jour déterministe à pas fourni : accélération moteur, freinage, traînée, résistance au roulement, vitesse maximale et direction par modèle cinématique bicycle simplifié.
- Entrées normalisées : accélérateur [-1,1], frein [0,1], direction [-1,1].

## Cloth
- Grille de particules 2D dans l'espace 3D, avec contraintes structurelles, diagonales et de flexion.
- Intégration de Verlet, gravité, amortissement et itérations de correction de distance.
- Épinglage des particules, déplacement explicite, accès en lecture et réinitialisation.

## Limites
Le véhicule est un modèle cinématique simplifié : pas de roues physiques indépendantes, suspension, différentiel, pneus, collisions ni intégration au backend physique. Le cloth est un solveur CPU de grille : pas de collision avec le monde, auto-collision, déchirure, vent/aérodynamique, GPU, LOD ou rendu. La masse de particule est exposée dans les réglages mais le solveur actuel répartit les corrections uniformément entre particules mobiles. Ces systèmes restent des modules autonomes.
