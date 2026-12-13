import os
import sys
import re
import math
import pygame

# ============================================================
# Mo2-3D - INTERPRETEUR V1
#
# FONCTIONS PLANES (2D) : px, py = position ; x, y = dimensions.
# FONCTIONS SOLIDES (3D) : px, py, pz = position ;
# x, y, z = longueur, hauteur et profondeur.
# Syntaxe : fonction : procede1, procede2, ...;
# ============================================================

LARGEUR = 800
HAUTEUR = 600
FPS = 60
TAILLE_PAR_DEFAUT = 50
COULEUR_PAR_DEFAUT = "white"
FOCALE = 400

FONCTIONS_PLANES = ("square", "rectangle", "circle", "oval", "triangle", "diamond", "pentagon", "hexagon", "octagon", "trapezoid", "parallelogram", "star", "heart", "cross", "arrow", "line")
FONCTIONS_SOLIDES = ("cube", "box", "sphere", "oval3d", "pyramid", "cylinder", "cone", "prism", "diamond3d", "capsule", "torus", "star3d", "heart3d", "cross3d", "arrow3d", "platform")
TOUTES_LES_FONCTIONS = FONCTIONS_PLANES + FONCTIONS_SOLIDES

EXEMPLE = """# Mo2-3D - EXEMPLES COMPLETS : 16 FIGURES PLANES + 16 FIGURES SOLIDES
# FIGURES PLANES : px/py = position ; x/y = dimensions.
square : px=50, py=50, x=50, y=50;
rectangle : px=120, py=50, x=100, y=50, color=red, border=blue, borderSize=5, round=15;
circle : px=250, py=50, x=60, y=60, color=pink, opacity=50, shadow=true;
oval : px=330, py=50, x=80, y=50, color=orange, fill=false;
triangle : px=430, py=50, x=70, y=60, color=green, rotation=45;
diamond : px=520, py=50, x=60, y=60, color=blue;
pentagon : px=600, py=50, x=60, y=60, color=purple;
hexagon : px=680, py=50, x=60, y=60, color=yellow;
octagon : px=50, py=150, x=60, y=60, color=orange;
trapezoid : px=130, py=150, x=80, y=60, color=green;
parallelogram : px=230, py=150, x=80, y=60, color=blue;
star : px=330, py=150, x=70, y=70, color=yellow, layer=2, visible=true;
heart : px=430, py=150, x=70, y=70, fill=false, border=red, borderSize=3;
cross : px=530, py=150, x=60, y=60, color=pink;
arrow : px=630, py=150, x=90, y=50, color=black;
line : px=50, py=250, x=700, y=10, color=black;
# FIGURES SOLIDES : px/py/pz = position ; x/y/z = dimensions.
cube : px=50, py=350, pz=50, x=50, y=50, z=50, color=green, rotationY=45, light=true;
box : px=130, py=350, pz=50, x=70, y=50, z=60, color=blue;
sphere : px=230, py=350, pz=100, x=60, y=60, z=60, color=pink, opacity=80, shadow=true;
oval3d : px=320, py=350, pz=50, x=70, y=50, z=40, color=orange;
pyramid : px=410, py=350, pz=50, x=70, y=60, z=70, wireframe=true, border=black;
cylinder : px=500, py=350, pz=50, x=50, y=80, z=50, color=purple;
cone : px=580, py=350, pz=50, x=50, y=80, z=50, color=yellow;
prism : px=660, py=350, pz=50, x=60, y=60, z=60, color=green;
diamond3d : px=50, py=450, pz=50, x=60, y=70, z=60, color=blue;
capsule : px=140, py=450, pz=50, x=40, y=80, z=40;
torus : px=220, py=450, pz=50, x=70, y=70, z=30, color=orange;
star3d : px=320, py=450, pz=50, x=70, y=70, z=20, color=yellow;
heart3d : px=410, py=450, pz=50, x=60, y=60, z=20, color=red;
cross3d : px=500, py=450, pz=50, x=60, y=60, z=20, color=red;
arrow3d : px=590, py=450, pz=50, x=80, y=40, z=20, color=black;
platform : px=0, py=550, pz=0, x=800, y=20, z=200, color=black, layer=0;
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

    try:
        couleur = pygame.Color(valeur)
        return (couleur.r, couleur.g, couleur.b)
    except ValueError:
        raise ValueError("couleur inconnue : " + valeur)


def separer_procedes(texte):
    """Separe les virgules, sauf a l'interieur de rgb(...)."""
    elements = []
    debut = 0
    profondeur = 0

    for index, caractere in enumerate(texte):
        if caractere == "(":
            profondeur += 1
        elif caractere == ")":
            profondeur -= 1
            if profondeur < 0:
                raise ValueError("parentheses incorrectes")
        elif caractere == "," and profondeur == 0:
            elements.append(texte[debut:index].strip())
            debut = index + 1

    if profondeur != 0:
        raise ValueError("parentheses incorrectes")

    elements.append(texte[debut:].strip())
    return elements


