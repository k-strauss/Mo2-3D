# Phase 56 — Cinématique inverse (IK)

## Ajouts

- Ajout de `FabrikSettings` : nombre maximal d'itérations (1 à 256) et tolérance.
- Ajout de `FabrikResult` : positions des articulations, nombre d'itérations, erreur à la cible et indicateur de convergence.
- Ajout de `solve_fabrik`, solveur positionnel FABRIK (Forward And Backward Reaching Inverse Kinematics).
- La racine reste fixe et la longueur de chaque segment est conservée.
- Les cibles atteignables sont approchées jusqu'à la tolérance ; les cibles au-delà de la longueur totale étirent la chaîne dans leur direction sans prétendre être atteintes.
- Ajout de tests pour convergence, conservation des longueurs, cible inaccessible et paramètres/géométries invalides.

## Limites

Le solveur renvoie des positions de joints. Il ne convertit pas encore ces positions en rotations locales de `Skeleton`, n'applique pas de limites articulaires, ne gère pas les contraintes de pole vector, les chaînes multiples, les collisions ou les solveurs spécialisés (doigts, regard, pieds). Il n'est pas encore branché automatiquement à `SkeletalAnimator` ou à l'éditeur.
