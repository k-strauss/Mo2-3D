# Phase 34 — ECS natif (Entity Component System)

## Objectif
Ajouter une première base ECS en C++ pour séparer l'identité des entités des données portées par leurs composants.

## API
- `mo2::EcsEntity` : poignée composée d'un index et d'une génération.
- `mo2::EcsWorld::create()` / `destroy()` : cycle de vie des entités et recyclage des index.
- `valid()` : vérifie la génération afin de rejeter les poignées périmées.
- `emplace<T>()`, `get<T>()`, `has<T>()`, `remove<T>()) : gestion typée des composants.
- `entity_count()` et `clear()`.

Les composants sont conservés dans des stockages clairsemés typés, effacés automatiquement à la destruction de l'entité.

## Limites de cette première version
ECS mono-thread, sans système d'itération multi-composants, sans ordonnanceur de systèmes, sans sérialisation ni intégration de migration avec les anciennes entités Scene. Les adresses de composants ne sont pas garanties stables en cas de réallocation/rehash du conteneur. Ces capacités seront ajoutées dans les phases suivantes.

## Tests
Les tests couvrent création, validité, ajout/récupération/retrait de composants, destruction, nettoyage automatique, recyclage avec génération et rejet des poignées périmées.