def analyser_ligne(ligne):
    texte = ligne.strip()
    if not texte or texte.startswith("#"):
        return None
    if not texte.endswith(";"):
        raise ValueError("la ligne doit se terminer par ';'")
    instruction = texte[:-1].strip()
    if ":" not in instruction:
        raise ValueError("il manque ':' apres le nom de fonction")
    fonction, texte_procedes = instruction.split(":", 1)
    fonction = fonction.strip().lower()
    if fonction not in TOUTES_LES_FONCTIONS:
        raise ValueError("fonction inconnue : " + fonction)

    procedes = {}
    for element in separer_procedes(texte_procedes.strip()):
        if not element or "=" not in element:
            raise ValueError("procede invalide : " + element)
        nom, valeur = element.split("=", 1)
        nom, valeur = nom.strip().lower(), valeur.strip()
        if nom in procedes:
            raise ValueError("procede repete : " + nom)
        if not valeur:
            raise ValueError("valeur manquante pour : " + nom)
        procedes[nom] = valeur

    est_solide = fonction in FONCTIONS_SOLIDES
    if not est_solide and ("z" in procedes or "pz" in procedes):
        raise ValueError("une fonction plane ne peut pas utiliser z ou pz")
    obligatoires = ("px", "py", "pz", "x", "y", "z") if est_solide else ("px", "py", "x", "y")
    facultatif_commence = False
    for nom in procedes:
        if nom in obligatoires:
            if facultatif_commence:
                raise ValueError("les procedes obligatoires doivent etre places avant les procedes facultatifs")
        else:
            facultatif_commence = True
    for nom in obligatoires:
        if nom not in procedes:
            raise ValueError("procede obligatoire manquant : " + nom)

    try:
        valeurs = {n: int(procedes[n]) for n in obligatoires}
    except ValueError:
        raise ValueError("les procedes de position et de dimension doivent etre des entiers")

    dimensions = ("x", "y", "z") if est_solide else ("x", "y")
    if any(valeurs[n] <= 0 for n in dimensions):
        raise ValueError("les dimensions doivent etre superieures a zero")
    if est_solide and valeurs["pz"] < 0:
        raise ValueError("pz doit etre positif ou egal a zero")

    # Valeurs par defaut communes aux deux familles.
    objet = {
        "fonction": fonction,
        "famille": "solide" if est_solide else "plane",
        **valeurs,
        "couleur": convertir_couleur(procedes.get("color", "white")),
        "border": convertir_couleur(procedes.get("border", "black")),
        "borderSize": 2,
        "opacity": 100,
        "rotation": 0.0,
        "visible": True,
        "layer": 0,
        "shadow": False,
        "round": 0,
        "fill": True,
        "rotationX": 0.0,
        "rotationY": 0.0,
        "rotationZ": 0.0,
        "light": True,
        "wireframe": False,
    }

    communs = {"color", "border", "bordersize", "opacity", "rotation", "visible", "layer", "shadow"}
    facultatifs = communs | ({"round", "fill"} if not est_solide else {"rotationx", "rotationy", "rotationz", "light", "wireframe"})
    # Un procede facultatif inconnu ou reserve a l'autre famille est ignore :
    # il ne bloque jamais l'execution du jeu.
    for nom, valeur in procedes.items():
        if nom in obligatoires:
            continue
        if nom not in facultatifs:
            continue
        try:
            if nom == "color":
                objet["couleur"] = convertir_couleur(valeur)
            elif nom == "border":
                objet["border"] = convertir_couleur(valeur)
            elif nom == "bordersize":
                objet["borderSize"] = int(valeur)
                if objet["borderSize"] < 0:
                    raise ValueError("borderSize ne peut pas etre negatif")
            elif nom == "opacity":
                objet["opacity"] = int(valeur)
                if not 0 <= objet["opacity"] <= 100:
                    raise ValueError("opacity doit etre entre 0 et 100")
            elif nom in ("rotation", "rotationx", "rotationy", "rotationz"):
                angle = float(valeur)
                objet[{"rotation":"rotation", "rotationx":"rotationX", "rotationy":"rotationY", "rotationz":"rotationZ"}[nom]] = angle
                # Sur une figure solide, rotation est le raccourci de rotationZ.
                if nom == "rotation" and est_solide:
                    objet["rotationZ"] = angle
            elif nom == "visible":
                if valeur not in ("true", "false"):
                    raise ValueError("visible accepte seulement true ou false")
                objet["visible"] = valeur == "true"
            elif nom == "shadow":
                if valeur not in ("true", "false"):
                    raise ValueError("shadow accepte seulement true ou false")
                objet["shadow"] = valeur == "true"
            elif nom == "layer":
                objet["layer"] = int(valeur)
            elif nom == "round":
                objet["round"] = int(valeur)
                if objet["round"] < 0:
                    raise ValueError("round ne peut pas etre negatif")
            elif nom in ("fill", "light", "wireframe"):
                if valeur not in ("true", "false"):
                    raise ValueError(nom + " accepte seulement true ou false")
                objet[nom] = valeur == "true"
        except ValueError as erreur:
            raise ValueError("valeur invalide pour " + nom + " : " + str(erreur))

    return objet

