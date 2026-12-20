# Phase 51 — Architecture du système physique

## Objectif

Définir un contrat backend indépendant du moteur physique afin que le moteur Mo2-3D puisse accueillir plusieurs implémentations sans coupler les scènes au fournisseur choisi.

## Ajouts

- `PhysicsBackend` : interface commune pour l'identification, les capacités, l'initialisation, l'arrêt et l'avancement d'une simulation.
- `PhysicsBackendKind` : identifiants Builtin, Jolt, PhysX, Bullet et Custom. Les noms Jolt, PhysX et Bullet sont des points d'extension, pas des intégrations livrées.
- `PhysicsBackendCapabilities` : déclaration explicite des dimensions 2D/3D, corps rigides, triggers, joints, cloth, véhicules, CCD et requêtes de scène.
- `PhysicsWorldDescriptor` : configuration de simulation, itérations du solveur, limites de corps/contacts, sommeil et déterminisme.
- `is_valid_physics_world_descriptor` : validation stricte des paramètres avant création du monde.
- `BuiltinPhysicsBackend` : adaptateur concret autour du `PhysicsWorld` existant, avec cycle de vie explicite.
- Tests CTest isolés pour la validation de configuration, les capacités déclarées et le cycle initialize/step/shutdown.

## Limites connues

Cette phase formalise l'architecture et adapte le moteur physique existant. Elle n'ajoute pas encore de solveur de joints, de cloth, de véhicules, de CCD, de requêtes spatiales, de simulation GPU ou de backend tiers. Les champs de limite et les options de sommeil/déterminisme sont des contrats de configuration : ils ne signifient pas que le solveur actuel applique déjà ces fonctionnalités.
