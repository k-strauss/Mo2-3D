# Mo2-3D Engine — Phase 2 : interface intégrée

La phase 2 ajoute une application de bureau unique, construite avec PySide6 (Qt), qui reprend l'organisation d'un éditeur de jeu de type Unity.

## Lancer l'éditeur

Installer les dépendances puis lancer depuis la racine du dépôt :

```bash
python -m pip install -r requirements.txt
python mo2_editor.py
```

## Panneaux

- Vue scène centrale : grille et repères d'axes provisoires.
- Hiérarchie : scène et objets, sélection d'un objet.
- Inspecteur : libellé d'éditeur, identifiant, état et composants.
- Projet : aperçu des grands dossiers du projet.
- Console : messages de l'éditeur.
- Outils : accès visuel aux familles de manipulation prévues.

Les panneaux sont déplaçables, flottants, masquables et redimensionnables via les docks Qt. Le menu Fenêtre permet de les réafficher.

## Actions déjà utilisables

- Lancement de l'éditeur sans projet et sans programme : une scène Main vide est créée automatiquement.
- Création d'un projet `.mo2proj`.
- Ouverture d'un projet existant.
- Enregistrement du projet et de la scène.
- Création d'objets dans la scène.
- Sélection et renommage d'objets dans l'inspecteur.
- Bascule de présentation 2D/3D de la grille.

## Limites de cette phase

La vue centrale est une grille de travail, pas encore le rendu réel de la scène. Les boutons Déplacement, Rotation et Échelle sont des emplacements d'interface : les gizmos interactifs arrivent en phase 5. Les objets ne sont pas encore rendus, les outils de physique ne sont pas présents et le bouton Jouer indique que l'exécution sera raccordée aux phases suivantes. Ces limites sont documentées volontairement pour ne pas présenter des fonctionnalités futures comme déjà opérationnelles.
