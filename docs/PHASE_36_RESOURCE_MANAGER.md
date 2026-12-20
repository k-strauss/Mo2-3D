# Phase 36 — Gestion et cache des ressources natifs

Ajout de `mo2::ResourceManager`, cache natif générique et conscient du type.

## API
- `load<T>(path, loader)` charge à la première demande et réutilise la même instance pour les demandes suivantes du même type et du même chemin normalisé.
- `get<T>(path)` récupère une ressource existante sans la charger.
- `unload<T>(path)` retire une entrée précise ; `clear()` vide le cache.
- `contains(path)`, `size()` et `stats()` permettent de consulter le cache.
- Chemins rendus absolus puis normalisés lexicalement.
- Mutex protégeant les accès concurrents.

## Statistiques
Hits, misses, chargements réussis, déchargements et nombre d'entrées courantes.

## Limites
- Les loaders/importeurs des modèles, textures et sons restent fournis par l'appelant : cette phase fournit le gestionnaire, pas les décodeurs.
- Le cache conserve une référence partagée forte jusqu'à `unload` ou `clear`. Les autres `shared_ptr` restent valides après retrait du cache.
- Les chemins ne résolvent pas les liens symboliques et leur existence n'est pas vérifiée.
- Le loader s'exécute sous le mutex pour éviter les doubles chargements concurrents ; il ne doit pas rappeler ce même gestionnaire.
- L'intégration automatique aux systèmes graphiques et audio reste à faire.

## Tests
Déduplication, chemins normalisés, séparation par type, récupération, déchargement, vidage et statistiques.
