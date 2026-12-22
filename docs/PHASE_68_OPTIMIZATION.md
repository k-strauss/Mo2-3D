# Phase 68 — Optimisation intermédiaire

## Ajouts
- Ajout de `IrOptimizer`, `OptimizationOptions`, `OptimizationResult` et `OptimizationReport`.
- Ajout des niveaux `None` et `Basic`, avec activation/désactivation du pliage de constantes.
- Pliage arithmétique des constantes numériques : addition, soustraction, multiplication, division et modulo.
- Pliage des comparaisons et opérateurs logiques numériques.
- Pliage des opérateurs unaires négation et NOT.
- Préservation des instructions dont les valeurs sont inconnues ou dont le calcul n'est pas sûr (division/modulo par zéro, dépassement non fini).
- Statistiques sur les instructions avant/après, les constantes pliées et les instructions retirées.
- Ajout de la cible CTest `mo2_optimizer_tests`.

## Limites connues
L'optimiseur travaille sur la convention de pile de l'IR actuelle. Il ne fait pas encore d'élimination générale du code mort, de propagation de variables, de SSA, d'optimisation interprocédurale ni de réorganisation du graphe de contrôle. Les chaînes et les effets de bord ne sont pas pliés. Il faut donc considérer cette optimisation comme une première passe sûre et limitée.
