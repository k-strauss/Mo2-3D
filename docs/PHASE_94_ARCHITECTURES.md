# Phase 94 — Compatibilité native x64 / ARM64

## Objectif

Vérifier que le moteur natif C++20 peut être configuré, compilé et testé sur deux architectures 64 bits réelles, avec des runners Linux natifs x86_64 et AArch64. Cette validation complète les workflows Windows, Linux x64 et macOS des phases précédentes.

## Ajouts

- Test C++ `native/tests/architecture_tests.cpp` qui détecte x86_64, AArch64, x86 et ARM via les macros du compilateur.
- Le test affiche l'architecture détectée et la largeur des pointeurs ; il échoue si l'architecture est inconnue ou si le processus n'est pas 64 bits.
- Cible CTest `mo2_architecture_tests`.
- Workflow `.github/workflows/architecture-native.yml` avec runners Linux x64 (`ubuntu-24.04`) et ARM64 (`ubuntu-24.04-arm`).
- Matrice Debug/Release sur chaque architecture, soit quatre configurations.
- Vérification explicite de `uname -m` pour empêcher qu'un runner d'une autre architecture soit pris pour ARM64.
- Configuration CMake, compilation complète des cibles natives et exécution de CTest.

## Limites

- La matrice dédiée x64/ARM64 de cette phase est Linux. Elle ne constitue pas encore une validation ARM64 Windows ou macOS.
- Vulkan et Assimp optionnels sont désactivés pour isoler la portabilité de base.
- Le test d'architecture vérifie l'architecture du binaire et la largeur des pointeurs ; il ne mesure pas les performances et ne valide pas chaque SDK système.
- Les résultats réels doivent être confirmés dans GitHub Actions après exécution du workflow.

## Commandes équivalentes

```sh
cmake -S . -B build/native -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DMO2_BUILD_NATIVE_TESTS=ON \
  -DMO2_ENABLE_WARNINGS=ON \
  -DMO2_ENABLE_VULKAN=OFF \
  -DMO2_ENABLE_ASSIMP=OFF
cmake --build build/native --parallel 2
ctest --test-dir build/native --output-on-failure
```
