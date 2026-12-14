# Mo2-3D

Mo2-3D est un langage expérimental en français/anglais simple pour créer des jeux 2D et en fausse 3D. La V1 utilise Python et Pygame dans l'interpréteur, mais le joueur écrit uniquement dans `mon_jeu.txt`.

## Démarrer avec le jeu Windows

1. Téléchargez et extrayez l'archive `Mo2-3D-Windows` depuis GitHub Actions.
2. Gardez `Mo2-3D.exe` et `mon_jeu.txt` dans le même dossier.
3. Ouvrez `mon_jeu.txt` avec le Bloc-notes.
4. Écrivez ou modifiez les instructions Mo2-3D.
5. Enregistrez le fichier, puis lancez `Mo2-3D.exe`.

Python et Pygame sont intégrés dans l'exécutable par PyInstaller. Il n'est pas nécessaire de les installer sur le PC qui exécute le jeu. Si `mon_jeu.txt` est absent, l'interpréteur le crée avec un exemple complet.

La V1 lit automatiquement `mon_jeu.txt` à côté du programme. Elle n'affiche pas de fenêtre de sélection de fichier. La fonction interne `lire_fichier(nom_du_fichier)` est conservée pour une évolution ultérieure.

## Grammaire du langage

Chaque instruction occupe une ligne et suit cette forme :

```text
fonction : procede1=valeur, procede2=valeur;
```

- Le nom de la fonction est avant les deux-points `: `.
- Les procédés sont séparés par des virgules.
- Chaque procédé utilise `nom=valeur`.
- Les variables utilisent leur syntaxe séparée `nom << valeur;`.
- Chaque instruction se termine par un point-virgule `;`.
- Les lignes vides et les commentaires qui commencent par `#` sont ignorés.
- Les valeurs booléennes s'écrivent `true` et `false`.

## Position et dimensions

### Figures planes (2D)
- `px` : position depuis la gauche de la fenêtre.
- `py` : position depuis le haut.
- `x` : largeur/longueur.
- `y` : hauteur.
- Les figures planes n'utilisent jamais `pz` ni `z`.

### Figures solides (3D)
- `px`, `py`, `pz` : position horizontale, verticale et profondeur.
- `x`, `y`, `z` : largeur/longueur, hauteur et profondeur/épaisseur.
- Plus `pz` est grand, plus la figure paraît petite et se rapproche du centre de l'écran.

La 3D de la V1 est une projection dessinée avec Pygame, qui reste une bibliothèque 2D. Ce n'est pas un moteur 3D matériel.

## Famille 1 — Figures planes

Fonctions : `square`, `rectangle`, `circle`, `oval`, `triangle`, `diamond`, `pentagon`, `hexagon`, `octagon`, `trapezoid`, `parallelogram`, `star`, `heart`, `cross`, `arrow`, `line`.

Procédés obligatoires : `px`, `py`, `x`, `y`.

Procédés facultatifs :
- `name` : identifiant unique pour viser la figure depuis les commandes de jeu.
- `color=white` : couleur intérieure.
- `border=black` : couleur du contour.
- `borderSize=2` : épaisseur du contour ; 0 le masque.
- `opacity=100` : opacité de 0 à 100.
- `rotation=0` : rotation en degrés.
- `visible=true` : afficher ou cacher.
- `layer=0` : ordre d'affichage, du plus petit au plus grand.
- `shadow=false` : ombre grise décalée.
- `round=0` : coins arrondis des rectangles et carrés.
- `fill=true` : rempli ; false laisse seulement le contour.

Exemple :
```text
rectangle : px=100, py=100, x=200, y=50, color=red, round=15, name=plateforme;
```

## Famille 2 — Figures solides

Fonctions : `cube`, `box`, `sphere`, `oval3d`, `pyramid`, `cylinder`, `cone`, `prism`, `diamond3d`, `capsule`, `torus`, `star3d`, `heart3d`, `cross3d`, `arrow3d`, `platform`.

Procédés obligatoires : `px`, `py`, `pz`, `x`, `y`, `z`.

