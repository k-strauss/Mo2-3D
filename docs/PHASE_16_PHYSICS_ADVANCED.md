# Phase 16 — Physique 2D et 3D avancée

Cette phase ajoute un premier système physique natif C++20, indépendant du renderer et utilisable avec les entités de `Scene`.

## API

Inclure `mo2/physics/physics_world.hpp` et créer un monde :

```cpp
mo2::PhysicsSettings settings;
settings.dimension = mo2::PhysicsDimension::ThreeD;
settings.gravity = {0.0F, -9.81F, 0.0F};
mo2::PhysicsWorld physics(settings);

const auto floor = scene.create_entity("Sol");
mo2::RigidBody static_body;
static_body.type = mo2::BodyType::Static;
physics.add_body(floor, static_body, {{5.0F, 0.5F, 5.0F}});

const auto crate = scene.create_entity("Caisse");
scene.find_entity(crate)->transform.position = {0.0F, 3.0F, 0.0F};
mo2::RigidBody dynamic_body;
dynamic_body.mass = 2.0F;
dynamic_body.restitution = 0.15F;
physics.add_body(crate, dynamic_body, {{0.5F, 0.5F, 0.5F}});

physics.apply_force(crate, {0.0F, 4.0F, 0.0F});
const auto contacts = physics.step(scene, 1.0F / 60.0F);
```

## Fonctionnalités

- Corps rigides statiques, dynamiques et cinématiques.
- Gravité configurable et accélération constante par corps.
- Forces accumulées et impulsions instantanées.
- Masse, vitesse linéaire, traînée, restitution et friction.
- Colliders boîte AABB avec demi-tailles et décalage local.
- Simulation 2D (axes X/Y) ou 3D (X/Y/Z).
- Détection de contacts, normales, profondeur de pénétration et déclencheurs (triggers).
- Correction de pénétration pondérée par la masse et résolution d'impulsions.
- Pas de temps fixe, sous-pas bornés et ordre de traitement déterministe des entités.
- Validation des entrées physiques et API d'ajout/suppression de corps.

Les corps cinématiques déplacent leur entité par le code utilisateur et participent aux contacts, sans être déplacés par la résolution. Un corps sans Rigidbody peut aussi servir de collider statique.

## Limites connues

- Les colliders sont des boîtes alignées sur les axes : les rotations ne changent pas leur orientation.
- Détection par paires (O(n²)), sans broadphase spatiale.
- Pas encore de CCD anti-tunneling, de capsules/sphères/convex hulls, de joints, de ragdolls, de corps souples ni de simulation de fluides.
- Pas de dynamique angulaire/torque ni de friction de roulement.
- Les événements retournés décrivent les contacts détectés pendant le pas, pas encore des événements distincts enter/stay/exit reliés au langage Mo2-3D.
- Le monde physique natif n'est pas encore connecté à l'éditeur Qt/Python ni à l'interpréteur de jeu. L'ancien système Python reste présent.
- Cette implémentation est un solveur de base maison, pas une intégration de PhysX, Bullet ou Jolt.

Les tests natifs couvrent les corps, forces, gravité, impulsions, contacts, triggers, friction/restitution de base et le mode 2D. Ils seront exécutés lors de la compilation finale du projet.
