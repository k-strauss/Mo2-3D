# Phase 23 — Extensions natives C++

## Ajouts

- ABI C stable et versionnée dans `native/include/mo2/plugins/plugin_api.h`.
- Chargement dynamique de bibliothèques natives : DLL sous Windows, dylib sous macOS et .so sous Linux.
- Gestion du cycle de vie : découverte des points d'entrée, validation du descripteur, démarrage, arrêt et déchargement.
- API hôte limitée à la journalisation et à l'enregistrement de types de composants.
- Refus des identifiants de plugins en double, des versions d'ABI inconnues et des composants déjà enregistrés.
- Nettoyage des types de composants appartenant à un plugin lors de son déchargement.
- Extension exemple compilable et test de chargement/déchargement.

## Contrat d'un plugin

Chaque bibliothèque exporte trois fonctions :
- `mo2_plugin_query` retourne son descripteur.
- `mo2_plugin_start` reçoit l'API hôte.
- `mo2_plugin_stop` libère ses ressources.

Les plugins sont des bibliothèques natives compilées pour la plateforme et l'architecture du moteur.

## Construction et tests C++

À la racine du dépôt :

```bash
cmake -S . -B build -DMO2_BUILD_NATIVE_TESTS=ON
cmake --build build --config Release
ctest --test-dir build --build-config Release --output-on-failure
```

Le test construit une extension native exemple puis la charge réellement via le gestionnaire.

## Sécurité et limites

Une extension C++ s'exécute dans le processus du moteur avec ses permissions complètes. Une ABI versionnée n'est pas un bac à sable : ne chargez que des bibliothèques fiables. Les extensions doivent être compilées séparément pour chaque système et architecture.

Cette phase fournit l'infrastructure de plugins et l'enregistrement de types de composants. Elle ne fournit pas encore d'interface graphique de gestion des extensions, de téléchargement automatique, de SDK C++ stable à long terme, ni d'API d'accès complet aux scènes et systèmes. Ces fonctions seront développées dans les phases 24 à 29.