Procédés facultatifs : `name`, `color=white`, `border=black`, `borderSize=2`, `opacity=100`, `rotation=0`, `rotationX=0`, `rotationY=0`, `rotationZ=0`, `visible=true`, `layer=0`, `shadow=false`, `light=true`, `wireframe=false`.
- `rotationX` : rotation avant/arrière.
- `rotationY` : rotation gauche/droite.
- `rotationZ` et `rotation` : rotation sur le côté.
- `light=true` : faces ombrées différemment et reflet sur sphere.
- `wireframe=true` : arêtes seules, sans faces.

Exemple :
```text
cube : px=100, py=100, pz=50, x=60, y=60, z=60, color=blue, rotationY=45, wireframe=false, name=joueur;
```

## Famille 3 — Fenêtre et jeu

```text
window : x=800, y=600, title=Mon_Jeu, color=white;
game : fps=60, fullscreen=false;
```

`window` règle la taille, le titre et la couleur de fond initiale. `game` règle le nombre d'images par seconde et le plein écran.

## Famille 4 — Fond et scène

```text
background : color=blue, opacity=100, layer=0;
grid : px=0, py=0, x=800, y=600, size=50, color=gray, borderSize=1, visible=true;
```

`background` définit le fond. `grid` dessine une grille pour aider à placer les figures ; `size` vaut 50 par défaut.

## Famille 5 — Texte et interface

- `text : px=100, py=50, content=Score, color=black, size=30, name=scoreTexte;` affiche du texte.
- `button : px=300, py=300, x=200, y=50, content=Jouer, color=green, border=black, round=15, name=boutonJouer;` dessine un bouton.
- `bar : px=50, py=50, x=200, y=20, value=80, max=100, color=red, border=black, name=barreVie;` dessine une barre de progression.

Le texte et les boutons peuvent avoir `color`, `size`, `name`, `visible`, `layer` et `opacity`. La barre utilise `value` sur `max`.

## Famille 6 — Mouvement automatique

- `move : target=joueur1, vx=2, vy=0, vz=0;` déplace une figure selon ses vitesses.
- `bounce : target=balle1, vx=3, vy=3;` fait rebondir la figure sur les bords de la fenêtre.
- `rotate : target=etoile1, speed=2;` fait tourner la figure.
- `follow : target=ennemi1, with=joueur1, speed=2;` fait suivre une autre figure.
- `patrol : target=ennemi1, px=100, py=100, x=300, y=0, speed=2;` fait patrouiller la cible.

Les cibles doivent avoir un `name`.

## Famille 7 — Joueur et contrôles

- `player : target=joueur1, speed=5, keys=arrows;` contrôle la cible avec les flèches ; `keys=wasd` utilise W/A/S/D.
- `jump : target=joueur1, power=12, key=space, gravity=true;` prépare le saut.
- `click : target=boutonJouer, action=start;` associe un clic à une action.
- `mouse : target=joueur1, follow=true;` fait suivre la souris.

Actions connues : `start`, `hide`, `show`, `restart`, `quit`, `win`, `gameover`, `destroy`, `jump`.

## Famille 8 — Physique et collisions

- `gravity : target=joueur1, power=1, direction=down;` applique une force dans une direction.
- `collision : target=joueur1, with=sol1;` détecte un contact et évite un chevauchement simple.
- `solid : target=sol1;` déclare une cible comme surface solide.
- `physics : target=balle1, bounce=80, friction=10, mass=1;` configure les paramètres physiques.

La physique de cette V1 est simplifiée et ne remplace pas un moteur physique complet.

## Famille 9 — Caméra

- `camera : px=0, py=0, pz=0, rotationX=0, rotationY=0, zoom=100;`
- `camera : follow=joueur1, zoom=100, speed=5;`
- `shake : power=5, time=20;`

Ces instructions décrivent la position/suivi de caméra, le zoom et le tremblement. Les effets de caméra avancés sont encore limités dans cette première implémentation.

## Famille 10 — Lumière

- `light : px=400, py=100, pz=50, color=yellow, power=100, name=soleil;` décrit une source lumineuse.
- `ambient : color=white, power=50;` règle l'ambiance lumineuse globale.

Les solides ont également leur procédé `light=true` pour l'ombrage de leurs faces.

## Famille 11 — Son

- `sound : file=jump, volume=50, loop=false, name=sonSaut;` déclare un effet sonore.
- `music : file=theme, volume=30, loop=true;` lance une musique de fond.

