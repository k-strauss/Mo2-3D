# Phase 96 — Exportation de jeux autonomes

Le script `tools/export_game.py` accepte un fichier de jeu Mo2-3D `.txt`, construit l'interpréteur avec PyInstaller en mode `onedir`, embarque Pygame et place le jeu à côté de l'exécutable sous le nom attendu `mon_jeu.txt`. Il ajoute une notice et un manifeste JSON, puis produit une archive ZIP vérifiée.

```sh
python -m pip install pygame==2.6.1 pyinstaller
python tools/export_game.py mon_jeu.txt --name MonJeu --output builds/standalone
```

Le joueur extrait le dossier puis lance l'exécutable qu'il contient. Python et Pygame sont embarqués. Le workflow `.github/workflows/standalone-games.yml` se déclenche manuellement, accepte un chemin de fichier .txt présent dans le dépôt et un nom d'application, puis construit trois archives sur Windows 2022, Ubuntu 24.04 et macOS 14.

Les paquets sont propres au système et à l'architecture du runner, sans cross-compilation. Cette phase utilise le runtime V1 Python/Pygame ; elle ne compile pas le langage Mo2 en code natif, ne garantit pas les plugins externes, et ne signe ni ne notarise les applications.
