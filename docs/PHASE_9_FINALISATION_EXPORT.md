# Phase 9 — Finalisation, validation et export

La phase 9 ajoute une étape de contrôle avant partage et un export portable de projet.

## Vérification du projet

`validate_project(project)` vérifie :
- la présence du fichier `.mo2proj` ;
- l'existence et la validité de la scène principale ;
- les chemins de ressources enregistrés dans les propriétés de scène (`asset_path`, `texture_path`, `file_path`, `source_path`) ;
- les chemins qui sortiraient du dossier du projet.

La validation retourne une liste de problèmes. Une liste vide signifie que les contrôles implémentés sont passés ; cela ne garantit pas que chaque fonctionnalité de rendu ou de jeu est complète.

## Export ZIP

`export_project(project, destination)` crée une archive ZIP qui conserve la structure du projet : fichier projet, scènes, scripts et ressources. Les dossiers `Builds`, `.git`, `__pycache__` ainsi que les fichiers temporaires et bytecode sont exclus.

Dans l'éditeur : **Fichier → Exporter le projet…**. Le projet est enregistré puis vérifié avant la création de l'archive. Les erreurs de validation empêchent l'export et sont affichées.

## Tests

Les tests couvrent un export complet avec ressource, une ressource manquante, une scène principale absente et l'extension ZIP.

## Limites restantes

- L'export ZIP est un paquet de projet éditable, pas un jeu autonome exécutable.
- Il ne convertit pas encore les scènes de l'éditeur en instructions du langage Mo2-3D.
- La génération d'un jeu Windows autonome à partir d'un projet Engine complet reste une évolution future.
- Les limites de rendu 3D, d'éclairage, d'audio spatial et de simulation listées dans les phases précédentes restent applicables.