Placez les fichiers audio WAV, OGG ou MP3 à côté du programme et utilisez leur nom sans extension. Un fichier manquant est ignoré avec un message.

## Variables — la mémoire du jeu

Une variable ne dessine rien et ne déplace rien : elle garde une valeur en mémoire.

La syntaxe officielle est :

```text
score << 0;
message << "bonjour";
aLaCle << true;
gameOver << false;
```

Les trois types autorisés sont :
- **Nombre** : entier ou décimal, avec un point (ex. `2.5`).
- **Texte** : toujours entre guillemets doubles (ex. `"Game Over"`).
- **Booléen** : uniquement `true` ou `false`, sans guillemets.

La première affectation crée la variable. Une affectation suivante remplace sa valeur. Les calculs numériques sont autorisés :

```text
score << score + 10;
vie << vie - 1;
vitesse << vitesse * 2;
bonus << 10;
score << score + bonus;
```

Les calculs et les collages utilisent le même signe `+`, selon les types :

- **Nombre + nombre** : addition mathématique, résultat numérique (`2 + 3` donne `5`).
- **Texte + texte** : les textes sont collés bout à bout (`"bon" + "jour"` donne `"bonjour"`).
- **Caractère + caractère** : un caractère est un texte d'une seule lettre ; `"a" + "b"` donne `"ab"`.
- **Texte + nombre** ou **nombre + texte** : le nombre est converti en texte pour le résultat (`"Score : " + score` donne `"Score : 23"` si score vaut 23).
- **Texte + booléen** ou **booléen + texte** : le booléen devient le texte `"true"` ou `"false"`.
- Dès qu'un texte intervient dans une addition, le résultat est un texte. Les variables sources conservent leur type en mémoire.

Exemples :

```text
prenom << "Kay";
nom << "ron";
nomComplet << prenom + nom;
message << "Bonjour " + nomComplet + " !";
score << 23;
messageScore << "Score : " + score;
messageVie << "Vies restantes : " + 3;
messageCle << "Cle : " + true;
resultatTexte << "2" + "3";
resultatNombre << 2 + 3;
messageAvance << "Score : " + (score + 10);
```

`nomComplet` vaut `"Kayron"`, `messageScore` vaut `"Score : 23"`, `resultatTexte` vaut `"23"` et `resultatNombre` vaut le nombre `5`.

Les additions sont évaluées de gauche à droite : si `score` vaut 23, `"Score : " + score + 10` donne `"Score : 2310"`. Pour effectuer le calcul avant le collage, utilisez des parenthèses : `"Score : " + (score + 10)` donne `"Score : 33"`. Les parenthèses sont également utilisables dans les calculs numériques.

Les opérations `-`, `*` et `/` sont réservées aux nombres. Elles sont interdites dès qu'une opération porte sur du texte. La division par zéro est également interdite. En cas d'erreur, l'affectation est ignorée et l'ancienne valeur de la variable est conservée.

Le collage s'effectue à droite de `<<`, dans une variable. Il n'est pas ajouté directement dans les procédés d'une fonction. Pour afficher le résultat, utilisez ensuite `# Mo2-3D

Mo2-3D est un langage expérimental en français/anglais simple pour créer des jeux 2D et en fausse 3D. La V1 utilise Python et Pygame dans l'interpréteur, mais le joueur écrit uniquement dans `mon_jeu.txt`.

## Démarrer avec le jeu Windows

1. Téléchargez et extrayez l'archive `Mo2-3D-Windows` depuis GitHub Actions.
2. Gardez `Mo2-3D.exe` et `mon_jeu.txt` dans le même dossier.
3. Ouvrez `mon_jeu.txt` avec le Bloc-notes.
4. Écrivez ou modifiez les instructions Mo2-3D.
5. Enregistrez le fichier, puis lancez `Mo2-3D.exe`.

Python et Pygame sont intégrés dans l'exécutable par PyInstaller. Il n'est pas nécessaire de les installer sur le PC qui exécute le jeu. Si `mon_jeu.txt` est absent, l'interpréteur le crée avec un exemple complet.

La V1 lit automatiquement `mon_jeu.txt` à côté du programme. Elle n'affiche pas de fenêtre de sélection de fichier. La fonction interne `lire_fichier(nom_du_fichier)` est conservée pour une évolution ultérieure.

