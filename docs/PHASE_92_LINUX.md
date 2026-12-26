# Phase 92 — Validation native Linux

## Objectif

Ajouter un contrôle Linux dédié au moteur natif C++20. Le dépôt possède déjà un workflow global Windows/Linux/macOS ; cette phase apporte une matrice ciblée sur les compilateurs C++ Linux pour mieux isoler les problèmes de portabilité.

## Workflow ajouté

Fichier : `.github/workflows/linux-native.yml`.

- Exécution sur Ubuntu 24.04 x64.
- Deux compilateurs : GCC et Clang.
- Deux configurations : Debug et Release (quatre combinaisons au total).
- Installation de CMake, Ninja, GCC et Clang.
- Activation des tests natifs et des avertissements.
- Désactivation de Vulkan et Assimp optionnels pour une validation de base reproductible sans SDK externes.
- Compilation du moteur natif puis exécution de la suite CTest.
- Déclenchement ciblé sur les changements CMake/natifs et lancement manuel.
- Permissions en lecture seule, annulation des anciens runs concurrents et délai maximal de 45 minutes.

## Portée

Cette matrice vérifie la compilation et les tests du code natif Linux avec deux toolchains courantes, dans les configurations Debug et Release. Elle complète le workflow multiplateforme existant et la validation Windows MSVC de la phase 91.

## Limites

Le workflow ne valide ici que Linux x64 ; ARM64 reste prévu en phase 94. Vulkan et Assimp ne sont pas testés dans cette configuration de base. Le résultat réel dépend de l'exécution GitHub Actions après le push et ne doit pas être considéré comme réussi avant la fin des jobs.
