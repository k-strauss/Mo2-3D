# Phase 40 — Tests complets et benchmarks natifs

Cette phase renforce la validation du socle C++ et ajoute des microbenchmarks facultatifs.

## Changements

- Extension des tests natifs existants avec une boucle de stress déterministe pour vérifier la réutilisation des entités ECS et l'invalidation des anciens handles.
- Ajout de `native/benchmarks/core_benchmarks.cpp`, exécutable autonome mesurant trois chemins : allocation/reset de `MemoryArena`, cycle création/composant/destruction de l'ECS et publication `EventBus`.
- Ajout de l'option CMake `MO2_BUILD_BENCHMARKS`, désactivée par défaut. Quand elle est activée, la cible `mo2_native_benchmarks` est construite.
- Les mesures affichent la durée, le nombre d'opérations, un débit indicatif et un checksum pour rendre le travail observable.

## Construire et lancer les benchmarks

```sh
cmake -S . -B build -DMO2_BUILD_BENCHMARKS=ON
cmake --build build --target mo2_native_benchmarks --config Release
./build/native/mo2_native_benchmarks
```

Sous Windows, exécuter l'exécutable généré dans le répertoire de configuration correspondant.

## Interprétation et limites

Ces microbenchmarks ne constituent pas encore une suite de performance exhaustive : ils ne mesurent pas les rendus GPU, la physique, le chargement d'assets ou le multithreading. Les résultats dépendent du processeur, du compilateur, des options d'optimisation et de la charge de la machine. Ils servent de point de départ reproductible, pas de promesse de performance ni de seuil CI.
