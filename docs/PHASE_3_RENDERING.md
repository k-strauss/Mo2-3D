# Phase 3 — rendu de scène 2D/3D

## Objectif
Remplacer la grille seule de l'éditeur par un aperçu qui dessine réellement les objets présents dans la scène active.

## Ajouts
- La vue centrale reçoit maintenant la scène active et se rafraîchit après la création ou le chargement d'une scène.
- En mode 2D, l'éditeur dessine les objets sous forme de rectangles arrondis, ellipses ou triangles, avec couleur, taille, position et rotation Z.
- En mode 3D, l'éditeur dessine un aperçu perspectif des volumes sous forme de faces polygonales ombrées, avec position X/Y/Z, dimensions, couleur et rotation Z.
- Les objets inactifs ou masqués ne sont pas dessinés.
- Les objets issus de l'interpréteur réutilisent les données disponibles dans le composant `Mo2DSource`; les objets créés depuis l'éditeur utilisent leur composant `Transform`.
- Une grille et les axes restent visibles pour aider au placement.

## Limites assumées
Ce rendu est un aperçu logiciel 2D/3D intégré à Qt, pas encore un moteur 3D matériel complet. La caméra est encore fixe, les modèles OBJ/GLB/GLTF/FBX importés ne sont pas encore maillés et texturés dans la vue, et il n'y a pas encore de lumières dynamiques, d'ombres portées réalistes, de gizmos ni de simulation physique. Ces fonctions appartiennent aux phases suivantes.

## Vérification
Les tests de l'éditeur vérifient la transmission de la scène, les données de transformation et le rendu de la vue dans les deux modes. La compilation Windows reste pilotée par GitHub Actions lors des commits sur `main`; aucune compilation manuelle n'est lancée pendant cette phase.
