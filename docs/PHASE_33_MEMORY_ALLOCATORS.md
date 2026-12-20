# Phase 33 — Allocateurs mémoire et pools natifs

## Objectif

Introduire deux outils C++ bornés et explicites pour réduire les allocations répétées du moteur :
une arène de mémoire temporaire et un pool d'objets à capacité fixe.

## API livrée

- `mo2::MemoryArena` : bloc préalloué, allocations alignées, capacité/usage/restant,
  vérification d'appartenance et remise à zéro rapide avec `reset()`.
- `mo2::ObjectPool<T>` : stockage préalloué de capacité fixe, construction/destruction
  à la demande, réutilisation des emplacements, et compteurs capacité/actifs/disponibles.
- Les deux outils sont non copiables et non thread-safe dans cette première version.
- L'arène accepte les alignements puissances de deux jusqu'à `alignof(std::max_align_t)).
  Une allocation impossible retourne `nullptr`; elle ne grossit pas implicitement.
- Le pool retourne `nullptr` lorsqu'il est plein et refuse la destruction d'un pointeur
  qui ne correspond pas exactement à un objet actif du pool.

## Limites explicites

Ces utilitaires ne remplacent pas encore l'allocateur global du moteur et ne sont pas
branchés à toutes les scènes ou ressources. Les allocations des conteneurs STL internes
au moteur restent gérées par leurs allocateurs standards. La sécurité multi-thread sera
traitée avec l'architecture de tâches et de synchronisation des phases suivantes.

## Vérification

Les tests natifs couvrent l'alignement, l'épuisement, le reset, la réutilisation des slots,
la destruction invalide et le nettoyage des objets encore actifs.
