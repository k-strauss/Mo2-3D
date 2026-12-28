import os
import sys
import re
import ast
import math
import json
import random
import time
try:
    import pygame
except ImportError:
    pygame = None

from mo2_engine.hardening import resolve_safe_path

# ============================================================
# Mo2-3D - INTERPRETEUR V1.0.4
#
# DEUX FAMILLES DE FONCTIONS A FIGURE :
# PLANES (2D) : px, py, x, y obligatoires.
# SOLIDES (3D) : px, py, pz, x, y, z obligatoires.
# Les procedes obligatoires peuvent etre dans n’importe quel ordre.
# Les autres procedes autorises sont facultatifs.
# Syntaxe : fonction : procede1=valeur, procede2=valeur, ...;
# ============================================================

LARGEUR = 800
HAUTEUR = 600
FPS = 60
TAILLE_PAR_DEFAUT = 50
COULEUR_PAR_DEFAUT = "white"
FOCALE = 400

FONCTIONS_PLANES = ("square", "rectangle", "circle", "oval", "triangle", "diamond", "pentagon", "hexagon", "octagon", "trapezoid", "parallelogram", "star", "heart", "cross", "arrow", "line")
FONCTIONS_SOLIDES = ("cube", "box", "sphere", "oval3d", "pyramid", "cylinder", "cone", "prism", "diamond3d", "capsule", "torus", "star3d", "heart3d", "cross3d", "arrow3d", "platform")
FONCTIONS_PARTICULES = ("fire", "smoke", "explosion", "spark", "magic", "rain", "snow", "dust", "water", "energy")
TOUTES_LES_FONCTIONS = FONCTIONS_PLANES + FONCTIONS_SOLIDES + FONCTIONS_PARTICULES
COULEURS_PARTICULES = {"fire":"orange","smoke":"gray","explosion":"orange","spark":"yellow","magic":"purple","rain":"deepskyblue","snow":"white","dust":"tan","water":"blue","energy":"cyan"}
EXTENSIONS_IMPORT = {".png":"image",".jpg":"image",".jpeg":"image",".bmp":"image",".gif":"image",".wav":"audio",".ogg":"audio",".mp3":"audio",".json":"json",".obj":"model3d",".glb":"model3d",".gltf":"model3d",".fbx":"model3d"}
IMPORTS_RESSOURCES = {}
DOSSIER_JEU_ACTUEL = os.path.dirname(os.path.abspath(__file__))

EXEMPLE = """# Mo2-3D V1.0.4 - TROIS FAMILLES DE FONCTIONS ET COMMANDES DU JEU
# Syntaxe : fonction : procede=valeur, procede=valeur;
# px/py/pz = position ; x/y/z = dimensions. Les figures planes n'utilisent ni z ni pz.

# FAMILLE 1 : FIGURES PLANES 2D
square : px=30, py=40, x=50, y=50, name=carre1;
rectangle : px=100, py=40, x=180, y=50, color=red, border=blue, borderSize=3, round=12, name=plateforme2d;
circle : px=320, py=40, x=60, y=60, color=pink, opacity=90, shadow=true, name=balle1;
oval : px=410, py=40, x=90, y=50, fill=false, border=purple, name=ovale1;
triangle : px=520, py=40, x=70, y=60, color=green, rotation=15, name=triangle1;
diamond : px=610, py=40, x=60, y=60, color=blue, name=diamant1;
pentagon : px=30, py=130, x=60, y=60, color=orange, name=pentagone1;
hexagon : px=110, py=130, x=60, y=60, color=yellow, name=hexagone1;
octagon : px=190, py=130, x=60, y=60, color=purple, name=octogone1;
trapezoid : px=270, py=130, x=80, y=60, color=green, name=trapeze1;
parallelogram : px=370, py=130, x=80, y=60, color=blue, name=parallelogramme1;
star : px=470, py=130, x=70, y=70, color=yellow, layer=2, name=etoile1;
heart : px=560, py=130, x=70, y=70, fill=false, border=red, name=coeur1;
cross : px=650, py=130, x=60, y=60, color=pink, name=croix1;
arrow : px=30, py=230, x=90, y=50, color=black, name=fleche1;
line : px=150, py=250, x=600, y=4, color=black, name=ligne1;

# FAMILLE 2 : FIGURES SOLIDES 3D
cube : px=40, py=330, pz=40, x=50, y=50, z=50, color=green, rotationY=35, light=true, name=joueur1;
box : px=120, py=330, pz=60, x=80, y=50, z=60, color=blue, name=boite1;
sphere : px=230, py=330, pz=80, x=60, y=60, z=60, color=pink, opacity=90, shadow=true, name=sphere1;
oval3d : px=310, py=330, pz=60, x=70, y=50, z=40, color=orange, name=ovale3d1;
pyramid : px=400, py=330, pz=50, x=70, y=60, z=70, wireframe=true, border=black, name=pyramide1;
cylinder : px=490, py=330, pz=50, x=50, y=80, z=50, color=purple, name=cylindre1;
cone : px=560, py=330, pz=50, x=50, y=80, z=50, color=yellow, name=cone1;
prism : px=630, py=330, pz=50, x=60, y=60, z=60, color=green, name=prisme1;
diamond3d : px=40, py=430, pz=50, x=60, y=70, z=60, color=blue, name=diamant3d1;
capsule : px=120, py=430, pz=50, x=40, y=80, z=40, name=personnage1;
torus : px=200, py=430, pz=50, x=70, y=70, z=30, color=orange, name=anneau1;
star3d : px=290, py=430, pz=50, x=70, y=70, z=20, color=yellow, name=etoile3d1;
heart3d : px=380, py=430, pz=50, x=60, y=60, z=20, color=red, name=coeur3d1;
cross3d : px=460, py=430, pz=50, x=60, y=60, z=20, color=red, name=croix3d1;
arrow3d : px=540, py=430, pz=50, x=80, y=40, z=20, color=black, name=fleche3d1;
platform : px=0, py=550, pz=0, x=800, y=20, z=200, color=green, name=sol1;
cube : px=600, py=430, pz=50, x=50, y=50, z=50, color=red, name=ennemi1;

# FAMILLE 3 : PARTICULES
fire : name=feuDemo, px=680, py=420, count=18, color=orange, size=5, life=55, spread=25;
smoke : name=fumeeDemo, px=680, py=410, count=8, color=gray, speed=1, life=80;

# IMPORTS (exemples à décommenter si les fichiers existent)
# import images/personnage.png;
# import donnees.json;

# COMMANDES : FENETRE ET JEU
window : x=800, y=600, title=Mon_Jeu, color=white;
game : fps=60, fullscreen=false;

# COMMANDES : FOND ET SCENE
background : color=blue, opacity=100, layer=0;
grid : px=0, py=0, x=800, y=600, size=50, color=gray, borderSize=1, visible=false;

# COMMANDES : TEXTE ET INTERFACE
text : px=20, py=20, content=$score, color=black, size=30, name=scoreTexte;
button : px=300, py=250, x=200, y=50, content=Jouer, color=green, border=black, round=15, size=24, name=boutonJouer;
bar : px=20, py=70, x=200, y=20, value=80, max=100, color=red, border=black, name=barreVie;

# COMMANDES : MOUVEMENT AUTOMATIQUE
move : target=balle1, vx=2, vy=0, vz=0;
bounce : target=etoile1, vx=3, vy=3;
rotate : target=coeur1, speed=2;
follow : target=ennemi1, with=joueur1, speed=2;
patrol : target=ennemi1, px=100, py=100, x=300, y=0, speed=2;

# COMMANDES : JOUEUR ET CONTROLES
player : target=joueur1, speed=5, keys=arrows;
jump : target=joueur1, power=12, key=space, gravity=true;
click : target=boutonJouer, action=start;
mouse : target=etoile1, follow=false;

# COMMANDES : PHYSIQUE ET COLLISIONS
gravity : target=joueur1, power=0.2, direction=down;
collision : target=joueur1, with=sol1;
solid : target=sol1;
physics : target=balle1, bounce=80, friction=10, mass=1;

# COMMANDES : CAMERA
camera : follow=joueur1, zoom=100, speed=5;
shake : power=5, time=20;

# COMMANDES : LUMIERE
light : px=400, py=100, pz=50, color=yellow, power=100, name=soleil;
ambient : color=white, power=50;

# COMMANDES : SON
sound : file=jump, volume=50, loop=false, name=sonSaut;
music : file=theme, volume=30, loop=true;

# VARIABLES - MEMOIRE DU JEU
score << 0;
life << 3;
timer << 60;
vitesse << 5;
pieces << 0;
aLaCle << false;
gameOver << false;
message << "Ramasse les etoiles";
nomJoueur << "Kayron";
couleurJoueur << "red";
lettre << "a";
bonus << 10;

# ADDITION DE CARACTERES ET DE TEXTE
mot << $lettre + "bc";
messageConcat << "Bonjour " + $nomJoueur;
messageScore << "Score : " + $score;
messageMixte << "bonjour" + 10;
messageBooleen << "Cle : " + $aLaCle;
resultatTexte << "2" + "3";
resultatNombre << 2 + 3;
messageParentheses << "Score apres bonus : " + ($score + 10);

# Calculs :
# score << $score + 10;
# vie << $vie - 1;
# score << $score + $bonus;

# COMMANDES : EVENEMENTS ET CONDITIONS
ifTouch : target=joueur1, with=etoile1, action=hide, score=10, sound=sonSaut;
ifClick : target=boutonJouer, action=start;
ifKey : key=space, target=joueur1, action=jump;
ifScore : value=100, action=win;
ifTimer : value=0, action=gameover;
spawn : target=etoile1, px=random, py=random, time=60;
destroy : target=ennemi1, time=120;

# COMMANDES : ANIMATIONS
blink : target=etoile1, speed=10;
pulse : target=coeur1, size=20, speed=5;
fade : target=scoreTexte, opacity=0, time=60;
animate : target=joueur1, x=100, y=0, time=60, loop=true;
"""


def dossier_du_programme():
    if getattr(sys, "frozen", False):
        return os.path.dirname(os.path.abspath(sys.executable))
    return os.path.dirname(os.path.abspath(__file__))


DOSSIER = dossier_du_programme()
FICHIER_JEU = os.path.join(DOSSIER, "mon_jeu.txt")


def creer_fichier_exemple_si_absent():
    if not os.path.exists(FICHIER_JEU):
        with open(FICHIER_JEU, "w", encoding="utf-8") as fichier:
            fichier.write(EXEMPLE)
        print("mon_jeu.txt a ete cree avec un exemple.")



MEMOIRE_INITIALE = {}
ERREURS_VARIABLES_AFFICHEES = set()
FONCTIONS_APPEL = {}
APPELS_FONCTIONS_EN_COURS = 0
MAX_APPELS_FONCTIONS = 10000

PREFIXE_VARIABLE_DOLLAR = "__mo2dollar_"


def remplacer_variables_dollar(expression):
    """Transforme $nom en identifiant interne, sans toucher aux textes entre guillemets."""
    resultat = []
    index = 0
    dans_texte = False
    echappe = False
    while index < len(expression):
        caractere = expression[index]
        if dans_texte:
            resultat.append(caractere)
            if echappe:
                echappe = False
            elif caractere == "\\":
                echappe = True
            elif caractere == '"':
                dans_texte = False
            index += 1
            continue
        if caractere == '"':
            dans_texte = True
            resultat.append(caractere)
            index += 1
            continue
        if caractere == "'":
            raise ValueError("guillemets simples interdits. Utilise des guillemets doubles.")
        if caractere == "$":
            correspondance = re.match(r"\$([A-Za-z_][A-Za-z0-9_]*)", expression[index:])
            if not correspondance:
                raise ValueError("le signe $ doit etre suivi d'un nom de variable")
            resultat.append(PREFIXE_VARIABLE_DOLLAR + correspondance.group(1))
            index += len(correspondance.group(0))
            continue
        resultat.append(caractere)
        index += 1
    return "".join(resultat)


def nom_variable_dollar(identifiant):
    """Retourne le nom public d'un identifiant interne, ou None."""
    if identifiant.startswith(PREFIXE_VARIABLE_DOLLAR):
        return identifiant[len(PREFIXE_VARIABLE_DOLLAR):]
    return None


def convertir_en_texte_langage(valeur):
    """Convertit une valeur en texte uniquement pendant une concatenation."""
    if isinstance(valeur, bool):
        return "true" if valeur else "false"
    if isinstance(valeur, (int, float)):
        return str(valeur)
    if isinstance(valeur, str):
        return valeur
    raise ValueError("type de valeur interdit dans une addition de texte")


def evaluer_expression_variable(expression, memoire):
    """Evalue une expression avec nombres, textes, booleens et parentheses."""
    expression = remplacer_variables_dollar(str(expression))
    try:
        arbre = ast.parse(expression, mode="eval")
    except SyntaxError:
        raise ValueError("expression invalide")

    def evaluer(noeud):
        if isinstance(noeud, ast.Constant):
            valeur = noeud.value
            if isinstance(valeur, (str, bool, int, float)):
                return valeur
            raise ValueError("seuls les nombres, textes et booleens sont autorises")

        if isinstance(noeud, (ast.List, ast.Tuple)):
            return [evaluer(element) for element in noeud.elts]

        if isinstance(noeud, ast.Call) and isinstance(noeud.func, ast.Name) and noeud.func.id == "random" and len(noeud.args) == 2:
            minimum, maximum = evaluer(noeud.args[0]), evaluer(noeud.args[1])
            if any(isinstance(v, bool) or not isinstance(v, int) for v in (minimum, maximum)) or minimum > maximum:
                raise ValueError("random exige deux nombres entiers dans l'ordre croissant")
            import random
            return random.randint(minimum, maximum)

        if isinstance(noeud, ast.Subscript):
            conteneur = evaluer(noeud.value)
            indice = evaluer(noeud.slice)
            if not isinstance(conteneur, list) or isinstance(indice, bool) or not isinstance(indice, int):
                raise ValueError("un indice de liste doit etre un nombre entier")
            try:
                return conteneur[indice]
            except IndexError:
                raise ValueError("indice de liste hors limites")

        if isinstance(noeud, ast.Name):
            if noeud.id == "true":
                return True
            if noeud.id == "false":
                return False
            nom = nom_variable_dollar(noeud.id)
            if nom is None:
                raise ValueError("il manque $ devant la variable " + noeud.id)
            if nom not in memoire:
                raise ValueError("la variable " + nom + " n'existe pas")
            valeur = memoire[nom]
            if isinstance(valeur, (str, bool, int, float, list)):
                return valeur
            raise ValueError("type de variable interdit")

        if isinstance(noeud, ast.UnaryOp) and isinstance(noeud.op, (ast.UAdd, ast.USub)):
            valeur = evaluer(noeud.operand)
            if isinstance(valeur, bool) or not isinstance(valeur, (int, float)):
                raise ValueError("un signe + ou - devant une valeur exige un nombre")
            return +valeur if isinstance(noeud.op, ast.UAdd) else -valeur

        if isinstance(noeud, ast.BinOp):
            gauche = evaluer(noeud.left)
            droite = evaluer(noeud.right)

            if isinstance(noeud.op, ast.Add):
                if isinstance(gauche, list) and isinstance(droite, list):
                    return gauche + droite
                if isinstance(gauche, str) or isinstance(droite, str):
                    return convertir_en_texte_langage(gauche) + convertir_en_texte_langage(droite)
                if (isinstance(gauche, bool) or isinstance(droite, bool)
                        or not isinstance(gauche, (int, float))
                        or not isinstance(droite, (int, float))):
                    raise ValueError("l'addition numerique exige deux nombres")
                return gauche + droite

            if isinstance(gauche, str) or isinstance(droite, str):
                raise ValueError("on peut seulement additionner du texte avec +, pas -, *, / ou %.")
            if (isinstance(gauche, bool) or isinstance(droite, bool)
                    or not isinstance(gauche, (int, float))
                    or not isinstance(droite, (int, float))):
                raise ValueError("les operations -, *, / et % exigent deux nombres")

            if isinstance(noeud.op, ast.Sub):
                return gauche - droite
            if isinstance(noeud.op, ast.Mult):
                return gauche * droite
            if isinstance(noeud.op, ast.Div):
                if droite == 0:
                    raise ValueError("division par zero interdite")
                return gauche / droite
            if isinstance(noeud.op, ast.Mod):
                if droite == 0:
                    raise ValueError("modulo par zero interdit")
                return gauche % droite
            raise ValueError("operateur de calcul interdit")

        raise ValueError("expression invalide : seuls les nombres, textes, variables et operateurs + - * / % sont autorises")

    return evaluer(arbre.body)


def analyser_affectation_variable(instruction, memoire):
    if instruction.count("<<") != 1:
        raise ValueError("une affectation doit contenir un seul <<")
    nom, expression = [p.strip() for p in instruction.split("<<", 1)]
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", nom):
        raise ValueError("nom de variable invalide : utilise des lettres sans espace ni accent")
    if nom in ("true", "false"):
        raise ValueError("le nom " + nom + " est reserve aux booleens")
    if not expression:
        raise ValueError("valeur manquante apres <<")
    if "'" in expression:
        raise ValueError("guillemets simples interdits. Utilise des guillemets doubles.")
    # Les virgules sont permises dans les listes et les appels comme random(1, 6).
    # Une virgule décimale reste invalide et sera rejetée par l'analyse de l'expression.
    valeur = evaluer_expression_variable(expression, memoire)
    if not isinstance(valeur, (str, bool, int, float, list)):
        raise ValueError("seuls les nombres, textes, booleens et listes sont autorises")
    return nom, valeur

