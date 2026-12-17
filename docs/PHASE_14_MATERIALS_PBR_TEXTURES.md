# Phase 14 — Matériaux PBR, textures et shaders

Cette phase ajoute une première chaîne native de matériaux et textures au renderer OpenGL.

## Types de données

- `PbrMaterial` : couleur de base RGBA (linéaire), metallicité, rugosité, émission et opacité.
- `TextureData` : image CPU au format RGBA8 avec dimensions explicites.
- `GpuTexture` : identifiant et dimensions de la texture OpenGL.
- `RenderVertex` : position, couleur, normale et coordonnées UV.

Les fonctions `is_valid_material` et `is_valid_texture` contrôlent les plages numériques, les dimensions et la taille exacte du tampon RGBA.

## Renderer

`OpenGLRenderer` accepte désormais l'upload d'une texture RGBA8, sa libération, et le dessin d'un maillage avec un `PbrMaterial` et une texture albedo optionnelle. Les données normales et UV sont déclarées comme attributs de sommet. Le shader GLSL combine couleur de base, texture, metallicité, rugosité, émission et opacité, avec un éclairage directionnel simple et un terme spéculaire dépendant de la rugosité.

Exemple d'utilisation après initialisation du contexte OpenGL et upload du maillage :

```cpp
mo2::PbrMaterial material;
material.base_color[0] = 0.8F;
material.metallic = 0.25F;
material.roughness = 0.4F;

mo2::TextureData image{1, 1, {255, 255, 255, 255}};
mo2::GpuTexture gpu_texture;
renderer.upload_texture(image, gpu_texture, &error);
material.use_albedo_texture = true;
renderer.draw_mesh(mesh, mvp, material, &gpu_texture);
renderer.release_texture(gpu_texture);
```

## Importation

Le chemin Assimp de la phase 13 copie maintenant également les normales et le premier canal UV quand ils sont présents dans le modèle. L'importeur OBJ minimal conserve encore ses données de position et couleur de sommet, mais ne lit pas encore les fichiers MTL ni leurs textures.

## Tests ajoutés

- Valeurs par défaut et limites du matériau PBR.
- Rejet de rugosité hors plage.
- Validation d'une texture RGBA et rejet d'un tampon incomplet.
- Vérification de l'état vide d'une texture GPU.

## Limites connues

- Aucun décodeur PNG/JPEG/TGA n'est inclus dans cette phase : l'appelant doit fournir les pixels RGBA8 décodés.
- Le shader est une première approximation temps réel, pas une implémentation complète de référence Cook-Torrance/Metallic-Roughness.
- Une lumière directionnelle fixe est utilisée ; les lumières de scène, ombres, IBL, tone mapping et post-traitement relèvent des phases suivantes.
- Les normales ne sont pas encore transformées par une matrice normale indépendante.
- Les matériaux et textures importés par Assimp/MTL/glTF ne sont pas encore reliés automatiquement au rendu ; seule la géométrie, les normales et le premier canal UV sont repris.
- L'éditeur Qt/Python n'est pas encore relié à ce backend natif.

La compilation et l'exécution des tests natifs sont reportées à la compilation finale demandée pour la fin du projet.
