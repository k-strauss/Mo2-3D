# Phase 32 — Première tranche du runtime natif C++

## Objectif

Commencer la migration du cœur d'exécution Python vers C++ sans supprimer ni casser le runtime Python existant. Cette étape introduit une session native minimale, compilable et testable, qui possède sa scène et son monde physique.

## Ajouts

- `mo2::EngineRuntime` : cycle de vie natif avec `start()`, `stop()` et `running()`.
- La session possède une `Scene` et un `PhysicsWorld` natifs, accessibles par accesseurs.
- `RuntimeSettings` configure la limite maximale du delta d'une frame et les paramètres physiques.
- `update(delta_time)` rejette les deltas négatifs, nuls ou non finis, ne fait rien si la session est arrêtée et borne les grandes durées de frame.
- `RuntimeFrameReport` indique si la frame a avancé, le delta réellement appliqué, le numéro de frame et les contacts physiques.
- Le compteur de frames et le dernier delta appliqué sont exposés pour les diagnostics.
- Tests natifs couvrant le cycle de vie, les deltas invalides, le plafonnement du delta et l'avancement de la physique.
- La nouvelle implémentation est enregistrée dans la cible CMake `Mo2::NativeCore`.

## Limites assumées

Cette phase ne remplace pas encore `mo2_engine.EngineSession` en Python. Le rendu, les scripts Mo2-3D, C#, les plugins, l'UI, l'audio, le réseau et les outils de l'éditeur restent dans leurs systèmes actuels. La migration continuera par tranches testées afin de préserver la compatibilité.

Le runtime natif n'ouvre pas de fenêtre et ne crée pas de contexte graphique. Il orchestre uniquement la scène et la physique déjà disponibles en C++.

## Vérification

Commandes à exécuter dans l'environnement de compilation :

```bash
cmake -S . -B build -DMO2_BUILD_NATIVE_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Les workflows GitHub Actions déclenchent les vérifications sur Windows, Linux et macOS après les commits sur `main`. Leur résultat doit être consulté avant de déclarer la compilation multiplateforme réussie.

## Suite

La phase 33 porte sur les allocateurs mémoire et les pools, qui fourniront une base de gestion mémoire aux systèmes natifs à venir.
