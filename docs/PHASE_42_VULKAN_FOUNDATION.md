# Phase 42 — Fondation Vulkan

## Ajouts
- `VulkanDevice` initialise une instance Vulkan, énumère les GPU, sélectionne un périphérique possédant une file graphique (GPU discret préféré), crée le périphérique logique et récupère sa file graphique.
- Expose le nom du GPU, la version Vulkan annoncée, l'index de la file graphique et quelques limites/capacités matérielles.
- Les headers publics ne dépendent pas de `vulkan.h` : les handles Vulkan restent privés dans une implémentation PImpl.
- CMake détecte le SDK Vulkan facultativement via `find_package(Vulkan QUIET)`. Sans SDK, le moteur compile toujours et `initialize()` renvoie une erreur explicite.
- Tests indépendants du matériel vérifient l'état initial et le contrat de disponibilité du SDK.

## Configuration
CMake recherche `Vulkan::Vulkan`. Pour activer cette partie, installer un SDK Vulkan reconnu par CMake puis configurer le projet normalement. La prise en charge Vulkan est désactivée automatiquement si le SDK n'est pas disponible.

## Limites de cette phase
Cette étape est la fondation du backend, pas encore un renderer Vulkan complet : aucun swapchain/surface, render pass, pipeline graphique, allocation de buffers/images GPU, upload de maillages/textures ou appel de dessin n'est implémenté ici. Ces éléments seront ajoutés dans les phases de rendu suivantes. Aucun GPU ni SDK n'est requis pour les tests unitaires de base.

## Fichiers
- `native/include/mo2/render/vulkan_device.hpp`
- `native/src/vulkan_device.cpp`
- `native/CMakeLists.txt`
- `native/tests/core_tests.cpp`
- `README.md`
