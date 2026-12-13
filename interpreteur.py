import os
import shlex
import sys

import pygame


# ==========================================
# Mo2-3D - LANGAGE DE PROGRAMMATION V1
# ==========================================

LARGEUR = 800
HAUTEUR = 600
FPS = 60

EXEMPLE = """# Mon premier jeu Mo2-3D
cuby x=100 y=100 taille=50 couleur=rouge
cuby x=200 y=200 taille=30 couleur=bleu
cuby x=300 y=100 taille=70 couleur=vert
cuby x=450 y=250 taille=100 couleur=jaune
cuby x=550 y=100 taille=40 couleur=violet
cuby x=650 y=300 taille=60 couleur=orange
"""

COULEURS = {
    "rouge": (255, 0, 0),
    "bleu": (0, 0, 255),
    "vert": (0, 255, 0),
    "jaune": (255, 255, 0),
    "blanc": (255, 255, 255),
    "noir": (0, 0, 0),
    "orange": (255, 165, 0),
    "violet": (128, 0, 128),
    "rose": (255, 105, 180),
    "cyan": (0, 255, 255),
    "gris": (128, 128, 128),
}


def trouver_dossier_programme():
    """Retourne le dossier de l'EXE ou celui du script Python."""
    if getattr(sys, "frozen", False):
        return os.path.dirname(os.path.abspath(sys.executable))
    return os.path.dirname(os.path.abspath(__file__))


DOSSIER = trouver_dossier_programme()
FICHIER_JEU = os.path.join(DOSSIER, "mon_jeu.txt")


def creer_fichier_exemple_si_absent():
    """Cree mon_jeu.txt a cote du programme s'il n'existe pas."""
    if not os.path.exists(FICHIER_JEU):
        with open(FICHIER_JEU, "w", encoding="utf-8") as fichier:
            fichier.write(EXEMPLE)
        print("mon_jeu.txt a ete cree avec un exemple.")


def lire_code():
    """Lit les commandes Mo2-3D et retourne les objets a dessiner."""
    objets = []

    with open(FICHIER_JEU, "r", encoding="utf-8") as fichier:
        lignes = fichier.readlines()

    for numero, ligne in enumerate(lignes, start=1):
        ligne = ligne.strip()

        if not ligne or ligne.startswith("#"):
            continue

        try:
            morceaux = shlex.split(ligne)

            if not morceaux:
                continue

            commande = morceaux[0].lower()
            if commande != "cuby":
                raise ValueError("commande inconnue : " + commande)

            parametres = {}
            for morceau in morceaux[1:]:
                if "=" not in morceau:
                    raise ValueError("parametre invalide : " + morceau)

                cle, valeur = morceau.split("=", 1)
                cle = cle.lower()

                if cle in parametres:
                    raise ValueError("parametre repete : " + cle)

                parametres[cle] = valeur

            requis = ("x", "y", "taille", "couleur")
            for cle in requis:
                if cle not in parametres:
                    raise ValueError("parametre manquant : " + cle)

            x = int(parametres["x"])
            y = int(parametres["y"])
            taille = int(parametres["taille"])
            couleur_nom = parametres["couleur"].lower()

            if taille <= 0 or taille > 1000:
                raise ValueError("taille doit etre comprise entre 1 et 1000")

            if x < 0 or y < 0:
                raise ValueError("x et y doivent etre positifs")

            if couleur_nom not in COULEURS:
                raise ValueError("couleur inconnue : " + couleur_nom)

            objets.append({
                "type": "cuby",
                "x": x,
                "y": y,
                "taille": taille,
                "couleur": COULEURS[couleur_nom],
            })

        except (ValueError, KeyError) as erreur:
            print("Erreur ligne " + str(numero) + " : " + str(erreur))

    return objets


def main():
    creer_fichier_exemple_si_absent()

    objets = lire_code()

    pygame.init()
    fenetre = pygame.display.set_mode((LARGEUR, HAUTEUR))
    pygame.display.set_caption("Mo2-3D - V1")
    horloge = pygame.time.Clock()

    print("Mo2-3D V1 est demarre.")
    print("Nombre de cuby :", len(objets))
    print("Fichier de jeu :", FICHIER_JEU)

    en_cours = True
    while en_cours:
        for evenement in pygame.event.get():
            if evenement.type == pygame.QUIT:
                en_cours = False

        fenetre.fill((30, 30, 40))

        for objet in objets:
            if objet["type"] == "cuby":
                pygame.draw.rect(
                    fenetre,
                    objet["couleur"],
                    (
                        objet["x"],
                        objet["y"],
                        objet["taille"],
                        objet["taille"],
                    ),
                )

        pygame.display.flip()
        horloge.tick(FPS)

    pygame.quit()


if __name__ == "__main__":
    main()
