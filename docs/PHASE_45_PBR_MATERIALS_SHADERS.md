# Phase 45 — Matériaux PBR et sélection des variantes shader

## Ajouts

- Extension de `mo2::PbrMaterial` : mode alpha opaque/masque/transparence, seuil alpha, échelle de normale, force d'occlusion, force d'émission, double face et mode non éclairé.
- Validation des nouveaux paramètres numériques et de l'énumération alpha dans `is_valid_material`.
- Nouveau `PbrTextureBindings` pour identifier les textures base color, metallic/roughness, normal, occlusion et emissive.
- Nouveau `PbrShaderFeatures` déterminé à partir du matériau et des textures.
- Masque de bits stable `pbr_shader_feature_mask` pour identifier et mettre en cache une variante de shader.
- Tests natifs couvrant les valeurs par défaut, les paramètres invalides et les variantes.

## Compatibilité

Les anciens champs de `PbrMaterial` sont conservés et les nouveaux champs ont des valeurs par défaut. Les appels existants qui utilisent les matériaux simples restent compatibles.

## Limites

Cette étape décrit les paramètres PBR et les fonctionnalités nécessaires au choix d'une variante. Elle ne compile pas encore de shaders et ne charge pas automatiquement les textures. Les backends OpenGL, Vulkan, Direct3D 12 et Metal devront intégrer ces descriptions dans leurs pipelines lors des étapes suivantes.
