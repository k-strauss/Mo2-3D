# Mo2-3D

**Version V1.0.4**

Mo2-3D est un langage expérimental en français/anglais simple pour créer des jeux 2D et en fausse 3D. La V1 utilise Python et Pygame dans l'interpréteur, mais le joueur écrit uniquement dans `mon_jeu.txt`.

La V1.0.4 conserve les fonctions des versions précédentes et ajoute l'import de personnages 2D/3D avec des procédés de configuration. Les particules et l'import classique de ressources restent disponibles.

## Démarrer avec le jeu Windows

1. Téléchargez et extrayez l'archive `Mo2-3D-Windows` depuis GitHub Actions.
2. Gardez `Mo2-3D.exe` et `mon_jeu.txt` dans le même dossier.
3. Ouvrez `mon_jeu.txt` avec le Bloc-notes.
4. Écrivez ou modifiez les instructions Mo2-3D.
5. Enregistrez le fichier, puis lancez `Mo2-3D.exe`.

Python et Pygame sont intégrés dans l'exécutable par PyInstaller. Il n'est pas nécessaire de les installer sur le PC qui exécute le jeu. Si `mon_jeu.txt` est absent, le programme affiche une erreur ligne 1 et s'arrête. Ajoute le fichier à côté de l'exécutable.

La V1.0.2 lit automatiquement `mon_jeu.txt` à côté du programme. Elle n'affiche pas de fenêtre de sélection de fichier. La fonction interne `lire_fichier(nom_du_fichier)` est conservée pour une évolution ultérieure.

## Lancer depuis Python

Sur un ordinateur avec Python 3.12 installé :

1. Ouvre un terminal dans le dossier contenant `interpreteur.py`, `mon_jeu.txt` et `requirements.txt`.
2. Installe Pygame avec `python -m pip install -r requirements.txt` (ou `python3 -m pip install -r requirements.txt`).
3. Lance `python interpreteur.py`.

L'interpréteur lit automatiquement le fichier `mon_jeu.txt` placé dans le même dossier. Si ce fichier manque, il affiche une erreur et s'arrête.

## Phase 27 — Compilation multiplateforme

Le workflow `Multiplateforme Mo2-3D` prépare et vérifie les versions Windows, Linux et macOS :

- Matrice de construction sur Windows, Ubuntu et macOS.
- Installation des dépendances Python et vérification de toute la suite de tests.
- Configuration, compilation et tests C++ natifs avec CMake/CTest sur les trois systèmes.
- Construction des paquets de l'éditeur et de l'interpréteur avec PyInstaller sur chaque système.
- Publication d'un artefact distinct par système d'exploitation.
- Construction du host C# et de l'exemple .NET 8 sur Ubuntu.

Les exécutables doivent être construits sur leur système cible ; les bibliothèques et dépendances système peuvent varier.

## Phase 95 — Packages natifs CMake

- Installation du cœur natif C++20 et de ses en-têtes dans une arborescence standard (`lib/` et `include/`).
- Génération de paquets CPack : ZIP sous Windows et TGZ sous Linux/macOS.
- Workflow dédié qui construit et publie un artefact natif par système, sans remplacer les exécutables Python de la phase 27.
- Ces archives contiennent la bibliothèque native et les en-têtes ; elles ne sont pas encore des installateurs graphiques ni des jeux autonomes.
- Détails : [documentation de la phase 95](docs/PHASE_95_PACKAGING.md).

## Phase 32 — Première tranche du runtime natif C++

- Ajout de `mo2::EngineRuntime`, une session C++ native qui possède une scène et un monde physique.
- Cycle de vie `start/stop`, mise à jour des frames, validation des deltas et plafonnement des longues frames.
- Rapport de frame avec contacts physiques, delta appliqué et compteur.
- Le runtime Python existant est conservé pendant la migration progressive.
- Détails : [documentation de la phase 32](docs/PHASE_32_NATIVE_RUNTIME_FOUNDATION.md).

## Phase 29 — Optimisation, sécurité et stabilité

- Garde-fous de chemins de ressources et limites de taille des fichiers.
- Validation des archives ZIP contre les chemins malveillants, les liens symboliques, les doublons et les ratios de compression anormaux.
- Limitation du delta de temps et du nombre d'objets avant la mise à jour des systèmes.
- Mesures CPU bornées avec moyenne, maximum, percentile 95 et dépassements du budget de frame.
- Les extensions Python et bibliothèques natives restent du code de confiance exécuté dans le processus hôte ; ces contrôles ne constituent pas une sandbox.
- Jeton d'authentification réseau facultatif (16 caractères minimum) ; TCP reste non chiffré, utiliser TLS/VPN sur un réseau non fiable.

## Phase 30 — Finalisation Mo2-3D Engine 2.0

- Version du moteur centralisée : `2.0.0-dev` ; langage principal conservé en `1.0.4`.
- Cycle de vie de session : démarrage, état, fermeture ordonnée et gestionnaire de contexte.
- Rapport d'état des systèmes et contrôle statique de préparation de distribution.
- La compilation finale et la qualification de la version stable restent à faire après validation des workflows.

Consulte `docs/PHASE_30_FINALISATION_ENGINE_2.md` pour les limites et le périmètre exacts. La version n'est pas déclarée stable avant la compilation et les tests finaux.

## Grammaire du langage

Chaque instruction occupe une ligne et suit cette forme :

```text
fonction : procede1=valeur, procede2=valeur;
```

- Le nom de la fonction est avant les deux-points `: `.
- Les procédés sont séparés par des virgules.
- Chaque procédé utilise `nom=valeur`.
- Les variables utilisent leur syntaxe séparée `nom << valeur;` pour écrire, et `$nom` pour toute lecture.
- Chaque instruction se termine par un point-virgule `;`.
- Les lignes vides et les espaces inutiles sont ignorés.
- `// commentaire` ignore le reste de la ligne, même après un `;`.
- `/// ... ///` ignore un bloc de plusieurs lignes. Les accolades à l'intérieur sont ignorées.
- Les marqueurs `//` et `///` dans un texte entre guillemets doubles restent du texte.
- Les lignes commençant par `#` restent acceptées comme commentaires historiques.
- Les valeurs booléennes s'écrivent `true` et `false`.

## Commentaires et console

```text
score << 0; // score de départ
///
Tout ce bloc est ignoré.
Même les accolades { }.
///
message << "https://exemple.com"; // l'URL reste du texte
show($score)
show($message);
```

- `show($score)` et `show($score);` affichent `score = 0` dans la console.
- `show` accepte un seul nom de variable, précédé obligatoirement de `$`, sans guillemets.
- `show("score")` et `show(score)` sont des erreurs : le `$` est obligatoire.
- Pour afficher du texte dans le jeu, utilise la fonction `text` avec `content=$message`.

## Structures de contrôle

Les blocs utilisent des accolades. Les instructions à l'intérieur gardent leur point-virgule.

```text
if : $score>=100 {
    message << "Bravo";
} else if : $life==0 || $timer==0 {
    message << "Game Over";
} else {
    message << "Continue";
}

while : $score<10 {
    score << $score + 1;
    if : $score==5 {
        break;
    }
}

repeat : times=3 {
    score << $score + 1;
}

for : name=etoile$i, from=0, to=5, step=1 {
    star : px=100, py=100, x=30, y=30, name=etoile$i;
}

every : seconds=1 {
    timer << $timer - 1;
}
```

- `if`, `else if` et `else` choisissent un bloc selon une condition.
- Les conditions acceptent les comparaisons `==`, `!=`, `>`, `>=`, `<`, `<=`, ainsi que `&&` et `||`. Toute variable lue dans une condition prend `$` : `$score>=100`.
- `touch(nom1,nom2)` teste le contact entre deux objets nommés.
- `while` répète tant que la condition est vraie.
- `repeat : times=3` répète un nombre fixe de fois.
- `for : name=etoile$i, from=0, to=5, step=1` utilise une borne finale exclusive : les valeurs sont 0 à 4. Le suffixe `$i` dans un nom est remplacé par la valeur de l'itération.
- `every : seconds=1` exécute son bloc à l'intervalle indiqué pendant le jeu.
- `break` quitte la boucle en cours ; `continue` passe à l'itération suivante. Ils doivent être placés dans une boucle.
- `while`, `for` et `repeat` sont limités à 10 000 tours par exécution de boucle.

## Fonctions d'appel personnalisées

Il n'existe aucun nom prédéfini ni aucune liste de fonctions d'appel imposées par Mo2-3D. Le programmeur invente le nom de chaque fonction selon ses besoins : `soigner`, `attaque`, `bonus`, `maFonction` ou tout autre identifiant valide. Ces noms sont des exemples, pas des mots réservés du langage. Le seul nom déjà connu est celui que le programmeur a lui-même créé avec `!nom : { ... }`. Pour éviter les ambiguïtés, un nom de fonction ne doit toutefois pas être identique à une commande du moteur ni à une variable.

### Définir et appeler

Une définition commence par `!`, puis le nom choisi, `:` et un bloc entre accolades :

```text
pointsSoin << 10;

!soigner : {
    life << $life + $pointsSoin;
    show($life)
}

soigner;
```

- `!soigner : { ... }` crée la fonction.
- `soigner;` l'appelle.
- La définition doit être placée avant le premier appel.
- Le nom doit être unique et ne peut pas être celui d'une commande/fonction du moteur ou d'une variable.
- Il n'y a pas de procédé ni d'argument après le nom, ni dans la définition ni dans l'appel.
- Pour modifier le comportement, le programmeur change les variables globales avant l'appel.
- Les variables ne sont pas réservées aux fonctions : le programmeur peut les créer, les lire et les modifier dans le programme normal, avant ou après une fonction, et aussi à l'intérieur d'une fonction.
- Toutes les fonctions d'appel et le programme normal utilisent la même mémoire globale. Une modification faite dans une fonction reste disponible à l'extérieur après l'appel, et une valeur définie à l'extérieur peut être lue ou modifiée dans une fonction.
- Une fonction peut appeler une autre fonction déjà définie, et peut être appelée depuis les blocs de contrôle.
- La récursion est limitée à 10 000 appels imbriqués.

Exemple : la même fonction est appelée avec deux valeurs différentes :

```text
pointsSoin << 10;
soigner;
pointsSoin << 50;
soigner;
```

### Valeur de retour

`return expression;` renvoie un résultat et arrête immédiatement la fonction en cours. Les nombres, textes, booléens et listes peuvent être retournés.

```text
nombre << 50;

!doubler : {
    return $nombre * 2;
}

scoreDouble << doubler;
show($scoreDouble)
```

Une fonction appelée seule peut ne rien retourner. Pour affecter son résultat à une variable, elle doit exécuter un `return`.

### Ce qui peut être écrit dans une fonction

Le corps d'une fonction utilise les instructions déjà disponibles dans le langage : variables, calculs, concaténation de texte, listes, `if/else if/else`, `while`, `for`, `repeat`, `every`, `break`, `continue`, commandes du moteur, `show`, commentaires et appels d'autres fonctions personnalisées.

Les fonctions n'ont pas de paramètres écrits après leur nom : les variables globales servent à transmettre les valeurs.

### Listes et hasard

Une liste peut être créée avec des crochets et lue avec un indice commençant à zéro :

```text
pointsEtoiles << [10, 20, 50];
points << $pointsEtoiles[0];
add : target=pointsEtoiles, value=100;
remove : target=pointsEtoiles, value=20;
tirage << random(1, 6);
```

- `add` ajoute une valeur à la fin de la liste.
- `remove` retire la première occurrence de la valeur.
- `random(minimum, maximum)` renvoie un entier aléatoire compris entre les deux bornes.

### Erreurs des fonctions d'appel

Les erreurs arrêtent le programme et indiquent la ligne concernée :

- Fonction inconnue ou appelée avant sa définition : crée-la avec `!nom : { ... }` avant l'appel.
- Nom de fonction déjà défini : le message indique la ligne de la première définition.
- `!nom;` est interdit pour appeler : écris `nom;`.
- Une définition sans `!` est refusée : écris `!nom : { ... }`.
- Des procédés après le nom sont interdits : règle une variable, puis écris `nom;`.
- Une accolade fermante manquante, un `return` hors d'une fonction ou une récursion dépassant 10 000 appels provoque une erreur.

Messages de référence :

```text
Erreur ligne X : la fonction d'appel soigner n'existe pas. Crée-la avec !soigner : { ... } avant de l'appeler.
Erreur ligne X : la fonction d'appel soigner existe déjà, créée ligne Y.
Erreur ligne X : le ! sert à créer une fonction d'appel. Pour appeler, écris soigner; sans !.
Erreur ligne X : pas de procédés après le nom d'une fonction d'appel. Écris pointsSoin << 50; puis soigner;.
Erreur ligne X : return utilisé en dehors d'une fonction d'appel.
Programme arrêté. Corrige l'erreur ligne X dans mon_jeu.txt, puis relance le programme.
```

Exemples incorrects :

```text
!soigner;
soigner : points=50;
!soigner : points=50;
```

## Tests des deux familles et des fonctions d'appel

### Familles de figures

Les procédés obligatoires peuvent être écrits dans n'importe quel ordre. Une figure plane peut donc être créée avec seulement `px`, `py`, `x`, `y`, ou avec tous les procédés facultatifs de sa famille. Même règle pour une figure solide avec `px`, `py`, `pz`, `x`, `y`, `z`.

Un procédé qui n'appartient pas à la famille choisie arrête immédiatement le programme. Exemple :

```text
cube : px=0, py=0, pz=0, x=50, y=50, z=50, round=10;
```

Résultat attendu : `Erreur ligne X : le procédé round n'est pas possible dans cette famille.`

### Fonctions d'appel

```text
pointsSoin << 10;
!soigner : {
    life << $life + $pointsSoin;
}
soigner;
pointsSoin << 50;
soigner;

nombre << 50;
!doubler : {
    return $nombre * 2;
}
score << doubler;
show($score)
```

Autres erreurs à vérifier :

- Appel inconnu : `soigner;` sans définition préalable.
- Doublon : définir deux fois `!soigner : { ... }`.
- Appel avec procédés : `soigner : points=50;` au lieu de changer la variable puis d'écrire `soigner;`.
- Mauvaise création : `!soigner;` au lieu de `!soigner : { ... }`.
- `return resultat;` placé hors d'une fonction d'appel.

## Noms des objets

Chaque procédé `name=` doit être unique. Un doublon arrête le programme et indique la ligne de la première création. Les noms créés par `for` sont vérifiés après remplacement du suffixe, par exemple `etoile0`, `etoile1`, etc.

`destroy : target=etoile1;` détruit l'objet et libère son nom. Une action `hide` masque l'objet sans libérer son nom. Toute référence à un nom qui n'existe pas est une erreur bloquante.

## Erreurs et arrêt immédiat

La V1.0.2 s'arrête dès la première erreur : le reste du fichier n'est pas exécuté et le jeu ne démarre pas si l'erreur est détectée pendant l'analyse.

Format affiché dans la console :

```text
Erreur ligne X : explication.
Programme arrêté. Corrige l'erreur ligne X dans mon_jeu.txt, puis relance le programme.
```

Le numéro de ligne correspond à la vraie ligne de `mon_jeu.txt`, y compris les lignes vides et les commentaires. Cela concerne notamment les variables inexistantes, les divisions par zéro, les opérations interdites sur le texte, les noms en double ou inconnus, les fonctions/procédés inconnus, les points-virgules manquants, les accolades incorrectes, les commentaires `///` non fermés et les boucles qui dépassent 10 000 tours.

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

## Les deux familles de fonctions à figure

