# Documentation Mo2-3D

Cette page est le point d'entrée de la documentation du dépôt.

## Utiliser le langage V1

- [Référence du langage](LANGUAGE_REFERENCE.md) : syntaxe, variables, commentaires, conditions, boucles et structure d'un programme.
- [SDK de démarrage V1](SDK_GETTING_STARTED.md) : création d'un projet, lancement avec Python/Pygame et export autonome.
- [Kit SDK](../sdk/README.md) : modèle de jeu prêt à copier et conventions de projet.

## Architecture native C++20

Les phases natives sont documentées individuellement dans les fichiers `PHASE_*.md`. Les principales étapes sont :

- Compilation : phases 61 à 70, depuis les diagnostics et le lexer jusqu'à l'appel du compilateur externe.
- Éditeur : phases 71 à 80, documents de travail, hiérarchie, matériaux, terrain, animation, UI et outils.
- Runtime et services : phases 81 à 90, audio PCM, réplication, serveur, sauvegarde, streaming, scripts, catalogue d'assets et tests d'intégration.
- Distribution et qualité : phases 91 à 98, builds par plateforme, architecture, packaging, export de jeux, benchmarks et sécurité.

La bibliothèque native reste un ensemble de composants C++20 en évolution. Les documents de phase décrivent les limites d'intégration de chaque composant.

## Distribution et validation

- [Packaging natif](PHASE_95_PACKAGING.md)
- [Export de jeux autonomes](PHASE_96_STANDALONE_GAMES.md)
- [Benchmarks](PHASE_97_BENCHMARKS.md)
- [Sécurité des plugins](PHASE_98_SECURITY_STABILITY.md)

La validation finale multiplateforme est définie dans [la phase 100](PHASE_100_FINAL_VALIDATION.md). Les résultats effectifs restent ceux des workflows GitHub Actions exécutés.
