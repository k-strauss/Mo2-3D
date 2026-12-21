# Phase 59 — Perception et mémoire des agents IA

## Objectif

Ajouter une fondation native C++20 permettant à un agent de jeu de détecter les entités autour de lui et de conserver brièvement leur dernière position connue. Cette brique complète la navigation 3D de la phase 58 sans prétendre fournir une IA autonome complète.

## API

- `PerceptionObserver` : identifiant, équipe, position et direction de regard.
- `PerceptionTarget` : identifiant, équipe, position et état actif.
- `PerceptionSettings` : portée, champ de vision, durée de mémoire et option de détection des alliés.
- `LineOfSightQuery` : callback facultatif fourni par le moteur pour vérifier l'occlusion.
- `PerceptionSystem::update` : filtre les cibles par équipe, portée, champ de vision et visibilité ; met à jour la mémoire et trie les résultats par distance puis identifiant.
- `find`, `results` et `clear` : consultation et gestion de la mémoire.
- Validation stricte des paramètres, vecteurs et delta (0 à 1 seconde).

## Limites connues

- La perception est une requête CPU sur la liste de cibles fournie à chaque mise à jour ; aucun broadphase spatial n'est inclus.
- L'occlusion dépend entièrement du callback fourni par le moteur ; aucune requête physique n'est automatiquement appelée.
- La mémoire est locale à une instance de `PerceptionSystem`, volatile et non sérialisée.
- Pas encore de blackboard partagé, planificateur GOAP, apprentissage, navigation tactique, coordination multi-agents ni intégration automatique à l'ECS.
- Les callbacks et les instances ne sont pas conçus pour un accès concurrent sans synchronisation externe.

## Tests

La cible CTest `mo2_perception_tests` vérifie portée, champ de vision, équipes, occlusion, mémoire temporaire, mise à jour de la dernière position et entrées invalides.
