# Phase 83 — Sessions serveur dédiées et autorité

Cette phase ajoute une couche native de gestion de sessions serveur au-dessus des états répliqués de la phase 82.

## Ajouts
- `DedicatedServerSession` gère les connexions logiques, une limite de clients et la déconnexion.
- Enregistrement d'entités répliquées avec un propriétaire client ; les identifiants d'entité sont uniques.
- Entrées client séquencées : le serveur vérifie la connexion, la propriété de l'entité, l'ordre des ticks, la finitude des valeurs et le déplacement maximal configuré.
- Le serveur applique lui-même les déplacements acceptés et incrémente la séquence autoritaire.
- Mise à jour externe d'un état serveur uniquement si l'entité existe, si l'état est valide et si la séquence/horodatage progresse.
- `snapshot_for` fournit un instantané déterministe trié par identifiant à chaque client connecté.
- Test CTest `mo2_dedicated_server_tests`.

## Limites
Cette classe est un gestionnaire logique de serveur dédié, pas un processus serveur exécutable ni une couche réseau. Elle n'ouvre aucun socket et n'est pas branchée au protocole TCP JSON de la phase 25. Les snapshots sont des états complets en mémoire, non sérialisés ; pas de diffusion réseau, heartbeat, matchmaking, persistance, chiffrement/TLS, limitation par fenêtre de temps, anti-triche robuste ou simulation physique serveur intégrée. La validation de déplacement est un garde-fou simple, pas une preuve de légitimité du mouvement.
