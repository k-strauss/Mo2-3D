# Référence du langage Mo2-3D V1.0.4

## Fichier et lancement

Le runtime V1 lit le fichier `mon_jeu.txt` placé à côté de `interpreteur.py` (ou à côté de l'exécutable PyInstaller). Lancement depuis les sources :

```sh
python -m pip install -r requirements.txt
python interpreteur.py
```

Le runtime V1 est Python 3.12 avec Pygame. Cette référence décrit le langage interprété par ce runtime ; elle ne prétend pas que chaque instruction est déjà prise en charge par le compilateur natif C++.

## Forme d'une instruction

Une instruction simple suit la forme :

```text
fonction : procede1=valeur, procede2=valeur;
```

Les paramètres sont séparés par des virgules et utilisent `nom=valeur`. Les instructions simples se terminent par un point-virgule. Les noms de paramètres et les fonctions doivent correspondre aux commandes reconnues par l'interpréteur.

## Variables et expressions

L'affectation utilise `<<`, et la lecture d'une variable utilise le préfixe `$` :

```text
score << 0;
bonus << 10;
score << $score + $bonus;
nom << "Aventurier";
message << "Bonjour " + $nom;
```

Les valeurs booléennes s'écrivent `true` et `false`. Les expressions numériques peuvent utiliser les opérateurs arithmétiques pris en charge par l'interpréteur. Les chaînes sont délimitées par des guillemets doubles.

## Commentaires

```text
// commentaire sur une ligne
score << 0; // commentaire après une instruction
///
Commentaire sur plusieurs lignes.
///
```

Les lignes commençant par `#` sont également conservées comme commentaires historiques. Les marqueurs de commentaire placés dans une chaîne entre guillemets restent du texte.

## Conditions

Les blocs utilisent des accolades. Les conditions acceptent les comparaisons `==`, `!=`, `>`, `>=`, `<`, `<=` et les opérateurs logiques `&&`, `||`.

```text
if : $score>=100 {
    message << "Bravo";
} else if : $life==0 || $timer==0 {
    message << "Game Over";
} else {
    message << "Continue";
}
```

Les variables lues dans une condition doivent être préfixées par `$`.

## Boucles

```text
while : $score<10 {
    score << $score + 1;
}

repeat : times=3 {
    score << $score + 1;
}

for : name=etoile$i, from=0, to=5, step=1 {
    star : px=100, py=100, x=30, y=30, name=etoile$i;
}
```

- `while` répète tant que la condition est vraie.
- `repeat` répète le nombre de fois indiqué.
- `for` utilise une borne finale exclusive : avec `from=0, to=5`, les indices vont de 0 à 4.
- `break` quitte la boucle courante et `continue` passe à l'itération suivante.
- Les boucles `while`, `for` et `repeat` sont limitées à 10 000 tours par exécution de boucle.

## Tâches périodiques

```text
every : seconds=1 {
    timer << $timer - 1;
}
```

Le bloc est exécuté selon l'intervalle exprimé en secondes pendant le jeu.

## Exemple minimal de scène

```text
window : x=800, y=600, title=Mon_Jeu, color=white;
game : fps=60, fullscreen=false;

score << 0;
message << "Bienvenue";

background : color=blue, opacity=100, layer=0;
square : px=100, py=120, x=80, y=80, color=orange, name=joueur;
text : px=20, py=20, content=$message, color=black, size=24;
```

## Figures et commandes de jeu

Le runtime distingue notamment les figures planes 2D, les solides 3D et les effets de particules. Le dépôt fournit des exemples dans la constante `EXEMPLE` de `interpreteur.py` et dans le README principal. Les commandes de fenêtre, scène, texte, mouvement, joueur, physique, caméra, lumière, son, événements et animations ont chacune leurs paramètres attendus.

Ne pas supposer qu'un paramètre arbitraire sera accepté : utiliser les exemples du dépôt comme référence pour les noms de fonctions et procédés.

## Diagnostics et limites

- Une instruction inconnue ou un procédé invalide peut provoquer une erreur d'interprétation.
- Les fonctions personnalisées évoquées dans le README ne signifient pas que le runtime V1 expose une VM générale avec définition de fonctions arbitraires.
- Les fonctionnalités du cœur natif C++20 et le langage V1 Python/Pygame sont deux couches distinctes.
- Le compilateur natif actuel ne couvre qu'un sous-ensemble numérique linéaire ; voir [phase 69](PHASE_69_LLVM_CODEGEN.md) et les documents des phases 61–70.
