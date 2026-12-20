# Phase 39 — Erreurs, journalisation et configuration natives

Cette phase ajoute trois fondations C++20 indépendantes :

- **Résultats et erreurs** (`mo2/core/result.hpp`) : `ErrorCode`, `Error`, `Result<T>` et `Result<void>`. Une opération peut retourner une valeur ou une erreur structurée avec message et contexte.
- **Journalisation** (`mo2/core/logger.hpp`) : niveaux Trace à Critical, seuil configurable, sinks/callbacks ajoutables et supprimables par identifiant. Les callbacks sont copiés sous verrou puis appelés hors verrou pour autoriser la réentrance.
- **Configuration** (`mo2/core/config_store.hpp`) : stockage clé/valeur synchronisé, lecture de chaînes, entiers, nombres décimaux finis et booléens, présence, suppression et vidage. Les conversions invalides et clés absentes renvoient un `Result` en erreur.

## Exemple

```cpp
mo2::Logger logger;
logger.add_sink([](const mo2::LogRecord& record) {
    // Envoyer le message vers la console, un fichier ou l'éditeur.
});
logger.log(mo2::LogLevel::Info, "Runtime started", "runtime");

mo2::ConfigStore config;
config.set("window.width", "1280");
auto width = config.get_int("window.width");
if (width) {
    // Utiliser width.value().
}
```

## Limites connues

- Aucun sink console/fichier n'est installé par défaut : l'application choisit sa destination.
- Le logger ne garantit pas l'ordre global des callbacks entre plusieurs appels concurrents ; les sinks doivent protéger leurs propres données partagées.
- Une exception levée par un sink remonte à l'appelant et interrompt la diffusion aux sinks suivants.
- Le magasin de configuration reste en mémoire : pas encore de lecture/écriture JSON, TOML ou INI, ni de valeurs imbriquées.
- `Result<T>` est une primitive de retour, pas un mécanisme global d'exceptions ou de propagation automatique.

Les tests de cette phase sont intégrés à `native/tests/core_tests.cpp`.
