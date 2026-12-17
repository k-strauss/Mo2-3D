# Phase 12 — Caméras et transformations 3D

## Objectif

Donner au cœur natif les outils mathématiques pour placer, orienter et mettre à l'échelle les objets, puis calculer une vue 3D perspective ou orthographique à transmettre au renderer OpenGL de la phase 11.

## Mathématiques et conventions

- Vecteurs 3D : addition, soustraction, multiplication/division scalaire, longueur, normalisation, produit scalaire et produit vectoriel.
- Matrices 4×4 : stockage colonne-major compatible avec OpenGL.
- Transformations : translation, rotations d'Euler X/Y/Z en degrés, échelle et multiplication de matrices.
- Ordre de composition local : T × Rz × Ry × Rx × S.
- Convention caméra : Y vers le haut, caméra orientée vers -Z au repos, profondeur OpenGL.

## Caméra

`mo2::Camera` prend en charge :

- perspective avec champ de vision vertical ;
- projection orthographique avec hauteur de vue ;
- ratio largeur/hauteur actualisé par `set_viewport` ;
- plans de découpe proche et lointain ;
- position et rotation de caméra ;
- matrices vue, projection et vue-projection ;
- conversion d'un point écran (origine en haut à gauche) en rayon 3D via `screen_point_to_ray`.

## Exemple

```cpp
mo2::Camera camera;
camera.transform.position = {0.0F, 2.0F, 8.0F};
camera.transform.rotation = {-10.0F, 0.0F, 0.0F};
camera.set_viewport(1280, 720);

mo2::Transform object;
object.position = {0.0F, 0.0F, 0.0F};
const auto mvp = camera.view_projection_matrix() * object.matrix();
renderer.draw_mesh(gpu_mesh, mvp.values);
```

Le tableau `mvp.values` peut être fourni directement à l'API du renderer OpenGL de la phase 11.

## Tests ajoutés

Les tests natifs couvrent les produits vectoriels, la composition de transformation, la projection perspective/orthographique, le ratio de viewport, l'orientation initiale de caméra et les rayons écran en modes perspective et orthographique.

## Limites explicites

- Aucun contrôleur caméra interactif (orbite, FPS ou déplacement clavier/souris).
- Aucun système parent/enfant et aucune propagation de transform dans une hiérarchie de scène.
- Aucun raccordement de la caméra ou des matrices à l'éditeur Qt ni à la boucle de rendu.
- Aucun picking réel raccordé à la sélection de l'éditeur.
- Les tests sont écrits mais ne sont pas déclarés exécutés ici : la compilation globale est réservée à la fin du projet, comme demandé.