def _evaluer_arithmetique_sure(expression):
    """Évalue une expression arithmétique stricte (+, -, *, /, %) sans eval()."""
    try:
        arbre = ast.parse(expression, mode="eval")
    except SyntaxError:
        raise ValueError("calcul invalide")

    def _ev(noeud):
        if isinstance(noeud, ast.Constant):
            val = noeud.value
            if isinstance(val, bool) or not isinstance(val, (int, float)):
                raise ValueError("constante non numérique interdite")
            return val
        if isinstance(noeud, ast.UnaryOp) and isinstance(noeud.op, (ast.UAdd, ast.USub)):
            val = _ev(noeud.operand)
            return +val if isinstance(noeud.op, ast.UAdd) else -val
        if isinstance(noeud, ast.BinOp):
            gauche = _ev(noeud.left)
            droite = _ev(noeud.right)
            if isinstance(noeud.op, ast.Add):
                return gauche + droite
            if isinstance(noeud.op, ast.Sub):
                return gauche - droite
            if isinstance(noeud.op, ast.Mult):
                return gauche * droite
            if isinstance(noeud.op, ast.Div):
                if droite == 0:
                    raise ZeroDivisionError("division par zero")
                return gauche / droite
            if isinstance(noeud.op, ast.Mod):
                if droite == 0:
                    raise ZeroDivisionError("modulo par zero")
                return gauche % droite
            raise ValueError("operateur interdit")
        raise ValueError("expression interdite")

    return _ev(arbre.body)


def resoudre_variable_procede(valeur, memoire, procede):
    if not isinstance(valeur, str) or "$" not in valeur:
        return valeur
    expression = valeur
    exact = re.fullmatch(r"\s*\$([A-Za-z_][A-Za-z0-9_]*)\s*", expression)
    if exact:
        nom = exact.group(1)
        if nom not in memoire:
            raise ValueError("la variable " + nom + " n'existe pas")
        return memoire[nom]

    def remplacer(correspondance):
        nom = correspondance.group(1)
        if nom not in memoire:
            raise ValueError("la variable " + nom + " n'existe pas")
        variable = memoire[nom]
        if isinstance(variable, bool) or not isinstance(variable, (int, float)):
            raise ValueError("le calcul de " + procede + " exige un nombre")
        return str(variable)

    expression = re.sub(r"\$([A-Za-z_][A-Za-z0-9_]*)", remplacer, expression)
    if "**" in expression or not re.fullmatch(r"[0-9+*/().%\s-]+", expression):
        raise ValueError("calcul invalide pour " + procede)
    try:
        return _evaluer_arithmetique_sure(expression)
    except ZeroDivisionError:
        raise ValueError("division ou modulo par zero dans " + procede)
    except Exception:
        raise ValueError("calcul invalide dans " + procede)


_COULEURS_HEADLESS = {
    "white": (255, 255, 255), "black": (0, 0, 0), "red": (255, 0, 0),
    "green": (0, 128, 0), "lime": (0, 255, 0), "blue": (0, 0, 255),
    "yellow": (255, 255, 0), "orange": (255, 165, 0), "purple": (128, 0, 128),
    "pink": (255, 192, 203), "gray": (128, 128, 128), "grey": (128, 128, 128),
    "cyan": (0, 255, 255), "magenta": (255, 0, 255), "brown": (165, 42, 42),
    "deepskyblue": (0, 191, 255), "tan": (210, 180, 140), "gold": (255, 215, 0),
    "silver": (192, 192, 192), "navy": (0, 0, 128), "teal": (0, 128, 128),
    "maroon": (128, 0, 0), "olive": (128, 128, 0), "crimson": (220, 20, 60),
    "skyblue": (135, 206, 235), "lightgray": (211, 211, 211), "darkgray": (169, 169, 169),
    "darkgreen": (0, 100, 0), "darkblue": (0, 0, 139), "darkred": (139, 0, 0),
    "transparent": (0, 0, 0),
}


def convertir_couleur(valeur):
    """Accepte les noms de couleur Pygame, HEX et rgb(r, g, b)."""
    correspondance = re.fullmatch(
        r"rgb\s*\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*\)",
        valeur,
        flags=re.IGNORECASE,
    )

    if correspondance:
        composantes = tuple(int(nombre) for nombre in correspondance.groups())
        if all(0 <= nombre <= 255 for nombre in composantes):
            return composantes
        raise ValueError("chaque valeur RGB doit etre entre 0 et 255")

    if pygame is not None:
        try:
            couleur = pygame.Color(valeur)
            return (couleur.r, couleur.g, couleur.b)
        except ValueError:
            raise ValueError("couleur inconnue : " + valeur)

    nom = valeur.strip().lower()
    if nom in _COULEURS_HEADLESS:
        return _COULEURS_HEADLESS[nom]
    hex_match = re.fullmatch(r"#([0-9a-f]{3}|[0-9a-f]{6}|[0-9a-f]{8})", nom)
    if hex_match:
        h = hex_match.group(1)
        if len(h) == 3:
            return tuple(int(c * 2, 16) for c in h)
        return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))
    raise ValueError("couleur inconnue : " + valeur)


def separer_procedes(texte):
    """Separe les virgules, sauf a l'interieur de rgb(...) ou entre guillemets."""
    elements = []
    debut = 0
    profondeur = 0
    dans_texte = False
    echappe = False

    for index, caractere in enumerate(texte):
        if dans_texte:
            if echappe:
                echappe = False
            elif caractere == "\\":
                echappe = True
            elif caractere == '"':
                dans_texte = False
            continue
        if caractere == '"':
            dans_texte = True
        elif caractere == "(":
            profondeur += 1
        elif caractere == ")":
            profondeur -= 1
            if profondeur < 0:
                raise ValueError("parentheses incorrectes")
        elif caractere == "," and profondeur == 0:
            elements.append(texte[debut:index].strip())
            debut = index + 1

    if dans_texte:
        raise ValueError("guillemets non fermes")
    if profondeur != 0:
        raise ValueError("parentheses incorrectes")

    elements.append(texte[debut:].strip())
    return elements


# Commandes de jeu reconnues par l'interpreteur (hors familles de figures).
FONCTIONS_FENETRE = {"window", "game"}
FONCTIONS_SCENE = {"background", "grid"}
FONCTIONS_UI = {"text", "button", "bar"}
FONCTIONS_MOUVEMENT = {"move", "bounce", "rotate", "follow", "patrol"}
FONCTIONS_CONTROLE = {"player", "jump", "click", "mouse"}
FONCTIONS_PHYSIQUE = {"gravity", "collision", "solid", "physics"}
FONCTIONS_CAMERA = {"camera", "shake"}
FONCTIONS_LUMIERE = {"light", "ambient"}
FONCTIONS_SON = {"sound", "music"}
FONCTIONS_VARIABLES = set()
FONCTIONS_EVENEMENT = {"ifTouch", "ifClick", "ifKey", "ifScore", "ifTimer", "spawn", "destroy"}
FONCTIONS_ANIMATION = {"blink", "pulse", "fade", "animate"}
FONCTIONS_JEU = (FONCTIONS_FENETRE | FONCTIONS_SCENE | FONCTIONS_UI |
    FONCTIONS_MOUVEMENT | FONCTIONS_CONTROLE | FONCTIONS_PHYSIQUE |
    FONCTIONS_CAMERA | FONCTIONS_LUMIERE | FONCTIONS_SON |
    FONCTIONS_EVENEMENT | FONCTIONS_ANIMATION)
FONCTIONS_FORMES = set(FONCTIONS_PLANES) | set(FONCTIONS_SOLIDES) | set(FONCTIONS_PARTICULES)

# Procédés reconnus par Mo2-3D. Une faute de frappe est une erreur bloquante.
PROCEDES_CONNUS = {
    "px","py","pz","x","y","z","taille","color","border","borderSize","opacity",
    "rotation","rotationX","rotationY","rotationZ","visible","layer","shadow","round",
    "fill","light","wireframe","name","title","fps","fullscreen","size","content",
    "value","max","target","vx","vy","vz","speed","with","keys","power","key","gravity",
    "action","follow","direction","bounce","friction","mass","zoom","time","file",
    "volume","loop","score","life","sound","seconds","condition","times","count",
    "from","to","step","start","end","variable","spread","attach","endColor","endSize","endOpacity",
    "animation","frame","scale","collision","collisionType","solid"
}


def valeur_procede(texte):
    t = texte.strip()
    if t in ("true", "false"):
        return t == "true"
    if re.fullmatch(r"-?\d+", t):
        return int(t)
    if re.fullmatch(r"-?(?:\d+\.\d*|\d*\.\d+)", t):
        return float(t)
    return t


def analyser_ligne(ligne):
    texte = ligne.strip()
    if not texte or texte.startswith("#"):
        return None
    if not texte.endswith(";"):
        raise ValueError("la ligne doit se terminer par ';'")
    instruction = texte[:-1].strip()
    if "<<" in instruction and ":" not in instruction:
        nom, valeur = analyser_affectation_variable(instruction, MEMOIRE_INITIALE)
        MEMOIRE_INITIALE[nom] = valeur
        return None
    if ":" not in instruction:
        raise ValueError("il manque ':' apres le nom de fonction")
    fonction, reste = instruction.split(":", 1)
    fonction = fonction.strip()
    procedes = {}
    for morceau in separer_procedes(reste.strip()):
        if not morceau or "=" not in morceau:
            raise ValueError("procede invalide : " + morceau)
        nom, valeur = morceau.split("=", 1)
        nom = nom.strip()
        if nom in procedes:
            raise ValueError("procede repete : " + nom)
        if nom not in PROCEDES_CONNUS:
            raise ValueError("procédé inconnu : " + nom)
        procedes[nom] = valeur_procede(valeur)

    if fonction in FONCTIONS_PARTICULES:
        defaults = {"px":0,"py":0,"pz":0,"count":24,"color":COULEURS_PARTICULES[fonction],"size":5,"speed":2,"direction":"up","life":60,"opacity":100,"gravity":0.05,"spread":30,"visible":True,"layer":5,"loop":fonction != "explosion","endSize":1,"endOpacity":0,"rotation":0}
        allowed = set(defaults) | {"name","endColor","attach","rotation"}
        for key in procedes:
            if key not in allowed: raise ValueError("le procédé " + key + " n'est pas possible dans cette famille")
        obj = {"fonction":fonction,"famille":"particule","name":None,"couleur":convertir_couleur(COULEURS_PARTICULES[fonction]),"particles":[],"_started":False,"_next_emit":0}
        for key,value in defaults.items(): obj[key] = procedes.get(key,value)
        if "name" in procedes: obj["name"] = str(procedes["name"])
        if "color" in procedes and "$" not in str(procedes["color"]): obj["couleur"] = convertir_couleur(str(procedes["color"]))
        if "endColor" in procedes and "$" not in str(procedes["endColor"]): obj["endColor"] = convertir_couleur(str(procedes["endColor"]))
        if "endColor" not in obj: obj["endColor"] = obj["couleur"]
        for key in ("px","py","pz","count","size","speed","life","opacity","gravity","spread","layer","endSize","endOpacity","rotation"):
            try: obj[key] = float(obj[key]) if "." in str(obj[key]) else int(obj[key])
            except (TypeError,ValueError): raise ValueError(key + " doit être un nombre")
        if not 1 <= obj["count"] <= 500: raise ValueError("count doit être entre 1 et 500")
        if obj["life"] < 1 or obj["size"] <= 0 or obj["speed"] < 0: raise ValueError("life et size doivent être positifs et speed ne peut pas être négatif")
        if not 0 <= obj["opacity"] <= 100 or not 0 <= obj["endOpacity"] <= 100: raise ValueError("opacity et endOpacity doivent être entre 0 et 100")
        if obj["spread"] < 0: raise ValueError("spread ne peut pas être négatif")
        if obj["direction"] not in ("up","down","left","right","random","all"):
            try: obj["direction"] = float(obj["direction"])
            except (TypeError,ValueError): raise ValueError("direction accepte up, down, left, right, random, all ou un angle")
        if not isinstance(obj["visible"],bool) or not isinstance(obj["loop"],bool): raise ValueError("visible et loop acceptent true ou false")
        obj["_procedes_bruts"] = dict(procedes)
        return obj

    if fonction == "particle":
        for key in ("target","action"):
            if key not in procedes: raise ValueError("procédé obligatoire manquant : " + key)
        if procedes["action"] not in ("hide","show","destroy","restart"):
            raise ValueError("action accepte hide, show, destroy ou restart")
        return {"fonction":"particle","famille":"particle_action",**procedes,"_procedes_bruts":dict(procedes)}

    # Figures planes et solides : garder les regles et le dessin existants.
    if fonction in FONCTIONS_FORMES:
        est_solide = fonction in FONCTIONS_SOLIDES
        obligatoires = ("px", "py", "pz", "x", "y", "z") if est_solide else ("px", "py", "x", "y")
        if not est_solide and "z" in procedes:
            raise ValueError("le procédé z n'est pas possible dans cette famille")
        if not est_solide and "pz" in procedes:
            raise ValueError("le procédé pz n'est pas possible dans cette famille")
        valeurs = {}
        for nom in obligatoires:
            if nom not in procedes:
                raise ValueError("procede obligatoire manquant : " + nom)
            try:
                valeurs[nom] = 1 if isinstance(procedes[nom], str) and "$" in procedes[nom] else int(procedes[nom])
            except (TypeError, ValueError):
                raise ValueError(nom + " doit etre un nombre entier")
        dimensions = ("x", "y", "z") if est_solide else ("x", "y")
        if any(valeurs[n] <= 0 for n in dimensions):
            raise ValueError("les dimensions doivent etre superieures a zero")
        if est_solide and valeurs["pz"] < 0:
            raise ValueError("pz doit etre positif ou egal a zero")
        obj = {"fonction": fonction, "famille": "solide" if est_solide else "plane",
               **valeurs, "name": None, "couleur": (convertir_couleur(str(procedes.get("color", "white"))) if "$" not in str(procedes.get("color", "")) else convertir_couleur("white")),
               "border": (convertir_couleur(str(procedes.get("border", "black"))) if "$" not in str(procedes.get("border", "")) else convertir_couleur("black")),
               "borderSize": 2, "opacity": 100, "rotation": 0.0, "visible": True,
               "layer": 0, "shadow": False, "round": 0, "fill": True,
               "rotationX": 0.0, "rotationY": 0.0, "rotationZ": 0.0,
               "light": True, "wireframe": False}
        communs = {"name", "color", "border", "borderSize", "opacity", "rotation",
                   "visible", "layer", "shadow"}
        procedes_plan = {"round", "fill"}
        procedes_solides = {"rotationX", "rotationY", "rotationZ", "light", "wireframe"}
        autorises = communs | (procedes_plan if not est_solide else procedes_solides)
        for nom in procedes:
            if nom not in obligatoires and nom not in autorises:
                raise ValueError("le procédé " + nom + " n'est pas possible dans cette famille")
        for nom, val in procedes.items():
            if nom in obligatoires:
                continue
            if nom == "color":
                if "$" not in str(val): obj["couleur"] = convertir_couleur(str(val))
            elif nom == "border":
                if "$" not in str(val): obj["border"] = convertir_couleur(str(val))
            elif nom == "name": obj["name"] = str(val)
            elif nom in ("borderSize", "opacity", "layer", "round") and "$" in str(val): obj[nom] = 0
            elif nom == "borderSize": obj[nom] = int(val)
            elif nom == "opacity": obj[nom] = int(val)
            elif nom == "layer": obj[nom] = int(val)
            elif nom in ("rotation", "rotationX", "rotationY", "rotationZ"): obj[nom] = 0.0 if "$" in str(val) else float(val)
            elif nom in ("visible", "shadow", "fill", "light", "wireframe"):
                if isinstance(val, str) and "$" in val:
                    obj[nom] = False if nom in ("shadow", "wireframe") else True
                else:
                    if not isinstance(val, bool): raise ValueError(nom + " accepte true ou false")
                    obj[nom] = val
            elif nom == "round": obj[nom] = int(val)
        if obj["borderSize"] < 0 or not 0 <= obj["opacity"] <= 100 or obj["round"] < 0:
            raise ValueError("borderSize/round doivent etre positifs et opacity entre 0 et 100")
        if est_solide and obj["rotation"] != 0 and "rotationZ" not in procedes:
            obj["rotationZ"] = obj["rotation"]
        obj["_procedes_bruts"] = dict(procedes)
        return obj

    if fonction in ("add", "remove"):
        for nom in ("target", "value"):
            if nom not in procedes:
                raise ValueError("procede obligatoire manquant : " + nom)
        return {"fonction": fonction, "famille": "liste", **procedes,
                "_procedes_bruts": dict(procedes)}

    if fonction not in FONCTIONS_JEU:
        raise ValueError("fonction inconnue : " + fonction)

    requis = {
      "window": (), "game": (), "background": (), "grid": (),
      "text": ("px","py","content"), "button": ("px","py","x","y","content"),
      "bar": ("px","py","x","y","value","max"), "move": ("target",),
      "bounce": ("target",), "rotate": ("target",), "follow": ("target","with"),
      "patrol": ("target","px","py","x","y"), "player": ("target",),
      "jump": ("target",), "click": ("target","action"), "mouse": ("target",),
      "gravity": ("target",), "collision": ("target","with"), "solid": ("target",),
      "physics": ("target",), "camera": (), "shake": (), "light": ("px","py"),
      "ambient": (), "sound": ("file",), "music": ("file",),
      "ifTouch": ("target","with"), "ifClick": ("target","action"),
      "ifKey": ("key","action"), "ifScore": ("value","action"),
      "ifTimer": ("value","action"), "spawn": ("target",), "destroy": ("target",),
      "blink": ("target",), "pulse": ("target",), "fade": ("target","opacity"),
      "animate": ("target",)
    }[fonction]
    for nom in requis:
        if nom not in procedes: raise ValueError("procede obligatoire manquant : " + nom)
    obj = {"fonction": fonction, "famille": "jeu", **procedes}
    def defaut(nom, valeur):
        if nom not in obj: obj[nom] = valeur
    if fonction == "window":
        defaut("x", 800); defaut("y", 600); defaut("title", "Mon_Jeu"); defaut("color", "white")
    elif fonction == "game":
        defaut("fps", 60); defaut("fullscreen", False)
    elif fonction == "background":
        defaut("color", "white"); defaut("opacity", 100); defaut("layer", 0)
    elif fonction == "grid":
        defaut("px", 0); defaut("py", 0); defaut("x", 800); defaut("y", 600)
        defaut("size", 50); defaut("color", "gray"); defaut("borderSize", 1); defaut("visible", True)
    elif fonction == "text":
        defaut("color", "black"); defaut("size", 20); defaut("opacity", 100); defaut("visible", True); defaut("layer", 10); defaut("rotation", 0); defaut("shadow", False)
    elif fonction == "button":
        defaut("color", "white"); defaut("border", "black"); defaut("borderSize", 2); defaut("round", 10); defaut("size", 20); defaut("visible", True); defaut("layer", 10); defaut("opacity", 100)
    elif fonction == "bar":
        defaut("color", "red"); defaut("border", "black"); defaut("borderSize", 2); defaut("visible", True); defaut("layer", 10)
    elif fonction in ("move", "bounce", "follow", "patrol"):
        defaut("vx", 3 if fonction == "bounce" else 0); defaut("vy", 3 if fonction == "bounce" else 0); defaut("vz", 0); defaut("speed", 2)
    elif fonction == "rotate": defaut("speed", 1)
    elif fonction == "player": defaut("speed", 5); defaut("keys", "arrows")
    elif fonction == "jump": defaut("power", 10); defaut("key", "space"); defaut("gravity", True)
    elif fonction == "mouse": defaut("follow", True)
    elif fonction == "gravity": defaut("power", 1); defaut("direction", "down")
    elif fonction == "physics": defaut("bounce", 0); defaut("friction", 0); defaut("mass", 1)
    elif fonction == "camera": defaut("px", 0); defaut("py", 0); defaut("pz", 0); defaut("rotationX", 0); defaut("rotationY", 0); defaut("zoom", 100); defaut("speed", 5)
    elif fonction == "shake": defaut("power", 5); defaut("time", 20)
    elif fonction == "light": defaut("pz", 0); defaut("color", "white"); defaut("power", 100); defaut("visible", True)
    elif fonction == "ambient": defaut("color", "white"); defaut("power", 50)
    elif fonction == "sound": defaut("volume", 100); defaut("loop", False)
    elif fonction == "music": defaut("volume", 50); defaut("loop", True)
    elif fonction == "ifTouch": defaut("action", "hide"); defaut("score", 0); defaut("life", 0); defaut("sound", "none")
    elif fonction == "ifClick": defaut("sound", "none")
    elif fonction == "ifKey": defaut("sound", "none")
    elif fonction == "spawn": defaut("time", 0); defaut("px", "random"); defaut("py", "random")
    elif fonction == "destroy": defaut("time", 0)
    elif fonction == "blink": defaut("speed", 10)
    elif fonction == "pulse": defaut("size", 10); defaut("speed", 5)
    elif fonction == "fade": defaut("time", 60)
    elif fonction == "animate": defaut("time", 60); defaut("loop", False)
    # Retirer les guillemets doubles des textes litteraux.
    if fonction in ("text", "button") and isinstance(obj.get("content"), str):
        brut_contenu = obj["content"].strip()
        if len(brut_contenu) >= 2 and brut_contenu[0] == '"' and brut_contenu[-1] == '"':
            try:
                obj["content"] = ast.literal_eval(brut_contenu)
            except (SyntaxError, ValueError):
                obj["content"] = brut_contenu[1:-1]
    # Valider les actions d'evenements connues.
    actions_valides = {"hide", "show", "destroy", "start", "restart", "quit", "win", "gameover", "jump"}
    if fonction in ("click", "ifTouch", "ifClick", "ifKey", "ifScore", "ifTimer") and "action" in obj:
        act = obj["action"]
        if isinstance(act, str) and "$" not in act and act not in actions_valides:
            raise ValueError("action inconnue : " + act)
    # Convertir les valeurs numeriques/bool connues en types utiles.
    for cle, val in list(obj.items()):
        if cle in {"x","y","z","px","py","pz","fps","size","value","max","speed","power","volume","time","score","life","opacity","borderSize","round","layer","vx","vy","vz","mass","friction","bounce","zoom","rotation","rotationX","rotationY","rotationZ","size"} and isinstance(val, str) and "$" not in val:
            if fonction == "spawn" and cle in {"px", "py", "pz"} and val == "random":
                continue
            try: obj[cle] = float(val) if "." in val else int(val)
            except ValueError:
                if not (cle == "value" and fonction == "bar"):
                    raise ValueError("valeur numerique invalide pour " + cle)
        if cle in {"fullscreen","visible","loop","gravity"} and isinstance(val, str) and "$" not in val:
            if val not in ("true","false"): raise ValueError(cle + " accepte true ou false")
            obj[cle] = val == "true"
        if cle == "follow" and fonction == "mouse" and isinstance(val, str) and "$" not in val:
            if val not in ("true","false"): raise ValueError("mouse follow accepte true ou false")
            obj[cle] = val == "true"
    if "color" in obj and fonction in (FONCTIONS_SCENE | FONCTIONS_UI | FONCTIONS_LUMIERE | {"window"}) and "$" not in str(obj["color"]):
        obj["couleur"] = convertir_couleur(str(obj["color"]))
    if "border" in obj and not (isinstance(obj["border"], str) and "$" in obj["border"]): obj["bord"] = convertir_couleur(str(obj["border"]))
    obj["_procedes_bruts"] = dict(procedes)
    return obj



