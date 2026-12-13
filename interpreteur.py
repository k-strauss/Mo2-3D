import os
import sys
import pygame

# ============================================================
# Mo2-3D - INTERPRETEUR V1
# Sans z : carre 2D. Avec z : cube 3D en perspective.
# Syntaxe : cuby x=100, y=100, z=100, taille=50, color=red;
# ============================================================

LARGEUR = 800
HAUTEUR = 600
FPS = 60
TAILLE_PAR_DEFAUT = 50
COULEUR_PAR_DEFAUT = "white"
FOCALE = 400

COULEURS = {
    "red": (230, 45, 45),
    "blue": (45, 100, 230),
    "green": (45, 180, 75),
    "yellow": (245, 215, 45),
    "black": (25, 25, 25),
    "white": (245, 245, 245),
    "orange": (245, 135, 35),
    "purple": (150, 75, 190),
}

EXEMPLE = """# Exemples Mo2-3D
cuby x=100, y=100;
cuby x=250, y=100, taille=80, color=blue;
cuby x=100, y=250, z=50;
cuby x=300, y=250, z=200, taille=60, color=yellow;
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


def analyser_ligne(ligne):
    texte = ligne.strip()

    if not texte or texte.startswith("#"):
        return None

    if not texte.endswith(";"):
        raise ValueError("la ligne doit se terminer par ';'")

    instruction = texte[:-1].strip()
    morceaux = instruction.split(None, 1)

    if not morceaux or morceaux[0].lower() != "cuby":
        nom = morceaux[0] if morceaux else "(vide)"
        raise ValueError("commande inconnue : " + nom)

    if len(morceaux) < 2:
        raise ValueError("les parametres x et y sont obligatoires")

    parametres = {}

    for element in morceaux[1].split(","):
        element = element.strip()
        if not element or "=" not in element:
            raise ValueError("parametre invalide : " + element)

        cle, valeur = element.split("=", 1)
        cle = cle.strip().lower()
        valeur = valeur.strip().lower()

        if cle in parametres:
            raise ValueError("parametre repete : " + cle)
        if cle not in ("x", "y", "z", "taille", "color"):
            raise ValueError("parametre inconnu : " + cle)
        if not valeur:
            raise ValueError("valeur manquante pour : " + cle)

        parametres[cle] = valeur

    if "x" not in parametres or "y" not in parametres:
        raise ValueError("les parametres x et y sont obligatoires")

    try:
        x = int(parametres["x"])
        y = int(parametres["y"])
        taille = int(parametres.get("taille", TAILLE_PAR_DEFAUT))
        z = int(parametres["z"]) if "z" in parametres else None
    except ValueError:
        raise ValueError("x, y, z et taille doivent etre des nombres entiers")

    if taille <= 0:
        raise ValueError("taille doit etre superieure a zero")
    if z is not None and z < 0:
        raise ValueError("z doit etre positif ou egal a zero")

    couleur_nom = parametres.get("color", COULEUR_PAR_DEFAUT)
    if couleur_nom not in COULEURS:
        raise ValueError("couleur inconnue : " + couleur_nom)

    return {
        "type": "3D" if z is not None else "2D",
        "x": x,
        "y": y,
        "z": z,
        "taille": taille,
        "couleur": COULEURS[couleur_nom],
    }


def lire_code():
    objets = []
    with open(FICHIER_JEU, "r", encoding="utf-8") as fichier:
        for numero, ligne in enumerate(fichier, start=1):
            try:
                objet = analyser_ligne(ligne)
                if objet is not None:
                    objets.append(objet)
            except ValueError as erreur:
                print("Erreur ligne {} : {}".format(numero, erreur))
    return objets


def dessiner_cuby_2d(surface, objet):
    # En 2D, x et y indiquent le coin superieur gauche.
    rect = pygame.Rect(objet["x"], objet["y"],
                       objet["taille"], objet["taille"])
    pygame.draw.rect(surface, objet["couleur"], rect)
    pygame.draw.rect(surface, (0, 0, 0), rect, width=2)


def projeter_point(x_centre, y_centre, z_centre, dx, dy, dz):
    profondeur = max(1.0, FOCALE + z_centre + dz)
    facteur = FOCALE / profondeur
    return (
        round(x_centre + dx * facteur),
        round(y_centre + dy * facteur),
    )


def teinter(couleur, facteur):
    return tuple(max(0, min(255, int(c * facteur))) for c in couleur)


def dessiner_cuby_3d(surface, objet):
    # En 3D, x et y indiquent le centre du cube sur l'ecran.
    demi = objet["taille"] / 2.0
    x, y, z = float(objet["x"]), float(objet["y"]), float(objet["z"])

    sommets_3d = [
        (-demi, -demi, -demi), (demi, -demi, -demi),
        (demi, demi, -demi), (-demi, demi, -demi),
        (-demi, -demi, demi), (demi, -demi, demi),
        (demi, demi, demi), (-demi, demi, demi),
    ]

    sommets_2d = [
        projeter_point(x, y, z, sx, sy, sz)
        for sx, sy, sz in sommets_3d
    ]

    # Chaque face est remplie avec une nuance differente.
    faces = [
        ((0, 1, 2, 3), 1.12),
        ((4, 5, 6, 7), 0.72),
        ((0, 1, 5, 4), 1.00),
        ((3, 2, 6, 7), 0.62),
        ((0, 3, 7, 4), 0.82),
        ((1, 2, 6, 5), 0.68),
    ]

    # Peindre les faces eloignees avant les faces proches.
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
        pygame.draw.line(surface, (0, 0, 0),
                         sommets_2d[debut], sommets_2d[fin], 2)


def main():
    creer_fichier_exemple_si_absent()
    objets = lire_code()

    pygame.init()
    fenetre = pygame.display.set_mode((LARGEUR, HAUTEUR))
    pygame.display.set_caption("Mo2-3D - V1")
    horloge = pygame.time.Clock()

    print("Mo2-3D demarre.")
    print("CUBY 2D :", sum(o["type"] == "2D" for o in objets))
    print("CUBY 3D :", sum(o["type"] == "3D" for o in objets))
    print("Fichier :", FICHIER_JEU)

    en_cours = True
    while en_cours:
        for evenement in pygame.event.get():
            if evenement.type == pygame.QUIT:
                en_cours = False

        fenetre.fill((35, 38, 48))

        for objet in objets:
            if objet["type"] == "2D":
                dessiner_cuby_2d(fenetre, objet)
            else:
                dessiner_cuby_3d(fenetre, objet)

        pygame.display.flip()
        horloge.tick(FPS)

    pygame.quit()


if __name__ == "__main__":
    main()
