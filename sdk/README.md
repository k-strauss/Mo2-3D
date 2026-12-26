# Kit SDK Mo2-3D — V1

Ce dossier fournit un modèle minimal de projet pour créer un jeu avec le runtime Mo2-3D V1 Python/Pygame.

## Contenu

- `templates/mon_jeu.txt` : fichier source de jeu à copier dans le dossier du runtime.

## Démarrage

1. Copiez le modèle dans le dossier contenant `interpreteur.py`.
2. Gardez le nom `mon_jeu.txt`.
3. Installez les dépendances du dépôt avec `python -m pip install -r requirements.txt`.
4. Lancez `python interpreteur.py`.

Pour exporter un jeu autonome, utilisez `tools/export_game.py` (voir [guide SDK](../docs/SDK_GETTING_STARTED.md)).

Ce kit ne fournit pas encore d'API C++ stable, de binding Python externe, de système de modules ou de gestionnaire de dépendances.
