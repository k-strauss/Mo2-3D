# Phase 69 — Génération LLVM IR

## Ajouts
- Ajout de `LlvmCodeGenerator`, `LlvmCodegenOptions` et `LlvmCodegenResult`.
- Génération d'un module LLVM IR textuel pour un sous-ensemble numérique linéaire de l'IR Mo2-3D.
- Traduction des constantes, lectures/écritures de variables, opérations arithmétiques, comparaisons et opérateurs logiques.
- Déclaration des variables globales et possibilité d'ajouter un target triple.
- Diagnostics L0000–L0009 pour les IR invalides, opérations non prises en charge et incohérences de pile.
- Ajout de la cible CTest `mo2_llvm_codegen_tests`.

## Limites importantes
Cette phase génère du texte LLVM IR ; elle ne lie pas encore les bibliothèques LLVM, n'exécute pas `llvm-as`, `opt`, `llc` ou un linker et ne produit donc pas de binaire machine. Les fonctions, appels, procédures, chaînes et structures de contrôle sont refusés explicitement car l'IR actuelle ne contient pas encore un graphe de contrôle/ABI suffisant. La compilation native réelle et l'intégration d'exécution sont poursuivies à la phase 70 et dans les travaux suivants.
