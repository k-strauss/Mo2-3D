# Phase 55 — Animation squelettique GPU

## Ajouts

- Ajout de `GpuSkinningLimits` et `GpuSkinningPalette` pour représenter une palette de matrices d'os bornée, avec une limite par défaut de 128 os.
- Ajout de `build_gpu_skinning_palette` : copie la pose squelettique vers une palette prête à être transférée, en vérifiant la limite et les valeurs finies.
- Ajout de `validate_gpu_skinning_mesh` : vérifie les poids et les indices d'os utilisés par chaque sommet.
- Ajout de `native/shaders/skinning.glsl`, shader de référence GLSL 330 avec quatre influences par sommet et repli en transformation identité si aucun poids n'est actif.
- Ajout de tests CTest pour la limite d'os, les matrices invalides, les indices hors palette et les poids incorrects.

## Limites explicites

Cette phase prépare les données et fournit le shader, mais ne réalise pas encore l'upload GPU ni le dessin animé. Le renderer OpenGL actuel ne configure pas encore les attributs d'os ni l'uniforme de palette, et les backends Vulkan, Direct3D 12 et Metal ne disposent pas encore de pipeline de skinning. La normale utilise ici la partie 3x3 de la matrice de skinning ; les transformations non uniformes demanderont une matrice normale dédiée. L'animation et le calcul des poses restent CPU ; seule la déformation des sommets est prévue pour le GPU.
