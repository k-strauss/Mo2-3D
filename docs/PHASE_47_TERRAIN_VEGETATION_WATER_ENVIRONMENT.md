# Phase 47 — Terrain, végétation, eau et environnement

Cette phase ajoute une fondation CPU portable pour construire et décrire les environnements 3D.

## Terrain
- `TerrainData` stocke une heightmap rectangulaire avec dimensions et taille de cellule.
- Validation stricte des dimensions (2 à 2048), du nombre d'échantillons, de l'espacement et des hauteurs finies.
- Échantillonnage de hauteur bilinéaire dans les limites du terrain.
- Génération d'un maillage triangulé avec positions, normales calculées à partir des pentes, UV normalisés et indices.

## Végétation
- Paramètres de densité, échelle min/max, pente maximale, graine déterministe et limite d'instances.
- Génération reproductible de positions, rotations et échelles à partir du terrain.
- Les points dépassant la pente autorisée sont rejetés ; le nombre généré peut être inférieur à la cible si le terrain est trop pentu.

## Eau et environnement
- Réglages validés pour niveau, couleur, opacité et paramètres de vagues.
- Réglages validés pour couleur du ciel, couleur/densité du brouillard et exposition.

## Limites
Ces éléments sont des données et algorithmes CPU. Aucun rendu GPU de terrain, tessellation, LOD, streaming de tuiles, végétation instanciée, simulation de vagues, réflexion/réfraction ou système météo n'est livré dans cette phase. Les backends graphiques devront consommer ces données dans les phases de rendu suivantes.
