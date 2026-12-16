# Phase 6 — Physique et collisions

La phase 6 ajoute une simulation physique légère intégrée au moteur.

## Composants

- `Rigidbody` : masse, vitesse linéaire X/Y/Z, gravité activable, corps statique, frottement, restitution (rebond) et résistance de l'air (`drag`).
- `BoxCollider` : boîte de collision alignée sur les axes, décalage, activation et mode déclencheur (`is_trigger`).

Les composants sont ajoutés aux nouveaux objets de l'éditeur et peuvent être ajoutés automatiquement lorsqu'un objet est sélectionné dans l'inspecteur. Les propriétés sont sauvegardées dans les composants de scène existants.

## Simulation

Le panneau **Physique** permet de démarrer/arrêter la simulation et de régler la gravité sur X/Y/Z. Le moteur avance à pas fixes, applique l'accélération gravitationnelle, intègre la vitesse, applique la résistance et détecte les contacts entre boîtes AABB.

Les collisions solides corrigent le chevauchement selon l'axe de pénétration minimale et appliquent une impulsion avec restitution. Le frottement amortit les vitesses tangentielles. Les déclencheurs signalent un contact sans déplacer les objets. Les collisions sont accessibles dans `PhysicsWorld.last_collisions` et dans la liste renvoyée par `PhysicsWorld.step()`.

## API Python

```python
from mo2_engine import EngineSession, ensure_physics_components

engine = EngineSession()
player = engine.import_interpreter_object({
    "famille": "personnage2d", "px": 0, "py": 0, "x": 32, "y": 32
})
body, collider = ensure_physics_components(player)
body.properties["mass"] = 2.0
body.properties["linear_velocity"]["x"] = 3.0
contacts = engine.step_physics(1 / 60)
```

## Limites

- Colliders boîte AABB uniquement : pas encore de colliders cercle, capsule, maillage ou convexes.
- Pas de joints, ragdolls, forces/impulsions externes configurables, ni moteur de contraintes avancé.
- Les rotations ne tournent pas encore les boîtes de collision.
- Le solveur est un système logiciel simplifié, sans CCD (détection continue) ni simulation de corps souples.
- La simulation dans l'éditeur est un aperçu ; la physique du runtime/interpréteur et les événements de gameplay seront raccordés dans une phase ultérieure.