## Grammaire du langage

Chaque instruction occupe une ligne et suit cette forme :

```text
fonction : procede1=valeur, procede2=valeur;
```

- Le nom de la fonction est avant les deux-points `: `.
- Les procédés sont séparés par des virgules.
- Chaque procédé utilise `nom=valeur`.
- Les variables utilisent leur syntaxe séparée `nom << valeur;`.
- Chaque instruction se termine par un point-virgule `;`.
- Les lignes vides et les commentaires qui commencent par `#` sont ignorés.
- Les valeurs booléennes s'écrivent `true` et `false`.

## Position et dimensions

### Figures planes (2D)
- `px` : position depuis la gauche de la fenêtre.
- `py` : position depuis le haut.
- `x` : largeur/longueur.
- `y` : hauteur.
- Les figures planes n'utilisent jamais `pz` ni `z`.

### Figures solides (3D)
- `px`, `py`, `pz` : position horizontale, verticale et profondeur.
- `x`, `y`, `z` : largeur/longueur, hauteur et profondeur/épaisseur.
- Plus `pz` est grand, plus la figure paraît petite et se rapproche du centre de l'écran.

La 3D de la V1 est une projection dessinée avec Pygame, qui reste une bibliothèque 2D. Ce n'est pas un moteur 3D matériel.

## Famille 1 — Figures planes

Fonctions : `square`, `rectangle`, `circle`, `oval`, `triangle`, `diamond`, `pentagon`, `hexagon`, `octagon`, `trapezoid`, `parallelogram`, `star`, `heart`, `cross`, `arrow`, `line`.

Procédés obligatoires : `px`, `py`, `x`, `y`.

Procédés facultatifs :
- `name` : identifiant unique pour viser la figure depuis les commandes de jeu.
- `color=white` : couleur intérieure.
- `border=black` : couleur du contour.
- `borderSize=2` : épaisseur du contour ; 0 le masque.
- `opacity=100` : opacité de 0 à 100.
- `rotation=0` : rotation en degrés.
- `visible=true` : afficher ou cacher.
- `layer=0` : ordre d'affichage, du plus petit au plus grand.
- `shadow=false` : ombre grise décalée.
- `round=0` : coins arrondis des rectangles et carrés.
- `fill=true` : rempli ; false laisse seulement le contour.

Exemple :
```text
rectangle : px=100, py=100, x=200, y=50, color=red, round=15, name=plateforme;
```

## Famille 2 — Figures solides

Fonctions : `cube`, `box`, `sphere`, `oval3d`, `pyramid`, `cylinder`, `cone`, `prism`, `diamond3d`, `capsule`, `torus`, `star3d`, `heart3d`, `cross3d`, `arrow3d`, `platform`.

Procédés obligatoires : `px`, `py`, `pz`, `x`, `y`, `z`.

Procédés facultatifs : `name`, `color=white`, `border=black`, `borderSize=2`, `opacity=100`, `rotation=0`, `rotationX=0`, `rotationY=0`, `rotationZ=0`, `visible=true`, `layer=0`, `shadow=false`, `light=true`, `wireframe=false`.
- `rotationX` : rotation avant/arrière.
- `rotationY` : rotation gauche/droite.
- `rotationZ` et `rotation` : rotation sur le côté.
- `light=true` : faces ombrées différemment et reflet sur sphere.
- `wireframe=true` : arêtes seules, sans faces.

Exemple :
```text
cube : px=100, py=100, pz=50, x=60, y=60, z=60, color=blue, rotationY=45, wireframe=false, name=joueur;
```

## Famille 3 — Fenêtre et jeu

```text
window : x=800, y=600, title=Mon_Jeu, color=white;
game : fps=60, fullscreen=false;
```

`window` règle la taille, le titre et la couleur de fond initiale. `game` règle le nombre d'images par seconde et le plein écran.

## Famille 4 — Fond et scène

```text
background : color=blue, opacity=100, layer=0;
grid : px=0, py=0, x=800, y=600, size=50, color=gray, borderSize=1, visible=true;
```

`background` définit le fond. `grid` dessine une grille pour aider à placer les figures ; `size` vaut 50 par défaut.

