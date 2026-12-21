# Phase 64 — AST C++ (arbre syntaxique abstrait)

## Ajouts
- `AstNodeKind`, `AstNode` et `Ast` pour représenter le programme et ses constructions.
- `AstBuilder` transforme les tokens du lexer en arbre possédé par `std::unique_ptr`.
- Classification des instructions : affectation de variable (`<<`), définition de fonction (`!nom`), commande à procédés (`nom :`), contrôle et instruction d'expression.
- Nœuds dédiés aux blocs, groupes, identifiants, références `$variable`, nombres, chaînes, opérateurs et ponctuation.
- Conservation des positions sources pour chaque nœud, comptage des nœuds et diagnostics A0000–A0007.
- Test CTest couvrant la structure d'un programme, les catégories de nœuds et un bloc incomplet.

## Limites
Cette première AST est structurelle : les groupes d'expressions conservent leurs tokens et ne forment pas encore un arbre d'opérateurs avec priorité/précédence. La résolution des noms, les types, la validation sémantique et l'IR restent des étapes séparées (phases 65 à 67). Le parser de phase 63 demeure disponible comme validateur syntaxique.
