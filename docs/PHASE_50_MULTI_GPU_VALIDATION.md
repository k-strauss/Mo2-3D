# Phase 50 — Multi-GPU et validation du rendu

## Ajouts

- `GpuAdapterInfo` décrit un adaptateur fourni par un énumérateur de plateforme : identifiant, nom, backend, caractère discret, mémoire dédiée et capacités.
- `GpuSelectionPolicy` définit le nombre maximal d'adaptateurs et les exigences minimales de mémoire, texture, attachments, compute, ray tracing et bindless.
- `select_gpu_adapters` filtre les adaptateurs incompatibles puis applique un ordre déterministe : GPU discret préféré si demandé, mémoire dédiée décroissante, nom puis identifiant.
- `validate_render_capabilities` produit un rapport structuré avec chaque exigence non satisfaite.

## Portée réelle

Cette phase fournit le contrat commun de sélection et de validation. Les descripteurs sont alimentés par les backends ; cette API ne détecte pas elle-même les GPU physiques, n'ouvre pas plusieurs périphériques, ne répartit pas les commandes et ne synchronise pas plusieurs cartes. Le rendu multi-GPU effectif, le partage de ressources, les fences inter-périphériques et le fallback à chaud restent à implémenter.

## Tests

La cible CTest dédiée vérifie le filtrage, la préférence GPU discret, le tri déterministe, les limites de sélection et les rapports de capacités compatibles/incompatibles.