def actualiser_procedes_dynamiques(commandes, objets, memoire):
    """Met a jour les procedes qui contiennent $ a chaque image."""
    numeriques = {"px","py","pz","x","y","z","fps","size","value","max","speed","power","volume","time","score","life","opacity","borderSize","round","layer","vx","vy","vz","mass","friction","bounce","zoom","rotation","rotationX","rotationY","rotationZ","count","spread","gravity","endSize","endOpacity"}
    for element in list(commandes) + list(objets):
        bruts = element.get("_procedes_bruts", {})
        for nom, brut in bruts.items():
            if not isinstance(brut, str) or "$" not in brut:
                continue
            try:
                valeur = resoudre_variable_procede(brut, memoire, nom)
            except (ValueError, TypeError) as erreur:
                raise ErreurMo2D(element.get("_ligne", 1), str(erreur), "corrige la variable utilisée dans le procédé")
            cle = "couleur" if nom == "color" else "bord" if nom == "border" and element.get("famille") == "jeu" else nom
            if nom in ("color", "border", "endColor"):
                try:
                    element[cle] = convertir_couleur(str(valeur))
                except ValueError as erreur:
                    raise ErreurMo2D(element.get("_ligne", 1), str(erreur), "corrige la couleur ou sa variable")
            elif nom in numeriques:
                try:
                    element[cle] = float(valeur) if isinstance(valeur, str) and "." in valeur else int(valeur) if isinstance(valeur, str) else valeur
                except (TypeError, ValueError):
                    raise ErreurMo2D(element.get("_ligne", 1), "le procédé " + nom + " attend un nombre", "corrige la valeur de la variable")
            else:
                element[cle] = valeur


def choisir_fichier():
    # Fonction conservee pour compatibilite avec les anciens scripts ;
    # elle n'est plus appelee en V1.
    return None




# ============================================================
# V1.0.2 : analyse stricte, commentaires, controles et show
# ============================================================

class ErreurMo2D(Exception):
    def __init__(self, ligne, explication, conseil="verifie cette instruction"):
        super().__init__(explication)
        self.ligne = int(ligne)
        self.explication = str(explication)
        self.conseil = str(conseil)


def afficher_erreur_mo2d(erreur):
    print("Erreur ligne {} : {}.".format(
        erreur.ligne, erreur.explication
    ))
    print("Programme arrêté. Corrige l'erreur ligne {} dans mon_jeu.txt, puis relance le programme.".format(erreur.ligne))


def retirer_commentaires(source):
    """Retire // et /// hors des textes, sans modifier les numeros de ligne."""
    lignes = source.splitlines()
    resultat = []
    bloc = False
    ligne_ouverture = None
    for numero, ligne in enumerate(lignes, 1):
        sortie = []
        i = 0
        dans_texte = False
        echappe = False
        while i < len(ligne):
            if bloc:
                fin = ligne.find("///", i)
                if fin < 0:
                    i = len(ligne)
                    break
                bloc = False
                i = fin + 3
                continue
            c = ligne[i]
            if dans_texte:
                sortie.append(c)
                if echappe:
                    echappe = False
                elif c == "\\":
                    echappe = True
                elif c == '"':
                    dans_texte = False
                i += 1
                continue
            if c == '"':
                dans_texte = True
                sortie.append(c)
                i += 1
                continue
            if ligne.startswith("///", i):
                bloc = True
                ligne_ouverture = numero
                i += 3
                continue
            if ligne.startswith("//", i):
                break
            sortie.append(c)
            i += 1
        resultat.append("".join(sortie))
    if bloc:
        raise ErreurMo2D(ligne_ouverture or 1, "commentaire /// jamais fermé",
                         "ajoute /// pour fermer le commentaire multilignes")
    return resultat


def _separer_instruction_controle(texte, numero):
    """Lit les conditions directement et les procédés des autres contrôles."""
    if ":" not in texte:
        raise ErreurMo2D(numero, "il manque ':' dans le contrôle", "écris par exemple if : $score>=10 {")
    type_controle, reste = texte.split(":", 1)
    type_controle = type_controle.strip()
    reste = reste.strip()

    # if, else if et while reçoivent directement une expression, sans condition=.
    if type_controle in ("if", "while"):
        if not reste:
            raise ErreurMo2D(numero, "condition manquante", "écris directement une condition après ':'")
        if reste.startswith("condition="):
            raise ErreurMo2D(numero, "ne mets plus condition= dans un contrôle",
                             "écris directement l'expression, par exemple if : $score>=10 {")
        return {"condition": reste}

    proc = {}
    try:
        morceaux = separer_procedes(reste)
    except ValueError as exc:
        raise ErreurMo2D(numero, str(exc), "vérifie les parenthèses et les virgules")
    for morceau in morceaux:
        if "=" not in morceau:
            raise ErreurMo2D(numero, "procédé invalide : " + morceau, "utilise nom=valeur")
        nom, valeur = morceau.split("=", 1)
        nom = nom.strip()
        if nom in proc:
            raise ErreurMo2D(numero, "procédé répété : " + nom, "supprime le doublon")
        proc[nom] = valeur.strip()
    return proc


def analyser_structure(source):
    """Construit un arbre de blocs en gardant les vrais numeros de ligne."""
    nettoye = retirer_commentaires(source)
    lignes = []
    for numero, contenu in enumerate(nettoye, 1):
        # Une fermeture et son else peuvent partager la meme ligne.
        texte = contenu.strip()
        fn_monoligne = re.match(r"^(!?[A-Za-z_][A-Za-z0-9_]*\s*:\s*\{)(.+?)(\})\s*$", texte)
        if fn_monoligne and texte.startswith("!"):
            lignes.append((numero, fn_monoligne.group(1).strip()))
            interieur = fn_monoligne.group(2).strip()
            if interieur:
                lignes.append((numero, interieur))
            lignes.append((numero, "}"))
        elif texte.startswith("}") and texte != "}":
            reste = texte[1:].strip()
            lignes.append((numero, "}"))
            if reste:
                lignes.append((numero, reste))
        else:
            lignes.append((numero, texte))

    def bloc(index, attendre_fermeture=False):
        noeuds = []
        while index < len(lignes):
            numero, texte = lignes[index]
            if not texte or texte.startswith("#"):
                index += 1
                continue
            if texte == "}":
                if not attendre_fermeture:
                    raise ErreurMo2D(numero, "accolade } sans bloc ouvert", "supprime cette accolade ou ouvre un bloc")
                return noeuds, index + 1
            if texte.startswith("else"):
                raise ErreurMo2D(numero, "else sans if correspondant", "place else ou else if juste après le bloc if")
            entete = re.match(r"^(if|while|for|repeat|every)\s*:\s*(.*?)\s*\{\s*$", texte)
            definition = re.match(r"^!([A-Za-z_][A-Za-z0-9_]*)\s*:\s*\{\s*$", texte)
            if definition:
                nom_fonction = definition.group(1)
                corps_fonction, suivant = bloc(index + 1, True)
                noeuds.append({"type": "function_def", "nom": nom_fonction,
                               "corps": corps_fonction, "ligne": numero})
                index = suivant
                continue
            if re.match(r"^[A-Za-z_][A-Za-z0-9_]*\s*:\s*\{\s*$", texte):
                raise ErreurMo2D(numero, "pour créer une fonction d'appel, ajoute ! devant le nom : !nom : { ... }",
                                 "utilise !nom : { ... } pour créer une fonction d'appel")
            if re.fullmatch(r"![A-Za-z_][A-Za-z0-9_]*\s*;", texte):
                raise ErreurMo2D(numero, "le ! sert à créer une fonction d'appel. Pour appeler, écris nom; sans !",
                                 "écris nom; pour appeler une fonction déjà créée")
            if re.match(r"^![A-Za-z_][A-Za-z0-9_]*\s*:", texte):
                raise ErreurMo2D(numero, "pas de procédés après le nom d'une fonction d'appel. Écris !nom : { ... }",
                                 "utilise des variables pour régler la fonction avant l'appel")
            retour = re.fullmatch(r"return(?:\s+(.+?))?\s*;", texte)
            if retour:
                noeuds.append({"type": "return", "expression": retour.group(1), "ligne": numero})
                index += 1
                continue
            # break et continue sont des instructions de boucle, pas des appels
            # de fonctions personnalisées, même s'ils ont la forme mot;.
            if texte in ("break;", "continue;"):
                noeuds.append({"type": texte[:-1], "ligne": numero})
                index += 1
                continue
            appel = re.fullmatch(r"([A-Za-z_][A-Za-z0-9_]*)\s*;", texte)
            if appel:
                noeuds.append({"type": "call", "nom": appel.group(1), "ligne": numero})
                index += 1
                continue
            if entete:
                type_bloc, reste = entete.groups()
                procedes = _separer_instruction_controle(type_bloc + " : " + reste, numero)
                corps, suivant = bloc(index + 1, True)
                branches = []
                if type_bloc == "if":
                    branches.append((procedes.get("condition"), corps, numero))
                    index = suivant
                    while index < len(lignes) and lignes[index][1].startswith("else"):
                        n_else, t_else = lignes[index]
                        m_else = re.match(r"^else\s+if\s*:\s*(.*?)\s*\{\s*$", t_else)
                        m_final = re.match(r"^else\s*\{\s*$", t_else)
                        if m_else:
                            p_else = _separer_instruction_controle("if : " + m_else.group(1), n_else)
                            c_else, index = bloc(index + 1, True)
                            branches.append((p_else.get("condition"), c_else, n_else))
                        elif m_final:
                            c_else, index = bloc(index + 1, True)
                            branches.append((None, c_else, n_else))
                            break
                        else:
                            raise ErreurMo2D(n_else, "syntaxe else incorrecte", "utilise } else if : condition { ou } else {")
                    noeuds.append({"type": "if", "branches": branches, "ligne": numero})
                    continue
                noeuds.append({"type": type_bloc, "procedes": procedes, "corps": corps, "ligne": numero})
                index = suivant
                continue
            if "{" in texte or "}" in texte:
                raise ErreurMo2D(numero, "accolade incorrecte", "ouvre un bloc avec { et ferme-le avec }")
            if re.fullmatch(r"show\s*\(.*\)\s*;?", texte):
                noeuds.append({"type": "show", "texte": texte, "ligne": numero})
                index += 1
                continue
            if texte in ("break;", "continue;", "break", "continue"):
                noeuds.append({"type": texte.rstrip(";"), "ligne": numero})
                index += 1
                continue
            if not texte.endswith(";"):
                raise ErreurMo2D(numero, "point-virgule manquant", "termine l'instruction par ;")
            noeuds.append({"type": "instruction", "texte": texte, "ligne": numero})
            index += 1
        if attendre_fermeture:
            numero = lignes[-1][0] if lignes else 1
            raise ErreurMo2D(numero, "accolade } manquante", "ferme le bloc avec }")
        return noeuds, index

    arbre, fin = bloc(0, False)
    return arbre


