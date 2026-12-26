# Phase 100 — Validation finale multiplateforme

## Objectif

Cette phase ajoute une validation finale reproductible sur les runners Windows, Linux et macOS. Elle prépare également une archive native de distribution sur chaque système.

## Workflow

Le workflow `.github/workflows/final-validation.yml` est déclenché par les changements pertinents sur `main` ou manuellement depuis GitHub Actions.

Sur chacun des trois systèmes, il :

1. installe Python 3.12 et les dépendances du dépôt ;
2. exécute la suite de tests Python avec `unittest` ;
3. configure CMake en C++20 avec les tests natifs et les avertissements activés ;
4. désactive Vulkan et Assimp optionnels pour rendre la matrice indépendante de la présence de leurs SDK ;
5. compile toutes les cibles natives ;
6. exécute l'ensemble des tests CTest ;
7. crée une archive CPack (ZIP sous Windows, TGZ sous Linux/macOS) ;
8. publie l'archive comme artefact GitHub Actions avec une rétention de 30 jours.

La matrice est indépendante par système : une erreur sur un runner n'empêche pas les autres plateformes de fournir leur résultat.

## Résultat attendu

Trois artefacts sont produits si toutes les étapes correspondantes réussissent :

- `Mo2-3D-Final-Windows`
- `Mo2-3D-Final-Linux`
- `Mo2-3D-Final-macOS`

## Limites et critères de vérité

L'ajout du workflow ne signifie pas que les compilations ont déjà réussi. Le résultat réel est celui des exécutions GitHub Actions associées au commit de phase 100. Une plateforme est validée uniquement lorsque ses étapes de compilation, CTest et packaging sont toutes terminées avec succès.

Les builds de cette matrice désactivent Vulkan et Assimp ; ils valident le cœur portable et les tests, pas les intégrations SDK GPU/import optionnelles. Les artefacts sont des archives natives de bibliothèque et d'en-têtes, pas des installateurs graphiques ni des exécutables de jeux autonomes. La validation ne constitue pas une certification de sécurité, une garantie ABI stable ou une validation de toutes les fonctionnalités graphiques sur matériel réel.

## Suite

La phase 100 clôt le plan initial des 100 phases. Les résultats CI doivent être consultés avant de déclarer la distribution finale validée.

## Correction trouvée pendant la compilation

La première compilation Linux a révélé une corruption préexistante dans `native/src/lexer.cpp` : un fragment de source dupliqué après la fermeture du namespace et une instruction `switch` interrompue empêchaient le compilateur de parser le fichier. Le lexer a été réécrit proprement en conservant les règles de tokenisation prévues, notamment le token `$` (`TokenKind::Dollar`), puis le pipeline CI a été relancé sur le nouveau commit. Cette correction ne vaut pas encore validation complète : la nouvelle exécution doit terminer avec succès.
