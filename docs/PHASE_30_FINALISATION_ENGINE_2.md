# Phase 30 — Finalisation Mo2-3D Engine 2.0

## Livrables de finalisation

- Versionnement centralisé dans `mo2_engine/version.py` : moteur `2.0.0-dev`, langage `1.0.4`.
- Cycle de vie complet de `EngineSession` : démarrage, rapport d'état, fermeture, gestionnaire de contexte.
- Fermeture ordonnée du runtime C#, des plugins et du réseau. Une erreur de nettoyage n'empêche pas les autres nettoyages d'être tentés ; elle est remontée après les tentatives.
- Rapport d'état JSON-compatible : projet, scène active, objets, plugins chargés, état C#, réseau et mesures de frames.
- Contrôle de préparation de distribution dans `mo2_engine/release.py` : présence des fichiers principaux, des workflows et des documentations des phases 1 à 30.
- Tests de finalisation dans `tests/test_release.py`.
- Documentation du périmètre et des limites dans ce fichier et le README.

## API

```python
from mo2_engine import EngineSession

with EngineSession() as engine:
    engine.start()
    report = engine.status_report()
    # faire avancer les systèmes du jeu avec engine.step_runtime(delta_time)
```

Contrôle statique du dépôt :

```python
from mo2_engine.release import check_release_readiness
report = check_release_readiness(".")
print(report)
```

Ce contrôle ne lance volontairement ni compilateur ni suite de tests. Il ne certifie pas qu'une version est prête à être publiée.

## État de version

La version est marquée `2.0.0-dev`, pas comme une version stable publiée. Elle ne deviendra une version de distribution qu'après réussite des builds, des tests Python/C++/C#, et des validations Windows, Linux et macOS.

## Limites connues à ne pas masquer

- Le langage principal reste l'interpréteur Python/Pygame V1.0.4 ; le compilateur V2 produit un bytecode intermédiaire JSON, pas du code machine natif.
- Le renderer OpenGL est une base native qui nécessite un contexte graphique fourni par l'application hôte ; il n'est pas encore intégré comme viewport natif complet dans l'éditeur Qt.
- L'import OBJ est intégré ; glTF, GLB et FBX dépendent de la présence d'Assimp.
- Le moteur audio fournit une interface backend, mais aucun backend audio natif complet n'est livré ici.
- Les extensions Python et C++ s'exécutent avec les privilèges du processus hôte et ne sont pas sandboxées.
- Le réseau est une base TCP ; il manque notamment TLS intégré, matchmaking, réplication automatique, prédiction et rollback.
- Les systèmes de physique, navigation, animation, UI et outils éditeur sont des fondations en évolution ; ils ne couvrent pas encore toute la profondeur de Unity ou Unreal.
- Les builds et artefacts doivent être vérifiés sur les runners cibles. La signature et notarisation macOS ainsi que des installateurs natifs restent à réaliser.

## Compilation finale

Aucune compilation manuelle finale n'est lancée dans cette phase. La compilation et la validation finales restent l'étape suivante, après vérification des workflows automatiques déclenchés par les commits.
