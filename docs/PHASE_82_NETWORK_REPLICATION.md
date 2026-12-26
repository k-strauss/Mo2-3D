# Phase 82 — Réplication réseau optimisée

## Ajouts

- Modèle ReplicatedEntityState horodaté et numéroté par séquence, avec transform et vélocité.
- QuantizedEntityDelta encode uniquement les champs modifiés : position en millimètres (entiers 32 bits), rotation en centièmes de degré, échelle en millièmes et vélocité en centièmes.
- make_delta/apply_delta pour produire et appliquer un delta sur une baseline connue, avec validation de l'entité, des séquences et des champs.
- SnapshotBuffer borné par entité, rejet des snapshots invalides ou hors ordre et interpolation temporelle linéaire entre snapshots.
- ClientPrediction conserve les commandes locales, applique les déplacements prédits puis réconcilie la position autoritaire en rejouant les commandes non acquittées.
- Ajout de la cible CTest mo2_replication_tests.

## Limites

Il s'agit d'une couche de réplication et de prédiction indépendante du transport. Elle n'ouvre pas de sockets et n'est pas encore reliée au protocole TCP de la phase 25. La quantification est une représentation de données C++ (pas encore un sérialiseur binaire ni un chiffrement). L'interpolation est linéaire, sans interpolation quaternion, extrapolation avancée, compensation de latence, interest management, compression de paquets, contrôle de congestion, autorité serveur ni anti-triche.
