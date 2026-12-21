# Phase 62 — Lexer C++

## Objectif

Transformer le texte Mo2-3D en une suite de jetons (tokens) avec leur emplacement source. Cette phase réalise uniquement l'analyse lexicale ; elle ne valide pas encore la grammaire complète.

## Fichiers ajoutés

- `native/include/mo2/compiler/lexer.hpp`
- `native/src/lexer.cpp`
- `native/tests/lexer_tests.cpp`
- `docs/PHASE_62_LEXER.md`

## Jetons reconnus

- Identifiants ASCII (lettres et underscore, suivis de lettres, chiffres ou underscore).
- Nombres entiers et décimaux, avec exposant scientifique.
- Chaînes entre guillemets doubles et échappements pris en charge : `\\`, `\"`, `\n`, `\r`, `\t`.
- Délimiteurs : parenthèses, accolades, crochets, virgule, deux-points, point-virgule et point.
- Opérateurs arithmétiques, affectations, comparaisons, `<<`, `&&`, `||` et `!`.
- Commentaires de ligne `//`, commentaires historiques `#` et blocs délimités par `///` ouvrant et fermant.

Chaque jeton porte un `SourceLocation` (fichier, offset, longueur, ligne et colonne). Les erreurs lexicales sont retournées sous forme de diagnostics, sans interrompre brutalement l'analyse ; un jeton EOF termine chaque flux valide.

## Limites

Les identifiants sont ASCII dans cette première version. Les mots-clés ne sont pas encore classés séparément : ils restent des identifiants pour que le parser puisse les interpréter selon la grammaire. Le lexer ne vérifie pas l'ordre des instructions, les types, les noms de fonctions ou la syntaxe des blocs. Les nombres sont tokenisés mais leur conversion numérique est laissée aux étapes suivantes.
