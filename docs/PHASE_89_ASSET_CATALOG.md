# Phase 89 — Catalogue et dépendances des ressources

## Ajouts

- `mo2::assets::AssetCatalog` enregistre les ressources sources du projet avec un identifiant déterministe 64 bits calculé sur leur chemin relatif normalisé (FNV-1a).
- Chaque entrée expose son chemin source, son type, sa liste de dépendances et une révision.
- Détection des collisions d'identifiants : deux chemins différents ne sont jamais fusionnés silencieusement.
- Validation des chemins relatifs et des types, limites configurables sur le nombre d'assets, la longueur des chemins/types et le nombre de dépendances.
- Déduplication des dépendances, vérification des références et refus des cycles.
- Calcul d'un ordre d'import topologique (dépendances avant la ressource racine).
- Suppression protégée : une ressource référencée ne peut pas être retirée.
- Cible CTest dédiée `mo2_asset_catalog_tests`.

## Limites

Ce catalogue est une base de métadonnées en mémoire : il ne lit ni n'écrit de fichiers, ne sérialise pas la base, ne calcule pas de hash du contenu et ne surveille pas les modifications sur disque. Il ne décode pas les images, sons ou modèles et ne déclenche pas automatiquement les importers OBJ/Assimp. Les identifiants sont déterministes pour un même chemin, mais un renommage de fichier change l'identifiant. FNV-1a sert à l'identification, pas à la sécurité cryptographique.

La phase 90 ajoutera les tests d'intégration transversaux.
