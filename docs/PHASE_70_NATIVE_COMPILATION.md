# Phase 70 — Chaîne de compilation native

## Ajouts
- Ajout de `NativeCompiler`, `NativeCompileOptions` et `NativeCompileResult`.
- Génération du fichier LLVM IR intermédiaire à partir de l'IR Mo2-3D.
- Invocation directe de Clang pour produire un exécutable natif, sans passer par un shell.
- Configuration de la cible (`target_triple`), du niveau `-O0` à `-O3`, des fichiers de liaison et d'arguments additionnels.
- Processus natif multiplateforme : `_spawnvp` sous Windows et `fork/execvp/waitpid` sous Linux/macOS.
- Diagnostics sur les options, chemins, fichiers intermédiaires et erreurs de lancement/compilation.
- Ajout de la cible CTest `mo2_native_compiler_tests`.
- Correction de l'émission LLVM du modulo flottant : instruction `frem` sans espace parasite.

## Utilisation
Le programme appelant fournit le chemin de Clang, le chemin de sortie et éventuellement le target triple et les bibliothèques du moteur à lier. Le fichier `.ll` est conservé comme intermédiaire pour inspection et diagnostic.

## Limites honnêtes
- Clang/LLVM doit être installé séparément et accessible par le chemin configuré ; il n'est pas téléchargé ni embarqué par le projet.
- Cette tranche ne lie pas automatiquement le runtime C++ : les bibliothèques nécessaires doivent être passées dans `link_inputs`.
- Le sous-ensemble de langage accepté reste celui de la phase 69 : expressions numériques linéaires. Les fonctions Mo2-3D, appels, procédures, chaînes et structures de contrôle ne sont pas encore compilés.
- Les tests vérifient le pipeline et ses erreurs sans prétendre qu'un binaire LLVM a été construit sur toutes les plateformes. La qualification multiplateforme complète reste prévue à la phase 100.
