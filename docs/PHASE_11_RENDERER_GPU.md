# Phase 11 — Premier moteur de rendu 3D GPU

## Objectif

Introduire un premier renderer natif réellement fondé sur le GPU, sans remplacer le langage Mo2-3D ni casser l'éditeur Python existant.

## Backend OpenGL

Le backend vise OpenGL 3.3 Core et charge ses fonctions dynamiquement à partir d'un contexte déjà créé par l'application hôte. Il n'impose donc pas GLFW, SDL ou Qt au cœur natif.

L'API `mo2::OpenGLRenderer` fournit :

- `initialize(loader)` : charge les points d'entrée OpenGL et compile/lie les shaders GLSL.
- `begin_frame(width, height, clear_color)` : règle le viewport, active le test de profondeur et efface les buffers couleur/profondeur.
- `upload_mesh(data, gpu_mesh)` : valide un maillage triangulé puis envoie sommets et indices dans les buffers GPU.
- `draw_mesh(gpu_mesh, mvp)` : dessine les triangles avec la matrice MVP fournie.
- `release_mesh(gpu_mesh)` et `shutdown()` : libèrent les ressources GPU.

Les sommets contiennent une position 3D et une couleur RGBA. Les buffers sont organisés en VAO, VBO et EBO. Les shaders utilisent GLSL 330 Core.

## Exemple d'intégration

L'application hôte doit créer et activer un contexte OpenGL 3.3+ avant d'initialiser le renderer. Le chargeur peut être adapté à la fonction de récupération d'adresses de GLFW ou d'une autre bibliothèque :

```cpp
mo2::OpenGLRenderer renderer;
std::string error;
if (!renderer.initialize(mon_chargeur_opengl, &error)) {
    // Afficher error dans la console de l'éditeur.
}

mo2::MeshData triangle;
// Ajouter trois RenderVertex et les indices {0, 1, 2}.
mo2::GpuMesh gpu_mesh;
renderer.upload_mesh(triangle, gpu_mesh, &error);

renderer.begin_frame(1280, 720, {0.08F, 0.09F, 0.12F, 1.0F});
const std::array<float, 16> mvp{/* matrice 4x4 colonne-major */};
renderer.draw_mesh(gpu_mesh, mvp);

// Avant de détruire le contexte OpenGL :
renderer.release_mesh(gpu_mesh);
renderer.shutdown();
```

## Validation des données

`is_valid_mesh` refuse les maillages avec moins de trois sommets, moins d'un triangle, un nombre d'indices non multiple de trois ou un indice hors des limites du tableau de sommets. Les tests natifs couvrent ces cas.

## Limites explicites

- Aucun contexte/fenêtre n'est créé par cette bibliothèque.
- Le renderer n'est pas encore connecté à la fenêtre de l'éditeur Mo2-3D.
- La matrice MVP est fournie par l'appelant ; la caméra et les transformations complètes sont la phase 12.
- Le shader actuel affiche une couleur par sommet : pas encore de textures, UV, matériaux PBR, éclairage, ombres ou post-traitement.
- Aucun modèle OBJ/GLTF/FBX n'est encore envoyé automatiquement au GPU.
- Le chargement OpenGL et le rendu réel nécessitent une machine avec un contexte OpenGL 3.3+ ; ces opérations ne sont pas exécutées par les tests unitaires sans contexte graphique.

La phase 11 ajoute donc un véritable chemin de rendu GPU minimal, mais ne constitue pas encore un éditeur 3D de niveau Unity.
