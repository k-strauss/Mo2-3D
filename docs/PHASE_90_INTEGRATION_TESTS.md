# Phase 90 — Tests d'intégration transversaux

## Ajouts

Ajout de `native/tests/integration_tests.cpp` et de la cible CTest `mo2_integration_tests`.

Le scénario relie plusieurs sous-systèmes natifs dans un même flux de test :
- démarrage/arrêt de `EngineRuntime`, création d'entité et validation d'une frame ;
- création d'un catalogue de ressources et dépendances texture → matériau → modèle ;
- calcul de l'ordre d'importation ;
- chargement typé dans `ResourceManager`, vérification du cache et déchargement ;
- enregistrement et appel d'une fonction native via `ScriptRuntime`.

Le test est compilé avec C++20, les avertissements natifs du projet et les assertions activées.

## Portée et limites

Il s'agit d'un premier test d'intégration transversal ciblé, pas encore d'une validation exhaustive de tous les systèmes. Le scénario utilise un cache de ressources en mémoire et une fonction de script native simulée ; il ne charge pas de véritable modèle, ne décode pas de média, n'exécute pas de source Mo2 et ne lance pas de renderer graphique. Les tests matériels, réseau réel, plugins isolés et compilation sur chaque OS restent à confirmer par les phases suivantes et les workflows CI.
