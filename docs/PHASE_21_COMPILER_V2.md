# Phase 21 — Langage Mo2-3D V2 et compilateur

## Objectif

Faire évoluer le langage existant sans le remplacer : sa syntaxe, ses familles de figures, ses procédés, les variables `nom << valeur;`, les fonctions personnalisées, les blocs et les commandes de jeu restent la base de compatibilité.

## Nouveaux éléments

- Module `mo2_engine/compiler.py` : compilation du texte source vers un bytecode structuré.
- Format portable `.mo2c` en JSON, avec version du format, version du langage, code structuré, nom du source, dossier des ressources et statistiques.
- Opcodes dédiés : `INSTRUCTION`, `SHOW`, `CALL`, `RETURN`, `BRANCH`, `WHILE`, `FOR`, `REPEAT`, `EVERY`, `BREAK`, `CONTINUE`.
- Contrôles de compilation : fonctions inconnues/appelées avant leur définition, doublons, noms réservés, `return` hors fonction et `break/continue` hors boucle.
- Machine virtuelle initiale : lecture et vérification du bytecode, reconstruction des nœuds et exécution via le runtime Mo2-3D existant.
- Intégrité : empreinte SHA-256 du source embarqué et contrôle de version du bytecode.

## Utilisation

Depuis la racine du dépôt :

```bash
python mo2_compiler.py mon_jeu.txt
python mo2_compiler.py mon_jeu.txt -o build/mon_jeu.mo2c
python mo2_compiler.py mon_jeu.txt --run
```

Le fichier `.mo2c` embarque le code source et le bytecode structuré. Les imports de ressources continuent d'être résolus relativement au dossier du fichier source d'origine.

## Architecture et compatibilité

- Mo2-3D reste le langage principal.
- Le runtime Python/Pygame existant est conservé comme backend d'exécution.
- Le compilateur produit un bytecode intermédiaire versionné ; ce n'est pas encore un compilateur natif qui génère directement du code machine.
- Les commandes de jeu et le rendu graphique restent gérés par le runtime existant. `--run` exécute la logique compilée sans ouvrir la fenêtre graphique.

## Limites à compléter

L'analyse sémantique complète de chaque procédé et de chaque expression sera renforcée dans les prochaines itérations. Le bytecode n'est pas encore optimisé et n'est pas encore exécuté par le cœur C++ natif. La compilation native/AOT, le débogueur source-à-source, les modules et l'intégration C# restent des étapes ultérieures.
