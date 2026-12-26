# Phase 91 — Validation native Windows / MSVC

## Objectif

Ajouter une validation Windows dédiée au moteur natif C++20, complémentaire au workflow multiplateforme général déjà présent.

## Workflow ajouté

Fichier : `.github/workflows/windows-native.yml`.

- Exécution sur `windows-2022` avec Visual Studio 2022 et générateur CMake MSVC.
- Architecture x64 explicitement sélectionnée (`-A x64`).
- Deux configurations indépendantes : Debug et Release.
- Activation des tests natifs et des avertissements du projet.
- Désactivation des dépendances optionnelles Vulkan et Assimp pour rendre cette validation de base reproductible sans SDK tiers.
- Compilation du projet natif puis exécution de toute la suite CTest avec affichage des erreurs.
- Déclenchement sur les modifications de CMake, du dossier `native/` et du workflow, ainsi que lancement manuel.
- Permissions GitHub Actions limitées à la lecture du contenu ; exécution annulable par groupe et délai maximal de 45 minutes.

## Ce que cette phase vérifie

Elle fournit un contrôle ciblé de la compatibilité du code natif et de ses tests avec MSVC x64, en Debug et Release. Elle ne constitue pas encore une validation ARM64, ne produit pas d'installateur et ne remplace pas les validations Linux/macOS.

## Limites

Le workflow a été ajouté au dépôt, mais son résultat doit être confirmé par GitHub Actions après le push. Aucune compilation locale Windows n'est effectuée par cette modification. Les SDK optionnels Vulkan/Assimp sont volontairement exclus de ce job de base.
