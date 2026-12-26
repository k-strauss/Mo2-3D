# Phase 84 — Sauvegarde et chargement des parties

## Ajouts
- Nouveau namespace `mo2::save` et structures `SaveGameData`, `SaveGameEntity`, `SaveGameLimits`.
- Capture d'une scène : noms, identifiants source, activation, transforms locaux, parenté, titre de sauvegarde et temps de jeu.
- Validation des identifiants uniques, parents existants, absence de cycles, dimensions des noms/titre et valeurs numériques finies.
- Format texte versionné `MO2SAVE 1`, avec chaînes échappées par `std::quoted` et précision flottante suffisante.
- Écriture vers un fichier temporaire puis renommage ; lecture vérifiée avant de remplacer les données de sortie.
- Restauration dans une nouvelle `Scene`, avec table de correspondance des anciens et nouveaux identifiants et reconstruction de la hiérarchie.
- Limites configurables pour éviter les fichiers contenant un nombre excessif d'entités.
- Test CTest `mo2_save_game_tests`.

## Limites
Cette première version sauvegarde les entités et leur état de transform/hiérarchie, pas les ressources externes, composants arbitraires, inventaires, variables de gameplay, états physiques, scripts, audio ou progression spécifique d'un jeu. Les identifiants d'entité sont remappés lors de la restauration ; les références externes doivent donc être remappées par le jeu. Le format est textuel et versionné, sans compression ni chiffrement. L'écriture par renommage peut échouer si le système de fichiers refuse de remplacer un fichier existant ; aucun fallback destructif n'est effectué.