def choisir_fichier():
    """Ouvre une fenetre pour choisir le fichier de jeu .txt."""
    import tkinter as tk
    from tkinter import filedialog

    racine = tk.Tk()
    racine.withdraw()
    racine.attributes("-topmost", True)

    nom = filedialog.askopenfilename(
        title="Choisir un fichier Mo2-3D",
        initialdir=DOSSIER,
        filetypes=[("Fichiers texte", "*.txt"), ("Tous les fichiers", "*.*")],
    )

    racine.destroy()
    return nom or None


def lire_fichier(nom_du_fichier):
    """Lit et analyse le fichier choisi, situe dans le dossier du programme.

    On peut transmettre un nom simple (ex. 'niveau1.txt') ou un chemin complet.
    Cette fonction est independante de la fenetre de selection.
    """
    chemin = nom_du_fichier
    if not os.path.isabs(chemin):
        chemin = os.path.join(DOSSIER, chemin)

    objets = []
    with open(chemin, "r", encoding="utf-8") as fichier:
        for numero, ligne in enumerate(fichier, start=1):
            try:
                objet = analyser_ligne(ligne)
                if objet is not None:
                    objets.append(objet)
            except ValueError as erreur:
                print("Erreur dans {} ligne {} : {}".format(
                    os.path.basename(chemin), numero, erreur
                ))
    return objets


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


def main():
    # Creer un premier exemple si le dossier ne contient pas encore mon_jeu.txt.
    creer_fichier_exemple_si_absent()

    fichier_choisi = choisir_fichier()
    if fichier_choisi is None:
        print("Aucun fichier choisi. Fermeture de Mo2-3D.")
        return

    try:
        objets = lire_fichier(fichier_choisi)
    except OSError as erreur:
        print("Impossible de lire le fichier :", erreur)
        return

    pygame.init()
    fenetre = pygame.display.set_mode((LARGEUR, HAUTEUR))
    pygame.display.set_caption("Mo2-3D - " + os.path.basename(fichier_choisi))
    horloge = pygame.time.Clock()

    print("Mo2-3D demarre.")
    print("Fonctions planes :", sum(o["famille"] == "plane" for o in objets))
    print("Fonctions solides :", sum(o["famille"] == "solide" for o in objets))
    print("Fichier :", fichier_choisi)

    en_cours = True
    while en_cours:
        for evenement in pygame.event.get():
            if evenement.type == pygame.QUIT:
                en_cours = False

        fenetre.fill((35, 38, 48))

        # Le plus petit layer est dessine en premier ; le plus grand passe devant.
        for objet in sorted(objets, key=lambda o: o.get("layer", 0)):
            dessiner_objet(fenetre, objet)

        pygame.display.flip()
        horloge.tick(FPS)

    pygame.quit()


if __name__ == "__main__":
    main()