## Famille 5 — Texte et interface

- `text : px=100, py=50, content=Score, color=black, size=30, name=scoreTexte;` affiche du texte.
- `button : px=300, py=300, x=200, y=50, content=Jouer, color=green, border=black, round=15, name=boutonJouer;` dessine un bouton.
- `bar : px=50, py=50, x=200, y=20, value=80, max=100, color=red, border=black, name=barreVie;` dessine une barre de progression.

Le texte et les boutons peuvent avoir `color`, `size`, `name`, `visible`, `layer` et `opacity`. La barre utilise `value` sur `max`.

## Famille 6 — Mouvement automatique

- `move : target=joueur1, vx=2, vy=0, vz=0;` déplace une figure selon ses vitesses.
- `bounce : target=balle1, vx=3, vy=3;` fait rebondir la figure sur les bords de la fenêtre.
- `rotate : target=etoile1, speed=2;` fait tourner la figure.
- `follow : target=ennemi1, with=joueur1, speed=2;` fait suivre une autre figure.
- `patrol : target=ennemi1, px=100, py=100, x=300, y=0, speed=2;` fait patrouiller la cible.

Les cibles doivent avoir un `name`.

## Famille 7 — Joueur et contrôles

- `player : target=joueur1, speed=5, keys=arrows;` contrôle la cible avec les flèches ; `keys=wasd` utilise W/A/S/D.
- `jump : target=joueur1, power=12, key=space, gravity=true;` prépare le saut.
- `click : target=boutonJouer, action=start;` associe un clic à une action.
- `mouse : target=joueur1, follow=true;` fait suivre la souris.

Actions connues : `start`, `hide`, `show`, `restart`, `quit`, `win`, `gameover`, `destroy`, `jump`.

## Famille 8 — Physique et collisions

- `gravity : target=joueur1, power=1, direction=down;` applique une force dans une direction.
- `collision : target=joueur1, with=sol1;` détecte un contact et évite un chevauchement simple.
- `solid : target=sol1;` déclare une cible comme surface solide.
- `physics : target=balle1, bounce=80, friction=10, mass=1;` configure les paramètres physiques.

La physique de cette V1 est simplifiée et ne remplace pas un moteur physique complet.

## Famille 9 — Caméra

- `camera : px=0, py=0, pz=0, rotationX=0, rotationY=0, zoom=100;`
- `camera : follow=joueur1, zoom=100, speed=5;`
- `shake : power=5, time=20;`

Ces instructions décrivent la position/suivi de caméra, le zoom et le tremblement. Les effets de caméra avancés sont encore limités dans cette première implémentation.

## Famille 10 — Lumière

- `light : px=400, py=100, pz=50, color=yellow, power=100, name=soleil;` décrit une source lumineuse.
- `ambient : color=white, power=50;` règle l'ambiance lumineuse globale.

Les solides ont également leur procédé `light=true` pour l'ombrage de leurs faces.

## Famille 11 — Son

- `sound : file=jump, volume=50, loop=false, name=sonSaut;` déclare un effet sonore.
- `music : file=theme, volume=30, loop=true;` lance une musique de fond.

Placez les fichiers audio WAV, OGG ou MP3 à côté du programme et utilisez leur nom sans extension. Un fichier manquant est ignoré avec un message.

## Variables — la mémoire du jeu

Une variable ne dessine rien et ne déplace rien : elle garde une valeur en mémoire.

La syntaxe officielle est :

```text
score << 0;
message << "bonjour";
aLaCle << true;
gameOver << false;
```

Les trois types autorisés sont :
- **Nombre** : entier ou décimal, avec un point (ex. `2.5`).
- **Texte** : toujours entre guillemets doubles (ex. `"Game Over"`).
- **Booléen** : uniquement `true` ou `false`, sans guillemets.

La première affectation crée la variable. Une affectation suivante remplace sa valeur. Les calculs numériques sont autorisés :

```text
score << score + 10;
vie << vie - 1;
vitesse << vitesse * 2;
bonus << 10;
score << score + bonus;
```

 :

```text
score << 23;
nomJoueur << "Kayron";
message << "Score de " + nomJoueur + " : " + score;
text : px=50, py=30, content=$message, color=white, size=30;
```

