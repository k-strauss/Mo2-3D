# Phase 20 — Éditeur professionnel et outils de création

Cette phase renforce l'outillage de l'éditeur existant sans remplacer l'interface Qt/Python ni le langage Mo2-3D.

## Nouveaux outils

- **Historique de scène** : instantanés undo/redo, nouvelle branche d'historique après une modification suivant un retour arrière et limite configurable.
- **Index de ressources** : scan récursif, catégories (Images, Models, Audio, Other), filtre par nom et métadonnées de taille.
- **Validation de scène** : détection de noms vides, identifiants dupliqués, composants Transform multiples et propriétés mal formées.
- **Outils de transformation** : fonction commune pour appliquer déplacement, rotation et échelle par axe.
- **Préférences locales** : thème, mode de vue, grille et paramètres d'accrochage enregistrables en JSON hors du projet.

## Intégration et limites

Les services sont regroupés dans `mo2_engine/editor_tools.py` et testés dans `tests/test_editor_tools.py`. Ils sont indépendants de Qt afin d'être testables sans démarrer l'interface.

Cette phase fournit les fondations logicielles des outils professionnels, mais ne prétend pas livrer un éditeur Unity complet : les gizmos 3D natifs avec manipulation souris avancée, le snapping visuel dans le viewport, la timeline intégrée, le rendu OpenGL natif dans la fenêtre Qt, les layouts dockables sauvegardés automatiquement et l'intégration directe des systèmes C++ restent à approfondir. L'historique est un service disponible pour l'éditeur ; toutes les modifications possibles dans tous les inspecteurs ne sont pas encore historisées.
