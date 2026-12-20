# Phase 49 — Optimisation du rendu, instancing et culling

Cette phase ajoute une préparation CPU indépendante du backend graphique pour réduire le nombre de groupes de dessin et éliminer les objets qui ne peuvent pas être visibles par la caméra.

## Ajouts

- `RenderAabb` : boîte englobante alignée sur les axes, exprimée en coordonnées monde.
- `RenderFrustum` et six `FrustumPlane` : test conservateur de visibilité d'une AABB par rapport aux six plans du volume de vue.
- Validation des bornes, des normales de plans et des distances, avec rejet des données non finies ou dégénérées.
- `RenderInstance` : handle de maillage, clé de matériau, matrice de transformation et limites monde.
- `build_visible_instance_batches` : élimine les instances hors frustum et regroupe les autres par handle de maillage et clé de matériau.
- `RenderCullingStats` : compte les instances reçues, visibles et éliminées.
- Tests CTest séparés pour les limites, intersections, rejets, statistiques et regroupements déterministes.

## Utilisation

Le consommateur fournit des limites monde déjà calculées et un frustum en espace monde. Les normales des plans peuvent être non normalisées. Une boîte qui touche le plan est conservée pour éviter le culling prématuré.

## Limites

Il s'agit d'une fondation CPU de culling et de préparation de lots. Elle ne soumet pas de commandes GPU, ne crée pas de buffers d'instances, n'active pas les draw calls instanciés dans OpenGL/Vulkan/DirectX 12/Metal et ne réalise pas d'occlusion culling, de culling GPU, de LOD ni de multi-draw indirect. Les clés de matériau sont des identifiants fournis par l'appelant, pas des ressources GPU.
