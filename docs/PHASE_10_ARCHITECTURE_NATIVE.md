# Phase 10 — Architecture technique et cœur natif

## Objectif

Préparer une évolution progressive de Mo2-3D vers un moteur hybride : l'éditeur et les outils Python existants sont conservés pendant la construction d'un cœur natif C++20. Cette phase ne remplace pas l'interpréteur Mo2-3D et ne prétend pas encore fournir un rendu GPU.

## Décisions d'architecture

- Le langage Mo2-3D reste le langage principal accessible aux créateurs.
- Python reste utilisé provisoirement pour l'interpréteur et l'éditeur existants.
- C++20 est introduit comme cœur natif pour les systèmes temps réel et les extensions performantes.
- C# est prévu comme langage de script supplémentaire dans une phase ultérieure, via une API stable.
- Les données de scène doivent rester indépendantes du backend graphique.
- Les échanges entre langages passeront par une API documentée, pas par des accès directs aux structures internes.

## Première fondation native

Le dossier `native/` contient une bibliothèque C++20 initiale :
- `Vec3` : vecteur mathématique 3D.
- `Transform` : position, rotation et échelle.
- `Entity` : identifiant stable, nom, activation et transform.
- `Scene` : création, recherche et destruction d'entités.
- tests CTest pour les opérations de base.

La configuration CMake à la racine permet de construire le cœur indépendamment de l'application Python.

## Limites de cette phase

Cette fondation n'est pas encore un moteur 3D complet. Elle ne contient pas encore de rendu GPU, de physique native, de moteur audio natif, de liaison Python/C++, de runtime C#, ni de compilateur Mo2-3D. Ces systèmes doivent être ajoutés et testés dans les phases suivantes.

## Critères de validation

- Le projet CMake configure une bibliothèque C++20.
- Le cœur natif compile sans dépendance à Qt ou Pygame.
- Les tests vérifient les opérations de vecteurs, transforms et scènes.
- Les fonctionnalités Python existantes restent intactes.
