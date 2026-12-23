# Phase 73 — Hiérarchie et inspecteur de scène

Cette phase ajoute un modèle natif indépendant de l'interface graphique.

## Fonctionnalités
- Construction d'une hiérarchie aplatie avec profondeur, parent, nom et état actif.
- Parcours des racines puis des enfants dans l'ordre de la scène, avec protection contre les références cycliques et prise en compte des nœuds orphelins.
- Sélection d'entité et inspection de son nom, état, transform local, parent et nombre d'enfants.
- Modification du nom, de l'état actif et du transform local.
- Reparentage et détachement en réutilisant les validations anti-cycles de Scene.

## Limites
Ce module fournit le modèle de données de l'outliner et de l'inspecteur. Il ne crée pas encore de panneau graphique, de glisser-déposer, de commandes undo/redo ni de système de composants éditables. Les transformations affichées dans l'inspecteur sont locales.