Pour lire une variable dans un procédé, placez `# Mo2-3D

Mo2-3D est un langage expérimental en français/anglais simple pour créer des jeux 2D et en fausse 3D. La V1 utilise Python et Pygame dans l'interpréteur, mais le joueur écrit uniquement dans `mon_jeu.txt`.

## Démarrer avec le jeu Windows

1. Téléchargez et extrayez l'archive `Mo2-3D-Windows` depuis GitHub Actions.
2. Gardez `Mo2-3D.exe` et `mon_jeu.txt` dans le même dossier.
3. Ouvrez `mon_jeu.txt` avec le Bloc-notes.
4. Écrivez ou modifiez les instructions Mo2-3D.
5. Enregistrez le fichier, puis lancez `Mo2-3D.exe`.

Python et Pygame sont intégrés dans l'exécutable par PyInstaller. Il n'est pas nécessaire de les installer sur le PC qui exécute le jeu. Si `mon_jeu.txt` est absent, l'interpréteur le crée avec un exemple complet.

La V1 lit automatiquement `mon_jeu.txt` à côté du programme. Elle n'affiche pas de fenêtre de sélection de fichier. La fonction interne `lire_fichier(nom_du_fichier)` est conservée pour une évolution ultérieure.

## Grammaire du langage

Chaque instruction occupe une ligne et suit cette forme :

```text
fonction : procede1=valeur, procede2=valeur;
```

- Le nom de la fonction est avant les deux-points `: `.
- Les procédés sont séparés par des virgules.
- Chaque procédé utilise `nom=valeur`.
- Les variables utilisent leur syntaxe séparée `nom << valeur;`.
- Chaque instruction se termine par un point-virgule `;`.
- Les lignes vides et les commentaires qui commencent par `#` sont ignorés.
- Les valeurs booléennes s'écrivent `true` et `false`.

## Position et dimensions

### Figures planes (2D)
- `px` : position depuis la gauche de la fenêtre.
- `py` : position depuis le haut.
- `x` : largeur/longueur.
- `y` : hauteur.
- Les figures planes n'utilisent jamais `pz` ni `z`.

### Figures solides (3D)
- `px`, `py`, `pz` : position horizontale, verticale et profondeur.
- `x`, `y`, `z` : largeur/longueur, hauteur et profondeur/épaisseur.
- Plus `pz` est grand, plus la figure paraît petite et se rapproche du centre de l'écran.

La 3D de la V1 est une projection dessinée avec Pygame, qui reste une bibliothèque 2D. Ce n'est pas un moteur 3D matériel.

## Famille 1 — Figures planes

Fonctions : `square`, `rectangle`, `circle`, `oval`, `triangle`, `diamond`, `pentagon`, `hexagon`, `octagon`, `trapezoid`, `parallelogram`, `star`, `heart`, `cross`, `arrow`, `line`.

Procédés obligatoires : `px`, `py`, `x`, `y`.

Procédés facultatifs :
- `name` : identifiant unique pour viser la figure depuis les commandes de jeu.
- `color=white` : couleur intérieure.
- `border=black` : couleur du contour.
- `borderSize=2` : épaisseur du contour ; 0 le masque.
- `opacity=100` : opacité de 0 à 100.
- `rotation=0` : rotation en degrés.
- `visible=true` : afficher ou cacher.
- `layer=0` : ordre d'affichage, du plus petit au plus grand.
- `shadow=false` : ombre grise décalée.
- `round=0` : coins arrondis des rectangles et carrés.
- `fill=true` : rempli ; false laisse seulement le contour.

Exemple :
```text
rectangle : px=100, py=100, x=200, y=50, color=red, round=15, name=plateforme;
```

## Famille 2 — Figures solides

Fonctions : `cube`, `box`, `sphere`, `oval3d`, `pyramid`, `cylinder`, `cone`, `prism`, `diamond3d`, `capsule`, `torus`, `star3d`, `heart3d`, `cross3d`, `arrow3d`, `platform`.

Procédés obligatoires : `px`, `py`, `pz`, `x`, `y`, `z`.

