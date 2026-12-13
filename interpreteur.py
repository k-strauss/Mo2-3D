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
FONCTIONS_SOLIDES = ("cube", "box", "sphere", "oval3d", "pyramid", "cylinder", "cone", "prism", "diamond3d", "capsule", "torus", "star3d", "heart3d", "cross3d", "arrow3d", "platform")
TOUTES_LES_FONCTIONS = FONCTIONS_PLANES + FONCTIONS_SOLIDES

EXEMPLE = """# Mo2-3D : fonctions planes et solides
square : px=50, py=50, x=50, y=50, color=red;
rectangle : px=150, py=50, x=200, y=50, color=blue;
circle : px=450, py=50, x=60, y=60, color=pink;
triangle : px=550, py=50, x=80, y=60, color=green;
star : px=100, py=200, x=80, y=80, color=yellow;
heart : px=250, py=200, x=60, y=60;
line : px=0, py=500, x=800, y=20, color=black;
# Solides : px/py/pz = position, x/y/z = dimensions.
cube : px=50, py=50, pz=50, x=50, y=50, z=50, color=red;
box : px=150, py=50, pz=50, x=200, y=50, z=80, color=blue;
sphere : px=450, py=50, pz=100, x=60, y=60, z=60, color=pink;
oval3d : px=550, py=50, pz=50, x=50, y=80, z=50, color=pink;
pyramid : px=100, py=200, pz=50, x=80, y=60, z=80, color=green;
cylinder : px=250, py=200, pz=50, x=50, y=100, z=50, color=orange;
cone : px=350, py=200, pz=200, x=60, y=100, z=60, color=yellow;
prism : px=450, py=200, pz=50, x=80, y=60, z=100, color=purple;
diamond3d : px=550, py=200, pz=50, x=60, y=100, z=60, color=blue;
capsule : px=100, py=350, pz=50, x=40, y=100, z=40;
torus : px=200, py=350, pz=50, x=80, y=80, z=30, color=orange;
star3d : px=300, py=350, pz=50, x=80, y=80, z=20, color=yellow;
heart3d : px=400, py=350, pz=50, x=60, y=60, z=20, color=red;
cross3d : px=500, py=350, pz=50, x=60, y=60, z=20, color=red;
arrow3d : px=600, py=350, pz=50, x=100, y=40, z=20, color=black;
platform : px=0, py=500, pz=0, x=800, y=20, z=200, color=green;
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
        if nom not in ("px", "py", "pz", "x", "y", "z", "taille", "color"):
            raise ValueError("procede inconnu : " + nom)
        if not valeur:
            raise ValueError("valeur manquante pour : " + nom)
        procedes[nom] = valeur

    est_solide = fonction in FONCTIONS_SOLIDES
    if est_solide:
        requis = ("px", "py", "pz", "x", "y", "z")
        if not all(n in procedes for n in requis):
            raise ValueError("une fonction solide exige px, py, pz, x, y et z")
        try:
            valeurs = {n: int(procedes[n]) for n in requis}
        except ValueError:
            raise ValueError("px, py, pz, x, y et z doivent etre des entiers")
        if min(valeurs["x"], valeurs["y"], valeurs["z"]) <= 0:
            raise ValueError("les dimensions x, y et z doivent etre superieures a zero")
        if valeurs["pz"] < 0:
            raise ValueError("pz doit etre positif ou egal a zero")
        return {"fonction": fonction, "famille": "solide", **valeurs,
                "couleur": convertir_couleur(procedes.get("color", COULEUR_PAR_DEFAUT))}

    if "z" in procedes or "pz" in procedes:
        raise ValueError("une fonction plane ne peut pas utiliser z ou pz")
    if not all(n in procedes for n in ("px", "py", "x", "y")):
        raise ValueError("une fonction plane exige px, py, x et y")
    try:
        px, py, largeur, hauteur = (int(procedes[n]) for n in ("px", "py", "x", "y"))
    except ValueError:
        raise ValueError("px, py, x et y doivent etre des entiers")
    if largeur <= 0 or hauteur <= 0:
        raise ValueError("x et y doivent etre superieurs a zero")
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


def facteur_perspective(pz):
    return FOCALE / (FOCALE + float(pz))


def teinter(couleur, facteur):
    return tuple(max(0, min(255, int(v * facteur))) for v in couleur[:3])


def projeter_point(objet, point):
    lx, ly, lz = point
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
        pygame.draw.polygon(surface, teinter(objet["couleur"], ombrage), points)
        pygame.draw.polygon(surface, (0, 0, 0), points, 2)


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
        for etape in range(1,9):
            r = rect.inflate(-etape*max(1,rw//12), -etape*max(1,rh//12))
            pygame.draw.ellipse(surface, teinter(objet["couleur"],1-etape*0.055), r)
        reflet = (rect.x+rw//3, rect.y+rh//3)
        pygame.draw.ellipse(surface,(255,255,255),pygame.Rect(reflet[0]-max(2,rw//10),reflet[1]-max(2,rh//10),max(3,rw//5),max(3,rh//5)))
        pygame.draw.ellipse(surface,(0,0,0),rect,2)
        return

    if sommets and faces:
        dessiner_maillage(surface, objet, sommets, faces)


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
            elif fonction in FONCTIONS_SOLIDES:
                dessiner_solide(fenetre, objet)

        pygame.display.flip()
        horloge.tick(FPS)

    pygame.quit()


if __name__ == "__main__":
    main()
