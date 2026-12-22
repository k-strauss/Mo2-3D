# Phase 66 — Résolution des noms, fonctions et portées

## Ajouts
- Ajout de `SymbolKind`, `ResolvedSymbol`, `NameResolutionResult` et `NameResolver`.
- Enregistrement préalable des fonctions personnalisées afin de reconnaître les appels même si leur définition apparaît plus loin.
- Table de symboles des variables avec recherche dans les portées lexicales parentales.
- Déclarations locales dans les blocs, avec possibilité de masquer un symbole d'une portée extérieure.
- Vérification des références `$variable`, détection des références inconnues et des doubles déclarations dans une même portée.
- Détection des définitions de fonctions en double.
- Comptage des déclarations et références résolues, avec diagnostics N0000–N0005.
- Ajout de la cible CTest `mo2_name_resolver_tests`.

## Limites connues
L'AST actuel ne modélise pas encore explicitement les paramètres de fonctions ni les nœuds d'appel de fonction. Le résolveur reconnaît les appels dont le nom correspond à une fonction personnalisée enregistrée, mais ne valide pas encore les arguments, signatures ou surcharges. Les fonctions intégrées, identifiants de procédés et propriétés de commandes restent à gérer par un registre dédié. Les règles de portée suivent les blocs actuellement présents dans l'AST.
