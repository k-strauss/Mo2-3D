# Phase 13 — Importation des modèles 3D

## Ajouts

- API native `mo2::import_model(path)` dans `native/include/mo2/assets/model_importer.hpp`.
- Importeur OBJ intégré sans dépendance externe : sommets, couleurs RGB(A) optionnelles, faces, indices positifs/négatifs et triangulation des polygones en éventail.
- Importation de scènes multi-maillages avec Assimp pour glTF 2.x, GLB 2.x et FBX lorsque la dépendance Assimp est installée.
- Conversion des maillages importés vers `MeshData`, le format consommé par `OpenGLRenderer::upload_mesh()`.
- Vérification des maillages triangulés et messages d'erreur pour fichiers absents, formats non supportés et dépendance manquante.
- Tests natifs couvrant l'import OBJ, la triangulation d'un quad, les couleurs de sommets et la classification des formats.

## Formats

| Format | Import natif | Dépendance |
|---|---|---|
| OBJ | Oui, parser intégré | Aucune |
| glTF 2.x (.gltf) | Oui si Assimp est disponible | Assimp |
| GLB 2.x (.glb) | Oui si Assimp est disponible | Assimp |
| FBX (.fbx) | Oui si Assimp est disponible | Assimp |

CMake recherche Assimp automatiquement si `MO2_ENABLE_ASSIMP=ON` (valeur par défaut). Si Assimp est absent, le cœur compile avec l'import OBJ seulement et renvoie un message explicite pour les autres formats. Pour obtenir tous les formats dans la compilation finale, Assimp devra être installé sur la machine ou dans l'environnement de build.

## Affichage avec OpenGL

Chaque maillage retourné par `import_model` est directement compatible avec `OpenGLRenderer::upload_mesh`, puis `draw_mesh` avec la matrice MVP calculée en phase 12. Les fichiers multi-maillages retournent plusieurs `MeshData` séparés afin de conserver les sous-maillages.

## Limites restantes

- Le renderer actuel n'expose que position et couleur par sommet. Normales, coordonnées UV, textures, matériaux PBR et chargement MTL sont réservés aux phases 14 et 15.
- Les transformations hiérarchiques des nœuds de scène d'un fichier ne sont pas encore propagées aux entités ; les meshes sont importés comme liste de sous-maillages.
- Le pipeline natif n'est pas encore connecté à la fenêtre d'aperçu Qt ni au menu d'import de l'éditeur Python.
- Les animations squelettiques et les rigs des formats glTF/FBX seront traités en phase 17.
- Les tests sont ajoutés mais n'ont pas été compilés/exécutés ici, conformément à la consigne de compiler à la fin.
