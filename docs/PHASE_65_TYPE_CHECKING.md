# Phase 65 — Vérification des types et analyse sémantique initiale

## Ajouts
- Ajout de `ValueType` : unknown, void, bool, int, float et string.
- Ajout de `TypeChecker`, `TypeCheckResult` et `SymbolInfo`.
- Inférence des types des littéraux numériques et chaînes, des booléens true/false et des références `$variable`.
- Suivi des affectations et vérification des références déclarées auparavant.
- Vérification initiale des opérateurs arithmétiques, de concaténation de chaînes, de comparaison et logiques.
- Promotion numérique int/float et rejet des réaffectations incompatibles.
- Portées locales pour les blocs.
- Diagnostics T0000–T0009 et cible CTest `mo2_type_checker_tests`.

## Limites connues
Cette première passe est volontairement limitée à la structure AST actuelle. Elle ne constitue pas encore un système de types complet : les expressions ne sont pas analysées avec une vraie précédence, les paramètres et valeurs de retour des fonctions ne sont pas typés, les signatures des procédés ne sont pas déclarées, et les types complexes (vecteurs, entités, ressources, etc.) ne sont pas encore présents. Les variables doivent être affectées avant leur lecture. Les déclarations de portée et la résolution avancée des noms seront approfondies en phase 66.
