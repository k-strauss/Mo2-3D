# Phase 31 — Architecture générale Mo2-3D V3 (C++ natif)

## Objectif

Préparer la transition progressive vers Mo2-3D V3 en prenant le cœur C++ existant comme fondation. Cette phase ne réécrit pas le moteur et ne retire aucun composant Python : elle fixe une architecture, des contrats de build et des métadonnées natives vérifiables.

## État de départ constaté

Le dépôt contient déjà un cœur C++20 sous `native/` : mathématiques et transformations, scènes, caméra, renderer OpenGL, import de modèles, matériaux, éclairage, physique, animation squelettique, navigation, audio et plugins natifs. Le runtime du langage et l'éditeur restent principalement Python/Pygame/Qt. Le compilateur V2 produit un bytecode intermédiaire JSON ; il ne génère pas encore de code machine natif.

## Livrables

- Standard C++20 explicitement défini au niveau du projet, extensions compilateur désactivées.
- Configuration CMake du cœur natif centralisée et reproductible.
- Alias de cible public `Mo2::NativeCore` pour les futurs modules et applications.
- Options de compilation avec avertissements activés par défaut, sans transformer les avertissements en erreurs bloquantes.
- Métadonnées natives accessibles par `mo2::build_info()` : version d'architecture native, versions actuelles du moteur et du langage, compilateur, configuration, plateforme et standard C++.
- Test natif vérifiant la cohérence des métadonnées et le standard C++ utilisé.
- Documentation des frontières de modules, dépendances autorisées et stratégie de migration.

## Architecture cible

```text
Applications
  ├── Éditeur natif (phases ultérieures)
  ├── Runtime de jeu natif
  └── Outils et SDK
       │
       ▼
Modules du moteur (core / scene / assets / render / physics / ...)
       │
       ▼
Fondations communes (types, mémoire, événements, diagnostics)
       │
       ▼
Plateforme et bibliothèques externes
```

Règles de dépendances :

1. `core` ne dépend d'aucun système de rendu, UI, audio ou réseau.
2. Les modules spécialisés peuvent dépendre de `core`, mais pas importer les détails privés d'un autre module.
3. Les intégrations système et bibliothèques tierces restent derrière des interfaces de module.
4. Les en-têtes publics décrivent des contrats stables ; les implémentations restent dans `native/src`.
5. Les plugins natifs utilisent leur ABI C versionnée ; les types C++ internes ne deviennent pas automatiquement une ABI publique.
6. Python reste une couche de compatibilité tant que les fonctions équivalentes natives ne sont pas complètes et testées.

## Versions et compatibilité

- Architecture native en préparation : `3.0.0-dev`.
- Version moteur encore déclarée par le projet : `2.0.0-dev`.
- Version du langage existant : `1.0.4`.
- Standard de compilation actuel : C++20.

La version d'architecture V3 n'est pas une annonce de sortie stable. Le standard reste C++20 pendant cette phase afin de préserver les compilateurs des trois plateformes et le code déjà livré. Le passage éventuel à C++23 sera évalué avec les besoins réels et la matrice de compilateurs.

## Vérification

```bash
cmake -S . -B build -DMO2_BUILD_NATIVE_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

La phase ajoute un test de métadonnées au test natif existant. Les compilations Windows, Linux et macOS sont déclenchées par le workflow GitHub Actions lors du commit sur `main`. Elles doivent être consultées séparément avant d'affirmer que les trois plateformes ont réussi.

## Hors périmètre de cette phase

- Pas de migration massive du runtime Python.
- Pas de nouveau compilateur Mo2-3D/LLVM.
- Pas de nouveau backend Vulkan/DirectX/Metal.
- Pas de suppression ni de renommage des API existantes.
- Pas de déclaration de stabilité V3.

Ces travaux sont planifiés dans les phases 32 à 100.
