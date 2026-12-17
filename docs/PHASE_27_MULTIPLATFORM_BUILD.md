# Phase 27 — Compilation multiplateforme

## Objectif

Préparer des builds reproductibles pour Windows, Linux et macOS. Un binaire produit sur un système n'est pas supposé fonctionner directement sur les autres.

## Ajouts

- Workflow GitHub Actions `.github/workflows/multiplatform.yml` avec une matrice Windows, Ubuntu et macOS.
- Installation des dépendances Python 3.12 et exécution de la suite complète des tests Python sur chaque système.
- Compilation du noyau C++20 par CMake et exécution des tests natifs CTest sur chaque système.
- Construction de l'éditeur et de l'interpréteur avec PyInstaller sur le système cible.
- Copie de `mon_jeu.txt` dans le dossier de distribution de l'interpréteur.
- Publication des artefacts `Mo2-3D-Windows`, `Mo2-3D-Linux` et `Mo2-3D-macOS`.
- Construction du host C# et de l'exemple .NET 8.
- Correction du dispatch des événements dans `mo2_engine/plugins.py` : un événement est maintenant traité comme une contribution contenant son propriétaire et son callback. Cela corrige l'erreur du test de cycle de vie qui échouait dans le workflow précédent.

## Limites

- Chaque build est natif à son runner ; Windows, Linux et macOS ont chacun leur artefact.
- La distribution Linux peut dépendre de bibliothèques système installées sur la machine cible.
- La signature et la notarisation macOS ne sont pas configurées.
- Les installateurs signés MSI, DEB/RPM et DMG restent à réaliser.
- Les pilotes GPU, OpenGL et les bibliothèques optionnelles comme Assimp peuvent dépendre de l'environnement.
- Le host C# est construit sous Ubuntu dans cette phase ; sa matrice complète de distribution reste à affiner.
- Ce workflow automatise les builds de plateforme ; il ne remplace pas la compilation finale et la validation complète de la phase 30.
