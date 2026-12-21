# Phase 61 — Architecture du compilateur C++

## Objectif

Poser une base native C++20 commune aux prochaines étapes du compilateur Mo2-3D, sans anticiper le lexer, le parser ou la génération de code.

## Éléments ajoutés

- `SourceFileId` : identifiant numérique attribué à chaque fichier source.
- `SourceFile` : nom et contenu du fichier conservés dans le contexte.
- `SourceLocation` : fichier, décalage, longueur, ligne et colonne pour localiser un diagnostic.
- `Diagnostic` : sévérité, code, message et emplacement.
- `CompilerOptions` : niveau d'optimisation, cible, conversion des avertissements en erreurs et plafond d'erreurs.
- `CompilerContext` : stockage des sources, recherche par identifiant, collecte des diagnostics et gestion du plafond.
- Conversions textuelles des niveaux de diagnostic et d'optimisation.

## Fichiers

- `native/include/mo2/compiler/compiler_context.hpp`
- `native/src/compiler_context.cpp`
- `native/tests/compiler_architecture_tests.cpp`

Le test couvre l'ajout et la recherche des sources, les diagnostics, le plafond d'erreurs, les avertissements traités comme erreurs et les options invalides.

## Limites de cette phase

Aucun lexer, parser, AST, système de types, résolution de symboles, IR, optimiseur ni backend LLVM n'est livré ici. Les identifiants de sources sont locaux à un contexte et celui-ci n'est pas conçu pour des modifications concurrentes. Les positions sont des unités d'octets ; la conversion en colonnes Unicode devra être définie par le lexer.

## Suite

- Phase 62 : lexer et analyse lexicale.
- Phase 63 : parser et analyse syntaxique.
- Phase 64 : AST.
