# Phase 98 — Sécurité et stabilité

## Renforcement de la politique des extensions natives

La politique de sécurité des plugins natifs est maintenant plus stricte avant toute autorisation :

- Identifiants limités à 128 caractères ASCII, commençant par une lettre ou un chiffre.
- Capacités limitées à 64 entrées, 64 caractères chacune, avec alphabet ASCII explicite.
- Refus des capacités vides, dupliquées, mal formées ou non autorisées.
- Canonicalisation des chemins et vérification que le fichier régulier reste dans le répertoire de confiance.
- Vérification SHA-256 toujours exigée par défaut ; exceptions du vérificateur traitées comme un refus.
- Contrôles conservés sans dépendre de la locale du système.

## Tests ajoutés

La cible existante `mo2_plugin_security_tests` couvre maintenant les capacités inconnues/dupliquées/malformées, les tailles excessives, les identifiants invalides, les chemins hors racine, les liens symboliques d'évasion lorsque le système autorise leur création, les empreintes invalides, les exceptions du vérificateur et le mode explicitement configuré sans empreinte.

## Validation automatisée

Le workflow `.github/workflows/plugin-security.yml` compile et exécute ce test ciblé sur Ubuntu, Windows et macOS. Il ne remplace pas les workflows de compilation complète.

## Limites importantes

- Cette politique est une vérification préalable ; elle n'est pas encore branchée automatiquement à `PluginManager::load`. L'appelant doit l'exécuter et utiliser le chemin canonique autorisé.
- Les plugins natifs sont du code arbitraire dans le processus hôte : aucune sandbox, isolation mémoire, contrôle des appels système ou protection contre un plugin déjà chargé n'est fournie.
- Le contrôle du chemin n'élimine pas toutes les courses TOCTOU entre validation et chargement de bibliothèque.
- Le vérificateur SHA-256 est injecté par l'appelant ; cette phase ne fournit pas elle-même une implémentation cryptographique.
- Le workflow cible uniquement la politique de sécurité ; la qualification multiplateforme complète reste la phase 100.
