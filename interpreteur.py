import os
import sys
import re
import math
import pygame

# ============================================================
# Mo2-3D - INTERPRETEUR V1
#
# FONCTIONS PLANES (2D) : square, circle, triangle
# FONCTIONS SOLIDES (3D) : cube, sphere, pyramid
#
# Syntaxe : fonction : procede1, procede2;
# x et y sont des pixels depuis le coin haut gauche.
# z est la profondeur en pixels : plus z augmente,
# plus la figure solide parait petite.
# ============================================================

LARGEUR = 800
HAUTEUR = 600
FPS = 60
TAILLE_PAR_DEFAUT = 50
COULEUR_PAR_DEFAUT = "white"
FOCALE = 400

FONCTIONS_PLANES = ("square", "rectangle", "circle", "oval", "triangle", "diamond", "pentagon", "hexagon", "octagon", "trapezoid", "parallelogram", "star", "heart", "cross", "arrow", "line")
FONCTIONS_SOLIDES = ("cube", "sphere", "pyramid")
TOUTES_LES_FONCTIONS = FONCTIONS_PLANES + FONCTIONS_SOLIDES

EXEMPLE = """# Mo2-3D : fonctions planes et solides
square : px=50, py=50, x=50, y=50, color=red;
rectangle : px=150, py=50, x=200, y=50, color=blue;
circle : px=450, py=50, x=60, y=60, color=pink;
triangle : px=550, py=50, x=80, y=60, color=green;
star : px=100, py=200, x=80, y=80, color=yellow;
heart : px=250, py=200, x=60, y=60;
line : px=0, py=500, x=800, y=20, color=black;
# Les solides conservent leurs procedes x, y et z.
cube : x=100, y=250, z=50, color=red;
sphere : x=300, y=250, z=200, taille=60, color=pink;
pyramid : x=500, y=250, z=100, color=orange;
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
    if not texte_procedes.strip():
        raise ValueError("les procedes sont obligatoires")

    procedes = {}
    for element in separer_procedes(texte_procedes.strip()):
        if not element or "=" not in element:
            raise ValueError("procede invalide : " + element)
        nom, valeur = element.split("=", 1)
        nom, valeur = nom.strip().lower(), valeur.strip()
        if nom in procedes:
            raise ValueError("procede repete : " + nom)
        if nom not in ("px", "py", "x", "y", "z", "taille", "color"):
            raise ValueError("procede inconnu : " + nom)
        if not valeur:
            raise ValueError("valeur manquante pour : " + nom)
        procedes[nom] = valeur

    est_solide = fonction in FONCTIONS_SOLIDES
    if est_solide:
        if not all(n in procedes for n in ("x", "y", "z")):
            raise ValueError("une fonction solide exige x, y et z")
        if "px" in procedes or "py" in procedes:
            raise ValueError("px et py sont reserves aux fonctions planes")
        try:
            x, y, z = int(procedes["x"]), int(procedes["y"]), int(procedes["z"])
            taille = int(procedes.get("taille", TAILLE_PAR_DEFAUT))
        except ValueError:
            raise ValueError("x, y, z et taille doivent etre des entiers")
        if taille <= 0 or z < 0:
            raise ValueError("taille doit etre positive et z positif ou nul")
        return {"fonction": fonction, "famille": "solide", "x": x, "y": y,
                "z": z, "taille": taille,
                "couleur": convertir_couleur(procedes.get("color", COULEUR_PAR_DEFAUT))}

    if "z" in procedes:
        raise ValueError("une fonction plane ne peut pas utiliser z")
    if not all(n in procedes for n in ("px", "py", "x", "y")):
        raise ValueError("une fonction plane exige px, py, x et y")
    try:
        px, py, largeur, hauteur = (int(procedes[n]) for n in ("px", "py", "x", "y"))
    except ValueError:
        raise ValueError("px, py, x et y doivent etre des entiers")
    if largeur <= 0 or hauteur <= 0:
        raise ValueError("x (largeur) et y (hauteur) doivent etre superieurs a zero")
    return {"fonction": fonction, "famille": "plane", "px": px, "py": py,
            "x": largeur, "y": hauteur,
            "couleur": convertir_couleur(procedes.get("color", COULEUR_PAR_DEFAUT))}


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
    couleur, noir = objet["couleur"], (0, 0, 0)
    rect = pygame.Rect(px, py, largeur, hauteur)

    if fonction in ("square", "rectangle", "line"):
        pygame.draw.rect(surface, couleur, rect)
        pygame.draw.rect(surface, noir, rect, 2)
        return
    if fonction in ("circle", "oval"):
        pygame.draw.ellipse(surface, couleur, rect)
        pygame.draw.ellipse(surface, noir, rect, 2)
        return

    if fonction == "triangle":
        points = [(px + largeur // 2, py), (px + largeur, py + hauteur), (px, py + hauteur)]
    elif fonction == "diamond":
        points = [(px + largeur // 2, py), (px + largeur, py + hauteur // 2),
                  (px + largeur // 2, py + hauteur), (px, py + hauteur // 2)]
    elif fonction == "pentagon":
        points = points_polygone_regulier(px, py, largeur, hauteur, 5)
    elif fonction == "hexagon":
        points = points_polygone_regulier(px, py, largeur, hauteur, 6, -math.pi / 6)
    elif fonction == "octagon":
        points = points_polygone_regulier(px, py, largeur, hauteur, 8, -math.pi / 8)
    elif fonction == "trapezoid":
        retrait = largeur * 0.22
        points = [(round(px + retrait), py), (round(px + largeur - retrait), py),
                  (px + largeur, py + hauteur), (px, py + hauteur)]
    elif fonction == "parallelogram":
        decalage = largeur * 0.22
        points = [(round(px + decalage), py), (px + largeur, py),
                  (round(px + largeur - decalage), py + hauteur), (px, py + hauteur)]
    elif fonction == "star":
        points = []
        for i in range(10):
            angle = -math.pi / 2 + i * math.pi / 5
            rayon = 0.5 if i % 2 == 0 else 0.22
            points.append((round(px + largeur / 2 + math.cos(angle) * largeur * rayon),
                           round(py + hauteur / 2 + math.sin(angle) * hauteur * rayon)))
    elif fonction == "heart":
        points = []
        for i in range(80):
            t = 2 * math.pi * i / 80
            hx = 16 * math.sin(t) ** 3
            hy = 13 * math.cos(t) - 5 * math.cos(2*t) - 2 * math.cos(3*t) - math.cos(4*t)
            points.append((round(px + largeur / 2 + hx * largeur / 34),
                           round(py + hauteur * 0.48 - hy * hauteur / 34)))
    elif fonction == "cross":
        a, b = largeur * 0.33, hauteur * 0.33
        points = [(round(px+a), py), (round(px+largeur-a), py),
                  (round(px+largeur-a), round(py+b)), (px+largeur, round(py+b)),
                  (px+largeur, round(py+hauteur-b)), (round(px+largeur-a), round(py+hauteur-b)),
                  (round(px+largeur-a), py+hauteur), (round(px+a), py+hauteur),
                  (round(px+a), round(py+hauteur-b)), (px, round(py+hauteur-b)),
                  (px, round(py+b)), (round(px+a), round(py+b))]
    elif fonction == "arrow":
        t, pointe = hauteur * 0.35, largeur * 0.35
        points = [(px, round(py + hauteur/2 - t/2)),
                  (round(px + largeur - pointe), round(py + hauteur/2 - t/2)),
                  (round(px + largeur - pointe), py), (px + largeur, round(py + hauteur/2)),
                  (round(px + largeur - pointe), py + hauteur),
                  (round(px + largeur - pointe), round(py + hauteur/2 + t/2)),
                  (px, round(py + hauteur/2 + t/2))]
    else:
        return

    pygame.draw.polygon(surface, couleur, points)
    pygame.draw.polygon(surface, noir, points, 2)


def facteur_perspective(z):
    return FOCALE / (FOCALE + float(z))


def projeter_cube(x, y, z, dx, dy, dz):
    profondeur = max(1.0, FOCALE + z + dz)
    facteur = FOCALE / profondeur
    return (round(x + dx * facteur), round(y + dy * facteur))


def teinter(couleur, facteur):
    return tuple(
        max(0, min(255, int(composante * facteur)))
        for composante in couleur[:3]
    )


def dessiner_cube(surface, objet):
    taille = objet["taille"]
    demi = taille / 2.0
    facteur = facteur_perspective(objet["z"])

    # x et y indiquent le coin haut-gauche de l'emplacement de la figure.
    centre_x = objet["x"] + demi
    centre_y = objet["y"] + demi
    z = float(objet["z"])

    sommets_3d = [
        (-demi, -demi, -demi), (demi, -demi, -demi),
        (demi, demi, -demi), (-demi, demi, -demi),
        (-demi, -demi, demi), (demi, -demi, demi),
        (demi, demi, demi), (-demi, demi, demi),
    ]

    sommets_2d = [
        projeter_cube(centre_x, centre_y, z, sx, sy, sz)
        for sx, sy, sz in sommets_3d
    ]

    faces = [
        ((0, 1, 2, 3), 1.12),
        ((4, 5, 6, 7), 0.72),
        ((0, 1, 5, 4), 1.00),
        ((3, 2, 6, 7), 0.62),
        ((0, 3, 7, 4), 0.82),
        ((1, 2, 6, 5), 0.68),
    ]

    faces.sort(
        key=lambda face: sum(sommets_3d[i][2] for i in face[0]) / 4.0,
        reverse=True,
    )

    for indices, ombrage in faces:
        points = [sommets_2d[i] for i in indices]
        pygame.draw.polygon(surface, teinter(objet["couleur"], ombrage), points)

    aretes = [
        (0, 1), (1, 2), (2, 3), (3, 0),
        (4, 5), (5, 6), (6, 7), (7, 4),
        (0, 4), (1, 5), (2, 6), (3, 7),
    ]

    for debut, fin in aretes:
        pygame.draw.line(surface, (0, 0, 0), sommets_2d[debut], sommets_2d[fin], 2)


def dessiner_sphere(surface, objet):
    facteur = facteur_perspective(objet["z"])
    diametre = max(2, round(objet["taille"] * facteur))
    rayon = max(1, diametre // 2)
    centre = (objet["x"] + rayon, objet["y"] + rayon)

    pygame.draw.circle(surface, objet["couleur"], centre, rayon)

    # Ombres progressives pour donner du volume.
    for etape in range(1, 9):
        r = max(1, round(rayon * (1.0 - etape * 0.085)))
        nuance = teinter(objet["couleur"], 1.0 - etape * 0.055)
        decalage = round(rayon * etape * 0.035)
        pygame.draw.circle(
            surface, nuance,
            (centre[0] + decalage, centre[1] + decalage), r
        )

    # Reflet blanc en haut a gauche.
    reflet_rayon = max(2, round(rayon * 0.23))
    reflet = (
        centre[0] - round(rayon * 0.32),
        centre[1] - round(rayon * 0.32),
    )
    pygame.draw.circle(surface, (255, 255, 255), reflet, reflet_rayon)

    pygame.draw.circle(
        surface, (0, 0, 0), centre, rayon,
        width=max(1, round(diametre * 0.035))
    )


def dessiner_pyramid(surface, objet):
    # Pyramide a base carree, dessinee en perspective simple.
    taille = objet["taille"]
    facteur = facteur_perspective(objet["z"])
    demi = taille * facteur / 2.0
    x = objet["x"] + taille / 2.0
    y = objet["y"] + taille / 2.0

    base = [
        (round(x - demi), round(y - demi * 0.55)),
        (round(x + demi), round(y - demi * 0.55)),
        (round(x + demi), round(y + demi * 0.55)),
        (round(x - demi), round(y + demi * 0.55)),
    ]
    sommet = (round(x), round(y - demi * 1.5))

    faces = [
        ([base[0], base[1], sommet], 1.12),
        ([base[1], base[2], sommet], 0.72),
        ([base[2], base[3], sommet], 0.58),
        ([base[3], base[0], sommet], 0.88),
    ]

    for points, ombrage in faces:
        pygame.draw.polygon(surface, teinter(objet["couleur"], ombrage), points)
        pygame.draw.polygon(surface, (0, 0, 0), points, width=2)

    pygame.draw.polygon(surface, (0, 0, 0), base, width=2)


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

        for objet in objets:
            fonction = objet["fonction"]

            if fonction in FONCTIONS_PLANES:
                dessiner_figure_plane(fenetre, objet)
            elif fonction == "cube":
                dessiner_cube(fenetre, objet)
            elif fonction == "sphere":
                dessiner_sphere(fenetre, objet)
            elif fonction == "pyramid":
                dessiner_pyramid(fenetre, objet)

        pygame.display.flip()
        horloge.tick(FPS)

    pygame.quit()


if __name__ == "__main__":
    main()
