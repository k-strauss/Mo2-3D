# Phase 63 — Parser C++ (analyse syntaxique)

## Objectif
Ajouter une première analyse syntaxique native au-dessus du lexer de la phase 62, en suivant les formes documentées dans le README Mo2-3D.

## Ajouts
- `Parser` et `ParseResult` en C++20.
- Reconnaissance structurelle des instructions terminées par `;`, des commandes/procédés avec `:`, des définitions `!nom : { ... }` et des blocs entre accolades.
- Contrôle des parenthèses et crochets, des blocs non fermés, des accolades inattendues, des instructions sans terminaison et des tokens invalides.
- Diagnostics P0000–P0012 avec les emplacements sources du lexer.
- Test CTest autonome pour un programme valide et plusieurs erreurs de syntaxe.

## Périmètre exact
Cette phase constitue un parser structurel initial. Elle ne construit pas encore d'AST, ne résout pas les variables/fonctions, ne vérifie pas les types et ne valide pas en profondeur la précédence ni la validité des expressions. Ces travaux sont séparés dans les phases 64 à 66. Les mots-clés et procédés restent interprétés selon la grammaire documentée, pas par une table de commandes figée.
