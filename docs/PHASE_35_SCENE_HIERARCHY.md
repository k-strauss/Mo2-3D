# Phase 35 — Scènes, transformations et hiérarchie

Cette phase étend la classe native `mo2::Scene` existante sans supprimer son API ni changer les identifiants historiques `EntityId`.

## Ajouts

- Chaque `Entity` peut maintenant avoir un parent facultatif et une liste ordonnée d'enfants.
- `Scene::set_parent(child, parent)` rattache un objet à un autre et met à jour les deux côtés de la relation.
- `Scene::clear_parent(child)` détache un objet et le transforme en racine.
- `parent_of` et `children_of` permettent de consulter la hiérarchie.
- Les rattachements refusent les entités inconnues, l'auto-parentage et les cycles. Un rattachement déjà existant est idempotent.
- `world_matrix(id)` calcule récursivement la matrice monde : matrice du parent multipliée par la transformation locale.
- Lorsqu'un parent est détruit, ses enfants sont conservés comme racines et gardent leurs transformations locales. Lorsqu'un enfant est détruit, il est retiré de la liste de son parent.

## Limites de cette tranche

- Les transformations locales sont conservées lors d'un détachement ou de la destruction d'un parent ; la transformation monde n'est donc pas automatiquement préservée.
- La matrice monde est calculée à la demande, sans cache ni invalidation incrémentale.
- La hiérarchie utilise les identifiants historiques `EntityId` et n'est pas encore migrée vers `EcsEntity`.
- Pas encore d'itérateur de parcours, de sérialisation de hiérarchie, de système de scènes multiples ni de synchronisation multi-thread.

## Vérification

Les tests natifs couvrent le parentage, le changement de parent, les cycles, le calcul des matrices monde, le détachement et la destruction d'un parent. La compilation multiplateforme complète reste planifiée pour la phase 100.
