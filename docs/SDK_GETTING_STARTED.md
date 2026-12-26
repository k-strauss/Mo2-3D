# Démarrage SDK Mo2-3D

## Périmètre du kit

Le kit SDK livré ici est un kit de projet pour le langage interprété V1 : modèle de fichier de jeu, instructions de démarrage et procédure d'exécution/export. Il ne s'agit pas encore d'un SDK natif C++ avec API stable, ni d'un gestionnaire de paquets ou d'un éditeur de projet.

## Créer un jeu

1. Copier `sdk/templates/mon_jeu.txt` dans le dossier du runtime.
2. Conserver le nom `mon_jeu.txt` pour le lancement standard V1.
3. Modifier les variables, la scène et les commandes en suivant la [référence du langage](LANGUAGE_REFERENCE.md).
4. Installer Python 3.12 puis les dépendances avec `python -m pip install -r requirements.txt`.
5. Lancer `python interpreteur.py`.

Le programme lit automatiquement `mon_jeu.txt` à côté du programme. Il ne propose pas de sélecteur de projet.

## Exporter une version autonome

Pour créer un dossier autonome depuis un fichier de jeu :

```sh
python -m pip install pygame==2.6.1 pyinstaller
python tools/export_game.py chemin/vers/mon_jeu.txt --name MonJeu --output builds/standalone
```

L'outil crée un dossier exécutable et une archive ZIP pour le système de construction. Il embarque le runtime Python/Pygame ; il ne traduit pas le source Mo2 en code machine natif. Les détails et limites figurent dans [la phase 96](PHASE_96_STANDALONE_GAMES.md).

## Utiliser la bibliothèque native

Le cœur natif C++20 est distribué séparément via les archives CPack décrites dans [la phase 95](PHASE_95_PACKAGING.md). Elles contiennent la bibliothèque et les en-têtes installés. Cette phase de documentation ne promet pas de paquet CMake `find_package`, de compatibilité ABI stable ou de SDK C++ prêt à l'emploi : ces garanties devront être ajoutées et testées explicitement avant une distribution SDK native stable.

## Exemple

Le dossier [sdk](../sdk/README.md) contient un petit modèle de jeu. Il est volontairement limité aux instructions V1 documentées et sert de point de départ, pas de démonstration de toutes les fonctions du moteur.