def evaluer_condition_mo2d(expression, memoire, objets):
    if expression is None or not str(expression).strip():
        raise ValueError("condition manquante")
    expression = str(expression).replace("||", " or ").replace("&&", " and ")
    expression = remplacer_variables_dollar(expression)
    try:
        arbre = ast.parse(expression, mode="eval")
    except SyntaxError:
        raise ValueError("condition invalide")
    noms_objets = {o.get("name"): o for o in objets if o.get("name")}

    def ev(n):
        if isinstance(n, ast.Constant) and isinstance(n.value, (str, int, float, bool)):
            return n.value
        if isinstance(n, ast.Name):
            if n.id in ("true", "True"): return True
            if n.id in ("false", "False"): return False
            nom = nom_variable_dollar(n.id)
            if nom is None:
                raise ValueError("il manque $ devant la variable " + n.id)
            if nom not in memoire:
                raise ValueError("la variable " + nom + " n'existe pas")
            return memoire[nom]
        if isinstance(n, ast.BoolOp):
            vals = [bool(ev(v)) for v in n.values]
            return all(vals) if isinstance(n.op, ast.And) else any(vals)
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.Not):
            return not bool(ev(n.operand))
        if isinstance(n, ast.Compare):
            gauche = ev(n.left)
            for op, droit_node in zip(n.ops, n.comparators):
                droite = ev(droit_node)
                if isinstance(op, ast.Eq): ok = gauche == droite
                elif isinstance(op, ast.NotEq): ok = gauche != droite
                elif isinstance(op, ast.Gt): ok = gauche > droite
                elif isinstance(op, ast.GtE): ok = gauche >= droite
                elif isinstance(op, ast.Lt): ok = gauche < droite
                elif isinstance(op, ast.LtE): ok = gauche <= droite
                else: raise ValueError("comparateur interdit")
                if not ok: return False
                gauche = droite
            return True
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "touch" and len(n.args) == 2:
            noms = [a.id if isinstance(a, ast.Name) else ev(a) for a in n.args]
            a, b = (noms_objets.get(str(nom)) for nom in noms)
            if a is None or b is None:
                manquant = noms[0] if a is None else noms[1]
                raise ValueError("le nom " + str(manquant) + " n'existe pas")
            if a.get("detruit") or b.get("detruit"): return False
            return rectangle_objet(a).colliderect(rectangle_objet(b))
        raise ValueError("expression de condition interdite")
    return bool(ev(arbre.body))


class _BreakMo2D(Exception): pass
class _ContinueMo2D(Exception): pass

class _ReturnMo2D(Exception):
    def __init__(self, valeur=None):
        self.valeur = valeur


def _show_mo2d(texte, memoire):
    m = re.fullmatch(r"show\s*\(\s*\$([A-Za-z_][A-Za-z0-9_]*)\s*\)\s*;?", texte)
    if not m:
        raise ValueError("show attend un seul nom de variable precede de $")
    nom = m.group(1)
    if nom not in memoire:
        raise ValueError("la variable " + nom + " n'existe pas")
    valeur = memoire[nom]
    if isinstance(valeur, bool):
        valeur = "true" if valeur else "false"
    print("{} = {}".format(nom, valeur))


def _executer_instruction_noeud(noeud, objets, commandes, memoire, noms, runtime=False):
    texte, ligne = noeud["texte"], noeud["ligne"]
    # Dans un for, name=etoile$i devient etoile0, etoile1, etc.
    texte = re.sub(r"([A-Za-z_][A-Za-z0-9_]*)\$([A-Za-z_][A-Za-z0-9_]*)",
                   lambda m: m.group(1) + str(memoire.get(m.group(2), "$" + m.group(2))), texte)
    try:
        appel_affectation = re.fullmatch(r"([A-Za-z_][A-Za-z0-9_]*)\s*<<\s*([A-Za-z_][A-Za-z0-9_]*)\s*;", texte)
        if appel_affectation and appel_affectation.group(2) in FONCTIONS_APPEL:
            nom_variable, nom_fonction = appel_affectation.groups()
            valeur = _appeler_fonction(nom_fonction, ligne, objets, commandes, memoire, noms, runtime)
            if valeur is None:
                raise ValueError("la fonction d'appel " + nom_fonction + " ne retourne aucune valeur")
            if not isinstance(valeur, (str, bool, int, float, list)):
                raise ValueError("la fonction d'appel " + nom_fonction + " retourne un type interdit")
            memoire[nom_variable] = valeur
            return
        if re.match(r"^[A-Za-z_][A-Za-z0-9_]*\s*<<", texte):
            nom, valeur = analyser_affectation_variable(texte[:-1].strip(), memoire)
            memoire[nom] = valeur
            return
        if texte.startswith("show"):
            _show_mo2d(texte, memoire)
            return
        import_match = re.fullmatch(r"import\s+([^\s<>;]+)(?:\s*<\s*(.*?)\s*>)?\s*;", texte)
        if import_match:
            fichier_import, texte_procedes = import_match.groups()
            extension = os.path.splitext(fichier_import)[1].lower()
            if extension not in EXTENSIONS_IMPORT:
                raise ErreurMo2D(ligne, "format de fichier non pris en charge : " + extension, "utilise PNG/JPG, WAV/OGG/MP3, JSON, OBJ/GLB/GLTF ou FBX")
            procedes_import = {}
            if texte_procedes is not None:
                for morceau in separer_procedes(texte_procedes):
                    if not morceau or "=" not in morceau:
                        raise ErreurMo2D(ligne, "procédé d'import invalide : " + morceau, "écris procédé=valeur entre < et >")
                    nom, valeur = morceau.split("=", 1)
                    nom = nom.strip()
                    if nom in procedes_import:
                        raise ErreurMo2D(ligne, "procédé répété : " + nom)
                    if nom not in PROCEDES_CONNUS or nom == "name":
                        raise ErreurMo2D(ligne, "procédé d'import inconnu ou interdit : " + nom, "name n'est pas un procédé d'import de personnage")
                    procedes_import[nom] = valeur_procede(valeur)
            genre = EXTENSIONS_IMPORT[extension]
            est_personnage = genre in ("image", "model3d")
            est_3d = genre == "model3d"
            obligatoires = ("px","py","pz","x","y","z") if est_3d else ("px","py","x","y")
            facultatifs = {"opacity","rotation","rotationX","rotationY","rotationZ","visible","layer","shadow",
                           "speed","vx","vy","vz","gravity","mass","friction","bounce",
                           "animation","frame","fps","loop","scale","collision","collisionType","solid"}
            if est_personnage:
                for nom in obligatoires:
                    if nom not in procedes_import:
                        raise ErreurMo2D(ligne, "procédé obligatoire manquant : " + nom,
                                         "personnage 3D : px, py, pz, x, y, z ; personnage 2D : px, py, x, y")
                for nom in procedes_import:
                    if nom not in set(obligatoires) | facultatifs:
                        raise ErreurMo2D(ligne, "le procédé " + nom + " n'est pas autorisé pour un personnage importé")
                if any(isinstance(procedes_import[n], bool) or not isinstance(procedes_import[n], (int,float)) for n in obligatoires):
                    raise ErreurMo2D(ligne, "les positions et dimensions du personnage doivent être numériques")
                if any(float(procedes_import[n]) <= 0 for n in (("x","y","z") if est_3d else ("x","y"))):
                    raise ErreurMo2D(ligne, "les dimensions du personnage doivent être supérieures à zéro")
                if float(procedes_import.get("scale",1)) <= 0:
                    raise ErreurMo2D(ligne, "scale doit être supérieur à zéro")
                for nom in ("visible","shadow","loop","collision","solid"):
                    if nom in procedes_import and not isinstance(procedes_import[nom],bool):
                        raise ErreurMo2D(ligne, nom + " accepte true ou false")
                if "collisionType" in procedes_import and procedes_import["collisionType"] not in ("rectangle","circle"):
                    raise ErreurMo2D(ligne, "collisionType accepte rectangle ou circle")
            try:
                chemin_import = str(resolve_safe_path(DOSSIER_JEU_ACTUEL, fichier_import))
            except ValueError as exc:
                raise ErreurMo2D(ligne, str(exc), "place le fichier à l'intérieur du dossier du jeu")
            if not os.path.isfile(chemin_import):
                raise ErreurMo2D(ligne, "fichier importé introuvable : " + fichier_import, "place le fichier à côté de mon_jeu.txt ou indique son sous-dossier")
            try:
                if genre == "image":
                    data = pygame.image.load(chemin_import)
                    if pygame.display.get_surface(): data = data.convert_alpha()
                elif genre == "json":
                    with open(chemin_import, "r", encoding="utf-8") as flux: data = json.load(flux)
                else:
                    data = chemin_import
            except Exception as exc:
                raise ErreurMo2D(ligne, "impossible de charger " + fichier_import + " : " + str(exc), "vérifie que le fichier n'est pas endommagé")
            ressource = {"file":fichier_import,"path":chemin_import,"type":genre,"extension":extension,"data":data}
            if est_personnage:
                defaults = {"opacity":100,"rotation":0,"rotationX":0,"rotationY":0,"rotationZ":0,"visible":True,
                            "layer":0,"shadow":False,"speed":0,"vx":0,"vy":0,"vz":0,"gravity":0,
                            "mass":1,"friction":0,"bounce":0,"animation":None,"frame":0,"fps":12,
                            "loop":True,"scale":1,"collision":True,"collisionType":"rectangle","solid":True}
                defaults.update(procedes_import)
                for nom in ("px","py","pz","x","y","z"):
                    if nom in procedes_import: defaults[nom] = float(procedes_import[nom])
                for nom in ("opacity","rotation","rotationX","rotationY","rotationZ","layer","speed","vx","vy","vz","gravity","mass","friction","bounce","frame","fps","scale"):
                    defaults[nom] = float(defaults[nom])
                if not 0 <= defaults["opacity"] <= 100: raise ErreurMo2D(ligne,"opacity doit être entre 0 et 100")
                if defaults["mass"] <= 0 or defaults["fps"] < 0: raise ErreurMo2D(ligne,"mass doit être positive et fps ne peut pas être négatif")
                ressource.update({"character":True,"dimension":"3D" if est_3d else "2D","procedures":defaults,"line":ligne})
                obj = {"fonction":"import","famille":"personnage3d" if est_3d else "personnage2d",
                       "file":fichier_import,"path":chemin_import,"data":data,**defaults}
                obj["couleur"] = convertir_couleur("white")
                objets.append(obj)
            IMPORTS_RESSOURCES[fichier_import] = ressource
            return
        if texte.startswith("import"):
            raise ErreurMo2D(ligne, "syntaxe import incorrecte", "écris import fichier.ext; ou import fichier.ext<px=..., py=..., x=..., y=...>;")
        appel_avec_procedes = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*:", texte)
        if appel_avec_procedes and appel_avec_procedes.group(1) in FONCTIONS_APPEL:
            nom_fonction = appel_avec_procedes.group(1)
            raise ErreurMo2D(ligne, "pas de procédés après le nom d'une fonction d'appel. Écris pointsSoin << 50; puis " + nom_fonction + ";",
                             "règle la fonction avec une variable, puis appelle-la sans procédé")
        if texte.startswith("!"):
            raise ErreurMo2D(ligne, "pas de procédés après le nom d'une fonction d'appel. Écris !nom : { ... }",
                             "utilise !nom : { ... } pour définir la fonction")
        objet = analyser_ligne(texte)
        if objet is None:
            return
        objet["_ligne"] = ligne
        if objet.get("famille") == "liste":
            nom_liste = str(objet.get("target"))
            if nom_liste not in memoire or not isinstance(memoire[nom_liste], list):
                raise ErreurMo2D(ligne, "la variable " + nom_liste + " n'est pas une liste",
                                 "crée une liste avec nomListe << [valeur1, valeur2];")
            valeur_liste = objet.get("value")
            if isinstance(valeur_liste, str) and valeur_liste.startswith("$"):
                valeur_liste = resoudre_variable_procede(valeur_liste, memoire, "value")
            elif isinstance(valeur_liste, str) and len(valeur_liste) >= 2 and valeur_liste[0] == '"' and valeur_liste[-1] == '"':
                valeur_liste = ast.literal_eval(valeur_liste)
            if objet["fonction"] == "add":
                memoire[nom_liste].append(valeur_liste)
            else:
                try:
                    memoire[nom_liste].remove(valeur_liste)
                except ValueError:
                    raise ErreurMo2D(ligne, "la valeur à supprimer n'existe pas dans " + nom_liste,
                                     "vérifie la valeur avant remove")
            return
        # Une figure créée depuis une fonction d'appel capture les valeurs
        # des variables au moment de l'appel (comme une nouvelle création).
        if APPELS_FONCTIONS_EN_COURS and objet.get("famille") in ("plane", "solide"):
            actualiser_procedes_dynamiques([], [objet], memoire)
            objet["_procedes_bruts"] = {}
        nom = objet.get("name")
        if nom and isinstance(nom, str) and "$" in nom:
            nom = str(resoudre_variable_procede(nom, memoire, "name"))
            objet["name"] = nom
            objet.setdefault("_procedes_bruts", {})["name"] = nom
        if nom:
            if nom in noms:
                precedent = noms[nom]
                if isinstance(precedent, tuple) and precedent == ("reserve", ligne):
                    noms[nom] = ligne
                elif runtime and precedent == ligne:
                    return
                else:
                    ligne_creation = precedent[1] if isinstance(precedent, tuple) else precedent
                    raise ValueError("nom déjà créé : {} (créé ligne {})".format(nom, ligne_creation))
            else:
                noms[nom] = ligne
        if objet.get("fonction") == "destroy":
            cible_nom = str(objet.get("target"))
            cible = next((o for o in objets if o.get("name") == cible_nom and not o.get("detruit")), None)
            if cible is None:
                raise ValueError("le nom " + cible_nom + " n'existe pas")
            delai = objet.get("time", 0)
            if isinstance(delai, (int, float)) and delai > 0:
                commandes.append(objet)
                return
            if isinstance(delai, str) and "$" in delai:
                commandes.append(objet)
                return
            cible["visible"] = False
            cible["detruit"] = True
            noms.pop(cible_nom, None)
            return
        if objet.get("famille") == "particle_action":
            cible = next((o for o in objets if o.get("name") == str(objet.get("target")) and o.get("famille") == "particule"), None)
            if cible is None: raise ValueError("la particule " + str(objet.get("target")) + " n'existe pas")
            action = objet.get("action")
            if action == "hide": cible["visible"] = False
            elif action == "show": cible["visible"] = True
            elif action == "destroy": cible["visible"] = False; cible["detruit"] = True; cible["particles"] = []
            elif action == "restart": cible["visible"] = True; cible["detruit"] = False; cible["particles"] = []; cible["_started"] = False
        elif objet.get("famille") in ("plane", "solide", "particule"):
            objets.append(objet)
        else:
            commandes.append(objet)
    except ErreurMo2D:
        raise
    except Exception as exc:
        raise ErreurMo2D(ligne, str(exc), "corrige cette instruction avant de relancer")


def _executer_noeuds(noeuds, objets, commandes, memoire, noms, runtime=False, profondeur=0, dans_boucle=False, dans_fonction=False):
    if profondeur > 100:
        raise ErreurMo2D(1, "imbrication de blocs trop profonde", "simplifie les blocs imbriqués")
    for noeud in noeuds:
        typ, ligne = noeud["type"], noeud["ligne"]
        try:
            if typ == "instruction" or typ == "show":
                _executer_instruction_noeud(noeud, objets, commandes, memoire, noms, runtime)
            elif typ == "call":
                _appeler_fonction(noeud["nom"], ligne, objets, commandes, memoire, noms, runtime)
            elif typ == "return":
                if not dans_fonction:
                    raise ErreurMo2D(ligne, "return utilisé en dehors d'une fonction d'appel",
                                     "place return dans un bloc !nom : { ... }")
                expression = noeud.get("expression")
                valeur = evaluer_expression_variable(expression, memoire) if expression else None
                raise _ReturnMo2D(valeur)
            elif typ == "break":
                if not dans_boucle: raise ErreurMo2D(ligne, "break utilisé hors d'une boucle", "place break dans while, for ou repeat")
                raise _BreakMo2D()
            elif typ == "continue":
                if not dans_boucle: raise ErreurMo2D(ligne, "continue utilisé hors d'une boucle", "place continue dans while, for ou repeat")
                raise _ContinueMo2D()
            elif typ == "if":
                if runtime:
                    noeud.setdefault("_derniere_execution", -1)
                    branches = noeud["branches"]
                    for condition, corps, n in branches:
                        if condition is None or evaluer_condition_mo2d(condition, memoire, objets):
                            _executer_noeuds(corps, objets, commandes, memoire, noms, True, profondeur+1, dans_boucle, dans_fonction)
                            break
                else:
                    for condition, corps, n in noeud["branches"]:
                        if condition is None or evaluer_condition_mo2d(condition, memoire, objets):
                            _executer_noeuds(corps, objets, commandes, memoire, noms, False, profondeur+1, dans_boucle, dans_fonction)
                            break
            elif typ == "every":
                commandes.append({"fonction": "_every", "famille": "controle",
                                  "secondes": float(noeud["procedes"].get("seconds", 1)),
                                  "corps": noeud["corps"], "ligne": ligne, "_dernier": 0,
                                  "dans_fonction": dans_fonction})
            elif typ in ("while", "repeat", "for"):
                p = noeud["procedes"]
                if typ == "repeat":
                    fois = int(p.get("times", p.get("count", 0)))
                    if fois < 0: raise ValueError("repeat exige un nombre positif")
                    if fois > 10000: raise ValueError("repeat dépasse 10000 tours")
                    for _ in range(fois):
                        try: _executer_noeuds(noeud["corps"], objets, commandes, memoire, noms, runtime, profondeur+1, True, dans_fonction)
                        except _ContinueMo2D: continue
                        except _BreakMo2D: break
                elif typ == "while":
                    tours = 0
                    while evaluer_condition_mo2d(p.get("condition"), memoire, objets):
                        tours += 1
                        if tours > 10000: raise ValueError("while dépasse 10000 tours")
                        try: _executer_noeuds(noeud["corps"], objets, commandes, memoire, noms, runtime, profondeur+1, True, dans_fonction)
                        except _ContinueMo2D: continue
                        except _BreakMo2D: break
                else:
                    motif = str(p.get("name", ""))
                    trouve = re.search(r"\$([A-Za-z_][A-Za-z0-9_]*)$", motif)
                    variable = p.get("variable", trouve.group(1) if trouve else "i")
                    depart = int(p.get("from", p.get("start", 0)))
                    fin = int(p.get("to", p.get("end", 0)))
                    pas = int(p.get("step", 1))
                    if pas == 0: raise ValueError("for step ne peut pas être zéro")
                    total = len(range(depart, fin, pas))
                    if total > 10000: raise ValueError("for dépasse 10000 tours")
                    avait_variable = variable in memoire
                    ancienne_variable = memoire.get(variable)
                    for valeur in range(depart, fin, pas):
                        memoire[variable] = valeur
                        try: _executer_noeuds(noeud["corps"], objets, commandes, memoire, noms, runtime, profondeur+1, True, dans_fonction)
                        except _ContinueMo2D: continue
                        except _BreakMo2D: break
                    if avait_variable:
                        memoire[variable] = ancienne_variable
                    else:
                        memoire.pop(variable, None)
        except (_BreakMo2D, _ContinueMo2D, _ReturnMo2D):
            raise
        except ErreurMo2D:
            raise
        except Exception as exc:
            raise ErreurMo2D(ligne, str(exc), "corrige le contrôle ou sa condition")


