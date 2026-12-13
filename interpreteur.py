import os
import sys
import re
import pygame

# ============================================================
# Mo2-3D - INTERPRETEUR V1
# cuby   : carre 2D sans z, cube 3D avec z
# rondex : rond 2D sans z, sphere 3D avec z
# x, y et z sont exprimes en pixels.
# ============================================================

LARGEUR = 800
HAUTEUR = 600
FPS = 60
TAILLE_PAR_DEFAUT = 50
COULEUR_PAR_DEFAUT = "white"
FOCALE = 400

EXEMPLE = """# Mo2-3D - exemples des quatre formes
cuby x=100, y=100;
rondex x=250, y=100, color=pink;
cuby x=100, y=250, z=50, color=red;
rondex x=300, y=250, z=200, taille=60, color=pink;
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
    """Accepte un nom Pygame, un code HEX ou rgb(r, g, b)."""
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
        raise ValueError(
            "couleur invalide : {}. Utilise un nom, un code HEX "
            "ou rgb(rouge, vert, bleu)".format(valeur)
        )


def separer_parametres(texte):
    """Separe les virgules, sauf celles situees dans des parentheses."""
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
    morceaux = instruction.split(None, 1)

    if not morceaux or morceaux[0].lower() not in ("cuby", "rondex"):
        nom = morceaux[0] if morceaux else "(vide)"
        raise ValueError("commande inconnue : " + nom)

    commande = morceaux[0].lower()

    if len(morceaux) < 2:
        raise ValueError("les parametres x et y sont obligatoires")

    parametres = {}

    for element in separer_parametres(morceaux[1]):
        if not element or "=" not in element:
            raise ValueError("parametre invalide : " + element)

        cle, valeur = element.split("=", 1)
        cle = cle.strip().lower()
        valeur = valeur.strip()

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

    couleur = convertir_couleur(
        parametres.get("color", COULEUR_PAR_DEFAUT)
    )

    return {
        "commande": commande,
        "type": "3D" if z is not None else "2D",
        "x": x,
        "y": y,
        "z": z,
        "taille": taille,
        "couleur": couleur,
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
    # x et y indiquent le coin superieur gauche.
    rect = pygame.Rect(
        objet["x"], objet["y"],
        objet["taille"], objet["taille"]
    )
    pygame.draw.rect(surface, objet["couleur"], rect)
    pygame.draw.rect(surface, (0, 0, 0), rect, width=2)


def dessiner_rondex_2d(surface, objet):
    # taille est le diametre ; x et y indiquent le coin superieur gauche.
    rayon = max(1, objet["taille"] // 2)
    centre = (objet["x"] + rayon, objet["y"] + rayon)
    pygame.draw.circle(surface, objet["couleur"], centre, rayon)
    pygame.draw.circle(surface, (0, 0, 0), centre, rayon, width=2)


def projeter_point(x_centre, y_centre, z_centre, dx, dy, dz):
    profondeur = max(1.0, FOCALE + z_centre + dz)
    facteur = FOCALE / profondeur
    return (
        round(x_centre + dx * facteur),
        round(y_centre + dy * facteur),
    )


def teinter(couleur, facteur):
    return tuple(
        max(0, min(255, int(composante * facteur)))
        for composante in couleur[:3]
    )


def dessiner_cuby_3d(surface, objet):
    # x et y donnent le coin superieur gauche de la zone de placement.
    demi = objet["taille"] / 2.0
    x = float(objet["x"]) + demi
    y = float(objet["y"]) + demi
    z = float(objet["z"])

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
        pygame.draw.polygon(
            surface, teinter(objet["couleur"], ombrage), points
        )

    aretes = [
        (0, 1), (1, 2), (2, 3), (3, 0),
        (4, 5), (5, 6), (6, 7), (7, 4),
        (0, 4), (1, 5), (2, 6), (3, 7),
    ]

    for debut, fin in aretes:
        pygame.draw.line(
            surface, (0, 0, 0),
            sommets_2d[debut], sommets_2d[fin], 2
        )


def dessiner_rondex_3d(surface, objet):
    # Sphere en perspective : z plus grand = diametre plus petit.
    facteur = FOCALE / (FOCALE + float(objet["z"]))
    diametre = max(2, round(objet["taille"] * facteur))
    rayon = max(1, diametre // 2)
    x = objet["x"]
    y = objet["y"]
    centre = (x + rayon, y + rayon)

    # Base coloree, puis couches concentriques pour simuler le volume.
    pygame.draw.circle(surface, objet["couleur"], centre, rayon)

    for etape in range(1, 9):
        r = max(1, round(rayon * (1.0 - etape * 0.085)))
        couleur_ombre = teinter(objet["couleur"], 1.0 - etape * 0.055)
        decalage = round(rayon * etape * 0.035)
        pygame.draw.circle(
            surface,
            couleur_ombre,
            (centre[0] + decalage, centre[1] + decalage),
            r,
        )

    # Reflet blanc en haut a gauche.
    reflet_rayon = max(2, round(rayon * 0.23))
    reflet_centre = (
        centre[0] - round(rayon * 0.32),
        centre[1] - round(rayon * 0.32),
    )
    pygame.draw.circle(
        surface, (255, 255, 255), reflet_centre, reflet_rayon
    )
    pygame.draw.circle(
        surface, (0, 0, 0), centre, rayon, width=max(1, round(diametre * 0.035))
    )


def main():
    pygame.init()
    fenetre = pygame.display.set_mode((LARGEUR, HAUTEUR))
    pygame.display.set_caption("Mo2-3D - V1")
    horloge = pygame.time.Clock()

    creer_fichier_exemple_si_absent()
    objets = lire_code()

    print("Mo2-3D demarre.")
    print("Objets 2D :", sum(o["type"] == "2D" for o in objets))
    print("Objets 3D :", sum(o["type"] == "3D" for o in objets))
    print("Fichier :", FICHIER_JEU)

    en_cours = True
    while en_cours:
        for evenement in pygame.event.get():
            if evenement.type == pygame.QUIT:
                en_cours = False

        fenetre.fill((35, 38, 48))

        for objet in objets:
            if objet["commande"] == "cuby":
                if objet["type"] == "2D":
                    dessiner_cuby_2d(fenetre, objet)
                else:
                    dessiner_cuby_3d(fenetre, objet)
            else:
                if objet["type"] == "2D":
                    dessiner_rondex_2d(fenetre, objet)
                else:
                    dessiner_rondex_3d(fenetre, objet)

        pygame.display.flip()
        horloge.tick(FPS)

    pygame.quit()


if __name__ == "__main__":
    main()
