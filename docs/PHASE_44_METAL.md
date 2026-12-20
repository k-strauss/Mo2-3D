# Phase 44 — Bootstrap Metal

## Ajouts
- Classe `mo2::MetalDevice` avec PIMPL ; aucun type Objective-C/Metal dans les headers publics.
- Détection de disponibilité limitée à macOS avec le backend activé.
- Création du périphérique système via `MTLCreateSystemDefaultDevice`.
- Création d'une file de commandes Metal.
- Exposition du nom GPU et de capacités de base.
- Destruction propre des objets Objective-C et échec explicite hors macOS.

## Limites
Cette phase initialise le périphérique et sa file de commandes. Elle ne fournit pas encore de surface de présentation, CAMetalLayer, drawable, render pass, pipeline state, shaders, buffers, textures, synchronisation ou implémentation complète de `RenderBackend`.

## Build
Sur macOS, CMake active Objective-C++, compile `metal_device.mm` et lie les frameworks Foundation et Metal. Sur Windows/Linux, le fichier Objective-C++ n'est pas ajouté à la cible.