def _appeler_fonction(nom, ligne, objets, commandes, memoire, noms, runtime=False):
    global APPELS_FONCTIONS_EN_COURS
    if nom not in FONCTIONS_APPEL:
        raise ErreurMo2D(ligne, "la fonction d'appel " + nom + " n'existe pas. Crée-la avec !" + nom + " : { ... } avant de l'appeler",
                         "définis la fonction avec !" + nom + " : { ... } avant son premier appel")
    if APPELS_FONCTIONS_EN_COURS >= MAX_APPELS_FONCTIONS:
        raise ErreurMo2D(ligne, "la limite de 10000 appels récursifs est dépassée",
                         "arrête la récursion ou ajoute une condition d'arrêt")
    APPELS_FONCTIONS_EN_COURS += 1
    try:
        try:
            _executer_noeuds(FONCTIONS_APPEL[nom]["corps"], objets, commandes, memoire, noms,
                             runtime, 0, False, True)
        except _ReturnMo2D as retour:
            return retour.valeur
        return None
    finally:
        APPELS_FONCTIONS_EN_COURS -= 1


def executer_controles(controles, objets, commandes, memoire, noms, frame):
    maintenant = pygame.time.get_ticks() / 1000.0 if pygame is not None else time.monotonic()
    for controle in controles:
        ligne = controle.get("ligne", 1)
        try:
            if controle["fonction"] == "_if":
                for condition, corps, no in controle["branches"]:
                    if condition is None or evaluer_condition_mo2d(condition, memoire, objets):
                        _executer_noeuds(corps, objets, commandes, memoire, noms, True)
                        break
            elif controle["fonction"] == "_every":
                intervalle = float(controle.get("secondes", 1))
                if intervalle <= 0:
                    raise ValueError("every seconds doit être supérieur à zéro")
                if maintenant - controle.get("_dernier", 0) >= intervalle:
                    controle["_dernier"] = maintenant
                    _executer_noeuds(controle.get("corps", []), objets, commandes, memoire, noms, True, 0, False, controle.get("dans_fonction", False))
        except ErreurMo2D:
            raise
        except Exception as exc:
            raise ErreurMo2D(ligne, str(exc), "corrige le bloc de contrôle")





def valider_noeuds_conditionnels(noeuds, memoire, noms, dans_boucle=False):
    """Valide les erreurs des blocs if/every avant de lancer la fenêtre."""
    variables = set(memoire)

    def collecter_variables(liste):
        for n in liste:
            if n["type"] == "instruction":
                m = re.match(r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s*<<", n["texte"])
                if m: variables.add(m.group(1))
            if n["type"] == "for":
                motif = str(n["procedes"].get("name", ""))
                trouve = re.search(r"\$([A-Za-z_][A-Za-z0-9_]*)$", motif)
                variables.add(n["procedes"].get("variable", trouve.group(1) if trouve else "i"))
            if n["type"] == "if":
                for condition, corps, numero in n["branches"]:
                    collecter_variables(corps)
            elif "corps" in n:
                collecter_variables(n["corps"])
    collecter_variables(noeuds)

    def valider_condition(condition, numero):
        if not condition:
            raise ErreurMo2D(numero, "condition manquante", "écris directement une expression après les deux-points")
        expression = str(condition).replace("||", " or ").replace("&&", " and ")
        expression = remplacer_variables_dollar(expression)
        try:
            arbre = ast.parse(expression, mode="eval")
        except SyntaxError:
            raise ErreurMo2D(numero, "condition invalide", "vérifie les comparaisons et les opérateurs")
        def visiter(n):
            if isinstance(n, ast.Expression):
                visiter(n.body)
            elif isinstance(n, ast.Constant):
                if not isinstance(n.value, (str, int, float, bool)):
                    raise ErreurMo2D(numero, "valeur interdite dans la condition", "utilise un nombre, un texte ou un booléen")
            elif isinstance(n, ast.Name):
                nom = nom_variable_dollar(n.id)
                if nom is not None:
                    if nom not in variables:
                        raise ErreurMo2D(numero, "la variable " + nom + " n'existe pas", "crée-la avec " + nom + " << valeur;")
                elif n.id not in ("true", "false", "True", "False"):
                    raise ErreurMo2D(numero, "il manque $ devant la variable " + n.id, "écris $" + n.id + " pour lire la variable")
            elif isinstance(n, ast.BoolOp) and isinstance(n.op, (ast.And, ast.Or)):
                for v in n.values: visiter(v)
            elif isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.Not):
                visiter(n.operand)
            elif isinstance(n, ast.Compare):
                visiter(n.left)
                for v in n.comparators: visiter(v)
                for op in n.ops:
                    if not isinstance(op, (ast.Eq, ast.NotEq, ast.Gt, ast.GtE, ast.Lt, ast.LtE)):
                        raise ErreurMo2D(numero, "comparateur interdit", "utilise ==, !=, >, >=, < ou <=")
            elif isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "random":
                if len(n.args) != 2:
                    raise ErreurMo2D(numero, "random exige deux nombres entiers", "utilise random(minimum, maximum)")
                for arg in n.args: visiter(arg)
            elif isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "touch":
                if len(n.args) != 2:
                    raise ErreurMo2D(numero, "touch exige deux noms d'objets", "utilise touch(objet1,objet2)")
                for arg in n.args:
                    if isinstance(arg, ast.Name):
                        nom_objet = arg.id
                    elif isinstance(arg, ast.Constant) and isinstance(arg.value, str):
                        nom_objet = arg.value
                    else:
                        raise ErreurMo2D(numero, "nom d'objet invalide dans touch", "utilise les noms sans guillemets")
                    if nom_objet not in noms:
                        raise ErreurMo2D(numero, "le nom " + nom_objet + " n'existe pas", "vérifie les noms dans touch()")
            else:
                raise ErreurMo2D(numero, "expression interdite dans la condition", "utilise des comparaisons, &&, || ou touch()")
        visiter(arbre)

    def parcourir(liste, boucle=False, bloc_runtime=False):
        for n in liste:
            typ, numero = n["type"], n["ligne"]
            if not bloc_runtime and typ in ("instruction", "show", "break", "continue"):
                continue
            if typ == "show":
                m = re.fullmatch(r"show\s*\(\s*\$([A-Za-z_][A-Za-z0-9_]*)\s*\)\s*;?", n["texte"])
                if not m:
                    raise ErreurMo2D(numero, "show attend un seul nom de variable precede de $", "écris show($score)")
                if m.group(1) not in variables:
                    raise ErreurMo2D(numero, "la variable " + m.group(1) + " n'existe pas", "crée-la avant show()")
            elif typ == "break" or typ == "continue":
                if not boucle:
                    raise ErreurMo2D(numero, typ + " utilisé hors d'une boucle", "place-le dans while, for ou repeat")
            elif typ == "instruction":
                texte = n["texte"]
                if re.match(r"^\s*[A-Za-z_][A-Za-z0-9_]*\s*<<", texte):
                    # Valider la syntaxe et les noms sans exécuter l'expression.
                    nom, expression = [p.strip() for p in texte[:-1].split("<<", 1)]
                    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", nom):
                        raise ErreurMo2D(numero, "nom de variable invalide", "utilise un nom simple sans espace")
                    if nom in ("true", "false"):
                        raise ErreurMo2D(numero, "le nom " + nom + " est reserve aux booleens", "choisis un autre nom de variable")
                    expression = remplacer_variables_dollar(expression)
                    try: arbre_expr = ast.parse(expression, mode="eval")
                    except SyntaxError: raise ErreurMo2D(numero, "expression invalide", "vérifie les calculs et les parenthèses")
                    for elem in ast.walk(arbre_expr):
                        if isinstance(elem, ast.Name):
                            nom_lu = nom_variable_dollar(elem.id)
                            if nom_lu is not None:
                                if nom_lu not in variables:
                                    raise ErreurMo2D(numero, "la variable " + nom_lu + " n'existe pas", "crée-la avant de l'utiliser")
                            elif elem.id not in ("true", "false", "True", "False", "random"):
                                raise ErreurMo2D(numero, "il manque $ devant la variable " + elem.id, "écris $" + elem.id + " pour lire la variable")
                        if isinstance(elem, ast.BinOp) and not isinstance(elem.op, (ast.Add, ast.Sub, ast.Mult, ast.Div, ast.Mod)):
                            raise ErreurMo2D(numero, "opérateur de calcul interdit", "utilise +, -, *, / ou %")
                    variables.add(nom)
                elif re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*:", texte) and re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*:", texte).group(1) in FONCTIONS_APPEL:
                    nom_fonction = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*:", texte).group(1)
                    raise ErreurMo2D(numero, "pas de procédés après le nom d'une fonction d'appel. Écris pointsSoin << 50; puis " + nom_fonction + ";",
                                     "règle la fonction avec une variable, puis appelle-la sans procédé")
                elif ":" in texte:
                    try:
                        obj = analyser_ligne(texte)
                    except Exception as exc:
                        raise ErreurMo2D(numero, str(exc), "corrige cette fonction ou ses procédés")
                    if obj:
                        for brut in obj.get("_procedes_bruts", {}).values():
                            if isinstance(brut, str):
                                for variable in re.findall(r"\$([A-Za-z_][A-Za-z0-9_]*)", brut):
                                    if variable not in variables:
                                        raise ErreurMo2D(numero, "la variable " + variable + " n'existe pas", "crée-la avant de l'utiliser")
                        nom = obj.get("name")
                        if nom:
                            if nom in noms:
                                precedent = noms[nom]
                                ligne_creation = precedent[1] if isinstance(precedent, tuple) else precedent
                                raise ErreurMo2D(numero, "nom déjà créé : {} (créé ligne {})".format(nom, ligne_creation), "choisis un autre nom")
                            noms[nom] = ("reserve", numero)
                        if obj.get("famille") != "liste":
                            cles_cibles = ("target", "with", "follow", "attach")
                        else:
                            cles_cibles = ()
                        for cle in cles_cibles:
                            cible = obj.get(cle)
                            if cle == "follow" and isinstance(cible, bool): continue
                            if cible and str(cible) not in noms:
                                raise ErreurMo2D(numero, "le nom " + str(cible) + " n'existe pas", "vérifie target, with ou follow")
            elif typ == "if":
                for condition, corps, no in n["branches"]:
                    if condition is not None: valider_condition(condition, no)
                    parcourir(corps, boucle, True)
            elif typ == "every":
                parcourir(n["corps"], False, True)
            elif typ in ("while", "for", "repeat"):
                if bloc_runtime:
                    parcourir(n["corps"], True, True)

    parcourir(noeuds, dans_boucle, False)



