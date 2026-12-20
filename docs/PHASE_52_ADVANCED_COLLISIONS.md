# Phase 52 — Collisions 2D/3D avancées

## Ajouts

- Types géométriques indépendants de la scène : `CollisionAabb`, `CollisionSphere`, `CollisionRay` et résultat `CollisionHit`.
- Validation des boîtes, sphères et rayons (valeurs finies, bornes cohérentes, rayon positif et direction non nulle).
- Tests d'intersection AABB/AABB, sphère/sphère et sphère/AABB, avec normale et profondeur de pénétration.
- Raycasts contre AABB et sphères, avec point d'impact, normale et paramètre de distance du rayon.
- Mode `CollisionDimension::TwoD` qui effectue les calculs dans le plan XY, et mode `ThreeD` qui prend en compte XYZ.
- Cible CTest indépendante `mo2_collision_tests`.

## Limites

Ces primitives géométriques sont utilisables par les futurs systèmes de collision et requêtes spatiales, mais ne remplacent pas encore le broadphase/narrowphase de `PhysicsWorld`. Pas encore de capsules, convex hulls, maillage triangulé, OBB, CCD, filtres de collision, arbres BVH ou intégration automatique des nouveaux tests dans le solveur de corps rigides. Les rayons utilisent un paramètre t : la direction n'a pas besoin d'être normalisée et la distance retournée est ce paramètre.
