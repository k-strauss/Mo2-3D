# Phase 95 — Packages natifs

## Objectif

Fournir une première distribution installable du cœur natif C++20, distincte des exécutables Python/PyInstaller déjà produits par le workflow historique.

## Installation CMake

L'option `MO2_ENABLE_PACKAGING` active les règles d'installation et CPack. Elle est activée par défaut. La cible `mo2_native_core` est installée dans le répertoire de bibliothèques standard et les en-têtes publics de `native/include` dans le répertoire d'inclusion standard.

Exemple :

```sh
cmake -S . -B build/package -DCMAKE_BUILD_TYPE=Release -DMO2_BUILD_NATIVE_TESTS=OFF -DMO2_ENABLE_VULKAN=OFF -DMO2_ENABLE_ASSIMP=OFF
cmake --build build/package --config Release
cpack --config build/package/CPackConfig.cmake
```

## Formats et CI

- Windows : archive ZIP.
- Linux : archive TGZ.
- macOS : archive TGZ.

Le workflow `.github/workflows/native-packages.yml` construit un artefact par système sur Windows Server 2022, Ubuntu 24.04 et macOS 14. Les dépendances graphiques optionnelles et les tests sont désactivés dans cette matrice afin de produire le paquet du cœur natif de base.

## Périmètre et limites

Ces livrables sont des archives contenant la bibliothèque native et ses en-têtes. Ils ne constituent pas encore des installateurs MSI/NSIS/DMG, n'embarquent pas automatiquement les DLL/frameworks externes, n'installent pas le runtime Python/Pygame, ne fournissent pas encore un export CMake consommable avec fichier de configuration, et ne sont pas des jeux autonomes. La phase 96 traitera l'export de jeux autonomes ; la phase 100 fera la qualification finale multiplateforme.
