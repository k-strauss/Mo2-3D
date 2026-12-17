# Phase 17 — Animations squelettiques et personnages

## Objectif
Ajouter un pipeline natif de squelettes, de clips d'animation et de déformation des personnages, sans retirer le système d'animation 2D ni le composant Animator de la partie Python.

## API native
- `Skeleton` contient les os, leur nom, leur parent, la pose locale de repos et leur matrice inverse-bind.
- `AnimationClip` contient durée, fréquence de ticks, boucle et pistes par os.
- Les pistes prennent en charge les clés de translation, rotation quaternionique et échelle.
- `SkeletalAnimator::set_model()` valide et installe squelette et clips.
- `play(name, restart, fade_seconds)`, `stop()` et `update(delta_seconds)` pilotent la lecture.
- Interpolation linéaire des vecteurs et SLERP des quaternions.
- Les transitions de clip mélangent les poses locales pendant une durée configurable.
- `pose()` fournit les matrices de skinning.
- `skin_mesh(source, pose, destination)` applique le skinning CPU et produit un MeshData standard pour le renderer OpenGL.

## Importation
Lorsque Assimp est disponible, l'importeur glTF/GLB/FBX lit les os, poids de sommets (quatre influences maximum, normalisées), hiérarchie, matrices inverse-bind et canaux d'animation. Les modèles OBJ restent statiques. Les indices d'os sont limités à 256 par maillage importé.

## Exemple
```cpp
auto model = mo2::import_model("Assets/hero.glb");
mo2::SkeletalAnimator animator;
if (model.success() && model.skeleton.valid()) {
    animator.set_model(model.skeleton, model.animations);
    animator.play("Walk", true, 0.15F);
    animator.update(delta_seconds);
    mo2::MeshData deformed;
    mo2::skin_mesh(model.meshes.front(), animator.pose(), deformed);
    renderer.upload_mesh(deformed, gpu_mesh);
}
```

## Limites
- Déformation CPU, pas encore de palette d'os dans le shader GPU.
- Pas de blend shapes/morph targets, retargeting, IK, ragdolls ou animation procédurale.
- Les canaux d'animation et squelettes ne sont pas encore reliés à l'éditeur ni au langage Mo2-3D.
- La conversion des transformations d'os suppose une hiérarchie d'os exploitable par nom ; les nœuds intermédiaires non-bones ne sont pas conservés comme nœuds animables.
- Assimp est nécessaire pour importer des animations riggées glTF/GLB/FBX.
- Les tests natifs sont écrits, mais la compilation reste reportée à la fin du projet.
