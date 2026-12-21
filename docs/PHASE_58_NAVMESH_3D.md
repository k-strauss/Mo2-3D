# Phase 58 — Navigation 3D avec NavMesh

## Ajouts

- `NavMesh` construit un graphe triangulé à partir d'un `TerrainData` validé.
- Filtrage des triangles selon la pente maximale et liaison des voisins partageant une arête, sous la hauteur de marche autorisée.
- Calcul des normales et centres de polygones.
- `project_point` projette une position sur la surface praticable la plus proche dans une distance donnée.
- `find_path` utilise A* sur les polygones et retourne le départ projeté, les centres du corridor et l'arrivée projetée.
- Nettoyage, accès en lecture aux sommets/polygones et validation des paramètres.
- Tests CTest : construction, voisinage, pente, projection, chemin, invalidités et nettoyage.

## Limites

- Génération depuis un heightfield/terrain uniquement, pas depuis des scènes ou maillages arbitraires.
- Le chemin est une approximation par centres de triangles ; le funnel/string-pulling, l'évitement dynamique, les coûts personnalisés et les liens de saut/escaliers restent à ajouter.
- Pas d'intégration automatique à SteeringAgent, ECS ou éditeur, ni de génération asynchrone, streaming, mise à jour incrémentale ou persistance.

Cette phase fournit une base de navigation 3D testable sur terrains, pas encore un système complet d'agents.
