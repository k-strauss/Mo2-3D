# Phase 46 — Éclairage avancé, ombres et illumination

## Ajouts

- Configuration validée des ombres avec résolution de carte, 1 à 4 cascades, plans near/far, mélange logarithmique/uniforme et biais de profondeur.
- Génération des profondeurs de séparation des cascades (CSM) avec une formule pratique contrôlée par `split_lambda`.
- Choix de filtrage d'ombre `Hard`, `Pcf3x3` ou `Pcf5x5`, exposé aux backends.
- Fonction d'atténuation des lumières ponctuelles combinant chute inverse du carré et adoucissement à la limite de portée.
- Les lumières désactivées sont ignorées par la validation de l'environnement.
- Tests natifs pour les paramètres, les séparations monotones et l'atténuation.

## Limites

Cette phase fournit les réglages et calculs CPU nécessaires. Elle ne crée pas les depth maps, ne réalise pas les passes de rendu des cascades, ne filtre pas les ombres sur GPU et n'implémente pas encore une illumination globale par probes, voxels ou ray tracing. Le rendu effectif dépendra de l'intégration dans les backends graphiques.
