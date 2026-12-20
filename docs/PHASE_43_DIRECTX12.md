# Phase 43 — Bootstrap Direct3D 12

## Ajouts

- `DirectX12Device` avec PIMPL : aucun en-tête Windows ou D3D dans l'API publique.
- Détection du backend uniquement sous Windows lorsque les bibliothèques Direct3D 12 sont disponibles.
- Énumération des adaptateurs DXGI en privilégiant le GPU haute performance et en ignorant les adaptateurs logiciels.
- Création d'un périphérique D3D12 (Feature Level 12.0, repli 11.0) et d'une file de commandes graphiques directes.
- Exposition du nom de l'adaptateur, du Feature Level et d'un ensemble conservateur de capacités.
- Échec explicite et sans dépendance sur les plateformes non Windows ou lorsque le backend n'est pas activé.
- Nettoyage RAII via ComPtr et tests de l'état initial multiplateforme.

## Limites

Cette phase initialise le périphérique et sa file graphique. Elle ne constitue pas encore un renderer Direct3D 12 complet : pas de swapchain/fenêtre, command allocator/list, descriptors/heaps, pipeline state objects, upload de maillages/textures, shaders HLSL, synchronisation fences ni présentation. Le backend n'implémente donc pas encore `RenderBackend`. Ces éléments seront ajoutés dans les phases de rendu suivantes.

## Configuration

Sous Windows, CMake lie `d3d12` et `dxgi` et définit `MO2_HAS_DIRECTX12`. Sur Linux/macOS, le code reste compilable et `sdk_available()` renvoie false.
