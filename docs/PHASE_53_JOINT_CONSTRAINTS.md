# Phase 53 — Contraintes et articulations physiques

Cette phase ajoute une première couche native de contraintes articulaires.

## API

- `JointType` : Fixed, Distance, Hinge, Slider et Spring.
- `JointConstraint` : identifiant, deux corps reliés, points d'ancrage locaux, axe, limites, longueur au repos, raideur, amortissement et seuil de rupture déclaré.
- `is_valid_joint_constraint` vérifie les identifiants, vecteurs finis, axe non nul et plages numériques.
- `solve_joint_positions` applique une correction positionnelle pondérée par les inverses de masse. Les corps statiques utilisent une masse inverse nulle.
- Tests CTest dédiés aux contraintes invalides, aux distances, aux ressorts et aux corps statiques.

## Limites importantes

Le solveur fourni est une correction translationnelle élémentaire, pas un solveur rigide complet. Les points d'ancrage doivent lui être fournis en espace monde par l'appelant. Les rotations, limites angulaires, vitesses, amortissement dynamique, détection effective de rupture et intégration à PhysicsWorld/PhysicsBackend ne sont pas encore implémentés. Hinge et Slider ne contraignent ici que la coïncidence des ancrages ; leur liberté angulaire/axiale reste à traiter dans une phase ultérieure. Le champ `break_force` est une configuration déclarative uniquement.
