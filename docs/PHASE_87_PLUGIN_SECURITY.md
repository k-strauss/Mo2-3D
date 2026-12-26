# Phase 87 — Sécurité et politique de confiance des plugins

## Ajouts
- PluginSecurityPolicy évalue une requête et retourne une décision explicite.
- Identifiants limités à des caractères sûrs.
- Canonicalisation du répertoire de confiance et du fichier ; rejet des chemins hors du répertoire autorisé, y compris via résolution des liens symboliques.
- Permissions explicites via allowlist ; toute capacité absente est refusée par défaut.
- Vérification SHA-256 obligatoire par défaut via un callback fourni par l'hôte ; format hexadécimal de 64 caractères contrôlé.
- Exceptions du vérificateur interceptées et transformées en refus.
- Tests pour chemins, capacités, digest et identifiants.

## Utilisation et limites
L'hôte doit appeler evaluate() avant PluginManager::load() et transmettre le canonical_path retourné. Le callback doit calculer réellement le SHA-256 du fichier et le comparer à une valeur de confiance obtenue par un canal fiable.

Le chargement existant n'est pas automatiquement modifié : le gestionnaire reste in-process. Cette phase n'implémente pas le calcul SHA-256, signatures asymétriques, stockage de clés, révocation, isolation OS, sandbox, quotas CPU/mémoire ou IPC. Les capacités sont une barrière d'autorisation côté hôte, pas une sandbox ; un plugin natif chargé dans le processus peut contourner ces règles si l'hôte ne les applique pas.
