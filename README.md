# Mo2-3D

**Mo2-3D** est un petit langage de programmation experimental, specialise dans la creation de jeux video. La V1 utilise Python et Pygame.

## Version 1

La V1 reconnait une seule instruction : `cuby`, qui dessine un carre dans la fenetre du jeu.

### Exemple de code

```text
cuby x=100 y=100 taille=50 couleur=rouge
cuby x=200 y=200 taille=30 couleur=bleu
cuby x=300 y=100 taille=70 couleur=vert
```

### Parametres de cuby

- `x` : position horizontale du carre, en pixels.
- `y` : position verticale du carre, en pixels.
- `taille` : largeur et hauteur du carre, en pixels.
- `couleur` : couleur du carre.

Couleurs disponibles : `rouge`, `bleu`, `vert`, `jaune`, `blanc`, `noir`, `orange`, `violet`, `rose`, `cyan`, `gris`.

Les lignes vides et les lignes commencant par `#` sont ignorees.

## Lancer depuis Python

Sur un ordinateur avec Python installe :

1. Installer les dependances avec `pip install -r requirements.txt`.
2. Lancer `python interpreteur.py`.
3. La fenetre Mo2-3D s'ouvre et lit `mon_jeu.txt`.

## Utiliser la version Windows

Le workflow GitHub Actions compile automatiquement une version Windows apres chaque envoi sur la branche `main`. Il peut aussi etre lance manuellement depuis l'onglet **Actions** avec **Run workflow**.

Quand la compilation reussit :

1. Ouvrir l'execution terminee dans **Actions**.
2. Telecharger l'artefact `Mo2-3D-Windows`.
3. Extraire le fichier ZIP.
4. Garder `Mo2-3D.exe` et `mon_jeu.txt` dans le meme dossier.
5. Modifier `mon_jeu.txt` avec le Bloc-notes, enregistrer, puis lancer `Mo2-3D.exe`.

L'executable embarque l'interpreteur Python et ses dependances, dont Pygame. Il n'est donc pas necessaire d'installer Python ou Pygame sur le PC Windows qui l'utilise.

Si `mon_jeu.txt` est absent, le programme le cree automatiquement avec un exemple.

## Fichiers du projet

- `interpreteur.py` : interpreteur du langage Mo2-3D.
- `mon_jeu.txt` : exemple de programme ecrit en Mo2-3D.
- `requirements.txt` : dependance Pygame.
- `.github/workflows/build.yml` : compilation Windows automatique avec PyInstaller et publication de l'artefact.

## Limites de la V1

- Une seule instruction : `cuby`.
- Les objets sont des carres 2D dessines avec Pygame.
- La fenetre mesure 800 x 600 pixels.
- L'executable produit par le workflow est destine a Windows. Il doit etre teste sur un PC Windows.

## Feuille de route

Les futures versions pourront ajouter des instructions comme `sphery`, `joueur`, `sol`, `camera` et `lumiere`.

---

Projet personnel : **Mo2-3D**.
