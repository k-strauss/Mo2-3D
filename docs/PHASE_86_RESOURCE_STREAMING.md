# Phase 86 — Streaming des ressources et des mondes

## Ajouts

- Nouveau module `mo2::resources::ResourceStreamingManager` pour piloter des chargements incrémentaux de ressources.
- Lecture par chunks via un fournisseur `ReadChunk` injectable ; le moteur peut connecter un système de fichiers, un archiveur ou un stockage distant.
- File d'attente avec priorité décroissante et ordre FIFO stable à priorité égale.
- Budget d'octets par appel à `pump()`, taille maximale par ressource, mémoire résidente totale et nombre de requêtes plafonnés.
- États Queued, Streaming, Ready, Failed et Cancelled, progression par offset, compteur de révision et diagnostics d'erreur.
- Déduplication des requêtes actives par chemin, annulation et libération explicite des ressources.
- Validation des chemins relatifs : refus des chemins absolus, segments `.`/`..`, séparateurs inverses et chemins vides.
- Ajout de la cible CTest `mo2_resource_streaming_tests`.

## Limites connues

Le gestionnaire orchestre les lectures mais ne fournit pas encore de backend disque/archives/réseau concret. `pump()` exécute le fournisseur de lecture de façon synchrone et doit être appelé par l'hôte ; ce n'est pas encore un système de streaming asynchrone multithread. Les ressources sont des octets opaques : pas de décodage de textures/meshes/audio, upload GPU, éviction LRU, streaming spatial de cellules de monde, dépendances de bundles, compression ou intégration automatique au ResourceManager historique. Les ressources prêtes restent résidentes jusqu'à `release()`.
