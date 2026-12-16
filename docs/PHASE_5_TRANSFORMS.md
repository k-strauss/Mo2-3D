# Phase 5 — Gizmos et transformations

La vue de scène dispose de quatre outils sélectionnables depuis le panneau **Outils** :

- **Sélection (Q)** : sélectionner un objet en cliquant dessus dans la vue.
- **Déplacement (W)** : déplacer l'objet par glisser-déposer.
- **Rotation (E)** : faire tourner l'objet autour de son centre.
- **Échelle (R)** : modifier sa largeur et sa hauteur par glisser-déposer.

Le gizmo s'affiche sur l'objet sélectionné et change selon l'outil actif. La sélection dans la vue est synchronisée avec la hiérarchie et l'inspecteur.

L'inspecteur expose les valeurs numériques de position (X/Y/Z), rotation (X/Y/Z) et dimensions (X/Y/Z). Les modifications dans l'inspecteur mettent immédiatement à jour la vue.

Les valeurs sont stockées dans le composant `Transform` de chaque objet. Elles sont donc conservées avec la scène au moyen du format `.mo2scene` existant et réapparaissent lors du rechargement.

## Limites

- Le déplacement direct à la souris agit sur X/Y ; le troisième axe est visible dans les données et modifiable depuis l'inspecteur.
- La rotation interactive est autour de Z ; X/Y restent modifiables depuis l'inspecteur.
- L'échelle interactive agit sur X/Y ; Z est modifiable depuis l'inspecteur.
- Le gizmo est un outil d'édition logiciel 2D/3D simplifié, pas encore un manipulateur 3D avec contraintes d'axes et caméra orbitale.
- Les transformations sont appliquées aux objets de l'éditeur et ne remplacent pas encore les transformations runtime de l'interpréteur.

## Tests

Le test de l'éditeur vérifie le déplacement à la souris et le changement des outils de transformation. Les tests de sauvegarde de scène existants couvrent la sérialisation des composants.