Procédés facultatifs : `name`, `color=white`, `border=black`, `borderSize=2`, `opacity=100`, `rotation=0`, `rotationX=0`, `rotationY=0`, `rotationZ=0`, `visible=true`, `layer=0`, `shadow=false`, `light=true`, `wireframe=false`.
- `rotationX` : rotation avant/arrière.
- `rotationY` : rotation gauche/droite.
- `rotationZ` et `rotation` : rotation sur le côté.
- `light=true` : faces ombrées différemment et reflet sur sphere.
- `wireframe=true` : arêtes seules, sans faces.

Exemple :
```text
cube : px=100, py=100, pz=50, x=60, y=60, z=60, color=blue, rotationY=45, wireframe=false, name=joueur;
```

## Famille 3 — Fenêtre et jeu

```text
window : x=800, y=600, title=Mon_Jeu, color=white;
game : fps=60, fullscreen=false;
```

`window` règle la taille, le titre et la couleur de fond initiale. `game` règle le nombre d'images par seconde et le plein écran.

## Famille 4 — Fond et scène

```text
background : color=blue, opacity=100, layer=0;
grid : px=0, py=0, x=800, y=600, size=50, color=gray, borderSize=1, visible=true;
```

`background` définit le fond. `grid` dessine une grille pour aider à placer les figures ; `size` vaut 50 par défaut.

## Famille 5 — Texte et interface

- `text : px=100, py=50, content=Score, color=black, size=30, name=scoreTexte;` affiche du texte.
- `button : px=300, py=300, x=200, y=50, content=Jouer, color=green, border=black, round=15, name=boutonJouer;` dessine un bouton.
- `bar : px=50, py=50, x=200, y=20, value=80, max=100, color=red, border=black, name=barreVie;` dessine une barre de progression.

Le texte et les boutons peuvent avoir `color`, `size`, `name`, `visible`, `layer` et `opacity`. La barre utilise `value` sur `max`.

## Famille 6 — Mouvement automatique

- `move : target=joueur1, vx=2, vy=0, vz=0;` déplace une figure selon ses vitesses.
- `bounce : target=balle1, vx=3, vy=3;` fait rebondir la figure sur les bords de la fenêtre.
- `rotate : target=etoile1, speed=2;` fait tourner la figure.
- `follow : target=ennemi1, with=joueur1, speed=2;` fait suivre une autre figure.
- `patrol : target=ennemi1, px=100, py=100, x=300, y=0, speed=2;` fait patrouiller la cible.

Les cibles doivent avoir un `name`.

## Famille 7 — Joueur et contrôles

- `player : target=joueur1, speed=5, keys=arrows;` contrôle la cible avec les flèches ; `keys=wasd` utilise W/A/S/D.
- `jump : target=joueur1, power=12, key=space, gravity=true;` prépare le saut.
- `click : target=boutonJouer, action=start;` associe un clic à une action.
- `mouse : target=joueur1, follow=true;` fait suivre la souris.

Actions connues : `start`, `hide`, `show`, `restart`, `quit`, `win`, `gameover`, `destroy`, `jump`.

## Famille 8 — Physique et collisions

- `gravity : target=joueur1, power=1, direction=down;` applique une force dans une direction.
- `collision : target=joueur1, with=sol1;` détecte un contact et évite un chevauchement simple.
- `solid : target=sol1;` déclare une cible comme surface solide.
- `physics : target=balle1, bounce=80, friction=10, mass=1;` configure les paramètres physiques.

La physique de cette V1 est simplifiée et ne remplace pas un moteur physique complet.

## Famille 9 — Caméra

- `camera : px=0, py=0, pz=0, rotationX=0, rotationY=0, zoom=100;`
- `camera : follow=joueur1, zoom=100, speed=5;`
- `shake : power=5, time=20;`

Ces instructions décrivent la position/suivi de caméra, le zoom et le tremblement. Les effets de caméra avancés sont encore limités dans cette première implémentation.

## Famille 10 — Lumière

- `light : px=400, py=100, pz=50, color=yellow, power=100, name=soleil;` décrit une source lumineuse.
- `ambient : color=white, power=50;` règle l'ambiance lumineuse globale.

Les solides ont également leur procédé `light=true` pour l'ombrage de leurs faces.

## Famille 11 — Son

- `sound : file=jump, volume=50, loop=false, name=sonSaut;` déclare un effet sonore.
- `music : file=theme, volume=30, loop=true;` lance une musique de fond.

