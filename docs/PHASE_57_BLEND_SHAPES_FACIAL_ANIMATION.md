# Phase 57 — Blend Shapes et animation faciale

## Ajouts

- `BlendShapeDelta` stocke les deltas de position et de normale pour un sommet.
- `BlendShapeTarget` définit une expression nommée, une plage de poids et un delta par sommet.
- `is_valid_blend_shape_target` vérifie le nom, les limites et la validité des deltas.
- `apply_blend_shapes` combine plusieurs expressions sur un maillage source sans modifier celui-ci. Les poids sont indexés dans le même ordre que les cibles et doivent rester dans leur plage.
- `BlendShapeController` permet de configurer jusqu'à 256 cibles, de régler/lire leurs poids par nom, de réinitialiser les poids et d'appliquer les déformations.
- Les normales résultantes sont renormalisées lorsqu'elles ne sont pas nulles. Les autres attributs du sommet (couleur, UV, indices et poids d'os) ainsi que les indices du maillage sont conservés.
- Un jeu de tests CTest dédié couvre le mélange, les plages de poids, les noms en double, les valeurs non finies et le contrôleur.

## Exemple d'utilisation C++

```cpp
mo2::BlendShapeController face;
face.set_targets({smile_target, blink_target}, mesh.vertices.size());
face.set_weight("smile", 0.8F);
face.set_weight("blink", 0.2F);
mo2::MeshData deformed;
face.apply(mesh, deformed);
```

## Limites actuelles

- Les cibles doivent être fournies par le pipeline d'import ou le code appelant ; aucun importeur glTF/FBX n'extrait encore automatiquement les morph targets.
- Les données sont stockées et mélangées côté CPU. Il n'y a pas encore de shader de morphing GPU ni d'upload/draw dédié.
- Le contrôleur règle les poids directement ; il ne possède pas encore de courbes temporelles, d'animation de phonèmes/lip-sync, de solveur facial ou d'interface d'édition.
- Les cibles doivent avoir exactement le nombre de sommets du maillage de base et partager son ordre de sommets.
- Les Blend Shapes ne sont pas encore combinés automatiquement avec le skinning GPU ou l'IK dans le renderer.

La phase 57 ajoute donc une base fonctionnelle de morph targets faciaux, et non un système complet de capture faciale ou de synchronisation labiale.
