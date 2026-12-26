# Phase 93 — Validation native macOS

## Objectif

Ajouter une validation dédiée du moteur C++20 natif sur macOS avec la chaîne Apple Clang. Le dépôt possédait déjà un workflow général multiplateforme (phase 27) ; ce workflow spécialisé isole les tests natifs et rend leur résultat plus facile à diagnostiquer.

## Ajouts

- Workflow GitHub Actions `.github/workflows/macos-native.yml`.
- Runner macOS 14 (x64) avec Apple Clang et Ninja.
- Matrice Debug et Release.
- Configuration CMake avec les tests natifs et les avertissements activés.
- Compilation du moteur et de ses exécutables de test, puis exécution de CTest.
- Déclenchement sur les modifications CMake/natives pertinentes et lancement manuel.
- Permissions GitHub limitées à la lecture, annulation des exécutions obsolètes et délai maximal de 45 minutes.

## Périmètre et limites

- Cette phase vérifie la chaîne native macOS x64 ; la validation ARM64 et les tests croisés d'architecture sont réservés à la phase 94.
- Vulkan et Assimp optionnels sont désactivés pour isoler la compilation de base.
- Elle ne construit pas d'installateur, ne signe/notarise pas d'application et ne valide pas les SDK graphiques optionnels.
- La présence du workflow ne prouve pas qu'une compilation a réussi : consulter l'exécution GitHub Actions associée au commit.

## Commandes équivalentes

```sh
cmake -S . -B build/native -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DMO2_BUILD_NATIVE_TESTS=ON \
  -DMO2_ENABLE_WARNINGS=ON \
  -DMO2_ENABLE_VULKAN=OFF \
  -DMO2_ENABLE_ASSIMP=OFF
cmake --build build/native --parallel 2
ctest --test-dir build/native --output-on-failure
```
