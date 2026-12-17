# Phase 29 — Optimisation, sécurité et stabilité

## Sécurité des projets et ressources
- Résolution des chemins sous la racine du projet, avec rejet des chemins absolus, des traversées `..` et des liens symboliques qui sortent du projet.
- Taille maximale configurable des ressources.
- Validation des archives ZIP avant de les publier : chemins sûrs, absence de doublons et de liens symboliques, refus des entrées chiffrées, limite du nombre de fichiers, du volume décompressé et du ratio de compression.
- L'export ignore les liens symboliques et valide l'archive temporaire avant son remplacement atomique.

## Stabilité d'exécution
- Validation du delta de temps : refus des valeurs négatives, infinies ou NaN, plafonnement des grands sauts à 250 ms par défaut.
- Contrôle du nombre d'objets de scène avant l'exécution des systèmes.
- Limites configurables regroupées dans `EngineLimits`.

## Mesures de performance
- `FrameMetrics` conserve un historique borné des temps de frame.
- Mesure de moyenne, maximum, percentile 95 et nombre de frames au-dessus du budget (16,67 ms par défaut).
- Intégration dans `EngineSession`, en complément du profiler de la phase 28.

## Limites de sécurité
- Les plugins Python et extensions C++ s'exécutent dans le processus hôte et ne sont pas sandboxés.
- Jeton d'authentification facultatif sur le serveur TCP ; le client doit fournir le même jeton (minimum 16 caractères).
- Le jeton d'authentification ne chiffre pas les échanges. Pour Internet ou un réseau non fiable, utiliser une couche TLS/VPN et ne pas exposer un serveur non protégé.
- Les seuils sont configurables et doivent être adaptés aux jeux et plateformes visés.