def lire_fichier(nom_du_fichier):
    global MEMOIRE_INITIALE, FONCTIONS_APPEL, APPELS_FONCTIONS_EN_COURS, IMPORTS_RESSOURCES, DOSSIER_JEU_ACTUEL
    chemin = nom_du_fichier if os.path.isabs(nom_du_fichier) else os.path.join(DOSSIER, nom_du_fichier)
    if not os.path.isfile(chemin):
        raise ErreurMo2D(1, "mon_jeu.txt introuvable", "place mon_jeu.txt à côté de Mo2-3D.exe")
    try:
        with open(chemin, "r", encoding="utf-8-sig") as fichier:
            source = fichier.read()
    except OSError as exc:
        raise ErreurMo2D(1, "impossible de lire mon_jeu.txt : " + str(exc), "vérifie le fichier et ses permissions")
    MEMOIRE_INITIALE = {"score": 0, "life": 3, "timer": 60}
    IMPORTS_RESSOURCES = {}
    DOSSIER_JEU_ACTUEL = os.path.dirname(os.path.abspath(chemin))
    FONCTIONS_APPEL = {}
    APPELS_FONCTIONS_EN_COURS = 0
    objets, commandes = [], []
    noms = {}
    arbre = analyser_structure(source)

    # Les définitions sont enregistrées avant l'exécution, mais un appel
    # placé avant sa définition reste interdit par la vérification des lignes.
    def trouver_definitions(liste, niveau=0):
        resultat = []
        for element in liste:
            if element["type"] == "function_def":
                if niveau != 0:
                    raise ErreurMo2D(element["ligne"], "une fonction d'appel doit être définie au niveau principal",
                                     "place !nom : { ... } en dehors des autres blocs")
                resultat.append(element)
                resultat.extend(trouver_definitions(element["corps"], niveau + 1))
            elif "corps" in element:
                resultat.extend(trouver_definitions(element["corps"], niveau + 1))
            elif element["type"] == "if":
                for _, corps, _ in element["branches"]:
                    resultat.extend(trouver_definitions(corps, niveau + 1))
        return resultat

    definitions = trouver_definitions(arbre)
    noms_variables = set(MEMOIRE_INITIALE)
    def collecter_noms_variables(liste):
        for element in liste:
            if element["type"] == "instruction":
                affectation = re.match(r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s*<<", element["texte"])
                if affectation:
                    noms_variables.add(affectation.group(1))
            if element["type"] == "if":
                for _, corps, _ in element["branches"]:
                    collecter_noms_variables(corps)
            elif "corps" in element:
                collecter_noms_variables(element["corps"])
    collecter_noms_variables(arbre)

    reserves = FONCTIONS_JEU | FONCTIONS_FORMES | {
        "show", "if", "else", "while", "for", "repeat", "every",
        "break", "continue", "return", "add", "remove", "random", "touch"
    }
    for definition in definitions:
        nom = definition["nom"]
        if nom in FONCTIONS_APPEL:
            premiere = FONCTIONS_APPEL[nom]["ligne"]
            raise ErreurMo2D(definition["ligne"],
                             "la fonction d'appel " + nom + " existe déjà, créée ligne " + str(premiere),
                             "choisis un autre nom de fonction")
        if nom in reserves:
            raise ErreurMo2D(definition["ligne"], "le nom " + nom + " est déjà utilisé par une fonction du moteur",
                             "choisis un nom qui ne correspond pas à une fonction Mo2-3D")
        if nom in noms_variables:
            raise ErreurMo2D(definition["ligne"], "le nom " + nom + " est déjà utilisé par une variable",
                             "choisis un nom différent de tes variables")
        FONCTIONS_APPEL[nom] = {"corps": definition["corps"], "ligne": definition["ligne"]}

    programme = [element for element in arbre if element["type"] != "function_def"]

    def valider_appels(liste, dans_fonction=False):
        for element in liste:
            ligne_element = element["ligne"]
            if element["type"] == "return" and not dans_fonction:
                raise ErreurMo2D(ligne_element, "return utilisé en dehors d'une fonction d'appel",
                                 "place return dans un bloc !nom : { ... }")
            if element["type"] == "call":
                nom_appel = element["nom"]
                definition = FONCTIONS_APPEL.get(nom_appel)
                if definition is None or definition["ligne"] > ligne_element:
                    raise ErreurMo2D(ligne_element,
                                     "la fonction d'appel " + nom_appel + " n'existe pas. Crée-la avec !" + nom_appel + " : { ... } avant de l'appeler",
                                     "définis la fonction avant son premier appel")
            if element["type"] == "instruction":
                appel_affectation = re.fullmatch(r"\s*([A-Za-z_][A-Za-z0-9_]*)\s*<<\s*([A-Za-z_][A-Za-z0-9_]*)\s*;\s*", element["texte"])
                if appel_affectation and appel_affectation.group(2) in FONCTIONS_APPEL:
                    nom_appel = appel_affectation.group(2)
                    if FONCTIONS_APPEL[nom_appel]["ligne"] > ligne_element:
                        raise ErreurMo2D(ligne_element,
                                         "la fonction d'appel " + nom_appel + " n'existe pas. Crée-la avec !" + nom_appel + " : { ... } avant de l'appeler",
                                         "définis la fonction avant son premier appel")
            if element["type"] == "if":
                for _, corps, _ in element["branches"]:
                    valider_appels(corps, dans_fonction)
            elif "corps" in element and element["type"] != "function_def":
                valider_appels(element["corps"], dans_fonction)

    valider_appels(programme, False)
    for definition in definitions:
        valider_appels(definition["corps"], True)
    # Les if sont conservés pour être évalués pendant la partie.
    def preparer(noeuds):
        resultat = []
        for n in noeuds:
            copie = dict(n)
            if n["type"] == "if":
                copie["branches"] = [(condition, preparer(corps), no) for condition, corps, no in n["branches"]]
            elif "corps" in copie:
                copie["corps"] = preparer(copie["corps"])
            resultat.append(copie)
        return resultat
    programme = preparer(programme)
    for nom, definition in list(FONCTIONS_APPEL.items()):
        definition["corps"] = preparer(definition["corps"])
    arbre = programme
    # Exécuter les instructions de préparation et collecter les blocs every.
    def executer_prepare(noeuds):
        for n in noeuds:
            if n["type"] == "if":
                commandes.append({"fonction":"_if","famille":"controle","branches":n["branches"],"ligne":n["ligne"]})
            elif n["type"] == "every":
                p=n["procedes"]
                try: intervalle=float(p.get("seconds",1))
                except Exception: intervalle=0
                if intervalle <= 0:
                    raise ErreurMo2D(n["ligne"],"every seconds doit être supérieur à zéro","utilise un nombre positif")
                commandes.append({"fonction":"_every","famille":"controle","secondes":intervalle,
                                  "corps":n["corps"],"ligne":n["ligne"],"_dernier":0})
            else:
                # while/for/repeat sont exécutés pendant la préparation.
                _executer_noeuds([n], objets, commandes, MEMOIRE_INITIALE, noms, False)
    try:
        executer_prepare(arbre)
    except ErreurMo2D:
        raise
    except Exception as exc:
        raise ErreurMo2D(1,str(exc),"corrige le programme")
    # Les blocs if/every sont validés avant l'ouverture du jeu, même s'ils ne se déclenchent pas.
    valider_noeuds_conditionnels(arbre, MEMOIRE_INITIALE, noms)
    # Vérifier les références statiques aux objets après lecture complète.
    noms_objets=set(noms)
    for cmd in commandes:
        if cmd.get("famille") != "jeu": continue
        for cle in ("target","with","follow"):
            cible=cmd.get(cle)
            if cle == "follow" and isinstance(cible, bool):
                continue
            if cible and str(cible) not in noms_objets:
                raise ErreurMo2D(cmd.get("_ligne",1),"le nom "+str(cible)+" n'existe pas","vérifie target/with/follow et crée d'abord l'objet")
    return objets + commandes

def points_polygone_regulier(px, py, largeur, hauteur, nombre, angle=-math.pi / 2):
    return [
        (round(px + largeur / 2 + math.cos(angle + i * 2 * math.pi / nombre) * largeur / 2),
         round(py + hauteur / 2 + math.sin(angle + i * 2 * math.pi / nombre) * hauteur / 2))
        for i in range(nombre)
    ]


def dessiner_figure_plane(surface, objet):
    fonction = objet["fonction"]
    px, py = objet["px"], objet["py"]
    largeur, hauteur = objet["x"], objet["y"]
    couleur, bord = objet["couleur"], objet["border"]
    epaisseur = objet["borderSize"] if objet["borderSize"] > 0 else 0
    rect = pygame.Rect(px, py, largeur, hauteur)
    rempli = objet["fill"]

    if fonction in ("square", "rectangle"):
        if objet["round"] > 0:
            rayon = min(objet["round"], largeur // 2, hauteur // 2)
            if rempli:
                pygame.draw.rect(surface, couleur, rect, border_radius=rayon)
            if epaisseur:
                pygame.draw.rect(surface, bord, rect, epaisseur, border_radius=rayon)
        else:
            if rempli:
                pygame.draw.rect(surface, couleur, rect)
            if epaisseur:
                pygame.draw.rect(surface, bord, rect, epaisseur)
        return

    if fonction == "line":
        if epaisseur <= 0:
            return
        depart = (px, py + hauteur // 2)
        arrivee = (px + largeur, py + hauteur // 2)
        pygame.draw.line(surface, couleur, depart, arrivee, epaisseur)
        return

    if fonction in ("circle", "oval"):
        if rempli:
            pygame.draw.ellipse(surface, couleur, rect)
        if epaisseur:
            pygame.draw.ellipse(surface, bord, rect, epaisseur)
        return

    if fonction == "triangle":
        points = [(px + largeur // 2, py), (px + largeur, py + hauteur), (px, py + hauteur)]
    elif fonction == "diamond":
        points = [(px + largeur // 2, py), (px + largeur, py + hauteur // 2), (px + largeur // 2, py + hauteur), (px, py + hauteur // 2)]
    elif fonction == "pentagon":
        points = points_polygone_regulier(px, py, largeur, hauteur, 5)
    elif fonction == "hexagon":
        points = points_polygone_regulier(px, py, largeur, hauteur, 6, -math.pi / 6)
    elif fonction == "octagon":
        points = points_polygone_regulier(px, py, largeur, hauteur, 8, -math.pi / 8)
    elif fonction == "trapezoid":
        retrait = largeur * 0.22
        points = [(round(px + retrait), py), (round(px + largeur - retrait), py), (px + largeur, py + hauteur), (px, py + hauteur)]
    elif fonction == "parallelogram":
        decalage = largeur * 0.22
        points = [(round(px + decalage), py), (px + largeur, py), (round(px + largeur - decalage), py + hauteur), (px, py + hauteur)]
    elif fonction == "star":
        points = []
        for i in range(10):
            angle = -math.pi / 2 + i * math.pi / 5
            rayon = 0.5 if i % 2 == 0 else 0.22
            points.append((round(px + largeur / 2 + math.cos(angle) * largeur * rayon), round(py + hauteur / 2 + math.sin(angle) * hauteur * rayon)))
    elif fonction == "heart":
        points = []
        for i in range(80):
            t = 2 * math.pi * i / 80
            hx = 16 * math.sin(t) ** 3
            hy = 13 * math.cos(t) - 5 * math.cos(2*t) - 2 * math.cos(3*t) - math.cos(4*t)
            points.append((round(px + largeur / 2 + hx * largeur / 34), round(py + hauteur * 0.48 - hy * hauteur / 34)))
    elif fonction == "cross":
        a, b = largeur * 0.33, hauteur * 0.33
        points = [(round(px+a), py), (round(px+largeur-a), py), (round(px+largeur-a), round(py+b)), (px+largeur, round(py+b)), (px+largeur, round(py+hauteur-b)), (round(px+largeur-a), round(py+hauteur-b)), (round(px+largeur-a), py+hauteur), (round(px+a), py+hauteur), (round(px+a), round(py+hauteur-b)), (px, round(py+hauteur-b)), (px, round(py+b)), (round(px+a), round(py+b))]
    elif fonction == "arrow":
        t, pointe = hauteur * 0.35, largeur * 0.35
        points = [(px, round(py + hauteur/2 - t/2)), (round(px + largeur - pointe), round(py + hauteur/2 - t/2)), (round(px + largeur - pointe), py), (px + largeur, round(py + hauteur/2)), (round(px + largeur - pointe), py + hauteur), (round(px + largeur - pointe), round(py + hauteur/2 + t/2)), (px, round(py + hauteur/2 + t/2))]
    else:
        return

    if rempli:
        pygame.draw.polygon(surface, couleur, points)
    if epaisseur:
        pygame.draw.polygon(surface, bord, points, epaisseur)

def facteur_perspective(pz):
    return FOCALE / (FOCALE + float(pz))


def teinter(couleur, facteur):
    return tuple(max(0, min(255, int(v * facteur))) for v in couleur[:3])


def projeter_point(objet, point):
    lx, ly, lz = point
    # Rotations 3D autour du centre local de l'objet.
    rx = math.radians(objet.get("rotationX", 0))
    ry = math.radians(objet.get("rotationY", 0))
    rz = math.radians(objet.get("rotationZ", objet.get("rotation", 0)))
    y1, z1 = ly * math.cos(rx) - lz * math.sin(rx), ly * math.sin(rx) + lz * math.cos(rx)
    x2, z2 = lx * math.cos(ry) + z1 * math.sin(ry), -lx * math.sin(ry) + z1 * math.cos(ry)
    lx, ly = x2 * math.cos(rz) - y1 * math.sin(rz), x2 * math.sin(rz) + y1 * math.cos(rz)
    lz = z2
    facteur = facteur_perspective(objet["pz"] + lz)
    centre_x, centre_y = LARGEUR / 2, HAUTEUR / 2
    # La profondeur locale decale legerement la figure en diagonale.
    ecran_x = centre_x + (objet["px"] - centre_x) * facteur + lx * facteur + lz * facteur * 0.42
    ecran_y = centre_y + (objet["py"] - centre_y) * facteur + ly * facteur - lz * facteur * 0.24
    return (round(ecran_x), round(ecran_y))


def dessiner_maillage(surface, objet, sommets, faces):
    projetes = [projeter_point(objet, p) for p in sommets]
    faces_triees = sorted(faces, key=lambda face: sum(sommets[i][2] for i in face[0]) / len(face[0]), reverse=True)
    for indices, ombrage in faces_triees:
        points = [projetes[i] for i in indices]
        if objet.get("wireframe", False):
            continue
        facteur = ombrage if objet.get("light", True) else 1.0
        pygame.draw.polygon(surface, teinter(objet["couleur"], facteur), points)
        if objet.get("borderSize", 2) > 0:
            pygame.draw.polygon(surface, objet.get("border", (0, 0, 0)), points, objet["borderSize"])
    if objet.get("wireframe", False) and objet.get("borderSize", 2) > 0:
        aretes = set()
        for indices, _ in faces:
            for i in range(len(indices)):
                aretes.add(tuple(sorted((indices[i], indices[(i + 1) % len(indices)]))))
        for a, b in aretes:
            pygame.draw.line(surface, objet.get("border", (0, 0, 0)), projetes[a], projetes[b], objet["borderSize"])


def maillage_extrude(points2d, profondeur):
    n = len(points2d)
    sommets = [(x, y, -profondeur / 2) for x, y in points2d] + [(x, y, profondeur / 2) for x, y in points2d]
    faces = [(tuple(range(n)), 0.72), (tuple(range(n, 2*n)), 1.12)]
    for i in range(n):
        j = (i + 1) % n
        faces.append(((i, j, j+n, i+n), 0.82 if i % 2 else 0.96))
    return sommets, faces


def polygone_etoile(largeur, hauteur, coeur=False):
    points = []
    if coeur:
        for i in range(64):
            t = 2 * math.pi * i / 64
            hx = 16 * math.sin(t) ** 3
            hy = 13 * math.cos(t) - 5 * math.cos(2*t) - 2 * math.cos(3*t) - math.cos(4*t)
            points.append((hx * largeur / 34, -hy * hauteur / 34))
    else:
        for i in range(10):
            a = -math.pi / 2 + i * math.pi / 5
            r = 0.5 if i % 2 == 0 else 0.22
            points.append((math.cos(a) * largeur * r, math.sin(a) * hauteur * r))
    return points


def maillage_tube(rx, ry, hauteur, nombre=16, cone=False):
    sommets, faces = [], []
    if cone:
        for i in range(nombre):
            angle = 2 * math.pi * i / nombre
            sommets.append((math.cos(angle) * rx, hauteur / 2, math.sin(angle) * ry))
        pointe = len(sommets)
        sommets.append((0, -hauteur / 2, 0))
        faces.append((tuple(range(nombre)), 0.68))
        for i in range(nombre):
            j = (i + 1) % nombre
            faces.append(((i, j, pointe), 0.82 + 0.2 * abs(math.cos(2 * math.pi * i / nombre))))
        return sommets, faces

    for niveau, y in enumerate((-hauteur / 2, hauteur / 2)):
        for i in range(nombre):
            angle = 2 * math.pi * i / nombre
            sommets.append((math.cos(angle) * rx, y, math.sin(angle) * ry))
    for i in range(nombre):
        j = (i + 1) % nombre
        faces.append(((i, j, nombre + j, nombre + i),
                      0.72 + 0.25 * abs(math.cos(2 * math.pi * i / nombre))))
    faces.append((tuple(range(nombre)), 0.68))
    faces.append((tuple(range(nombre, 2 * nombre)), 1.08))
    return sommets, faces


def dessiner_solide(surface, objet):
    f = objet["fonction"]
    w, h, d = float(objet["x"]), float(objet["y"]), float(objet["z"])
    hx, hy, hz = w/2, h/2, d/2
    sommets, faces = [], []

    if f in ("cube", "box", "platform"):
        sommets = [(-hx,-hy,-hz),(hx,-hy,-hz),(hx,hy,-hz),(-hx,hy,-hz),
                   (-hx,-hy,hz),(hx,-hy,hz),(hx,hy,hz),(-hx,hy,hz)]
        faces = [((0,1,2,3),0.72),((4,5,6,7),1.12),((0,1,5,4),0.95),
                 ((1,2,6,5),0.68),((2,3,7,6),0.62),((3,0,4,7),0.82)]
    elif f == "pyramid":
        sommets = [(-hx,hy,-hz),(hx,hy,-hz),(hx,hy,hz),(-hx,hy,hz),(0,-hy,0)]
        faces = [((0,1,4),0.72),((1,2,4),0.95),((2,3,4),0.65),((3,0,4),0.85),((0,1,2,3),0.58)]
    elif f == "prism":
        tri = [(-hx,hy,-hz),(hx,hy,-hz),(0,-hy,-hz)]
        sommets = tri + [(x,y,hz) for x,y,z0 in tri]
        faces = [((0,1,2),0.72),((3,5,4),1.08),((0,1,4,3),0.9),((1,2,5,4),0.72),((2,0,3,5),0.62)]
    elif f == "diamond3d":
        sommets = [(0,-hy,0),(0,hy,0),(-hx,0,0),(hx,0,0),(0,0,-hz),(0,0,hz)]
        faces = [((0,2,4),1.08),((0,4,3),0.88),((0,3,5),1.0),((0,5,2),0.72),
                 ((1,4,2),0.62),((1,3,4),0.78),((1,5,3),0.68),((1,2,5),0.82)]
    elif f in ("cylinder", "cone"):
        sommets, faces = maillage_tube(hx, hz, h, 20, cone=(f == "cone"))
    elif f in ("star3d", "heart3d", "cross3d", "arrow3d"):
        if f == "star3d":
            forme = polygone_etoile(w, h)
        elif f == "heart3d":
            forme = polygone_etoile(w, h, True)
        elif f == "cross3d":
            a, b = w*0.33, h*0.33
            forme = [(-a,-hy),(a,-hy),(a,-b),(hx,-b),(hx,b),(a,b),(a,hy),(-a,hy),(-a,b),(-hx,b),(-hx,-b),(-a,-b)]
        else:
            t, p = h*0.35, w*0.35
            forme = [(-hx,-t/2),(hx-p,-t/2),(hx-p,-hy),(hx,0),(hx-p,hy),(hx-p,t/2),(-hx,t/2)]
        sommets, faces = maillage_extrude(forme, d)
    elif f == "capsule":
        # Capsule verticale : cylindre central et deux calottes arrondies en maillage.
        rings = 12
        for i in range(rings + 1):
            angle = -math.pi/2 + math.pi * i / rings
            cy = -hy/2 + math.sin(angle) * hy/2
            radius = max(0.02, math.cos(angle))
            for j in range(16):
                a = 2*math.pi*j/16
                sommets.append((math.cos(a)*hx*radius, cy, math.sin(a)*hz*radius))
        for i in range(rings):
            for j in range(16):
                j2=(j+1)%16
                a=i*16+j; b=i*16+j2; cc=(i+1)*16+j2; dd=(i+1)*16+j
                faces.append(((a,b,cc,dd),0.8+0.2*abs(math.cos(a))))
    elif f == "torus":
        # Anneau simplifie en ellipse avec contour exterieur et interieur.
        centre_rx, centre_ry = max(1,hx-hz/2), max(1,hy-hz/2)
        points = []
        for i in range(64):
            a=2*math.pi*i/64
            points.append((math.cos(a)*centre_rx, math.sin(a)*centre_ry))
        outer = [(math.cos(2*math.pi*i/64)*(centre_rx+hz/2), math.sin(2*math.pi*i/64)*(centre_ry+hz/2)) for i in range(64)]
        inner = [(math.cos(2*math.pi*i/64)*max(1,centre_rx-hz/2), math.sin(2*math.pi*i/64)*max(1,centre_ry-hz/2)) for i in range(64)]
        points = outer + list(reversed(inner))
        sommets, faces = maillage_extrude(points, max(2,d*0.35))
    elif f in ("sphere", "oval3d"):
        # Ellipsoide ombre avec reflet, projete en fausse perspective.
        centre = projeter_point(objet, (0,0,0))
        facteur = facteur_perspective(objet["pz"])
        rw, rh = max(2,round(hx*2*facteur)), max(2,round(hy*2*facteur))
        rect = pygame.Rect(centre[0]-rw//2, centre[1]-rh//2, rw, rh)
        pygame.draw.ellipse(surface, objet["couleur"], rect)
        if objet.get("light", True):
            for etape in range(1, 9):
                r = rect.inflate(-etape*max(1,rw//12), -etape*max(1,rh//12))
                pygame.draw.ellipse(surface, teinter(objet["couleur"], 1-etape*0.055), r)
            reflet = (rect.x+rw//3, rect.y+rh//3)
            pygame.draw.ellipse(surface, (255,255,255), pygame.Rect(reflet[0]-max(2,rw//10), reflet[1]-max(2,rh//10), max(3,rw//5), max(3,rh//5)))
        if objet.get("wireframe", False):
            pygame.draw.ellipse(surface, objet.get("border", (0,0,0)), rect, max(1, objet.get("borderSize", 2)))
            for k in (-0.5, 0, 0.5):
                pygame.draw.arc(surface, objet.get("border", (0,0,0)), rect.inflate(round(k*rw), 0), 0, math.pi*2, 1)
        elif objet.get("borderSize", 2) > 0:
            pygame.draw.ellipse(surface, objet.get("border", (0,0,0)), rect, objet["borderSize"])
        return

    if sommets and faces:
        dessiner_maillage(surface, objet, sommets, faces)


def dessiner_objet(surface, objet):
    """Applique les effets communs : visibilite, ombre, opacite et rotation 2D."""
    if not objet.get("visible", True) or objet.get("opacity", 100) <= 0:
        return
    couche = pygame.Surface((LARGEUR, HAUTEUR), pygame.SRCALPHA)
    if objet["famille"] == "personnage2d":
        image = objet.get("data")
        if image is None: return
        largeur = max(1, int(float(objet["x"]) * float(objet.get("scale",1))))
        hauteur = max(1, int(float(objet["y"]) * float(objet.get("scale",1))))
        sprite = pygame.transform.smoothscale(image, (largeur, hauteur))
        if objet.get("rotation",0): sprite = pygame.transform.rotate(sprite, -float(objet["rotation"]))
        if objet.get("opacity",100) < 100: sprite.set_alpha(int(255*max(0,float(objet.get("opacity",100)))/100))
        surface.blit(sprite, (int(objet["px"]), int(objet["py"])))
        return
    if objet["famille"] == "personnage3d":
        # Le fichier de modèle est conservé comme ressource 3D ; le moteur
        # actuel ne décode pas encore les maillages OBJ/GLB/GLTF/FBX.
        return
    if objet["famille"] == "plane":
        dessiner_figure_plane(couche, objet)
    else:
        dessiner_solide(couche, objet)

    # Ombre grise decalée en bas a droite, sous la figure.
    if objet.get("shadow", False):
        masque = pygame.mask.from_surface(couche)
        ombre = masque.to_surface(setcolor=(90, 90, 90, 150), unsetcolor=(0, 0, 0, 0))
        surface.blit(ombre, (6, 6))

    if objet["famille"] == "plane" and objet.get("rotation", 0):
        zone = couche.get_bounding_rect()
        if zone.width and zone.height:
            zone.inflate_ip(8, 8)
            zone.clamp_ip(couche.get_rect())
            extrait = couche.subsurface(zone).copy()
            extrait = pygame.transform.rotate(extrait, -objet["rotation"])
            position = extrait.get_rect(center=zone.center)
            couche.fill((0, 0, 0, 0))
            couche.blit(extrait, position)

    couche.set_alpha(round(255 * objet.get("opacity", 100) / 100))
    surface.blit(couche, (0, 0))


def trouver_objet(objets, nom):
    for obj in objets:
        if obj.get("name") == nom and not obj.get("detruit"):
            return obj
    return None


class _RectFallback:
    """Rectangle minimal utilisé en mode sans pygame (compilateur / tests)."""
    def __init__(self, x, y, w, h):
        self.x, self.y, self.w, self.h = x, y, w, h

    def colliderect(self, other):
        return (self.x < other.x + other.w and self.x + self.w > other.x and
                self.y < other.y + other.h and self.y + self.h > other.y)


def rectangle_objet(obj):
    x, y = int(obj.get("px", 0)), int(obj.get("py", 0))
    w, h = max(1, int(obj.get("x", 1))), max(1, int(obj.get("y", 1)))
    if pygame is not None:
        return pygame.Rect(x, y, w, h)
    return _RectFallback(x, y, w, h)


def jouer_son(nom, sons, volume=100, boucle=False):
    if not nom or nom == "none" or pygame is None:
        return
    if nom not in sons:
        chemin = None
        for ext in (".wav", ".ogg", ".mp3"):
            try:
                candidat = str(resolve_safe_path(DOSSIER, str(nom) + ext))
            except ValueError:
                continue
            if os.path.isfile(candidat):
                chemin = candidat
                break
        if chemin is None:
            print("Son introuvable :", nom)
            return
        try:
            sons[nom] = pygame.mixer.Sound(chemin)
        except (pygame.error, OSError):
            print("Impossible de lire le son :", chemin)
            return
    try:
        son = sons[nom]
        son.set_volume(max(0, min(100, int(volume))) / 100)
        son.play(-1 if boucle else 0)
    except pygame.error:
        pass


def appliquer_action(action, cible, objets, etat):
    if action in ("hide", "show", "destroy") and cible:
        cible["visible"] = action == "show"
        if action == "destroy":
            cible["detruit"] = True
    elif action == "start":
        etat["demarre"] = True
    elif action == "restart":
        etat["restart"] = True
    elif action == "quit":
        etat["quitter"] = True
    elif action in ("win", "gameover"):
        etat["fin"] = action
    elif action == "jump" and cible:
        cible["vitesse_saut"] = -float(cible.get("jump_power", 10))
    elif action == "show" and cible:
        cible["visible"] = True


def dessiner_grille(surface, grille):
    if not grille or not grille.get("visible", True):
        return
    taille = max(2, int(grille.get("size", 50)))
    couleur = grille.get("couleur", (120, 120, 120))
    epaisseur = max(1, int(grille.get("borderSize", 1)))
    zone = pygame.Rect(int(grille.get("px", 0)), int(grille.get("py", 0)),
                       int(grille.get("x", LARGEUR)), int(grille.get("y", HAUTEUR)))
    for x in range(zone.left, zone.right + 1, taille):
        pygame.draw.line(surface, couleur, (x, zone.top), (x, zone.bottom), epaisseur)
    for y in range(zone.top, zone.bottom + 1, taille):
        pygame.draw.line(surface, couleur, (zone.left, y), (zone.right, y), epaisseur)


def dessiner_interface(surface, commandes, variables, horloge_animation):
    for cmd in sorted(commandes, key=lambda c: c.get("layer", 10)):
        f = cmd["fonction"]
        if f == "text" and cmd.get("visible", True):
            police = pygame.font.SysFont(None, max(8, int(cmd.get("size", 20))))
            contenu = str(cmd.get("content", "")).replace("_", " ")
            contenu = re.sub(r"\{([A-Za-z0-9_]+)\}", lambda m: str(variables.get(m.group(1), m.group(0))), contenu)
            image = police.render(contenu, True, cmd.get("couleur", (0,0,0)))
            if cmd.get("shadow",False):
                ombre=police.render(contenu,True,(100,100,100))
                surface.blit(ombre,(int(cmd["px"])+2,int(cmd["py"])+2))
            if cmd.get("rotation",0):
                image=pygame.transform.rotate(image,-float(cmd["rotation"]))
            if cmd.get("opacity", 100) < 100:
                image.set_alpha(int(255 * cmd["opacity"] / 100))
            surface.blit(image, (int(cmd["px"]), int(cmd["py"])))
        elif f == "button" and cmd.get("visible", True):
            rect = pygame.Rect(int(cmd["px"]), int(cmd["py"]), int(cmd["x"]), int(cmd["y"]))
            pygame.draw.rect(surface, cmd.get("couleur", (255,255,255)), rect, border_radius=max(0,int(cmd.get("round",10))))
            if cmd.get("borderSize",2) > 0:
                pygame.draw.rect(surface, cmd.get("bord",(0,0,0)), rect, int(cmd.get("borderSize",2)), border_radius=max(0,int(cmd.get("round",10))))
            police = pygame.font.SysFont(None, max(8,int(cmd.get("size",20))))
            image = police.render(str(cmd.get("content","")).replace("_"," "), True, (0,0,0))
            surface.blit(image, image.get_rect(center=rect.center))
        elif f == "bar" and cmd.get("visible", True):
            rect = pygame.Rect(int(cmd["px"]),int(cmd["py"]),int(cmd["x"]),int(cmd["y"]))
            pygame.draw.rect(surface,(70,70,70),rect)
            valeur = cmd.get("value",0)
            if isinstance(valeur,str):
                valeur = variables.get(valeur,0)
            maximum = max(1,float(cmd.get("max",100)))
            ratio = max(0,min(1,float(valeur)/maximum))
            interieur = rect.copy()
            interieur.width = int(rect.width * ratio)
            pygame.draw.rect(surface,cmd.get("couleur",(220,40,40)),interieur)
            if cmd.get("borderSize",2)>0:
                pygame.draw.rect(surface,cmd.get("bord",(0,0,0)),rect,int(cmd.get("borderSize",2)))


def mettre_a_jour(objets, commandes, variables, etat, touches, souris, dt, sons, frame):
    for emetteur in [o for o in objets if o.get("famille") == "particule"]:
        if emetteur.get("attach"):
            attache = next((o for o in objets if o.get("name") == emetteur["attach"] and o.get("famille") != "particule"), None)
            if attache:
                emetteur["px"] = attache.get("px",0) + attache.get("x",0)/2
                emetteur["py"] = attache.get("py",0) + attache.get("y",0)/2
                emetteur["pz"] = attache.get("pz",0)
        if not emetteur.get("visible",True) or emetteur.get("detruit"): continue
        particules = emetteur.setdefault("particles",[])
        for p in particules:
            p["px"] += p["vx"]; p["py"] += p["vy"]; p["pz"] += p["vz"]
            p["vy"] += float(emetteur.get("gravity",0.05)); p["age"] += 1
        emetteur["particles"] = [p for p in particules if p["age"] < p["life"]]
        if not emetteur.get("_started") or (emetteur.get("loop",True) and frame >= emetteur.get("_next_emit",0)):
            direction = emetteur.get("direction","up")
            angle_base = {"up":-math.pi/2,"down":math.pi/2,"left":math.pi,"right":0}.get(direction,random.uniform(0,2*math.pi))
            if isinstance(direction,(int,float)): angle_base = math.radians(direction)
            for _ in range(int(emetteur.get("count",24))):
                angle = angle_base + math.radians(random.uniform(-float(emetteur.get("spread",30)),float(emetteur.get("spread",30))))
                vitesse = random.uniform(0.35,1.0)*float(emetteur.get("speed",2))
                emetteur["particles"].append({"px":float(emetteur["px"]),"py":float(emetteur["py"]),"pz":float(emetteur.get("pz",0)),
                    "vx":math.cos(angle)*vitesse,"vy":math.sin(angle)*vitesse,"vz":random.uniform(-0.4,0.4)*vitesse,
                    "age":0,"life":max(1,int(emetteur.get("life",60))),"size":float(emetteur.get("size",5))})
            emetteur["_started"] = True
            emetteur["_next_emit"] = frame + max(1,int(emetteur.get("life",60)/3))
    noms = {o.get("name"): o for o in objets if o.get("name")}
    positions_initiales = {id(o): (o.get("px",0),o.get("py",0)) for o in objets}
    murs_solides = [noms.get(c.get("target")) for c in commandes if c["fonction"]=="solid"]
    murs_solides = [m for m in murs_solides if m]
    for cmd in commandes:
        f = cmd["fonction"]
        cible = noms.get(cmd.get("target"))
        if f == "move" and cible:
            cible["px"] += float(cmd.get("vx",0)); cible["py"] += float(cmd.get("vy",0))
            if cible["famille"] == "solide": cible["pz"] += float(cmd.get("vz",0))
        elif f == "bounce" and cible:
            cible["px"] += float(cmd.get("vx",3)); cible["py"] += float(cmd.get("vy",3))
            if cible["px"] < 0 or cible["px"] + cible["x"] > LARGEUR: cmd["vx"] = -float(cmd.get("vx",3))
            if cible["py"] < 0 or cible["py"] + cible["y"] > HAUTEUR: cmd["vy"] = -float(cmd.get("vy",3))
        elif f == "rotate" and cible:
            if cible["famille"] == "solide": cible["rotationY"] = cible.get("rotationY",0) + float(cmd.get("speed",1))
            else: cible["rotation"] = cible.get("rotation",0) + float(cmd.get("speed",1))
        elif f == "follow" and cible:
            autre = noms.get(cmd.get("with"))
            if autre:
                vitesse = float(cmd.get("speed",2))
                cible["px"] += max(-vitesse,min(vitesse,autre["px"]-cible["px"]))
                cible["py"] += max(-vitesse,min(vitesse,autre["py"]-cible["py"]))
        elif f == "patrol" and cible:
            if "patrol_depart" not in cmd:
                cmd["patrol_depart"] = (float(cmd["px"]),float(cmd["py"]))
                cmd["patrol_direction"] = 1
                cmd["patrol_parcours"] = 0.0
                cible["px"],cible["py"] = cmd["patrol_depart"]
            depart = cmd["patrol_depart"]
            dx,dy=float(cmd.get("x",300)),float(cmd.get("y",0))
            distance=max(1.0,math.hypot(dx,dy))
            vitesse=float(cmd.get("speed",2))*cmd["patrol_direction"]
            cible["px"] += dx/distance*vitesse
            cible["py"] += dy/distance*vitesse
            cmd["patrol_parcours"] += vitesse
            if cmd["patrol_parcours"] >= distance or cmd["patrol_parcours"] <= 0:
                cmd["patrol_direction"] *= -1
                cmd["patrol_parcours"] = max(0,min(distance,cmd["patrol_parcours"]))
        elif f == "player" and cible:
            vitesse=float(cmd.get("speed",5)); mode=cmd.get("keys","arrows")
            if mode=="arrows":
                if pygame.K_LEFT in touches: cible["px"]-=vitesse
                if pygame.K_RIGHT in touches: cible["px"]+=vitesse
                if pygame.K_UP in touches: cible["py"]-=vitesse
                if pygame.K_DOWN in touches: cible["py"]+=vitesse
            else:
                if pygame.K_a in touches: cible["px"]-=vitesse
                if pygame.K_d in touches: cible["px"]+=vitesse
                if pygame.K_w in touches: cible["py"]-=vitesse
                if pygame.K_s in touches: cible["py"]+=vitesse
        elif f == "mouse" and cible and cmd.get("follow",True):
            cible["px"] = souris[0]-cible["x"]//2; cible["py"] = souris[1]-cible["y"]//2
        elif f == "gravity" and cible:
            force=float(cmd.get("power",1)); direction=cmd.get("direction","down")
            if direction=="down": cible["py"]+=force
            elif direction=="up": cible["py"]-=force
            elif direction=="left": cible["px"]-=force
            elif direction=="right": cible["px"]+=force
        elif f == "jump" and cible:
            cible["jump_power"]=float(cmd.get("power",10))
            if cible.get("vitesse_saut") is not None:
                cible["py"] += cible["vitesse_saut"]
                if cmd.get("gravity",True): cible["vitesse_saut"] += 0.5
                if cible["vitesse_saut"] >= 0:
                    for mur in murs_solides:
                        if mur and rectangle_objet(cible).colliderect(rectangle_objet(mur)):
                            cible["py"]=mur["py"]-cible["y"]
                            cible["vitesse_saut"]=None
                            break
                if cible["py"] >= cible.get("sol_y",HAUTEUR-cible["y"]):
                    cible["py"]=cible.get("sol_y",HAUTEUR-cible["y"]); cible["vitesse_saut"]=None
        elif f == "blink" and cible:
            cible["visible"] = (frame // max(1,int(cmd.get("speed",10)))) % 2 == 0
        elif f == "pulse" and cible:
            amplitude=float(cmd.get("size",10)); speed=float(cmd.get("speed",5))
            facteur=1+math.sin(frame*speed/30)*amplitude/100
            base=cmd.setdefault("base_size",(cible["x"],cible["y"]))
            cible["x"]=max(1,int(base[0]*facteur)); cible["y"]=max(1,int(base[1]*facteur))
        elif f == "fade" and cible:
            debut=cmd.setdefault("_debut",frame)
            depart=cmd.setdefault("opacity_depart",cible.get("opacity",100))
            duree=max(1,int(cmd.get("time",60)))
            cible["opacity"]=max(0,min(100,int(depart+(float(cmd["opacity"])-depart)*min(1,(frame-debut)/duree))))
        elif f == "animate" and cible:
            duree=max(1,int(cmd.get("time",60)))
            debut=cmd.setdefault("_debut",frame)
            depart=cmd.setdefault("depart",(cible["px"],cible["py"]))
            progression=(frame-debut)/duree
            if cmd.get("loop",False):
                cycle=int(progression)
                progress=progression%1
                if cycle%2: progress=1-progress
            else:
                progress=min(1,progression)
            destination_x = cmd["px"] if "px" in cmd else depart[0] + float(cmd.get("x", 0))
            destination_y = cmd["py"] if "py" in cmd else depart[1] + float(cmd.get("y", 0))
            cible["px"]=depart[0]+(float(destination_x)-depart[0])*progress
            cible["py"]=depart[1]+(float(destination_y)-depart[1])*progress
        elif f == "physics" and cible:
            cible["px"] += float(cible.get("vx",0)); cible["py"] += float(cible.get("vy",0))
            friction=max(0,min(100,float(cmd.get("friction",0))))/100
            cible["vx"]=float(cible.get("vx",0))*(1-friction)
            cible["vy"]=float(cible.get("vy",0))*(1-friction)
            for mur in murs_solides:
                if mur and rectangle_objet(cible).colliderect(rectangle_objet(mur)):
                    if float(cible.get("vy",0)) > 0:
                        cible["py"]=mur["py"]-cible["y"]
                    elif float(cible.get("vy",0)) < 0:
                        cible["py"]=mur["py"]+mur["y"]
                    cible["vy"]=-float(cible.get("vy",0))*max(0,min(100,float(cmd.get("bounce",0))))/100
                    if abs(cible["vy"]) < 0.5: cible["vy"]=0

    # Les objets declares solid bloquent les autres figures en cas de contact.
    murs=murs_solides
    for cible_objet in objets:
        if cible_objet.get("famille") == "particule" or cible_objet in murs or not cible_objet.get("visible",True):
            continue
        ancienne=positions_initiales.get(id(cible_objet),(cible_objet.get("px",0),cible_objet.get("py",0)))
        for mur in murs:
            if mur and rectangle_objet(cible_objet).colliderect(rectangle_objet(mur)):
                ancien_bas=ancienne[1]+cible_objet.get("y",1)
                if ancien_bas <= mur["py"]+max(2,abs(cible_objet["py"]-ancienne[1])+2):
                    cible_objet["py"]=mur["py"]-cible_objet["y"]
                    cible_objet["vitesse_saut"]=None
                    if "vy" in cible_objet: cible_objet["vy"]=0
                else:
                    cible_objet["px"]=ancienne[0]
                    cible_objet["py"]=ancienne[1]
    for cmd in commandes:
        if cmd["fonction"]=="collision":
            cible=noms.get(cmd.get("target")); autre=noms.get(cmd.get("with"))
            if cible and autre and rectangle_objet(cible).colliderect(rectangle_objet(autre)):
                cible["py"]=min(cible["py"],autre["py"]-cible["y"])
    for cible in objets:
        if cible.get("famille")=="plane" and cible.get("py",0)+cible.get("y",0)>HAUTEUR:
            cible["py"]=HAUTEUR-cible["y"]

    for cmd in commandes:
        f=cmd["fonction"]; cible=noms.get(cmd.get("target"))
        if f=="ifTouch":
            autre=noms.get(cmd.get("with"))
            cle=("touch",id(cmd))
            if cible and autre and rectangle_objet(cible).colliderect(rectangle_objet(autre)) and not etat["declenche"].get(cle):
                etat["declenche"][cle]=True
                appliquer_action(cmd.get("action","hide"),autre,objets,etat)
                try:
                    variables["score"] = float(variables.get("score", 0)) + float(cmd.get("score", 0))
                    variables["life"] = float(variables.get("life", 3)) + float(cmd.get("life", 0))
                except (TypeError, ValueError):
                    print("Erreur : score et life doivent etre des nombres pour cet evenement.")
                jouer_son(cmd.get("sound"),sons,100)
        elif f=="ifScore" and isinstance(variables.get("score",0),(int,float)) and isinstance(cmd.get("value",0),(int,float)) and variables.get("score",0)>=cmd.get("value",0):
            appliquer_action(cmd.get("action"),None,objets,etat)
        elif f=="ifTimer" and isinstance(variables.get("timer",0),(int,float)) and isinstance(cmd.get("value",0),(int,float)) and variables.get("timer",0)<=cmd.get("value",0):
            appliquer_action(cmd.get("action"),None,objets,etat)
        elif f=="destroy" and cible and frame>=int(cmd.get("time",0)) and not cmd.get("_fait"):
            cible["visible"]=False
            cmd["_fait"]=True
        elif f=="spawn" and cible and frame>=int(cmd.get("time",0)) and not cmd.get("_fait"):
            cible["visible"]=True
            for axe in ("px","py","pz"):
                if cmd.get(axe)=="random":
                    cible[axe]=__import__("random").randint(0,max(0,(LARGEUR if axe=="px" else HAUTEUR)-cible.get("x" if axe=="px" else "y",1)))
                elif axe in cmd: cible[axe]=cmd[axe]
            cmd["_fait"]=True

    # Le timer est maintenant piloté explicitement par every : seconds=...;



def dessiner_particules(surface,objets,camera,decalage_x,decalage_y,zoom,tremblement_x,tremblement_y):
    couche = pygame.Surface(surface.get_size(), pygame.SRCALPHA)
    for emetteur in objets:
        if emetteur.get("famille") != "particule" or not emetteur.get("visible",True) or emetteur.get("detruit"): continue
        for p in emetteur.get("particles",[]):
            progression = min(1.0,p["age"]/max(1,p["life"]))
            debut = emetteur.get("couleur",(255,150,20)); fin = emetteur.get("endColor",debut)
            couleur = tuple(max(0,min(255,int(a+(b-a)*progression))) for a,b in zip(debut,fin))
            taille = max(1,int(p["size"]+(float(emetteur.get("endSize",1))-p["size"])*progression))
            opacite = max(0,min(100,int(float(emetteur.get("opacity",100))+(float(emetteur.get("endOpacity",0))-float(emetteur.get("opacity",100)))*progression)))
            x,y = p["px"],p["py"]
            if camera: x=(x-decalage_x)*zoom; y=(y-decalage_y)*zoom; taille=max(1,int(taille*zoom))
            pygame.draw.circle(couche,(*couleur,int(255*opacite/100)),(int(x+tremblement_x),int(y+tremblement_y)),taille)
    surface.blit(couche,(0,0))


def dessiner_scene(surface, objets, commandes, variables, frame):
    fond=(35,38,48)
    for cmd in commandes:
        if cmd["fonction"]=="window": fond=cmd.get("couleur",fond)
        if cmd["fonction"]=="background": fond=cmd.get("couleur",fond)
    surface.fill(fond)
    arriere=next((c for c in commandes if c["fonction"]=="window"),{})
    decor=next((c for c in commandes if c["fonction"]=="background"),None)
    if decor and int(decor.get("opacity",100))<100:
        voile=pygame.Surface(surface.get_size(),pygame.SRCALPHA)
        voile.fill((*decor.get("couleur",fond),int(255*max(0,min(100,int(decor.get("opacity",100))))/100)))
        surface.blit(voile,(0,0))
    camera=next((c for c in commandes if c["fonction"]=="camera"),None)
    decalage_x=decalage_y=0.0
    zoom=1.0
    if camera:
        cible_camera=trouver_objet(objets,camera.get("follow"))
        if cible_camera:
            destination_x=cible_camera["px"]+cible_camera["x"]/2-LARGEUR/2
            destination_y=cible_camera["py"]+cible_camera["y"]/2-HAUTEUR/2
            vitesse=max(0.01,min(1.0,float(camera.get("speed",5))/60))
            camera["_x"]=camera.get("_x",destination_x)+(destination_x-camera.get("_x",destination_x))*vitesse
            camera["_y"]=camera.get("_y",destination_y)+(destination_y-camera.get("_y",destination_y))*vitesse
            decalage_x=camera["_x"]; decalage_y=camera["_y"]
        else:
            decalage_x=float(camera.get("px",0)); decalage_y=float(camera.get("py",0))
        zoom=max(0.1,float(camera.get("zoom",100))/100)
    tremblement_x=tremblement_y=0
    for cmd in commandes:
        if cmd["fonction"]=="shake":
            debut=cmd.setdefault("_debut",frame)
            duree=max(0,int(cmd.get("time",20)))
            if frame-debut<duree:
                import random
                force=max(0,int(cmd.get("power",5)))
                tremblement_x=random.randint(-force,force)
                tremblement_y=random.randint(-force,force)
    grille=next((c for c in commandes if c["fonction"]=="grid"),None)
    if grille and not camera:
        dessiner_grille(surface,grille)
    sources_lumineuses=[l for l in commandes if l["fonction"]=="light" and l.get("visible",True)]
    ambiance=next((l for l in commandes if l["fonction"]=="ambient"),None)
    for obj in sorted(objets,key=lambda o:o.get("layer",0)):
        if obj.get("famille") == "particule": continue
        copie=dict(obj)
        if obj.get("famille")=="solide":
            niveau=0.55+(float(ambiance.get("power",50))/100*0.35 if ambiance else 0.25)
            for source in sources_lumineuses:
                distance=math.hypot(float(obj["px"])-float(source["px"]),float(obj["py"])-float(source["py"]))
                rayon=max(1.0,100.0+float(source.get("power",100))*4.0)
                niveau += max(0.0,1.0-distance/rayon)*float(source.get("power",100))/100*0.45
            niveau=max(0.25,min(1.5,niveau))
            copie["couleur"]=tuple(max(0,min(255,int(v*niveau))) for v in obj["couleur"])
        if camera:
            copie["px"]=round((float(obj["px"])-decalage_x)*zoom+ tremblement_x)
            copie["py"]=round((float(obj["py"])-decalage_y)*zoom+ tremblement_y)
            copie["x"]=max(1,round(float(obj["x"])*zoom))
            copie["y"]=max(1,round(float(obj["y"])*zoom))
            if "z" in copie: copie["z"]=max(1,round(float(obj["z"])*zoom))
        else:
            copie["px"]+=tremblement_x; copie["py"]+=tremblement_y
        dessiner_objet(surface,copie)
    for cmd in commandes:
        if cmd["fonction"]=="light" and cmd.get("visible",True):
            puissance=max(0,min(100,int(cmd.get("power",100))))
            rayon=max(10,int(80+puissance*2))
            halo=pygame.Surface(surface.get_size(),pygame.SRCALPHA)
            couleur=cmd.get("couleur",(255,255,255))
            for etape in range(8,0,-1):
                r=int(rayon*etape/8)
                alpha=int(puissance*2*(9-etape)/8)
                pygame.draw.circle(halo,(*couleur,min(100,alpha)),(int(cmd["px"]),int(cmd["py"])),r)
            surface.blit(halo,(0,0))
    dessiner_particules(surface,objets,camera,decalage_x,decalage_y,zoom,tremblement_x,tremblement_y)
    dessiner_interface(surface,commandes,variables,frame)
    for cmd in commandes:
        if cmd["fonction"]=="ambient":
            puissance=max(0,min(100,int(cmd.get("power",50))))
            voile=pygame.Surface(surface.get_size(),pygame.SRCALPHA)
            couleur=cmd.get("couleur",(255,255,255))
            voile.fill((*couleur,int((100-puissance)*0.45)))
            surface.blit(voile,(0,0))


def main():
    global LARGEUR, HAUTEUR, FPS
    try:
        if hasattr(sys.stdout, "reconfigure"):
            sys.stdout.reconfigure(encoding="utf-8")
        sys.setrecursionlimit(max(sys.getrecursionlimit(), 50000))
    except Exception:
        pass
    print("Mo2-3D V1.0.4")
    if pygame is None:
        print("pygame n'est pas installé. Installe-le avec : pip install pygame")
        return
    try:
        objets_et_commandes = lire_fichier("mon_jeu.txt")
    except ErreurMo2D as erreur:
        afficher_erreur_mo2d(erreur)
        return
    except Exception as erreur:
        afficher_erreur_mo2d(ErreurMo2D(1, str(erreur), "vérifie mon_jeu.txt"))
        return
    objets=[o for o in objets_et_commandes if o.get("famille") in ("plane","solide","particule")]
    commandes=[o for o in objets_et_commandes if o.get("famille")=="jeu"]
    controles=[o for o in objets_et_commandes if o.get("famille")=="controle"]
    variables = dict(MEMOIRE_INITIALE)
    variables.setdefault("score", 0)
    variables.setdefault("life", 3)
    variables.setdefault("timer", 60)
    variables_initiales = dict(variables)
    noms={o.get("name"):0 for o in objets if o.get("name")}
    try:
        actualiser_procedes_dynamiques(commandes, objets, variables)
    except ErreurMo2D as erreur:
        afficher_erreur_mo2d(erreur)
        return
    etat_initial_objets = [
        {k: o.get(k) for k in ("px", "py", "pz", "x", "y", "z", "visible", "detruit",
                               "opacity", "rotation", "rotationX", "rotationY", "rotationZ",
                               "vx", "vy", "vz")}
        for o in objets
    ]
    fenetre_cfg=next((c for c in commandes if c["fonction"]=="window"),{})
    jeu_cfg=next((c for c in commandes if c["fonction"]=="game"),{})
    LARGEUR=max(160,int(fenetre_cfg.get("x",800)))
    HAUTEUR=max(120,int(fenetre_cfg.get("y",600)))
    FPS=max(1,min(240,int(jeu_cfg.get("fps",60))))
    pygame.init()
    try: pygame.mixer.init()
    except pygame.error: pass
    flags=pygame.FULLSCREEN if jeu_cfg.get("fullscreen",False) else 0
    fenetre=pygame.display.set_mode((LARGEUR,HAUTEUR),flags)
    pygame.display.set_caption(str(fenetre_cfg.get("title","Mo2-3D V1.0.4")))
    horloge=pygame.time.Clock()
    sons={}
    for declaration in commandes:
        if declaration["fonction"]=="sound":
            alias=declaration.get("name")
            fichier=declaration.get("file")
            if alias and fichier:
                for extension in (".wav",".ogg",".mp3"):
                    try:
                        chemin_audio=str(resolve_safe_path(DOSSIER,str(fichier)+extension))
                    except ValueError:
                        continue
                    if os.path.isfile(chemin_audio):
                        try: sons[alias]=pygame.mixer.Sound(chemin_audio)
                        except pygame.error: pass
                        break
    etat={"demarre":True,"restart":False,"quitter":False,"fin":None,"declenche":{}}
    touches=set(); frame=0
    correspondance_touches={
        "space":pygame.K_SPACE,"enter":pygame.K_RETURN,"escape":pygame.K_ESCAPE,
        "tab":pygame.K_TAB,"shift":pygame.K_LSHIFT,"ctrl":pygame.K_LCTRL,
        "left":pygame.K_LEFT,"right":pygame.K_RIGHT,"up":pygame.K_UP,"down":pygame.K_DOWN,
        **{ch: getattr(pygame, f"K_{ch}") for ch in "abcdefghijklmnopqrstuvwxyz0123456789"},
    }
    groupes={"arrows":{pygame.K_LEFT,pygame.K_RIGHT,pygame.K_UP,pygame.K_DOWN},
             "wasd":{pygame.K_w,pygame.K_a,pygame.K_s,pygame.K_d}}
    for cmd in commandes:
        if cmd["fonction"]=="music": jouer_son(cmd.get("file"),sons,cmd.get("volume",50),cmd.get("loop",True))
    en_cours=True
    try:
        while en_cours:
            dt=horloge.tick(FPS)
            frame+=1
            for evenement in pygame.event.get():
                if evenement.type==pygame.QUIT: en_cours=False
                elif evenement.type==pygame.KEYDOWN:
                    touches.add(evenement.key)
                    for saut in commandes:
                        if saut["fonction"]=="jump" and evenement.key==correspondance_touches.get(saut.get("key","space")):
                            cible_saut=trouver_objet(objets,saut.get("target"))
                            if cible_saut and cible_saut.get("vitesse_saut") is None:
                                cible_saut["vitesse_saut"]=-float(saut.get("power",10))
                    for cmd in commandes:
                        touche=cmd.get("key")
                        correspond=correspondance_touches.get(touche)
                        correspondance=evenement.key in correspond if isinstance(correspond,set) else evenement.key==correspond
                        if cmd["fonction"]=="ifKey" and (correspondance or evenement.key in groupes.get(touche,set())):
                            cible=trouver_objet(objets,cmd.get("target"))
                            appliquer_action(cmd.get("action"),cible,objets,etat)
                            jouer_son(cmd.get("sound"),sons)
                elif evenement.type==pygame.KEYUP:
                    touches.discard(evenement.key)
                elif evenement.type==pygame.MOUSEBUTTONDOWN:
                    for cmd in commandes:
                        if cmd["fonction"] in ("click","ifClick"):
                            cible=trouver_objet(objets,cmd.get("target"))
                            if cible and not cible.get("visible",True):
                                continue
                            bouton=next((b for b in commandes if b["fonction"]=="button" and b.get("name")==cmd.get("target") and b.get("visible",True)),None)
                            zone=rectangle_objet(cible) if cible else (pygame.Rect(int(bouton["px"]),int(bouton["py"]),int(bouton["x"]),int(bouton["y"])) if bouton else None)
                            if zone and zone.collidepoint(evenement.pos):
                                appliquer_action(cmd.get("action","start"),cible,objets,etat)
                                jouer_son(cmd.get("sound"),sons)
            souris=pygame.mouse.get_pos()
            actualiser_procedes_dynamiques(commandes, objets, variables)
            mettre_a_jour(objets,commandes,variables,etat,touches,souris,dt,sons,frame)
            try:
                executer_controles(controles, objets, commandes, variables, noms, frame)
            except ErreurMo2D as erreur:
                afficher_erreur_mo2d(erreur)
                break
            if etat["restart"]:
                for obj, snap in zip(objets, etat_initial_objets):
                    for k, v in snap.items():
                        if v is not None:
                            obj[k] = v
                        elif k in obj:
                            obj.pop(k, None)
                    obj["detruit"] = bool(snap.get("detruit", False))
                    obj["vitesse_saut"] = None
                    if obj.get("famille") == "particule":
                        obj["particles"] = []
                        obj["_started"] = False
                        obj["_next_emit"] = 0
                for cmd in commandes:
                    cmd.pop("_fait", None)
                    cmd.pop("_debut", None)
                etat["declenche"] = {}
                etat["restart"] = False
                etat["fin"] = None
                variables.clear()
                variables.update(variables_initiales)
                frame = 0
            if etat["quitter"]: en_cours=False
            dessiner_scene(fenetre,objets,commandes,variables,frame)
            if etat["fin"]:
                police=pygame.font.SysFont(None,48)
                message="VICTOIRE" if etat["fin"]=="win" else "GAME OVER"
                image=police.render(message,True,(255,255,255))
                fenetre.blit(image,image.get_rect(center=(LARGEUR//2,HAUTEUR//2)))
            pygame.display.flip()
    except ErreurMo2D as erreur:
        afficher_erreur_mo2d(erreur)
    except Exception as erreur:
        afficher_erreur_mo2d(ErreurMo2D(1, str(erreur), "vérifie les procédés et les objets de mon_jeu.txt"))
    finally:
        pygame.quit()


if __name__ == "__main__":
    try:
        main()
    except Exception as erreur:
        afficher_erreur_mo2d(ErreurMo2D(1, str(erreur), "corrige mon_jeu.txt"))