Placez les fichiers audio WAV, OGG ou MP3 à côté du programme et utilisez leur nom sans extension. Un fichier manquant est ignoré avec un message.

## Variables — la mémoire du jeu

Une variable ne dessine rien et ne déplace rien : elle garde une valeur en mémoire.

La syntaxe officielle est :

```text
score << 0;
message << "bonjour";
aLaCle << true;
gameOver << false;
```

Les trois types autorisés sont :
- **Nombre** : entier ou décimal, avec un point (ex. `2.5`).
- **Texte** : toujours entre guillemets doubles (ex. `"Game Over"`).
- **Booléen** : uniquement `true` ou `false`, sans guillemets.

La première affectation crée la variable. Une affectation suivante remplace sa valeur. Les calculs numériques sont autorisés :

```text
score << score + 10;
vie << vie - 1;
vitesse << vitesse * 2;
bonus << 10;
score << score + bonus;
```

 devant son nom :

```text
vitesse << 5;
couleurJoueur << "red";
message << "bonjour";
player : target=joueur1, speed=$vitesse, keys=arrows;
square : px=100, py=100, x=50, y=50, color=$couleurJoueur;
text : px=50, py=30, content=$message, color=white, size=30;
square : px=100+$score, py=100, x=50, y=50, color=red;
```

Les références `$variable` sont relues pendant la partie afin que les procédés et les textes suivent les changements de mémoire. Les nombres peuvent alimenter les procédés numériques ; un texte peut notamment être utilisé dans `color` ou `content`.

`score`, `life` et `timer` sont des variables normales. Si elles ne sont pas déclarées, elles sont créées par défaut à 0, 3 et 60. `timer` diminue automatiquement d'une unité par seconde. Les événements `ifTouch` peuvent modifier le score et les vies avec `score=...` et `life=...`.

L'ancienne syntaxe `variable : name=..., value=...;` n'est plus utilisée.

## Famille 13 — Événements et conditions

- `ifTouch : target=joueur1, with=etoile1, action=hide, score=10, sound=sonSaut;` déclenche une action lors d'un contact.
- `ifClick : target=boutonJouer, action=start;` réagit à un clic.
- `ifKey : key=space, target=joueur1, action=jump;` réagit à une touche.
- `ifScore : value=100, action=win;` teste le score.
- `ifTimer : value=0, action=gameover;` teste le temps.
- `spawn : target=etoile1, px=random, py=random, time=60;` fait apparaître une cible.
- `destroy : target=ennemi1, time=120;` masque une cible après un délai.

## Famille 14 — Animations

- `blink : target=etoile1, speed=10;` fait clignoter.
- `pulse : target=heart1, size=20, speed=5;` fait grossir et rétrécir.
- `fade : target=texte1, opacity=0, time=60;` anime la transparence.
- `animate : target=joueur1, x=100, y=0, time=60, loop=true;` anime le déplacement.

## Valeurs par défaut et erreurs

Les procédés facultatifs ne sont pas nécessaires pour afficher une figure. Les figures planes et solides reçoivent leurs valeurs par défaut (blanc, contour noir, épaisseur 2, opacité 100, visibilité vraie, layer 0, etc.). Les procédés propres à l'autre famille sont ignorés pour les figures. Une ligne invalide affiche une erreur dans la console et les autres lignes continuent à être lues.

## Fichiers du dépôt

- `interpreteur.py` : analyseur et moteur Mo2-3D.
- `mon_jeu.txt` : exemple complet.
- `requirements.txt` : dépendance Pygame.
- `.github/workflows/build.yml` : compilation Windows via PyInstaller.

## Compilation Windows

Le workflow GitHub Actions s'exécute automatiquement lors d'un push sur `main`, ou manuellement depuis l'onglet Actions. Il installe Python, Pygame et PyInstaller, construit `Mo2-3D.exe`, puis publie l'exécutable et `mon_jeu.txt` dans l'artefact `Mo2-3D-Windows`.

**Important :** les fonctionnalités de cette version sont expérimentales. Les fonctions de dessin 2D/3D sont présentes ; certaines mécaniques avancées de caméra, lumière, collisions, physique et événements sont simplifiées et doivent être testées avant de considérer le langage comme final.
