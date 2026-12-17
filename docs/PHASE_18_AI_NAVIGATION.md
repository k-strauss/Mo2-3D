# Phase 18 — IA, navigation et comportements

Cette phase ajoute un socle IA natif C++20, indépendant du rendu et utilisable par une couche de jeu.

## Navigation sur grille
- Grille de navigation 2D configurable et cellules bloquables.
- Recherche de chemin A* avec mouvements orthogonaux ou diagonaux.
- Heuristique octile en diagonale et Manhattan sans diagonale.
- Les diagonales ne coupent pas les coins d'obstacles.
- Vérification des dimensions, limites et cellules de départ/arrivée.

## Déplacement dirigé
- Steering seek (rejoindre une cible), flee (fuir une menace) et arrive (ralentir à l'approche).
- Vitesse et accélération maximales.
- Intégration à pas de temps fourni par le jeu.

## Arbres de comportement
- Nœuds Action avec callback.
- Composite Sequence et Selector.
- États Success, Failure et Running.
- Le composite conserve son curseur lorsqu'un enfant est Running.

## Limites connues
Il s'agit d'une base IA déterministe, pas d'une IA autonome complète. Pas encore de navigation sur maillage 3D/navmesh, évitement multi-agents, perception/vision, planification GOAP, apprentissage, réseau neuronal, éditeur visuel de graphes, ni liaison avec les commandes du langage Mo2-3D. La navigation sur grille est 2D ; le steering utilise Vec3. Les données de grille doivent être alimentées par le jeu ou l'éditeur.