Une famille est définie par les procédés que ses fonctions acceptent et par leurs règles communes, pas par le thème ou le rôle des fonctions. Toutes les fonctions d'une même famille acceptent le même ensemble de procédés, avec les mêmes règles. Il existe exactement deux familles de fonctions à figure : les figures planes et les figures solides. Les autres instructions (fenêtre, interface, mouvement, physique, événements, animations, etc.) sont des **commandes du langage** ; elles ne constituent pas des familles de fonctions à figure.

Les procédés obligatoires peuvent être écrits dans n'importe quel ordre. Les procédés facultatifs peuvent aussi être placés dans n'importe quel ordre parmi les procédés obligatoires.

## Famille 1 — Figures planes

Fonctions : `square`, `rectangle`, `circle`, `oval`, `triangle`, `diamond`, `pentagon`, `hexagon`, `octagon`, `trapezoid`, `parallelogram`, `star`, `heart`, `cross`, `arrow`, `line`.

Procédés obligatoires : `px`, `py`, `x`, `y` (les quatre doivent être présents, dans n'importe quel ordre).

Procédés facultatifs communs aux deux familles :
- `name` : identifiant unique facultatif pour viser la figure depuis les commandes de jeu. Sans `name`, la figure est dessinée mais ne peut pas être ciblée par son nom.
- `color=white` : couleur intérieure.
- `border=black` : couleur du contour.
- `borderSize=2` : épaisseur du contour ; 0 le masque.
- `opacity=100` : opacité de 0 à 100.
- `rotation=0` : rotation en degrés.
- `visible=true` : afficher ou cacher.
- `layer=0` : ordre d'affichage, du plus petit au plus grand.
- `shadow=false` : ombre grise décalée.

Procédés facultatifs réservés aux figures planes :
- `round=0` : coins arrondis des rectangles et carrés.
- `fill=true` : rempli ; false laisse seulement le contour.

Exemple court (seuls les quatre procédés obligatoires) :

```text
square : px=30, py=40, x=50, y=50;
```

Exemple avec de nombreux procédés facultatifs :

```text
rectangle : px=100, py=100, x=200, y=50, color=red, border=blue, borderSize=3, opacity=90, rotation=15, visible=true, layer=2, shadow=true, round=15, fill=true, name=plateforme;
```

Valeurs par défaut si les procédés facultatifs sont omis : `color=white`, `border=black`, `borderSize=2`, `opacity=100`, `rotation=0`, `visible=true`, `layer=0`, `shadow=false`, `round=0`, `fill=true`. `name` n'a pas de nom par défaut : il reste absent.

## Famille 2 — Figures solides

Fonctions : `cube`, `box`, `sphere`, `oval3d`, `pyramid`, `cylinder`, `cone`, `prism`, `diamond3d`, `capsule`, `torus`, `star3d`, `heart3d`, `cross3d`, `arrow3d`, `platform`.

Procédés obligatoires : `px`, `py`, `pz`, `x`, `y`, `z` (les six doivent être présents, dans n'importe quel ordre).

Procédés facultatifs communs aux deux familles : `name`, `color=white`, `border=black`, `borderSize=2`, `opacity=100`, `rotation=0`, `visible=true`, `layer=0`, `shadow=false`.

Procédés facultatifs réservés aux figures solides : `rotationX=0`, `rotationY=0`, `rotationZ=0`, `light=true`, `wireframe=false`.
- `rotationX` : rotation avant/arrière.
- `rotationY` : rotation gauche/droite.
- `rotationZ` et `rotation` : rotation sur le côté.
- `light=true` : faces ombrées différemment et reflet sur sphere.
- `wireframe=true` : arêtes seules, sans faces.

Exemple court (seuls les six procédés obligatoires) :

```text
cube : px=100, py=100, pz=50, x=60, y=60, z=60;
```

Exemple avec de nombreux procédés facultatifs :

```text
cube : px=100, py=100, pz=50, x=60, y=60, z=60, color=blue, border=black, borderSize=3, opacity=90, rotation=10, rotationX=15, rotationY=45, rotationZ=20, visible=true, layer=2, shadow=true, light=true, wireframe=false, name=joueur;
```

Valeurs par défaut si les procédés facultatifs sont omis : `color=white`, `border=black`, `borderSize=2`, `opacity=100`, `rotation=0`, `rotationX=0`, `rotationY=0`, `rotationZ=0`, `visible=true`, `layer=0`, `shadow=false`, `light=true`, `wireframe=false`. `name` reste facultatif et absent si non écrit.

## Commandes — Fenêtre et jeu

```text
window : x=800, y=600, title=Mon_Jeu, color=white;
game : fps=60, fullscreen=false;
```

`window` règle la taille, le titre et la couleur de fond initiale. `game` règle le nombre d'images par seconde et le plein écran.

## Commandes — Fond et scène

```text
background : color=blue, opacity=100, layer=0;
grid : px=0, py=0, x=800, y=600, size=50, color=gray, borderSize=1, visible=true;
```

`background` définit le fond. `grid` dessine une grille pour aider à placer les figures ; `size` vaut 50 par défaut.

## Commandes — Texte et interface

- `text : px=100, py=50, content=Score, color=black, size=30, name=scoreTexte;` affiche du texte.
- `button : px=300, py=300, x=200, y=50, content=Jouer, color=green, border=black, round=15, name=boutonJouer;` dessine un bouton.
- `bar : px=50, py=50, x=200, y=20, value=80, max=100, color=red, border=black, name=barreVie;` dessine une barre de progression.

Le texte et les boutons peuvent avoir `color`, `size`, `name`, `visible`, `layer` et `opacity`. La barre utilise `value` sur `max`.

## Commandes — Mouvement automatique

- `move : target=joueur1, vx=2, vy=0, vz=0;` déplace une figure selon ses vitesses.
- `bounce : target=balle1, vx=3, vy=3;` fait rebondir la figure sur les bords de la fenêtre.
- `rotate : target=etoile1, speed=2;` fait tourner la figure.
- `follow : target=ennemi1, with=joueur1, speed=2;` fait suivre une autre figure.
- `patrol : target=ennemi1, px=100, py=100, x=300, y=0, speed=2;` fait patrouiller la cible.

Les cibles doivent avoir un `name`.

## Commandes — Joueur et contrôles

- `player : target=joueur1, speed=5, keys=arrows;` contrôle la cible avec les flèches ; `keys=wasd` utilise W/A/S/D.
- `jump : target=joueur1, power=12, key=space, gravity=true;` prépare le saut.
- `click : target=boutonJouer, action=start;` associe un clic à une action.
- `mouse : target=joueur1, follow=true;` fait suivre la souris.

Actions connues : `start`, `hide`, `show`, `restart`, `quit`, `win`, `gameover`, `destroy`, `jump`.

## Commandes — Physique et collisions

- `gravity : target=joueur1, power=1, direction=down;` applique une force dans une direction.
- `collision : target=joueur1, with=sol1;` détecte un contact et évite un chevauchement simple.
- `solid : target=sol1;` déclare une cible comme surface solide.
- `physics : target=balle1, bounce=80, friction=10, mass=1;` configure les paramètres physiques.

La physique de cette V1 est simplifiée et ne remplace pas un moteur physique complet.

## Commandes — Caméra

- `camera : px=0, py=0, pz=0, rotationX=0, rotationY=0, zoom=100;`
- `camera : follow=joueur1, zoom=100, speed=5;`
- `shake : power=5, time=20;`

Ces instructions décrivent la position/suivi de caméra, le zoom et le tremblement. Les effets de caméra avancés sont encore limités dans cette première implémentation.

## Commandes — Lumière

- `light : px=400, py=100, pz=50, color=yellow, power=100, name=soleil;` décrit une source lumineuse.
- `ambient : color=white, power=50;` règle l'ambiance lumineuse globale.

Les solides ont également leur procédé `light=true` pour l'ombrage de leurs faces.

## Commandes — Son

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

La première affectation crée la variable. Une affectation suivante remplace sa valeur. Le nom à gauche de `<<` ne prend jamais `$`. En revanche, toute lecture d'une variable prend obligatoirement `$`, même sans calcul :

```text
score << 0;
vie << 3;
vitesse << 5;
bonus << 10;
score << $score + 10;
vie << $vie - 1;
vitesse << $vitesse * 2;
score << $score + $bonus;
```

Le `$` doit être collé au nom : `$score` est correct, `$ score` est une erreur. Une variable doit avoir été créée avant d'être lue. Une affectation peut lire la variable qu'elle remplace si elle existe déjà.

Les calculs numériques utilisent `+`, `-`, `*`, `/` et `%`. Les parenthèses et les signes unaires `+` et `-` sont autorisés. La multiplication, la division et le modulo passent avant l'addition et la soustraction ; les opérations de même niveau vont de gauche à droite. La division `/` donne toujours un nombre décimal. La division et le modulo par zéro sont interdits. Les booléens ne peuvent pas être utilisés dans un calcul.

```text
total << 2 + 3 * 4;
moyenne << (2 + 3) * 4;
reste << $total % 5;
oppose << -$total;
```

Les calculs et les collages utilisent le même signe `+`, selon les types :

- **Nombre + nombre** : addition mathématique (`2 + 3` donne `5`).
- **Texte + texte** : collage (`"bon" + "jour"` donne `"bonjour"`).
- **Caractère + caractère** : un caractère est un texte d'une lettre (`"a" + "b"` donne `"ab"`).
- **Texte + nombre** ou **nombre + texte** : le nombre devient du texte pour le résultat (`"Score : " + $score` donne `"Score : 23"` si `$score` vaut 23).
- **Texte + booléen** ou **booléen + texte** : le booléen devient `"true"` ou `"false"`.
- Dès qu'un texte intervient dans une addition, le résultat est un texte. Les variables sources conservent leur type en mémoire.

Exemples :

```text
prenom << "Kay";
nom << "ron";
nomComplet << $prenom + $nom;
message << "Bonjour " + $nomComplet + " !";
score << 23;
messageScore << "Score : " + $score;
messageVie << "Vies restantes : " + 3;
messageCle << "Cle : " + true;
resultatTexte << "2" + "3";
resultatNombre << 2 + 3;
messageAvance << "Score : " + ($score + 10);
```

`nomComplet` vaut `"Kayron"`, `messageScore` vaut `"Score : 23"`, `resultatTexte` vaut `"23"` et `resultatNombre` vaut le nombre `5`.

Les additions sont évaluées de gauche à droite : si `$score` vaut 23, `"Score : " + $score + 10` donne `"Score : 2310"`. Pour calculer avant le collage, utilisez des parenthèses : `"Score : " + ($score + 10)` donne `"Score : 33"`.

Les opérations `-`, `*`, `/` et `%` sont réservées aux nombres. Elles sont interdites dès qu'une opération porte sur du texte. La division et le modulo par zéro sont interdits. En cas d'erreur, l'affectation est ignorée et l'ancienne valeur est conservée.

Le collage s'effectue à droite de `<<`, dans une variable, jamais directement dans les procédés d'une fonction :

```text
score << 23;
nomJoueur << "Kayron";
message << "Score de " + $nomJoueur + " : " + $score;
text : px=50, py=30, content=$message, color=white, size=30;
```

Pour lire une variable dans un procédé, placez `$` devant son nom :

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

Le `$` est également obligatoire dans les conditions, les appels `show` et les expressions de retour :

```text
if : $score>=100 {
    show($score)
}
while : $vie>0 {
    vie << $vie - 1;
}
every : seconds=1 {
    timer << $timer - 1;
}
```

Un nom de variable ne peut pas être `true` ou `false`, car ces mots sont réservés aux booléens. Un nom de variable ne prend ni espace ni accent. Une variable peut changer de type lors d'une nouvelle affectation.

`score`, `life` et `timer` sont des variables normales. Si elles ne sont pas déclarées, elles sont créées par défaut à 0, 3 et 60. Le timer est modifié par ton code, par exemple avec `every : seconds=1 { timer << $timer - 1; }`. Les événements `ifTouch` peuvent modifier le score et les vies avec `score=...` et `life=...`.

L'ancienne syntaxe `variable : name=..., value=...;` n'est plus utilisée.

## Commandes — Événements et conditions

- `ifTouch : target=joueur1, with=etoile1, action=hide, score=10, sound=sonSaut;` déclenche une action lors d'un contact.
- `ifClick : target=boutonJouer, action=start;` réagit à un clic.
- `ifKey : key=space, target=joueur1, action=jump;` réagit à une touche.
- `ifScore : value=100, action=win;` teste le score.
- `ifTimer : value=0, action=gameover;` teste le temps.
- `spawn : target=etoile1, px=random, py=random, time=60;` fait apparaître une cible.
- `destroy : target=ennemi1, time=120;` masque une cible après un délai.

## Commandes — Animations

- `blink : target=etoile1, speed=10;` fait clignoter.
- `pulse : target=heart1, size=20, speed=5;` fait grossir et rétrécir.
- `fade : target=texte1, opacity=0, time=60;` anime la transparence.
- `animate : target=joueur1, x=100, y=0, time=60, loop=true;` anime le déplacement.

## Valeurs par défaut et erreurs

Les procédés facultatifs ne sont pas nécessaires pour afficher une figure. Les figures planes et solides reçoivent leurs valeurs par défaut (blanc, contour noir, épaisseur 2, opacité 100, visibilité vraie, layer 0, etc.). Un procédé réservé à l'autre famille est une erreur : il n'est jamais ignoré. Un procédé inconnu ou interdit pour la famille choisie, ou un procédé obligatoire manquant, arrête immédiatement le programme. L'ordre des procédés obligatoires et facultatifs est libre. À la première erreur, aucune instruction suivante n'est exécutée et le jeu ne démarre pas si l'erreur est détectée avant son lancement. Le message indique le vrai numéro de ligne dans `mon_jeu.txt`.

## Fichiers du dépôt

- `interpreteur.py` : analyseur et moteur Mo2-3D.
- `mon_jeu.txt` : exemple complet.
- `requirements.txt` : dépendance Pygame.
- `.github/workflows/build.yml` : compilation Windows via PyInstaller.

## Compilation Windows

Le workflow GitHub Actions s'exécute automatiquement lors d'un push sur `main`, ou manuellement depuis l'onglet Actions. Il installe Python, Pygame et PyInstaller, construit `Mo2-3D.exe`, puis publie l'exécutable et `mon_jeu.txt` dans l'artefact `Mo2-3D-Windows`.

**Important :** les fonctionnalités de cette version sont expérimentales. Les fonctions de dessin 2D/3D sont présentes ; certaines mécaniques avancées de caméra, lumière, collisions, physique et événements sont simplifiées et doivent être testées avant de considérer le langage comme final.


## Famille 3 — Particules

Les particules sont des effets visuels animés : feu, fumée, explosion, étincelles, magie, pluie, neige, poussière, eau et énergie.

Exemples :

```text
fire : name=feu1, px=100, py=300, count=35, color=orange, size=5, life=60;
smoke : name=fumee1, px=150, py=300, count=15, color=gray, direction=up, speed=1, life=90;
explosion : name=boom1, px=400, py=250, count=60, spread=180, speed=5, loop=false;
```

Positions par défaut : `px=0`, `py=0`, `pz=0`. Les autres valeurs facultatives ont également des valeurs par défaut. Procédés disponibles : `name`, `px`, `py`, `pz`, `count`, `color`, `size`, `speed`, `direction`, `life`, `opacity`, `gravity`, `spread`, `visible`, `layer`, `loop`, `attach`, `endColor`, `endSize`, `endOpacity` et `rotation`.

- `count` : nombre de particules émises par vague (de 1 à 500).
- `direction` : `up`, `down`, `left`, `right`, `random`, `all` ou un angle en degrés.
- `life` : durée de vie en images.
- `gravity` : accélération verticale.
- `spread` : dispersion en degrés.
- `loop=false` : une seule vague, pratique pour une explosion.
- `attach=nomObjet` : suit la position d'un objet existant.
- `endColor`, `endSize`, `endOpacity` : valeurs atteintes progressivement à la fin de vie.

Contrôler un émetteur nommé :

```text
particle : target=feu1, action=hide;
particle : target=feu1, action=show;
particle : target=feu1, action=restart;
particle : target=feu1, action=destroy;
```

## Importer des ressources et des personnages

La syntaxe simple reste disponible pour les ressources qui ne sont pas des personnages :

```text
import donnees.json;
import son.wav;
```

Pour importer un personnage, les procédés sont écrits entre chevrons après le fichier. Le moteur détecte automatiquement le type à partir de l'extension :

- Images PNG/JPG/JPEG/BMP/GIF : personnage 2D.
- Modèles OBJ/GLB/GLTF/FBX : personnage 3D.
- Audio et JSON : import de ressource classique, sans procédés de personnage.

### Personnage 2D

Les quatre procédés obligatoires sont `px`, `py`, `x`, `y`.

```text
import images/personnage.png<px=100, py=200, x=64, y=64>;
```

### Personnage 3D

Les six procédés obligatoires sont `px`, `py`, `pz`, `x`, `y`, `z`.

```text
import modeles/personnage.glb<px=100, py=100, pz=0, x=2, y=2, z=2>;
```

### Procédés facultatifs des personnages 2D et 3D

Tous les procédés facultatifs suivants sont acceptés sur les deux types de personnages :

| Procédé | Valeur par défaut | Rôle |
|---|---:|---|
| `opacity` | `100` | Transparence, de 0 à 100 |
| `rotation` | `0` | Rotation 2D |
| `rotationX` | `0` | Rotation autour de X (3D) |
| `rotationY` | `0` | Rotation autour de Y (3D) |
| `rotationZ` | `0` | Rotation autour de Z (3D) |
| `visible` | `true` | Afficher ou masquer |
| `layer` | `0` | Ordre de dessin |
| `shadow` | `false` | Ombre |
| `speed` | `0` | Vitesse générale |
| `vx`, `vy`, `vz` | `0` | Vitesses sur les axes |
| `gravity` | `0` | Gravité |
| `mass` | `1` | Masse |
| `friction` | `0` | Frottement |
| `bounce` | `0` | Rebond |
| `animation` | `aucune` | Nom/identifiant d'animation |
| `frame` | `0` | Image d'animation |
| `fps` | `12` | Images par seconde |
| `loop` | `true` | Répéter l'animation |
| `scale` | `1` | Échelle |
| `collision` | `true` | Activer les collisions |
| `collisionType` | `rectangle` | Forme de collision : `rectangle` ou `circle` |
| `solid` | `true` | Personnage solide |

Exemple complet 2D :

```text
import images/heros.png<px=100, py=200, x=64, y=64, opacity=90, rotation=0, visible=true, layer=2, shadow=true, speed=5, vx=1, vy=0, gravity=0.5, mass=1, friction=0.1, bounce=0, animation=marche, frame=0, fps=12, loop=true, scale=1, collision=true, collisionType=rectangle, solid=true>;
```

Règles :
- Tous les procédés obligatoires doivent être présents ; leur ordre est libre.
- Les procédés facultatifs peuvent être omis ; leur valeur par défaut sera utilisée.
- `name` n'est pas accepté dans les procédés d'import de personnage.
- Un procédé inconnu, répété ou incompatible déclenche une erreur.
- Le chemin est relatif au dossier de `mon_jeu.txt`. Les sous-dossiers sont acceptés.

**Limite 3D actuelle :** les données et procédés du personnage 3D sont importés et conservés, mais le moteur ne décode pas encore les maillages externes OBJ/GLB/GLTF/FBX pour les dessiner. Les personnages 2D issus d'images sont affichés comme sprites. Les procédés de mouvement, d'animation et de collision sont enregistrés comme paramètres ; ils ne constituent pas encore tous des systèmes runtime dédiés.

## Mo2-3D Engine — fondations en cours

Le dépôt contient maintenant les fondations de la future édition visuelle intégrée, sans remplacer l'interpréteur V1.0.4.

La phase 1 ajoute :
- un modèle de données indépendant pour les scènes, objets et composants ;
- un gestionnaire de scènes avec scène active ;
- le format de projet versionné `.mo2proj` et le format de scène `.mo2scene` ;
- la création automatique d'une scène vide dans une session moteur ;
- un adaptateur qui conserve les données de l'interpréteur sans inventer de procédé `name=` ;
- des tests automatisés de ces fondations.

La fenêtre de type Unity, le rendu 2D/3D, les gizmos et la physique ne sont pas encore inclus. Ils arriveront dans les phases suivantes. Voir [la documentation de la phase 1](docs/PHASE_1_ARCHITECTURE.md).

Pour exécuter les tests des fondations depuis la racine du dépôt :

```bash
python -m unittest discover -s tests -v
```

## Mo2-3D Engine — phase 2 : éditeur visuel intégré

L'application de bureau intégrée est disponible dans le dépôt. Elle est construite avec PySide6/Qt et se lance avec :

```bash
python -m pip install -r requirements.txt
python mo2_editor.py
```

Elle démarre même sans projet ni programme avec une scène vide. Elle comprend une hiérarchie, un inspecteur, les panneaux Projet et Console, un panneau Outils, ainsi que les commandes de création/ouverture/enregistrement de projet et de création/renommage d'objets. Voir [la documentation de la phase 2](docs/PHASE_2_EDITOR.md).

## Mo2-3D Engine — phase 3 : rendu de scène 2D/3D

La vue centrale dessine maintenant les objets de la scène active. En mode 2D, elle affiche des formes avec position, taille, couleur et rotation. En mode 3D, elle affiche des volumes perspectifs avec faces ombrées et dimensions sur les axes. Les objets inactifs ou masqués sont ignorés, et la grille avec ses axes reste visible.

Ce rendu est un aperçu logiciel intégré à Qt : ce n'est pas encore un moteur 3D matériel complet. La caméra avancée, le décodage des maillages GLB/glTF/FBX, les textures de modèles, les lumières dynamiques et les ombres réalistes restent à développer. Voir [la documentation de la phase 3](docs/PHASE_3_RENDERING.md).

Le workflow Windows construit maintenant aussi `Mo2-3D-Engine.exe`, en plus du programme interpréteur existant.

## Mo2-3D Engine — phase 4 : importation avancée des ressources

Le menu **Ressources > Importer des ressources…** et la barre d'outils permettent d'importer plusieurs fichiers dans le projet. Les images PNG/JPG/JPEG/BMP/GIF peuvent être configurées en spritesheets (colonnes, lignes et FPS), puis animées dans la vue 2D. Les modèles OBJ/GLB/glTF/FBX sont reconnus et validés ; les maillages OBJ sont lus et affichés dans la vue 3D. Les fichiers WAV/OGG/MP3 sont importés dans les ressources audio.

Les fichiers sont copiés sous `Assets` et décrits par des manifestes `.mo2asset`. Dans l'arborescence Projet, un double-clic sur une ressource crée un objet de scène équipé du composant correspondant : `SpriteRenderer`, `ModelRenderer` ou `AudioSource`. Les modèles disposent d'un matériau de base à couleur unie.

**Limites :** seuls les maillages OBJ sont actuellement rendus. GLB/glTF/FBX sont importés et validés mais leur décodage graphique reste à faire. Les textures UV/PBR, la lecture audio et les animations squelettiques ne sont pas encore raccordées. Voir [la documentation de la phase 4](docs/PHASE_4_ASSETS.md).


## Mo2-3D Engine — phase 5 : gizmos et transformations

La vue de scène propose maintenant quatre outils : sélection (Q), déplacement (W), rotation (E) et échelle (R). Un clic dans la vue sélectionne l'objet et synchronise la sélection avec la hiérarchie et l'inspecteur. Les gizmos visuels s'adaptent à l'outil actif et permettent de manipuler les objets à la souris.

L'inspecteur permet aussi de modifier précisément les coordonnées X/Y/Z de la position, de la rotation et des dimensions. Les valeurs sont enregistrées dans le composant `Transform` et sauvegardées avec la scène `.mo2scene`.

**Limites actuelles :** le glisser-déposer agit sur X/Y pour le déplacement et l'échelle, et sur Z pour la rotation. Les axes X/Y/Z complets restent accessibles dans l'inspecteur. Les manipulateurs 3D contraints par axe, la caméra orbitale et les transformations runtime restent à développer. Voir [la documentation de la phase 5](docs/PHASE_5_TRANSFORMS.md).


## Mo2-3D Engine — phase 6 : physique et collisions

Le moteur intègre maintenant un système physique logiciel avec composants `Rigidbody` et `BoxCollider`. Les corps gèrent la masse, la vitesse linéaire X/Y/Z, la gravité, le frottement, la restitution, la résistance et le mode statique. Les boîtes de collision détectent les contacts, résolvent les chevauchements et prennent en charge les déclencheurs sans blocage.

Dans l'éditeur, le panneau **Physique** permet de démarrer/arrêter la simulation et de régler la gravité sur les trois axes. L'inspecteur expose les paramètres physiques et les options de collision. Les composants sont sérialisés avec la scène.

**Limites :** colliders AABB uniquement, pas de formes tournées, joints, CCD ou corps souples. Le moteur physique runtime et les événements de gameplay seront développés ultérieurement. Voir [la documentation de la phase 6](docs/PHASE_6_PHYSICS.md).


## Mo2-3D Engine — phase 7 : animations et comportements

Le moteur possède maintenant un composant `Animator` avec des clips nommés, des pistes à images clés et une interpolation linéaire pour la position, la rotation, les dimensions et l'image d'un sprite. Les clips peuvent boucler ou s'arrêter à leur dernière image.

Le composant `Behavior` permet d'associer des actions déclaratives aux événements `on_start`, `on_update` et `on_collision`. Les actions disponibles sont le déplacement, la rotation, le suivi d'une cible, l'activation/désactivation et l'affichage/masquage. Aucun code Python arbitraire n'est exécuté.

Dans l'éditeur, les panneaux **Animations** et **Comportements** permettent de créer/lire un clip de déplacement et d'ajouter des actions simples. Le bouton **Jouer / Arrêter** lance l'aperçu. L'API moteur expose `step_runtime()` et `play_animation()`.

**Limites :** pas encore de timeline complète, courbes avancées, animation squelettique, blending ou éditeur visuel de graphes de comportements. Voir [la documentation de la phase 7](docs/PHASE_7_ANIMATIONS_BEHAVIORS.md).


## Mo2-3D Engine — phase 8 : audio, éclairage, matériaux et particules

La phase 8 apporte un système audio via pygame.mixer (WAV/OGG/MP3, lecture/pause/reprise/arrêt/volume), des lumières ponctuelles et directionnelles avec éclairage d'aperçu, des composants de matériaux (couleur, texture, metallicité, rugosité) et un système de particules avec débit, durée de vie et limites configurables.

Le panneau **Audio · Lumières · Matériaux · Particules** de l'éditeur permet d'ajouter et de configurer ces composants. Les textures importées peuvent être affichées sur les objets 2D et les particules sont visibles dans l'aperçu de scène.

**Limites :** pas encore d'ombres calculées, de rendu PBR ou de textures UV sur modèles 3D, de son spatialisé 3D, ni de particules 3D avec collisions. Voir [la documentation de la phase 8](docs/PHASE_8_ADVANCED_FEATURES.md).


## Phase 9 — Finalisation et export de projet

L'éditeur propose **Fichier → Exporter le projet…**. Avant de créer une archive ZIP, Mo2-3D vérifie le fichier projet, la scène principale et les chemins de ressources référencés. Si un élément manque ou si un chemin sort du projet, l'export est bloqué et l'erreur est affichée. L'archive conserve les scènes, scripts et ressources ; elle exclut les dossiers de compilation et les fichiers temporaires.

API Python : `validate_project(project)` retourne les problèmes détectés et `export_project(project, destination)` crée l'archive ZIP. L'export ZIP est un paquet de projet éditable, pas encore un jeu Windows autonome.

Documentation : [Phase 9 — Finalisation et export](docs/PHASE_9_FINALISATION_EXPORT.md).


## Architecture native — Phase 10

Le dépôt prépare une architecture hybride pour faire évoluer le moteur sans supprimer le langage Mo2-3D ni l'éditeur existant. Python reste provisoirement utilisé pour l'interpréteur et l'éditeur ; un cœur natif C++20 indépendant est amorcé dans `native/`.

- `native/include/mo2/core/math.hpp` : vecteurs 3D et transforms.
- `native/include/mo2/core/scene.hpp` et `native/src/scene.cpp` : entités et scènes natives.
- `native/tests/core_tests.cpp` : tests du cœur natif.
- `CMakeLists.txt` : configuration de construction CMake.
- `docs/PHASE_10_ARCHITECTURE_NATIVE.md` : décisions, limites et critères de validation.

Cette étape est une fondation technique : elle ne constitue pas encore le nouveau moteur de rendu GPU et n'ajoute pas encore les runtimes C# ou les liaisons Python/C++.


## Phase 11 — Premier renderer 3D GPU (OpenGL)

Le cœur natif reçoit un premier backend de rendu OpenGL 3.3+ dans `native/`. Il charge les fonctions OpenGL depuis le contexte graphique fourni par l'application hôte, compile et lie des shaders GLSL, prépare les buffers GPU (VAO/VBO/EBO), active le test de profondeur et dessine des maillages triangulés avec couleur par sommet et matrice MVP.

- `native/include/mo2/render/opengl_renderer.hpp` : données de rendu, maillages GPU et API du renderer.
- `native/src/opengl_renderer.cpp` : chargement dynamique OpenGL, shaders, buffers, dessin et libération des ressources.
- `native/tests/core_tests.cpp` : tests de validation des maillages (triangles et indices).
- `docs/PHASE_11_RENDERER_GPU.md` : architecture, utilisation et limites.

Le renderer ne crée pas encore sa fenêtre ni son contexte : l'application hôte doit fournir un contexte OpenGL 3.3+ courant et un chargeur de fonctions (par exemple GLFW). La caméra et les transformations complètes arrivent en phase 12 ; les textures, matériaux PBR, ombres et l'intégration à l'éditeur viendront ensuite. Le moteur Python existant reste inchangé.


## Phase 12 — Caméras et transformations 3D

Le cœur natif gère maintenant les transformations complètes et les matrices nécessaires au rendu 3D :

- `Vec3` : produit scalaire, produit vectoriel et normalisation.
- `Mat4` : matrices 4×4 colonne-major compatibles OpenGL, identité, translation, rotation X/Y/Z, échelle et multiplication.
- `Transform::matrix()` : construit la matrice monde dans l'ordre translation × rotation Z/Y/X × échelle. Les rotations sont exprimées en degrés.
- `Camera` : caméra perspective ou orthographique, champ de vision, hauteur orthographique, ratio d'affichage, plans proche/lointain, orientation et matrices vue/projection/MVP.
- `screen_point_to_ray()` : transforme un point de l'écran en rayon 3D, utile pour sélectionner des objets et préparer le picking.

La caméra regarde vers -Z par défaut, avec Y comme axe vertical. `set_viewport(width, height)` actualise le ratio d'affichage. Le résultat `view_projection_matrix()` peut être combiné avec la matrice monde d'un objet puis transmis à `OpenGLRenderer::draw_mesh()`.

Exemple :

```cpp
mo2::Camera camera;
camera.transform.position = {0.0F, 2.0F, 8.0F};
camera.transform.rotation = {-10.0F, 0.0F, 0.0F};
camera.set_viewport(1280, 720);

mo2::Transform object;
object.position = {0.0F, 0.0F, 0.0F};
const auto mvp = camera.view_projection_matrix() * object.matrix();
```

Documentation : [Phase 12 — Caméras et transformations](docs/PHASE_12_CAMERAS_TRANSFORMS.md).

**Limites restantes :** les matrices ne sont pas encore reliées à la vue de l'éditeur Qt ni à un contexte OpenGL créé par l'application. Il n'y a pas encore de hiérarchie parent/enfant avec propagation des matrices, de contrôleur de caméra orbitale/première personne, de gizmos 3D contraints par axe ni de sélection/picking raccordé à l'interface. Ces intégrations seront développées dans les phases suivantes.


## Phase 13 — Importation native des modèles 3D

Le cœur C++ dispose maintenant d'une API d'importation de modèles compatible avec le renderer OpenGL :

- `native/include/mo2/assets/model_importer.hpp` expose `mo2::import_model(path)` et retourne un ou plusieurs `MeshData`.
- `native/src/model_importer.cpp` contient un lecteur OBJ intégré : sommets, couleurs de sommets facultatives, faces, indices positifs/négatifs et triangulation des polygones.
- glTF 2.x, GLB 2.x et FBX sont décodés par Assimp lorsque cette bibliothèque est disponible. CMake la détecte automatiquement avec `MO2_ENABLE_ASSIMP=ON`.
- Les maillages retournés sont directement utilisables par `OpenGLRenderer::upload_mesh()` et `draw_mesh()`.
- Les erreurs de fichier, de format et de dépendance manquante sont explicites.
- `native/tests/core_tests.cpp` vérifie l'import OBJ et la triangulation d'une face quadrilatérale.

**Important :** OBJ fonctionne sans dépendance supplémentaire. Pour lire réellement glTF, GLB et FBX, Assimp doit être présent dans l'environnement de compilation. Sans Assimp, le moteur indique clairement que ces trois formats ne sont pas activés. Le pipeline natif n'est pas encore relié au menu d'import et à la vue de l'éditeur Qt/Python : cette intégration reste à réaliser. Le renderer actuel n'utilise encore que positions et couleurs ; normales, UV, textures et matériaux complets arrivent dans les phases 14 et 15. Les rigs/animations de modèles sont prévus en phase 17.

Documentation : [Phase 13 — Importation des modèles 3D](docs/PHASE_13_MODEL_IMPORT.md).


## Phase 14 — Matériaux PBR, textures et shaders

Le renderer natif introduit les structures `PbrMaterial`, `TextureData` et `GpuTexture`. Les sommets contiennent maintenant des normales et coordonnées UV. Le backend OpenGL peut envoyer une texture RGBA8 au GPU et dessiner un maillage avec couleur de base, metallicité, rugosité, émission, opacité et texture albedo. Le shader GLSL combine ces propriétés avec un éclairage directionnel simple. L'importeur Assimp préserve désormais les normales et le premier canal UV des modèles.

**Limites :** aucun décodeur d'image PNG/JPEG n'est encore embarqué : les pixels RGBA8 doivent être fournis par l'appelant. Le shader est une première approximation PBR, sans IBL, ombres, tone mapping ni pipeline complet Cook-Torrance. Les matériaux importés depuis glTF/FBX/MTL ne sont pas encore automatiquement associés aux maillages. Le backend natif n'est pas encore connecté à l'éditeur Qt/Python. La compilation et les tests natifs sont réservés à la fin du projet.

Documentation : [Phase 14 — Matériaux PBR, textures et shaders](docs/PHASE_14_MATERIALS_PBR_TEXTURES.md).


## Phase 15 — Éclairage dynamique et ombres

Le moteur natif introduit `DirectionalLight`, `PointLight`, `LightingEnvironment` et `ShadowMap`. Le renderer OpenGL gère jusqu'à 4 lumières directionnelles et 8 lumières ponctuelles par dessin, une lumière ambiante, l'atténuation des sources ponctuelles et une contribution spéculaire liée à la rugosité. Le shader peut recevoir une shadow map de profondeur et appliquer une comparaison de profondeur avec filtrage PCF 3×3.

**Limites :** la réception des ombres est implémentée, mais la génération de la shadow map (framebuffer et passe de profondeur) doit encore être fournie par l'application hôte. Les lumières et ombres ne sont pas encore raccordées à l'inspecteur Qt/Python ni aux composants de scène. Les tests sont ajoutés mais non exécutés ; la compilation reste reportée à la fin du projet.

Documentation : [Phase 15 — Éclairage dynamique et ombres](docs/PHASE_15_DYNAMIC_LIGHTING_SHADOWS.md).


## Phase 16 — Physique 2D et 3D avancée

Le cœur natif reçoit `mo2::PhysicsWorld`, un solveur physique C++20 lié aux entités de scène. Il gère les corps rigides statiques, dynamiques et cinématiques, la gravité, les forces, les impulsions, la masse, la traînée, la friction, la restitution et les colliders boîte AABB. Le monde fonctionne en 2D (X/Y) ou 3D (X/Y/Z), avec détection des contacts, normales, correction de pénétration, triggers et sous-pas à temps fixe.

Les API principales sont `add_body`, `remove_body`, `apply_force`, `apply_impulse`, `set_gravity` et `step(scene, delta_time)`. Les contacts renvoient les identifiants des deux entités, leur normale, la pénétration et le statut trigger.

**Limites :** colliders AABB non orientés, détection O(n²), pas encore de CCD, joints, capsules/sphères, corps souples, dynamique angulaire ni événements enter/stay/exit. Le nouveau monde natif n'est pas encore branché à l'éditeur/interpréteur Python. Les tests sont écrits mais ne sont pas exécutés avant la compilation finale.

Documentation : [Phase 16 — Physique 2D et 3D avancée](docs/PHASE_16_PHYSICS_ADVANCED.md).


## Phase 17 — Animations squelettiques et personnages

Le cœur natif reçoit un système de squelettes et d'animations : hiérarchie d'os, transformations locales de repos, matrices inverse-bind, pistes d'animation de position/rotation/échelle, interpolation linéaire et quaternionique (SLERP), lecture en boucle ou non et transition progressive entre deux clips. `SkeletalAnimator` évalue la pose et produit les matrices de skinning. `skin_mesh()` applique ces matrices sur le CPU et renvoie un maillage standard qui peut être envoyé au renderer OpenGL existant.

L'import Assimp des modèles glTF/GLB/FBX récupère désormais les os, les poids (jusqu'à quatre influences par sommet, normalisées), les relations parentales, les matrices inverse-bind et les canaux d'animation. OBJ reste un format statique et ne fournit pas de squelette. Les données de skinning sont conservées dans `RenderVertex`.

**Limites :** le skinning est actuellement calculé sur CPU ; le renderer n'a pas encore de skinning GPU par palette d'os. Les animations morph targets/blend shapes, retargeting, IK, ragdolls et éditeur de timeline squelettique ne sont pas inclus. Le système natif n'est pas encore relié à l'éditeur Qt/Python ni à la syntaxe du langage Mo2-3D. L'import riggé glTF/GLB/FBX nécessite Assimp. Les tests sont ajoutés mais restent à exécuter lors de la compilation finale.

Documentation : [Phase 17 — Animations squelettiques et personnages](docs/PHASE_17_SKELETAL_ANIMATION.md).


## Phase 18 — IA, navigation et comportements natifs

Le cœur C++20 comprend maintenant une grille de navigation avec recherche de chemin A*, les comportements de déplacement seek/flee/arrive et des arbres de comportement Sequence/Selector. Voir [la documentation de la phase 18](docs/PHASE_18_AI_NAVIGATION.md). Cette base n'est pas encore reliée à l'éditeur ni aux commandes du langage Mo2-3D ; le navmesh 3D, la perception, l'évitement multi-agents et GOAP restent à venir.


## Phase 19 — Audio professionnel natif

Ajout d'un noyau audio C++20 avec sources, voix, bus Master/Music/Sfx/Voice/Ambient, contrôle du volume et mute, spatialisation 3D (atténuation et panoramique), ainsi que paramètres d'effets passe-bas et réverbération exposés au backend. Le backend concret de décodage et de sortie audio reste à intégrer. Voir [la documentation de la phase 19](docs/PHASE_19_PRO_AUDIO.md).


## Phase 20 — Éditeur professionnel et outils de création

La phase 20 ajoute une base d'outillage pour l'éditeur Qt/Python existant :

- Historique de scène **Annuler / Rétablir** (Ctrl+Z / Ctrl+Y), avec branchement correct après une annulation et limite d'instantanés.
- Duplication d'objet (Ctrl+D) et suppression (touche Suppr), accessibles depuis le menu Objet.
- Historisation des créations, suppressions, duplications, renommages et changements de transformation.
- Module `mo2_engine/editor_tools.py` : index récursif des ressources, filtrage par nom/catégorie, validation structurelle de scène, utilitaire de transformation par axe et préférences locales JSON (thème, grille, snapping).
- Tests unitaires ajoutés dans `tests/test_editor_tools.py`.

Documentation : [Phase 20 — Éditeur professionnel et outils de création](docs/PHASE_20_EDITOR_PRO_TOOLS.md).

**Limites restantes :** l'historique ne couvre pas encore chaque propriété de chaque panneau (notamment tous les réglages avancés/physiques), les préférences sont fournies comme service mais ne sont pas encore automatiquement reliées à tous les contrôles Qt, et les gizmos 3D avancés, le snapping graphique, la timeline professionnelle et le rendu natif C++ directement intégré au viewport restent à faire. Les tests ne sont pas exécutés et aucune compilation manuelle n'a été lancée, conformément au plan de compilation finale.


## Phase 21 — Langage Mo2-3D V2 et compilateur

La V2 conserve la syntaxe Mo2-3D existante et ajoute un compilateur intermédiaire :

- `mo2_engine/compiler.py` transforme le source en bytecode structuré versionné.
- Les fichiers compilés utilisent l'extension `.mo2c` et embarquent le source, le code intermédiaire, les métadonnées et une empreinte SHA-256.
- La machine virtuelle initiale relit le bytecode et exécute la logique au moyen du runtime Mo2-3D existant.
- Les erreurs de fonctions appelées trop tôt, doublons, noms réservés, `return` hors fonction et `break/continue` hors boucle sont détectées à la compilation.
- Le lanceur `mo2_compiler.py` fournit une interface en ligne de commande.

Exemples :

```bash
python mo2_compiler.py mon_jeu.txt
python mo2_compiler.py mon_jeu.txt -o build/mon_jeu.mo2c
python mo2_compiler.py mon_jeu.txt --run
```

Documentation : [Phase 21 — Langage Mo2-3D V2 et compilateur](docs/PHASE_21_COMPILER_V2.md).

**Limites :** le bytecode est un format intermédiaire JSON, pas encore du code machine natif. Le rendu et les commandes de jeu utilisent toujours le runtime Python/Pygame. La compilation native C++, l'optimisation avancée et l'analyse sémantique complète de tous les procédés restent à faire.


## Phase 22 — Intégration de C#

C# devient un langage de script complémentaire, sans remplacer Mo2-3D :

- SDK .NET 8 : `integrations/csharp/Mo2.SDK`, avec `Mo2Script` et `ScriptContext`.
- Host isolé : `integrations/csharp/Mo2.Host`, charge les scripts compilés en DLL et échange des messages JSON ligne par ligne.
- Exemple de jeu : `integrations/csharp/SampleGame`.
- Pont Python : `mo2_engine/csharp.py`, qui démarre le host, transmet les snapshots de scène et récupère les commandes.
- Intégration `EngineSession` : démarrage/arrêt explicite du runtime et application contrôlée des commandes de journalisation, création/suppression d'objets et propriétés dans le composant `CSharpProperties`.
- Documentation et tests Python dans `docs/PHASE_22_CSHARP.md`, `integrations/csharp/README.md` et `tests/test_csharp.py`.
- GitHub Actions construit le host et le script exemple avec .NET 8.

Construction locale :

```bash
dotnet build integrations/csharp/Mo2.Host/Mo2.Host.csproj -c Release
dotnet build integrations/csharp/SampleGame/SampleGame.csproj -c Release
```

**Limites :** .NET 8 doit être installé séparément, les scripts doivent être compilés en DLL et le runtime .NET n'est pas encore embarqué dans l'exécutable Windows. Les commandes spécialisées, l'inspecteur C#, les événements de physique/animation et le débogueur intégré restent à compléter.


## Phase 23 — Extensions natives C++

Mo2-3D ajoute un système d'extensions natives C++ chargeables dynamiquement :

- ABI C versionnée dans `native/include/mo2/plugins/plugin_api.h`.
- `PluginManager` charge les bibliothèques DLL, .so et dylib selon la plateforme.
- Cycle de vie des plugins : validation du descripteur, démarrage, arrêt et déchargement.
- API hôte pour les logs et l'enregistrement de types de composants.
- Détection des identifiants de plugins en double et des versions ABI incompatibles.
- Suppression des types de composants enregistrés par une extension lors de son déchargement.
- Extension exemple et tests de chargement réel dans CTest.

Documentation : [Phase 23 — Extensions natives C++](docs/PHASE_23_NATIVE_EXTENSIONS.md).

Construction native et tests :

```bash
cmake -S . -B build -DMO2_BUILD_NATIVE_TESTS=ON
cmake --build build --config Release
ctest --test-dir build --build-config Release --output-on-failure
```

**Sécurité :** les plugins C++ s'exécutent avec les permissions du moteur. Une ABI versionnée ne constitue pas un bac à sable. Ne charger que des extensions fiables. Les bibliothèques doivent être compilées pour le système et l'architecture ciblés.


## Phase 24 — Interface utilisateur et systèmes de jeu

Le système `mo2_engine.ui` fournit des documents d'interface 2D et des contrôles interactifs :

- Canvas et éléments panel, button, label, image, slider, toggle, progress et input.
- Rectangles, ancres, pivots et mise à l'échelle responsive.
- Layout groups horizontaux/verticaux avec padding et espacement.
- Interactions pointeur, focus clavier et saisie de texte.
- Événements click, change et focus récupérables via `drain_events()`.
- Intégration dans `EngineSession` et mise à jour dans la boucle du jeu.

Exemple : construire un canvas avec `UIElement`, l'enregistrer avec `EngineSession.add_ui_document()`, puis lire les événements UI pendant le jeu.

Documentation : [Phase 24 — Interface utilisateur et systèmes de jeu](docs/PHASE_24_UI_GAME_SYSTEMS.md).

**Aperçu graphique :** le viewport Qt affiche les panels, boutons, textes, images, sliders, toggles et barres de progression, et transmet les interactions au système UI. Le rendu natif GPU du jeu, les transitions, les thèmes avancés, la navigation manette et l'éditeur visuel de HUD restent à développer.


## Phase 25 — Multijoueur et réseau

Le moteur inclut maintenant un premier transport multijoueur TCP client/serveur :

- Hôte multi-clients avec limite configurable et client TCP.
- Protocole JSON versionné, messages limités à 1 Mio.
- Événements de connexion/déconnexion, messages de jeu et erreurs de protocole.
- Envoi d'actions client vers l'hôte et diffusion d'état autoritaire.
- Intégration dans `EngineSession` : `host_multiplayer()`, `join_multiplayer()`, `publish_multiplayer_state()`, `poll_network_events()`, `close_multiplayer()`.

Documentation : [Phase 25 — Multijoueur et réseau](docs/PHASE_25_MULTIPLAYER_NETWORK.md).

**Sécurité :** les actions reçues sont des demandes à valider côté serveur, jamais des modifications de scène appliquées automatiquement. TLS, authentification, matchmaking, prédiction réseau et réplication delta restent à développer. Ne pas exposer ce prototype sur Internet sans protections supplémentaires.


## Phase 26 — Système de plugins et extensions

Mo2-3D Engine dispose maintenant d'un gestionnaire de plugins Python en complément du chargeur natif C++ de la phase 23 :

- Découverte des extensions dans le dossier Plugins de chaque projet.
- Manifeste plugin.json avec identifiant, version, API, point d'entrée, dépendances et activation.
- Cycle de vie on_load, on_enable, on_disable et on_unload.
- Dépendances avec vérification de version exacte, détection des cycles et protection au déchargement.
- API PluginContext pour enregistrer des commandes, des types de composants et des événements.
- Dossier de données propre à chaque plugin.
- Menu Extensions dans l'éditeur : chargement explicite, liste et déchargement des extensions.
- Exemple prêt à adapter dans examples/plugins/hello_world.
- Tests dans tests/test_plugins.py.

Le chargement est volontairement explicite : ouvrir un projet n'exécute pas automatiquement le code tiers. Les plugins Python et C++ ne sont pas isolés et doivent provenir de sources fiables. Le catalogue, les signatures, l'installation/mise à jour automatique, les permissions granulaires et les plages de versions semver restent à développer.

Documentation : [Phase 26 — Système de plugins et extensions](docs/PHASE_26_PLUGIN_SYSTEM.md).


## Phase 28 — Débogueur et profiler

- Nouveau module `mo2_engine/diagnostics.py` : contrôleur de débogage, points d'arrêt source, pause/reprise et pas-à-pas frame par frame.
- Inspection d'un instantané de variables au déclenchement d'un point d'arrêt.
- Profiler des frames et des systèmes : FPS estimés, temps actuel/moyen/maximal, historique borné et suivi mémoire Python facultatif.
- Mesures ajoutées dans le runtime pour physique, plugins, animations, comportements, particules, interface et scripts C#.
- Nouveau dock « Débogueur · Profiler » dans l'éditeur avec commandes de contrôle, ajout de points d'arrêt et statistiques.
- Tests dédiés dans `tests/test_diagnostics.py` et étapes de vérification dans GitHub Actions.

Le pas-à-pas de l'éditeur porte sur les frames. Le hook des points d'arrêt source est disponible pour les VM, mais le langage Mo2-3D et le runtime C# ne sont pas encore entièrement instrumentés instruction par instruction. Le profiler actuel mesure le CPU Python, pas le GPU.


## Phase 33 — Allocateurs mémoire et pools natifs

- `mo2::MemoryArena` fournit un bloc préalloué pour les allocations temporaires, avec alignement contrôlé, capacité, usage, mémoire restante, vérification d'appartenance et remise à zéro.
- `mo2::ObjectPool<T>` fournit un pool à capacité fixe avec construction/destruction d'objets, réutilisation des emplacements et compteurs de capacité.
- Les deux outils sont non copiables et non thread-safe dans cette première version. L'arène refuse les tailles/alignements invalides et ne s'agrandit pas automatiquement ; le pool renvoie `nullptr` lorsqu'il est plein.
- Tests ajoutés dans `native/tests/core_tests.cpp`.
- Détails : [documentation de la phase 33](docs/PHASE_33_MEMORY_ALLOCATORS.md).

Ces primitives ne remplacent pas encore les allocateurs STL du moteur et ne sont pas encore raccordées à tous les systèmes. La synchronisation multi-thread sera traitée dans les phases suivantes.


## Phase 34 — ECS natif (Entity Component System)

- Ajout de `mo2::EcsWorld` et de poignées `EcsEntity` index/génération pour empêcher la réutilisation silencieuse d'identifiants périmés.
- API typée `create`, `destroy`, `valid`, `emplace<T>`, `get<T>`, `has<T>`, `remove<T>`, `entity_count` et `clear`.
- Stockages clairsemés séparés par type de composant ; les composants d'une entité sont supprimés automatiquement à sa destruction.
- Tests ajoutés dans `native/tests/core_tests.cpp`.
- Détails : [documentation de la phase 34](docs/PHASE_34_NATIVE_ECS.md).

Cette première base ECS est mono-thread et ne fournit pas encore d'itération multi-composants, d'ordonnanceur de systèmes, de sérialisation ni de migration de l'ancien modèle `Scene`. Les composants ne garantissent pas des adresses stables lors des rehashs.


## Phase 35 — Scènes, transformations et hiérarchie

- Extension de `mo2::Scene` avec des relations parent/enfant cohérentes et consultables.
- Ajout du rattachement/détachement, du changement de parent et de la prévention des cycles.
- Calcul récursif des matrices monde à partir des transformations locales.
- La destruction d'un parent conserve ses enfants comme racines ; la destruction d'un enfant nettoie son parent.
- Tests ajoutés pour les hiérarchies imbriquées, les matrices composées, les cycles et les destructions.
- Détails : [documentation de la phase 35](docs/PHASE_35_SCENE_HIERARCHY.md).

La matrice monde est calculée à la demande, sans cache. La préservation automatique de la pose monde lors d'un détachement, la migration vers les identifiants ECS et la sérialisation de scène restent à réaliser.


## Phase 36 — Gestion et cache des ressources natifs

- Ajout de `mo2::ResourceManager`, cache générique, thread-safe et séparé par type de ressource.
- Chargement à la demande via un loader fourni par l'appelant, puis réutilisation de la même instance pour un chemin normalisé.
- API de récupération, présence, déchargement ciblé et vidage du cache.
- Statistiques de hits, misses, chargements, déchargements et entrées.
- Tests ajoutés pour la déduplication, les chemins normalisés, les types distincts, le cycle de vie et les compteurs.
- Détails : [documentation de la phase 36](docs/PHASE_36_RESOURCE_MANAGER.md).

Les importeurs et décodeurs de modèles, textures et sons doivent encore être raccordés explicitement. Les loaders s'exécutent sous le verrou du gestionnaire et ne doivent pas rappeler celui-ci.


## Phase 37 — Système d'événements natif

- Ajout de `mo2::EventBus`, un bus C++20 avec abonnements typés, identifiants de souscription, publication et désabonnement.
- Comptage des abonnés par type ou globalement, et suppression de toutes les souscriptions.
- Les callbacks sont invoqués hors du mutex : ils peuvent publier un autre événement ou modifier les abonnements sans deadlock.
- Sémantique de snapshot documentée ; les callbacks concurrents doivent synchroniser leurs propres données partagées.
- Tests ajoutés pour les événements de types distincts, plusieurs abonnés, désabonnement, comptage et publication réentrante.
- Détails : [documentation de la phase 37](docs/PHASE_37_EVENT_SYSTEM.md).

Le bus est pour l'instant une primitive autonome : les événements de physique, scène, animation, réseau et les procédés du langage ne sont pas encore automatiquement connectés.


## Phase 38 — Multithreading et système de tâches natif

- Ajout de `mo2::TaskSystem`, un pool C++20 de workers à taille fixe dans `native/include/mo2/core/task_system.hpp`.
- Soumission de fonctions et d'arguments avec retour d'un `std::future` typé.
- File de tâches synchronisée, workers en attente sur condition variable et compteurs des tâches en attente/en cours.
- `wait_idle()` attend la fin de tous les travaux ; `shutdown()` refuse les nouvelles tâches, termine celles déjà acceptées et rejoint les workers.
- Les exceptions des tâches sont récupérables via `future.get()`.
- Tests ajoutés pour les résultats, arguments, exceptions, arrêt, rejet des soumissions et drainage de la file.
- Détails : [documentation de la phase 38](docs/PHASE_38_TASK_SYSTEM.md).

Le pool constitue une fondation : priorités, dépendances, work-stealing, groupes de tâches et intégration automatique aux systèmes du moteur restent à développer. L'arrêt doit être demandé depuis un thread externe, jamais depuis un worker du même pool.


## Phase 39 — Erreurs, journalisation et configuration natives

- Ajout de `mo2::Error`, `ErrorCode`, `Result<T>` et `Result<void>` pour représenter les succès et erreurs structurés.
- Ajout de `mo2::Logger` : niveaux Trace, Debug, Info, Warning, Error et Critical, seuil configurable et sinks enregistrables/supprimables.
- Ajout de `mo2::ConfigStore` : stockage clé/valeur thread-safe et lecture typée des chaînes, entiers, nombres décimaux et booléens.
- Les erreurs de conversion et les clés absentes sont renvoyées via `Result`.
- Tests ajoutés dans `native/tests/core_tests.cpp`.
- Détails : [documentation de la phase 39](docs/PHASE_39_DIAGNOSTICS_LOGGING_CONFIG.md).

Le logger n'installe aucun sink console/fichier par défaut et la configuration reste en mémoire ; les formats persistants et la configuration hiérarchique sont à venir.


## Phase 40 — Tests complets et benchmarks natifs

- Renforcement des tests du cycle de vie ECS avec 5 000 créations, ajouts de composants, lectures et destructions déterministes, en vérifiant les handles périmés.
- Ajout de microbenchmarks natifs facultatifs pour `MemoryArena`, le cycle de vie ECS et `EventBus`.
- Activation facultative par `-DMO2_BUILD_BENCHMARKS=ON`, avec la cible `mo2_native_benchmarks`.
- Les benchmarks affichent durée, débit indicatif et checksum ; ils ne sont pas exécutés automatiquement dans la CI et ne définissent pas de seuil de performance.
- Détails : [documentation de la phase 40](docs/PHASE_40_TESTS_BENCHMARKS.md).


## Phase 41 — Abstraction du renderer

- Ajout de l'interface native `RenderBackend`, indépendante de l'API graphique, avec cycle de vie, capacités, frame, ressources de maillage/texture et dessin.
- Contrat séparé des structures partagées (`render_types.hpp`) et de l'adaptateur OpenGL (`opengl_render_backend.hpp`) : l'interface neutre ne dépend pas directement de `OpenGLRenderer`.
- Ajout de handles opaques `RenderMeshHandle` et `RenderTextureHandle` pour éviter d'exposer les identifiants GPU propres à un backend.
- Ajout de `OpenGLRenderBackend`, adaptateur autour du renderer OpenGL 3.3 existant, avec suivi et libération des ressources.
- Ajout d'un backend factice dans les tests pour vérifier le contrat sans contexte GPU.
- Documentation : [Phase 41 — Abstraction du renderer](docs/PHASE_41_RENDERER_ABSTRACTION.md).

**Limites :** Vulkan, DirectX 12 et Metal ne sont pas encore implémentés. Les render passes, frame graphs, compute, ray tracing et la synchronisation GPU restent à développer. Le contexte OpenGL doit rester courant pendant l'utilisation et la libération des ressources.


## Phase 42 — Fondation Vulkan

- Ajout de `mo2::VulkanDevice` : création d'instance Vulkan, sélection d'un GPU avec file graphique (GPU discret préféré), création du périphérique logique et récupération de la file.
- Exposition du nom du GPU, de la version Vulkan, de la famille de file graphique et de limites matérielles de base.
- Dépendance au SDK Vulkan isolée dans le fichier source grâce à une interface publique PImpl sans inclusion de `vulkan.h`.
- Détection facultative du SDK avec `MO2_ENABLE_VULKAN` et `find_package(Vulkan QUIET)`. Le projet continue de compiler si le SDK n'est pas installé.
- Tests de l'état initial et du comportement explicite en l'absence du SDK.
- Détails : [Phase 42 — Fondation Vulkan](docs/PHASE_42_VULKAN_FOUNDATION.md).

**Limites :** cette phase prépare et initialise le périphérique Vulkan ; elle ne fournit pas encore de surface/swapchain, pipeline graphique, buffers/images GPU, upload d'assets ou appels de dessin. Ces fonctions arriveront dans les phases de rendu suivantes.


## Phase 43 — Bootstrap Direct3D 12

- Ajout de `DirectX12Device` avec une API publique indépendante des en-têtes Windows.
- Détection et sélection d'un adaptateur DXGI matériel, puis création d'un périphérique D3D12 et d'une file graphique.
- Prise en charge des Feature Levels 12.0 et 11.0 ; échec propre sur les systèmes non Windows.
- Les détails et limites (pas encore de swapchain ni de renderer complet) sont décrits dans [la documentation de la phase 43](docs/PHASE_43_DIRECTX12.md).


## Phase 44 — Bootstrap Metal
- Ajout de `mo2::MetalDevice`, avec interface C++ PIMPL sans types Objective-C dans les headers.
- Initialisation du GPU Metal macOS et création d'une file de commandes.
- Exposition du nom du périphérique et de capacités de base ; échec propre hors macOS.
- CMake active Objective-C++ et lie Foundation/Metal uniquement sur macOS.
- Limites et prochaines intégrations : [documentation phase 44](docs/PHASE_44_METAL.md).


## Phase 45 — Matériaux PBR et variantes de shaders

- Extension de `PbrMaterial` avec modes alpha opaque/masque/transparence, seuil alpha, contrôle des normales, occlusion, émission, double face et matériau non éclairé.
- Validation des nouveaux paramètres pour rejeter les valeurs non finies ou hors limites.
- Ajout des liaisons de textures PBR (couleur, métallique/roughness, normale, occlusion, émission).
- Ajout de `PbrShaderFeatures` et d'un masque de bits stable pour identifier les variantes nécessaires aux backends.
- Tests natifs couvrant matériaux valides/invalides et variantes de fonctionnalités.
- Documentation : [Phase 45 — Matériaux PBR et shaders](docs/PHASE_45_PBR_MATERIALS_SHADERS.md).

**Limite :** cette phase prépare les descriptions et les clés de variantes. Les sources shader réelles, leur compilation et leur intégration à chaque backend GPU restent à réaliser.


## Phase 46 — Éclairage avancé et ombres

- Ajout des réglages validés pour les ombres en cascades (CSM), jusqu'à quatre cascades et résolution configurable.
- Calcul des plans de séparation avec mélange logarithmique/uniforme.
- Choix des filtres d'ombre Hard, PCF 3x3 et PCF 5x5 pour les futurs backends.
- Atténuation des lumières ponctuelles avec chute inverse du carré et transition douce à la portée.
- Tests natifs pour les cascades, les réglages invalides, les lumières désactivées et l'atténuation.
- Documentation : [Phase 46 — Éclairage avancé et ombres](docs/PHASE_46_ADVANCED_LIGHTING_SHADOWS.md).

**Limite :** les passes de rendu des shadow maps et l'illumination globale GPU restent à intégrer aux backends.


## Phase 47 — Terrain, végétation, eau et environnement

- Ajout de `TerrainData` pour les heightmaps, avec validation stricte et échantillonnage bilinéaire des hauteurs.
- Génération CPU d'un maillage de terrain : sommets, normales calculées à partir des pentes, UV normalisés et indices triangulés.
- Génération reproductible d'instances de végétation avec densité, graine, échelle, rotation, pente maximale et plafond d'instances.
- Ajout de réglages validés pour les surfaces d'eau (niveau, couleur, opacité, vagues) et l'environnement (ciel, brouillard, exposition).
- Tests natifs couvrant l'échantillonnage, le maillage, les données invalides, la génération déterministe de végétation et les paramètres d'eau/environnement.
- Documentation : [Phase 47 — Terrain, végétation, eau et environnement](docs/PHASE_47_TERRAIN_VEGETATION_WATER_ENVIRONMENT.md).

**Limites :** cette phase fournit les données et algorithmes CPU. Le rendu GPU, les LOD, le streaming de terrains, l'instanciation GPU de la végétation, la simulation/réflexion de l'eau et la météo restent à réaliser.


## Phase 48 — Particules, effets visuels et post-traitement

- Ajout d'un système CPU de particules à capacité bornée : émission, position, vitesse, gravité, couleur, taille, âge et durée de vie.
- Simulation avec intégration de la gravité, validation du delta et suppression automatique des particules expirées.
- Ajout de réglages de post-traitement : tone mapping (None/Reinhard/ACES), exposition, bloom, vignettage, aberration chromatique et saturation.
- Tests natifs pour la capacité, l'émission, la simulation, l'expiration et la validation des effets.
- Documentation : [Phase 48 — Particules, effets visuels et post-traitement](docs/PHASE_48_PARTICLES_VFX_POSTPROCESS.md).

**Limites :** la simulation est CPU. Le rendu GPU, les collisions, billboards, compute shaders et les passes de post-traitement effectives restent à intégrer aux backends.


## Phase 49 — Optimisation du rendu, instancing et culling

- Ajout de `RenderAabb` et de `RenderFrustum` pour tester les limites monde contre les six plans du volume de vue.
- Ajout du culling CPU conservateur : les objets hors champ sont éliminés, ceux qui touchent un plan sont conservés.
- Ajout de `RenderInstance` et de `build_visible_instance_batches` pour regrouper les instances visibles par maillage et clé de matériau.
- Ajout de statistiques sur les instances entrantes, visibles et éliminées, avec tests CTest dédiés.
- Documentation : [Phase 49 — Optimisation du rendu](docs/PHASE_49_RENDER_OPTIMIZATION.md).

**Limites :** la phase prépare des lots côté CPU. Les buffers d'instances, draw calls instanciés réels, le culling GPU/occlusion, le multi-draw indirect et le LOD restent à intégrer aux backends.


## Phase 50 — Multi-GPU et validation du rendu

- Ajout de `GpuAdapterInfo` pour décrire les adaptateurs graphiques et leurs capacités.
- Ajout de `GpuSelectionPolicy` pour filtrer les GPU selon la mémoire, les textures, les attachments, compute, ray tracing et bindless.
- Ajout de `select_gpu_adapters` : préférence configurable pour les GPU discrets, tri déterministe et sélection limitée au nombre demandé.
- Ajout de `validate_render_capabilities` avec rapport des exigences non satisfaites.
- Tests CTest dédiés à la sélection des adaptateurs et à la validation des capacités.
- Documentation : [Phase 50 — Multi-GPU et validation du rendu](docs/PHASE_50_MULTI_GPU_VALIDATION.md).

**Limites :** la détection physique doit encore être fournie par les backends. Cette phase ne crée pas plusieurs périphériques et ne répartit/synchronise pas encore le rendu entre GPU.


## Phase 51 — Architecture du système physique

- Ajout de l'interface `PhysicsBackend` et de l'identification des backends Builtin, Jolt, PhysX, Bullet et Custom.
- Ajout de `PhysicsBackendCapabilities` pour déclarer les fonctions prises en charge sans les supposer présentes.
- Ajout de `PhysicsWorldDescriptor` et de sa validation (gravité, pas fixe, sous-étapes, solveur et limites).
- Ajout de `BuiltinPhysicsBackend`, adaptateur du `PhysicsWorld` existant avec initialisation, simulation et arrêt explicites.
- Ajout d'une cible CTest dédiée `mo2_physics_backend_tests`.
- Détails : [Phase 51 — Architecture du système physique](docs/PHASE_51_PHYSICS_ARCHITECTURE.md).

**Limites :** Jolt, PhysX et Bullet sont seulement des identifiants d'extension. Les joints, véhicules, cloth, CCD et requêtes spatiales ne sont pas fournis par le backend intégré actuel.


## Phase 52 — Collisions 2D/3D avancées

- Ajout des primitives géométriques `CollisionAabb`, `CollisionSphere`, `CollisionRay` et du résultat `CollisionHit`.
- Ajout des intersections AABB/AABB, sphère/sphère et sphère/AABB, avec normales et profondeurs de pénétration.
- Ajout des raycasts contre les AABB et les sphères, avec point d'impact, normale et paramètre de distance.
- Les requêtes acceptent le mode 2D (plan XY) ou 3D (XYZ).
- Ajout de la cible CTest `mo2_collision_tests`.
- Documentation : [Phase 52 — Collisions 2D/3D avancées](docs/PHASE_52_ADVANCED_COLLISIONS.md).

**Limites :** ces requêtes géométriques ne sont pas encore raccordées au solveur de `PhysicsWorld`. Capsules, OBB, maillages triangulés, CCD et broadphase accéléré restent à développer.


## Phase 53 — Contraintes et articulations physiques

- Ajout de `JointConstraint` avec les types Fixed, Distance, Hinge, Slider et Spring, deux corps, ancrages, axe, limites et paramètres de raideur/amortissement.
- Validation des identifiants, vecteurs, axes et plages numériques.
- Ajout d'une correction positionnelle bornée et pondérée par les inverses de masse pour les ancrages, avec prise en charge des corps statiques.
- Ajout de la cible CTest `mo2_joints_tests`.
- Documentation : [Phase 53 — Contraintes et articulations](docs/PHASE_53_JOINT_CONSTRAINTS.md).

**Limites :** ce premier solveur ne traite que les positions. Les rotations, vitesses, limites angulaires, amortissement dynamique, rupture réelle et intégration dans `PhysicsWorld` restent à faire. Hinge et Slider ne sont pas encore des articulations complètes.


## Phase 54 — Véhicules et simulation de tissus

- Ajout de `VehicleSettings`, `VehicleInput` et `VehicleState` avec accélération, freinage, traînée, résistance au roulement, vitesse maximale et direction selon un modèle cinématique bicycle simplifié.
- Ajout de `ClothSimulation` : grille 3D de particules, intégration de Verlet, gravité, amortissement et contraintes structurelles, diagonales et de flexion.
- Ajout de l'épinglage, du déplacement contrôlé des particules, de la réinitialisation et des validations.
- Ajout de la cible CTest `mo2_vehicle_cloth_tests`.
- Documentation : [Phase 54 — Véhicules et cloth](docs/PHASE_54_VEHICLES_CLOTH.md).

**Limites :** véhicule sans roues/suspensions/collisions physiques ; cloth CPU sans collisions monde/auto-collision/déchirure ni rendu GPU. Ces modules ne sont pas encore connectés au backend physique.


## Phase 55 — Animation squelettique GPU

- Ajout de `GpuSkinningPalette` et de limites configurables pour préparer les matrices de peau dans une palette GPU bornée.
- Ajout de la validation des palettes (taille et matrices finies) et des influences osseuses de chaque sommet (poids et indices).
- Ajout d'un shader de référence GLSL 330 dans `native/shaders/skinning.glsl`, avec quatre influences par sommet.
- Ajout de la cible CTest `mo2_gpu_skinning_tests` et de tests dédiés.
- Détails : [Phase 55 — Animation squelettique GPU](docs/PHASE_55_GPU_SKELETAL_ANIMATION.md).

**Limites :** la palette est préparée côté CPU et le shader est fourni, mais l'upload GPU, le binding des attributs et le dessin skinné ne sont pas encore raccordés au renderer. Les autres backends graphiques ne disposent pas encore de leur pipeline de skinning.


## Phase 56 — Cinématique inverse (IK)

- Ajout d'un solveur FABRIK positionnel pour chaînes d'articulations.
- Racine fixe et longueurs des segments conservées pendant la résolution.
- Paramètres configurables : nombre maximal d'itérations (1 à 256) et tolérance d'erreur.
- Résultat détaillé : positions des joints, itérations, distance à la cible et convergence.
- Ajout de tests CTest dans `mo2_inverse_kinematics_tests`.
- Détails : [Phase 56 — Cinématique inverse](docs/PHASE_56_INVERSE_KINEMATICS.md).

**Limites :** le solveur produit des positions de joints et ne les convertit pas encore en rotations du squelette. Les limites articulaires, pole vectors, collisions et l'intégration directe à l'animateur/éditeur restent à réaliser.


## Phase 57 — Blend Shapes et animation faciale

- Ajout de `BlendShapeDelta` et `BlendShapeTarget` pour décrire les déformations de position et de normale par sommet.
- Ajout de `apply_blend_shapes` pour mélanger plusieurs expressions sur une copie du maillage, avec validation stricte des poids et des données.
- Ajout de `BlendShapeController` pour configurer jusqu'à 256 cibles, régler/lire les poids par nom, réinitialiser les expressions et appliquer le résultat.
- Les normales sont renormalisées ; les UV, couleurs, influences osseuses et indices du maillage sont conservés.
- Ajout de la cible CTest `mo2_blend_shapes_tests`.
- Détails : [Phase 57 — Blend Shapes et animation faciale](docs/PHASE_57_BLEND_SHAPES_FACIAL_ANIMATION.md).

**Limites :** les morph targets doivent être fournis par le code appelant. L'import automatique glTF/FBX, le morphing GPU, les courbes d'animation faciale, le lip-sync et l'intégration directe au renderer restent à réaliser.


## Phase 58 — Navigation 3D avec NavMesh

- Ajout de `mo2::ai::NavMesh`, construit depuis un heightfield `TerrainData` avec triangles praticables.
- Filtrage par pente maximale et hauteur de marche ; graphe de voisinage construit à partir des arêtes partagées.
- Projection de positions sur la surface praticable avec `project_point`.
- Recherche A* sur les polygones avec `find_path`, qui retourne un corridor simplifié par centres de triangles.
- Ajout de `NavMeshSettings`, de la validation des paramètres, de l'accès aux polygones/sommets et du nettoyage.
- Ajout de la cible CTest `mo2_nav_mesh_tests`.
- Détails : [Phase 58 — Navigation 3D avec NavMesh](docs/PHASE_58_NAVMESH_3D.md).

**Limites :** génération depuis les terrains heightfield uniquement ; le funnel, les obstacles dynamiques, l'évitement multi-agent, les liens spéciaux, le streaming et l'intégration à l'ECS/éditeur restent à développer.


## Phase 59 — Perception et mémoire des agents IA

- Ajout de `PerceptionObserver`, `PerceptionTarget` et `PerceptionSettings` pour définir les agents, cibles, équipes, portée et champ de vision.
- Ajout de `PerceptionSystem` : détection selon la portée, le cône de vision et les équipes, avec callback facultatif de visibilité/occlusion.
- Mémorisation temporaire de la dernière position connue d'une cible lorsqu'elle sort du champ de vision ou devient masquée.
- Résultats triés par distance puis identifiant, avec accès par `find`, consultation par `results` et remise à zéro par `clear`.
- Ajout de la cible CTest `mo2_perception_tests` couvrant portée, FOV, équipes, occlusion, mémoire et paramètres invalides.
- Détails : [Phase 59 — Perception et mémoire IA](docs/PHASE_59_AI_PERCEPTION.md).

**Limites :** la liste des cibles et le callback d'occlusion sont fournis par l'appelant. Pas de broadphase spatial, blackboard partagé, GOAP, apprentissage ou intégration automatique à l'ECS.


## Phase 60 — Tests avancés de physique et d'animation

- Ajout de `native/tests/advanced_physics_animation_tests.cpp`, une suite de régression transversale.
- Physique : contact statique/dynamique, identité des contacts, accès au corps, rejet d'un delta invalide et comportement 2D sur l'axe Z.
- Animation : squelette et clip, échantillonnage, skinning CPU, validation de palette GPU, résolution FABRIK et blend shapes.
- Ajout de la cible CTest `mo2_advanced_physics_animation_tests`, liée à `Mo2::NativeCore`, avec C++20, avertissements et assertions actives.
- Documentation : [Phase 60 — Tests avancés de physique et d'animation](docs/PHASE_60_ADVANCED_PHYSICS_ANIMATION_TESTS.md).

**Limites :** cette phase ajoute une suite de validation, pas un nouveau solveur. Les tests GPU ne remplacent pas une validation sur matériel graphique réel ; les fonctions d'animation ne sont pas toutes intégrées automatiquement au runtime.


## Phase 61 — Architecture du compilateur C++

- Ajout de `CompilerContext` en C++20 pour centraliser les fichiers sources, options et diagnostics.
- Identifiants de fichiers et positions source (offset, longueur, ligne, colonne).
- Diagnostics typés avec codes, sévérités, avertissements convertibles en erreurs et plafond d'erreurs.
- Ajout du test CTest `mo2_compiler_architecture_tests`.
- Cette phase ne contient pas encore le lexer, le parser ni la génération de code.
- Détails : [documentation de la phase 61](docs/PHASE_61_CPP_COMPILER_ARCHITECTURE.md).


## Phase 62 — Lexer C++

- Ajout du lexer C++20 qui transforme le texte Mo2-3D en tokens avec leurs positions dans le fichier source.
- Reconnaissance des identifiants, nombres, chaînes, délimiteurs, opérateurs et commentaires `//`, `#`, `///...///`.
- Diagnostics pour les caractères inconnus, les chaînes/blocs non fermés et les exposants numériques incorrects.
- Ajout du test CTest `mo2_lexer_tests`.
- Les mots-clés restent des identifiants à cette étape ; le parser arrive en phase 63.
- Détails : [documentation de la phase 62](docs/PHASE_62_LEXER.md).

## Phase 63 — Parser C++ (analyse syntaxique)

- Ajout de `Parser` et `ParseResult` pour contrôler la structure des instructions Mo2-3D, des commandes à procédés, des définitions de fonctions personnalisées et des blocs.
- Contrôle des parenthèses, crochets, accolades, points-virgules et tokens invalides, avec diagnostics P0000–P0012.
- Ajout du token `$` au lexer pour reconnaître la syntaxe de lecture des variables (`$score`).
- Ajout de la cible CTest `mo2_parser_tests`.
- Le parser reste structurel : l'AST, l'analyse détaillée des expressions, la résolution des noms et les types sont prévus dans les phases suivantes.
- Détails : [documentation de la phase 63](docs/PHASE_63_CPP_PARSER.md).


## Phase 64 — AST C++ (arbre syntaxique abstrait)

- Ajout de `AstNodeKind`, `AstNode`, `Ast` et `AstBuilder` pour construire une représentation arborescente du programme à partir des tokens.
- Classification des affectations, fonctions personnalisées, commandes à procédés, contrôles, blocs, groupes, références de variables, littéraux, opérateurs et ponctuation.
- Conservation des positions sources et diagnostics A0000–A0007.
- Ajout de la cible CTest `mo2_ast_tests`.
- L'AST est structurelle à cette étape : les expressions ne sont pas encore réorganisées en arbre d'opérateurs avec priorité. L'analyse sémantique et l'IR restent à venir.
- Détails : [documentation de la phase 64](docs/PHASE_64_AST.md).


## Phase 65 — Vérification des types et analyse sémantique initiale

- Ajout de `ValueType` (unknown, void, bool, int, float, string), `SymbolInfo`, `TypeCheckResult` et `TypeChecker`.
- Inférence des types des nombres, chaînes, booléens et références `$variable`.
- Suivi des affectations, vérification des variables utilisées avant déclaration et gestion de portées locales dans les blocs.
- Contrôle initial des opérateurs arithmétiques, de concaténation de chaînes, de comparaison et logiques ; promotion numérique int/float.
- Rejet des opérations incompatibles et des réaffectations vers un type incompatible, avec diagnostics T0000–T0009.
- Ajout de la cible CTest `mo2_type_checker_tests`.
- Détails : [Phase 65 — Vérification des types](docs/PHASE_65_TYPE_CHECKING.md).

**Limites :** l'analyse reste limitée à la structure AST actuelle ; la précédence complète des expressions, les paramètres/retours de fonctions, les signatures de procédés, les types complexes et la résolution avancée des noms seront ajoutés ensuite.


## Phase 66 — Résolution des noms, fonctions et portées

- Ajout de `NameResolver`, `ResolvedSymbol`, `SymbolKind` et `NameResolutionResult`.
- Enregistrement préalable des fonctions personnalisées, avec détection des définitions en double.
- Table de symboles des variables et recherche dans les portées lexicales des blocs.
- Vérification des références `$variable`, détection des noms inconnus et des doubles déclarations dans une même portée.
- Reconnaissance des appels correspondant à des fonctions personnalisées connues.
- Ajout des diagnostics N0000–N0005 et de la cible CTest `mo2_name_resolver_tests`.
- Détails : [Phase 66 — Résolution des noms](docs/PHASE_66_NAME_RESOLUTION.md).

**Limites :** les paramètres, signatures et arguments des fonctions, les fonctions intégrées et le registre des procédés seront approfondis dans les étapes suivantes.


## Phase 67 — Représentation intermédiaire (IR)

- Ajout de `IrOpcode`, `IrInstruction`, `IrModule` et `IrBuilder`.
- Conversion des affectations en chargements de constantes/variables, opérations et stockage.
- Première conversion des expressions en instructions linéaires orientées pile, avec classement des opérateurs.
- Instructions dédiées aux appels de fonctions/procédés, aux fonctions et aux blocs de contrôle.
- Conservation des positions sources et diagnostics I0000–I0002.
- Ajout de la cible CTest `mo2_ir_tests`.
- Détails : [Phase 67 — Représentation intermédiaire](docs/PHASE_67_INTERMEDIATE_REPRESENTATION.md).

**Limites :** cette IR n'est pas encore SSA/LLVM ; les blocs de contrôle ne forment pas encore un graphe de flot explicite et les appels restent partiellement représentés.


## Phase 68 — Optimisation intermédiaire

- Ajout de `IrOptimizer`, `OptimizationOptions`, `OptimizationResult` et `OptimizationReport`.
- Ajout des niveaux `None` et `Basic`, avec activation du pliage de constantes.
- Pliage des opérations numériques constantes : calculs arithmétiques, comparaisons, opérateurs logiques et opérations unaires.
- Conservation des opérations non sûres ou inconnues, notamment les divisions par zéro.
- Statistiques sur les instructions avant/après, les constantes pliées et les instructions supprimées.
- Ajout de la cible CTest `mo2_optimizer_tests`.
- Détails : [Phase 68 — Optimisation intermédiaire](docs/PHASE_68_OPTIMIZATION.md).

**Limites :** première passe limitée à l'IR linéaire actuelle ; pas encore de SSA, d'élimination générale du code mort, d'optimisation interprocédurale ou de réorganisation du graphe de contrôle.


## Phase 69 — Génération LLVM IR

- Ajout de `LlvmCodeGenerator`, `LlvmCodegenOptions` et `LlvmCodegenResult`.
- Génération de texte LLVM IR pour le sous-ensemble numérique linéaire de l'IR : constantes, variables, opérations arithmétiques, comparaisons et logique.
- Déclaration des variables globales et prise en charge d'un target triple.
- Diagnostics dédiés pour les constructions non prises en charge ou les erreurs de pile.
- Ajout de la cible CTest `mo2_llvm_codegen_tests`.
- Détails : [Phase 69 — Génération LLVM IR](docs/PHASE_69_LLVM_CODEGEN.md).

**Limites :** la phase produit du texte LLVM IR mais ne lance pas encore les outils LLVM (`llvm-as`, `opt`, `llc`) et ne produit pas de binaire machine. Fonctions, appels, procédures, chaînes et contrôles sont explicitement refusés par cette première tranche.


## Phase 70 — Chaîne de compilation native

- Ajout de `NativeCompiler`, `NativeCompileOptions` et `NativeCompileResult`.
- Génération d'un fichier LLVM IR intermédiaire puis invocation directe de Clang pour produire un exécutable natif, sans shell.
- Prise en charge du target triple, des niveaux d'optimisation `-O0` à `-O3` et des fichiers de liaison fournis par l'appelant.
- Lancement multiplateforme du processus : `_spawnvp` sous Windows et `fork/execvp/waitpid` sous Linux/macOS.
- Diagnostics sur les options, chemins, fichiers intermédiaires et échecs de compilation.
- Correction de l'instruction LLVM de modulo flottant (`frem`).
- Ajout de la cible CTest `mo2_native_compiler_tests`.
- Détails : [Phase 70 — Chaîne de compilation native](docs/PHASE_70_NATIVE_COMPILATION.md).

**Limites :** Clang/LLVM doit être installé séparément. Le runtime C++ n'est pas lié automatiquement : ses bibliothèques doivent être fournies dans `link_inputs`. Seul le sous-ensemble numérique linéaire de la phase 69 peut actuellement être compilé ; les fonctions, appels, procédures, chaînes et contrôles restent à implémenter.


## Phase 71 — Fondations de l'éditeur natif C++

- Ajout de `mo2::editor::EditorDocument` : contenu, chemin, curseur, position ligne/colonne et état modifié.
- Ajout de l'insertion et suppression de texte, ouverture, sauvegarde et sauvegarde sous un nouveau chemin.
- Ajout de `EditorWorkspace` : création, ouverture sans doublon, activation et fermeture de documents avec protection contre la perte des modifications.
- Ajout de la cible CTest `mo2_editor_document_tests`.
- Détails : [Phase 71 — Fondations de l'éditeur C++](docs/PHASE_71_CPP_EDITOR_FOUNDATION.md).

**Limites :** cette phase fournit le noyau documentaire C++, pas encore une interface graphique. Fenêtre, panneaux, coloration syntaxique, autocomplétion et viewport 3D seront développés progressivement dans les phases suivantes.


## Phase 72 — Viewport 3D natif de l'éditeur

- Ajout de `mo2::editor::EditorViewport` : dimensions, caméra, couleur d'effacement et sélection d'entité.
- Redimensionnement avec actualisation du ratio de la caméra et validation des dimensions/couleurs.
- Conversion d'un point écran en rayon pour préparer le picking.
- Construction d'une `ViewportFrame` contenant les entités actives, leurs matrices monde et MVP, ainsi que l'état de sélection.
- Ajout de `Scene::entity_ids()` pour énumérer les entités de manière déterministe, y compris après des suppressions.
- Ajout de la cible CTest `mo2_editor_viewport_tests`.
- Détails : [Phase 72 — Viewport 3D natif](docs/PHASE_72_NATIVE_3D_VIEWPORT.md).

**Limites :** cette phase prépare les commandes/données d'affichage ; elle ne crée pas encore de fenêtre graphique, de widget Qt, de gizmos, de picking par collision ou de draw calls GPU. Le raccordement concret au backend de rendu et à l'interface arrive dans les phases suivantes.


## Phase 73 — Hiérarchie et inspecteur de scène

- Ajout de `mo2::editor::SceneHierarchy`, modèle natif de l'outliner indépendant du toolkit graphique.
- Construction d'une hiérarchie aplatie avec identifiant, parent, profondeur, nom et état actif ; parcours protégé contre les cycles et prise en compte des nœuds orphelins.
- Sélection d'entité et inspection du nom, de l'état actif, du transform local, du parent et du nombre d'enfants.
- Modification du nom, de l'état actif et du transform avec rejet des valeurs non finies.
- Reparentage et détachement via les règles de validation de `Scene`, notamment le refus des cycles.
- Ajout de la cible CTest `mo2_scene_hierarchy_tests`.
- Détails : [Phase 73 — Hiérarchie et inspecteur](docs/PHASE_73_SCENE_HIERARCHY_INSPECTOR.md).

**Limites :** le modèle de données est prêt, mais aucun panneau graphique, glisser-déposer, undo/redo ou inspecteur de composants n'est encore fourni. Les transformations présentées sont locales.


## Phase 74 — Éditeur de matériaux et shaders

- Ajout de `mo2::editor::MaterialDocument` pour éditer un matériau PBR, son nom, ses textures et une source shader facultative.
- Modification contrôlée des propriétés PBR avec validation des plages de valeurs.
- Association de handles de textures opaques et calcul des caractéristiques/masques de variantes shader à partir du pipeline PBR existant.
- Gestion de sources Vertex, Fragment et Compute, avec vérification structurelle minimale des accolades et chaînes.
- Suivi de l'état modifié et d'un compteur de révision, avec marquage comme sauvegardé.
- Ajout de la cible CTest `mo2_material_document_tests`.
- Détails : [Phase 74 — Matériaux et shaders](docs/PHASE_74_MATERIAL_SHADER_EDITOR.md).

**Limites :** pas encore d'interface graphique, de compilation GLSL/HLSL/MSL, de hot reload, d'aperçu GPU, de sérialisation ni de liaison effective des textures au backend. La vérification du code shader est structurelle, pas une compilation.


## Phase 75 — Éditeur de terrain, végétation et environnement

- Ajout de `mo2::editor::TerrainDocument` pour modifier un terrain et centraliser les réglages de végétation, d'eau et d'environnement.
- Ajout d'un pinceau avec modes hausse, aplatissement vers une hauteur cible et lissage local 3×3 à atténuation radiale.
- Ajout de la modification contrôlée des hauteurs, de l'échantillonnage et de la génération d'un maillage CPU de prévisualisation.
- Validation des réglages, suivi de l'état modifié et du compteur de révision.
- Ajout de la cible CTest `mo2_terrain_document_tests`.
- Détails : [Phase 75 — Éditeur de terrain](docs/PHASE_75_TERRAIN_EDITOR.md).

**Limites :** modèle natif sans interface graphique ni aperçu GPU ; pas encore de peinture de textures, d'import/export de heightmaps, de LOD, de streaming ou d'undo/redo.


## Phase 76 — Éditeur d'animation natif

- Ajout de `mo2::editor::AnimationDocument` pour gérer le squelette et les clips d'animation.
- Gestion des clips : sélection, ajout, renommage, suppression, durée, ticks/seconde et boucle.
- Édition des clés de translation, rotation et échelle par os, avec insertion chronologique et remplacement d'une clé au même instant.
- Normalisation des quaternions et validation des données à l'aide du système d'animation squelettique existant.
- Suivi de l'état modifié et du compteur de révision.
- Ajout de la cible CTest `mo2_animation_document_tests`.
- Détails : [Phase 76 — Éditeur d'animation](docs/PHASE_76_ANIMATION_EDITOR.md).

**Limites :** modèle de données C++ sans timeline graphique, aperçu intégré, courbes Bézier, retargeting, undo/redo ni sérialisation dédiée.


## Phase 77 — Éditeur d'interface utilisateur natif

- Ajout de `mo2::editor::UiDocument` et d'un canvas racine 1920×1080.
- Widgets Panel, Label, Button, Image et ProgressBar avec nom, texte, rectangle, couleur, ancrage, visibilité et activation.
- Création, suppression récursive et reparentage des éléments avec protection contre les cycles.
- Métadonnées de layout Absolute, Horizontal et Vertical avec espacement.
- Sélection, suivi des modifications et compteur de révision.
- Validation des dimensions, couleurs, ancres et espacements ; ajout de la cible CTest `mo2_ui_document_tests`.
- Détails : [Phase 77 — Éditeur d'interface](docs/PHASE_77_UI_EDITOR.md).

**Limites :** cette phase fournit le modèle de document C++ et non une interface graphique. Les layouts automatiques, le rendu, les événements, la sérialisation, l'undo/redo et l'intégration aux widgets runtime restent à faire.


## Phase 78 — Éditeur audio natif

- Ajout de `mo2::editor::AudioDocument` pour organiser une session audio en pistes.
- Pistes avec source audio, bus, timing de timeline, volume, pitch, boucle et paramètres spatiaux.
- Opérations de piste : création, suppression, renommage, sélection, mute et solo.
- Cinq bus Master, Music, Sfx, Voice et Ambient avec réglage volume, mute, filtre passe-bas et envoi de réverbération.
- Validation réutilisant les règles du moteur audio, suivi des modifications et compteur de révision.
- Ajout de la cible CTest `mo2_audio_document_tests`.
- Détails : [Phase 78 — Éditeur audio](docs/PHASE_78_AUDIO_EDITOR.md).

**Limites :** modèle de session C++ sans interface graphique, lecture/forme d'onde dans la timeline, décodeur, backend matériel, enregistrement, automation, effets DSP temps réel ou sérialisation.


## Phase 79 — Débogueur et profiler natifs

- Ajout de DebuggerDocument : points d'arrêt par fichier/ligne, activation, désactivation et suppression.
- États de session Detached, Ready, Running et Paused, transitions de base et commandes step into/over/out.
- Ajout de ProfilerDocument : historique de frames CPU/GPU borné, scopes catégorisés et budget de frame.
- Statistiques moyenne/max CPU et GPU, nombre de frames hors budget, capacité réglable et validation des mesures.
- Ajout de la cible CTest mo2_debugger_profiler_document_tests.
- Détails : [Phase 79 — Débogueur et profiler](docs/PHASE_79_DEBUGGER_PROFILER.md).

**Limites :** le débogueur n'est pas connecté à la VM et ses commandes de pas à pas ne pilotent pas l'exécution réelle. Les mesures GPU sont facultatives et doivent être fournies par un backend instrumenté ; pas encore de capture GPU, interface graphique, pile d'appels, inspection de variables ni traces persistantes.


## Phase 80 — Historique, restauration et extensions de l'éditeur

- Historique undo/redo dans EditorDocument avec restauration du texte et du curseur.
- Historique borné configurable, suppression de la branche redo après nouvelle modification et suivi de l'état sauvegardé.
- Chargement et sauvegarde réinitialisent ou mettent à jour le point de référence de l'historique.
- EditorExtensionRegistry enregistre, exécute, interroge et désinscrit des commandes d'extension nommées.
- Ajout de la cible CTest mo2_editor_history_tests.
- Détails : [Phase 80 — Historique et extensions](docs/PHASE_80_HISTORY_EXTENSIONS.md).

**Limites :** pas encore d'auto-save, récupération après crash, format complet de projet, undo global multi-documents, transactions composites ou chargement dynamique/sandbox des extensions.


## Phase 81 — Backend audio PCM natif

- Ajout de PcmAudioClip : stockage PCM flottant entrelacé mono/stéréo et validation des échantillons, canaux et fréquences.
- Ajout de PcmAudioBackend, implémentation concrète de AudioBackend avec enregistrement de clips décodés et gestion des voix (lecture, pause, arrêt, paramètres).
- Mixage logiciel à la demande : interpolation linéaire et changement de fréquence, pitch, gain, panoramique, filtre passe-bas, boucle, sorties mono/stéréo et limitation des crêtes.
- Refus de supprimer un clip encore utilisé ; suppression automatique des voix arrivées en fin de lecture.
- Ajout de la cible CTest mo2_pcm_audio_backend_tests.
- Détails : [Phase 81 — Backend audio PCM natif](docs/PHASE_81_PCM_AUDIO_BACKEND.md).

**Limites :** l'hôte doit fournir des échantillons PCM déjà décodés et appeler mix() depuis son callback audio. Aucun périphérique Windows/macOS/Linux n'est ouvert automatiquement ; WAV/MP3/OGG/FLAC, streaming disque, enregistrement, réverbération DSP et accès concurrent restent à intégrer.


## Phase 82 — Réplication réseau optimisée

- Ajout de ReplicatedEntityState : état d'entité horodaté, séquencé, avec transform et vélocité.
- Ajout de deltas de champs quantifiés : seules les positions, rotations, échelles et vélocités modifiées sont encodées.
- Ajout de make_delta/apply_delta avec contrôle de baseline, d'identité d'entité et d'ordre des séquences.
- Ajout de SnapshotBuffer : historique borné par entité, rejet des snapshots hors ordre et interpolation temporelle.
- Ajout de ClientPrediction : prédiction des déplacements locaux, acquittement des commandes et rejeu après réconciliation serveur.
- Ajout de la cible CTest mo2_replication_tests.
- Détails : [Phase 82 — Réplication réseau optimisée](docs/PHASE_82_NETWORK_REPLICATION.md).

**Limites :** cette couche ne transporte pas elle-même les paquets et n'est pas encore reliée au TCP de la phase 25. Pas encore de sérialisation binaire, chiffrement, compression de paquets, gestion d'intérêt, interpolation quaternion, extrapolation, compensation de latence, autorité serveur ou anti-triche.


## Phase 83 — Sessions serveur dédiées et autorité

- Ajout de `mo2::net::DedicatedServerSession` pour gérer les connexions logiques, la limite de clients et la déconnexion.
- Enregistrement d'entités répliquées avec un propriétaire client et suppression des entités appartenant à un client déconnecté.
- Validation des entrées client : propriétaire connecté, ticks strictement croissants, valeurs finies et déplacement inférieur à la limite configurée.
- Application autoritaire des déplacements acceptés et incrément de la séquence de l'entité.
- Mise à jour d'état serveur avec vérification de séquence et d'horodatage.
- Production d'instantanés complets déterministes, triés par identifiant, pour chaque client connecté.
- Ajout de la cible CTest `mo2_dedicated_server_tests`.
- Détails : [Phase 83 — Serveur dédié](docs/PHASE_83_DEDICATED_SERVER.md).

**Limites :** cette phase fournit un gestionnaire logique de sessions, pas un processus serveur exécutable. Aucun socket n'est ouvert et le gestionnaire n'est pas encore relié au protocole TCP JSON de la phase 25. Les instantanés restent en mémoire, sans sérialisation ni diffusion réseau. Pas encore de heartbeat, matchmaking, persistance, TLS, anti-triche robuste ou simulation physique serveur intégrée.


## Phase 84 — Sauvegarde et chargement des parties

- Ajout de `mo2::save::SaveGameData`, `SaveGameEntity` et de limites de validation configurables.
- Capture des entités d'une scène : noms, état actif, transforms locaux, parenté, titre de sauvegarde et temps de jeu.
- Validation des identifiants uniques, références parentales, cycles, tailles de chaînes et valeurs numériques finies.
- Format texte versionné `MO2SAVE 1`, avec chaînes protégées et précision flottante préservée.
- Sauvegarde via fichier temporaire puis renommage ; chargement dans un objet temporaire avant validation complète.
- Restauration dans une nouvelle scène avec reconstruction de la hiérarchie et remappage des identifiants.
- Ajout de la cible CTest `mo2_save_game_tests`.
- Détails : [Phase 84 — Sauvegarde et chargement](docs/PHASE_84_SAVE_GAME.md).

**Limites :** la sauvegarde couvre les entités, transforms et hiérarchie, pas les ressources externes, composants arbitraires, inventaires, variables de gameplay, états physiques, scripts ou audio. Les identifiants sont remappés à la restauration ; les références externes doivent être adaptées. Format non chiffré et non compressé. Le renommage du fichier temporaire peut échouer si le système refuse de remplacer une sauvegarde existante ; aucun remplacement destructif de secours n'est effectué.


## Phase 85 — Interface utilisateur native en jeu

- Ajout de `mo2::ui::UiRuntime`, moteur d'exécution qui transforme le document UI de la phase 77 en commandes de dessin ordonnées.
- Résolution des ancres et calcul réel des layouts Absolute, Horizontal et Vertical.
- Adaptation des coordonnées au viewport et production de commandes avec widget, rectangle, couleur, texte et état activé.
- Gestion du survol, de la pression et du relâchement du pointeur ; génération d'événements Click sur les boutons valides.
- Propagation de la visibilité et de l'activation des conteneurs parents.
- Ajout de la cible CTest `mo2_ui_runtime_tests`.
- Détails : [Phase 85 — Runtime UI](docs/PHASE_85_UI_RUNTIME.md).

**Limites :** les commandes sont prêtes à être consommées par un renderer, mais aucun backend graphique ne les dessine encore. Pas de rendu de polices/images, clipping GPU, clavier/manette, focus, accessibilité, animations, data binding gameplay, thèmes ou callbacks de scripts automatiques.


## Phase 86 — Streaming des ressources et des mondes

- Ajout de `mo2::resources::ResourceStreamingManager` pour lire les ressources progressivement par chunks via un fournisseur injectable.
- File d'attente avec priorités et ordre FIFO stable ; budget d'octets par appel à `pump()`.
- États Queued, Streaming, Ready, Failed et Cancelled, suivi des offsets et diagnostics.
- Limites configurables par ressource, mémoire résidente et nombre de requêtes.
- Déduplication des chemins actifs, annulation, libération explicite et validation des chemins relatifs contre les traversées de répertoires.
- Ajout de la cible CTest `mo2_resource_streaming_tests`.
- Détails : [Phase 86 — Streaming des ressources](docs/PHASE_86_RESOURCE_STREAMING.md).

**Limites :** l'orchestrateur est synchrone et le fournisseur de lecture doit être fourni par l'hôte. Aucun backend disque/archives/réseau, décodage de ressources, upload GPU, éviction LRU ou streaming spatial de cellules de monde n'est encore intégré.


## Phase 87 — Sécurité et politique de confiance des plugins

- Ajout de `mo2::plugins::PluginSecurityPolicy` avec refus par défaut.
- Validation des identifiants et canonicalisation des chemins ; les bibliothèques situées hors du répertoire de confiance sont rejetées.
- Autorisation explicite des capacités via une allowlist.
- Vérification SHA-256 obligatoire par défaut, déléguée à un callback fourni par l'hôte.
- Ajout de la cible CTest `mo2_plugin_security_tests`.
- Détails : [Phase 87 — Sécurité des plugins](docs/PHASE_87_PLUGIN_SECURITY.md).

**Limites :** la politique doit être appelée par l'hôte avant le chargement ; elle ne remplace pas automatiquement PluginManager. Le callback doit effectuer le vrai calcul SHA-256. Aucun système de signature, révocation, sandbox OS ou isolation de processus n'est fourni ; les plugins natifs restent exécutés dans le processus du moteur.


## Phase 88 — Runtime de scripting et extensions natives

- Ajout de `mo2::scripting::ScriptValue` et de `ScriptRuntime` pour enregistrer, appeler et retirer les fonctions natives par module.
- Contrôle des arguments, tailles de chaînes, valeurs numériques finies et exceptions.
- Ajout d'un contexte d'exécution avec budget d'étapes coopératif.
- Ajout de la cible CTest `mo2_script_runtime_tests`.
- Détails : [Phase 88 — Runtime de scripting](docs/PHASE_88_SCRIPT_RUNTIME.md).

**Limites :** ce runtime ne compile ni n'interprète encore les fichiers source Mo2 et n'est pas relié à l'IR. Le budget est coopératif et ne peut pas interrompre un callback natif bloquant ou non coopératif ; pas encore de VM bytecode, garbage collector, sandbox ou bridge Python/C# automatique.


## Phase 89 — Catalogue et dépendances des ressources

- Ajout de `mo2::assets::AssetCatalog` pour enregistrer les ressources du projet avec des identifiants stables calculés à partir des chemins relatifs.
- Métadonnées par ressource : chemin source, type, dépendances et révision.
- Validation des chemins/types, limites configurables et détection des collisions d'identifiants.
- Graphe de dépendances avec déduplication, refus des références inconnues et des cycles, puis calcul de l'ordre d'import (dépendances d'abord).
- Suppression refusée tant qu'une autre ressource dépend de l'asset.
- Ajout de la cible CTest `mo2_asset_catalog_tests`.
- Détails : [Phase 89 — Catalogue des ressources](docs/PHASE_89_ASSET_CATALOG.md).

**Limites :** catalogue en mémoire uniquement ; pas encore de persistance, surveillance de fichiers, hash de contenu, décodage de médias ou orchestration automatique des importers OBJ/Assimp.


## Phase 90 — Tests d'intégration transversaux

- Ajout de `native/tests/integration_tests.cpp` et de la cible CTest `mo2_integration_tests`.
- Scénario commun couvrant EngineRuntime (cycle de vie, scène, frame), AssetCatalog (ressources et dépendances), ResourceManager (chargement/cache/déchargement) et ScriptRuntime (enregistrement et appel natif).
- Vérification de l'ordre de dépendances texture → matériau → modèle et du comportement du cache.
- Détails : [Phase 90 — Tests d'intégration](docs/PHASE_90_INTEGRATION_TESTS.md).

**Limites :** ce premier test transversal ne couvre pas exhaustivement tous les modules, ne lance pas de renderer matériel, ne lit pas de véritables médias et n'exécute pas encore du code source Mo2. Les plateformes et architectures seront vérifiées dans les phases suivantes.


## Phase 91 — Validation native Windows / MSVC

- Ajout du workflow `.github/workflows/windows-native.yml` dédié à la compilation du moteur C++20 avec Visual Studio 2022 / MSVC sur Windows Server 2022.
- Matrice de compilation x64 en configurations Debug et Release.
- Activation de tous les tests natifs CTest et des avertissements ; Vulkan et Assimp optionnels désactivés pour isoler la validation MSVC de base.
- Déclenchement ciblé sur les changements CMake/natifs, plus lancement manuel.
- Détails : [Phase 91 — Validation Windows MSVC](docs/PHASE_91_WINDOWS_MSVC.md).

**Limites :** la phase valide le pipeline x64 lorsqu'il aura été exécuté ; elle ne couvre pas ARM64, les builds Linux/macOS, les installateurs ni les SDK optionnels. Le statut réel du workflow est à confirmer après le push.


## Phase 92 — Validation native Linux

- Ajout du workflow `.github/workflows/linux-native.yml` pour compiler le moteur C++20 sur Ubuntu 24.04 x64.
- Matrice de quatre builds : GCC/Clang en Debug/Release.
- Compilation CMake/Ninja avec avertissements activés et exécution de la suite CTest.
- Vulkan et Assimp optionnels désactivés pour isoler la validation Linux de base.
- Détails : [Phase 92 — Validation Linux](docs/PHASE_92_LINUX.md).

**Limites :** la matrice cible Linux x64 et ne valide pas encore ARM64 ni les SDK optionnels. Les résultats restent à confirmer par GitHub Actions après le push.


## Phase 94 — Validation native x64 / ARM64

- Ajout de `mo2_architecture_tests`, qui identifie l'architecture CPU du binaire (x86_64/AArch64 et familles reconnues), affiche la largeur des pointeurs et refuse les architectures inconnues ou non 64 bits.
- Ajout du workflow `.github/workflows/architecture-native.yml` : runners Linux x64 et ARM64 natifs, configurations Debug/Release, vérification de `uname -m`, compilation CMake et exécution CTest.
- Détails : [Phase 94 — Compatibilité x64 / ARM64](docs/PHASE_94_ARCHITECTURES.md).

**Limites :** la matrice ARM64 dédiée couvre Linux ; elle ne valide pas encore Windows/macOS ARM64, les SDK optionnels ni les performances comparatives. Les résultats restent à confirmer par GitHub Actions.


## Phase 96 — Exporter un jeu autonome

```sh
python -m pip install pygame==2.6.1 pyinstaller
python tools/export_game.py mon_jeu.txt --name MonJeu --output builds/standalone
```

Le résultat est une archive ZIP spécifique à la plateforme, contenant l'exécutable PyInstaller, `mon_jeu.txt`, une notice et un manifeste. Le workflow manuel `.github/workflows/standalone-games.yml` génère les archives Windows, Linux et macOS. Voir [la documentation de la phase 96](docs/PHASE_96_STANDALONE_GAMES.md).


## Phase 97 — Optimisation mesurée et benchmarks reproductibles

- Renforcement du microbenchmark natif existant pour MemoryArena, ECS et EventBus : passe d'échauffement, plusieurs mesures et statistiques minimum/médiane/maximum.
- Ajout des options `--iterations`, `--rounds` et `--csv`, avec validation des paramètres et vérification de stabilité des checksums.
- Ajout du workflow `.github/workflows/native-benchmarks.yml` qui compile en Release et exécute un smoke benchmark sur Ubuntu.
- Guide reproductible : [Phase 97 — Benchmarks](docs/PHASE_97_BENCHMARKS.md).

**Limites :** mesures indicatives, sensibles à la machine et à la toolchain ; pas de seuil de performance CI, pas de benchmark GPU/rendu réel et aucun gain chiffré revendiqué. La compilation multiplateforme complète reste la phase 100.


## Phase 98 — Renforcement de la sécurité et de la stabilité

- Durcissement de la politique des plugins natifs : identifiants ASCII stricts, limites sur le nombre et la taille des capacités, validation de leur syntaxe et refus des capacités inconnues ou dupliquées.
- Vérification des chemins canonisés dans la racine de confiance et traitement sûr des exceptions du vérificateur SHA-256.
- Extension de `mo2_plugin_security_tests` : identifiants invalides, capacités malformées/surdimensionnées, chemins externes et liens symboliques, empreintes et exceptions.
- Ajout du workflow ciblé `.github/workflows/plugin-security.yml` sur Ubuntu, Windows et macOS.
- Détails : [Phase 98 — Sécurité et stabilité](docs/PHASE_98_SECURITY_STABILITY.md).

**Limites :** la politique doit encore être appelée explicitement avant `PluginManager::load` ; elle ne sandboxe pas les extensions natives et ne supprime pas toutes les courses TOCTOU. Le vérificateur SHA-256 reste fourni par l'appelant.


## Phase 99 — Documentation et kit SDK

- Référence du langage V1.0.4 : [syntaxe et exemples](docs/LANGUAGE_REFERENCE.md).
- Guide de démarrage et export : [SDK getting started](docs/SDK_GETTING_STARTED.md).
- Kit de projet prêt à copier : [sdk/](sdk/README.md).
- Index de la documentation : [docs/INDEX.md](docs/INDEX.md).
- Le kit SDK actuel cible le runtime interprété Python/Pygame ; il ne constitue pas encore une API C++ stable.


## Phase 100 — Validation finale multiplateforme

- Workflow de validation Windows, Linux et macOS sur Python 3.12 et C++20.
- Exécution de la suite Python, compilation de toutes les cibles natives et suite complète CTest.
- Génération d'archives CPack ZIP (Windows) et TGZ (Linux/macOS), publiées comme artefacts GitHub Actions.
- Les SDK Vulkan et Assimp optionnels sont désactivés dans cette matrice portable.
- La réussite de la phase dépend des résultats réels de GitHub Actions ; l'ajout du workflow seul ne constitue pas une validation réussie.
- Détails : [documentation de la phase 100](docs/PHASE_100_FINAL_VALIDATION.md).
