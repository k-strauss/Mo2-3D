# Phase 41 — Abstraction du renderer

## Objectif
Introduire un contrat de rendu indépendant de l'API graphique, sans supprimer ni réécrire le renderer OpenGL 3.3 existant.

## Ajouts
- `RenderBackend` définit le cycle de vie, les capacités, le début de frame, la création/libération de maillages et textures et le dessin.
- `RenderBackendType` identifie OpenGL, Vulkan, DirectX 12, Metal ou un backend personnalisé.
- `RenderCapabilities` expose des capacités explicites. Les valeurs non prises en charge restent à `false`/0 plutôt que d'être supposées.
- `RenderMeshHandle` et `RenderTextureHandle` sont des identifiants opaques indépendants des handles GPU natifs.
- `OpenGLRenderBackend` adapte le renderer OpenGL existant à ce contrat et gère ses ressources derrière des handles opaques.
- Les tests vérifient le contrat avec un backend factice, sans nécessiter de contexte GPU.

## Utilisation
Créer un `OpenGLRenderBackend`, appeler `initialize(loader)` après avoir créé et activé un contexte OpenGL 3.3+, puis employer les méthodes héritées de `RenderBackend`. Les handles doivent être libérés avant l'arrêt si leur durée de vie est terminée ; `shutdown()` libère aussi toutes les ressources encore suivies.

## Limites
- Cette phase ne fournit pas encore d'implémentations Vulkan, DirectX 12 ou Metal : les valeurs de type servent à préparer l'architecture.
- Le contrat reste proche du chemin de rendu actuel (maillages, textures, matériaux, éclairage, dessin). Les render passes, frame graphs, compute, ray tracing, synchronisation GPU, gestion avancée des formats et swapchains multi-API restent à venir.
- L'adaptateur OpenGL conserve les contraintes du contexte : le contexte doit rester courant pendant l'utilisation et la libération des ressources.
- Les capacités OpenGL sont volontairement conservatrices ; elles ne constituent pas une détection complète des extensions du GPU.
- Les handles opaques ne sont pas thread-safe et ne doivent pas être utilisés après leur libération ou après `shutdown()`.

## Fichiers
- `native/include/mo2/render/render_backend.hpp` — contrat neutre, sans dépendance directe à OpenGL.
- `native/include/mo2/render/render_types.hpp` — données de maillage partagées entre backends.
- `native/include/mo2/render/opengl_render_backend.hpp` — adaptateur OpenGL isolé.
- `native/src/render_backend.cpp`
- `native/tests/core_tests.cpp`
- `native/CMakeLists.txt`
- `README.md`
