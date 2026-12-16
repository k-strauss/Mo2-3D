# Mo2-3D Engine — Phase 1 : fondations

Cette phase ajoute une base technique indépendante de l'interface graphique et du rendu. Elle ne remplace pas l'interpréteur Mo2-3D V1.0.4 et ne change pas sa syntaxe.

## Architecture ajoutée

- `mo2_engine/models.py` : modèles neutres `Scene`, `GameObject` et `Component`.
- `mo2_engine/scene.py` : gestionnaire de scènes, scène active et cycle de vie des objets.
- `mo2_engine/project.py` : création, ouverture et sauvegarde des projets `.mo2proj` et des scènes `.mo2scene`.
- `mo2_engine/bridge.py` : adaptateur des dictionnaires produits par l'interpréteur vers les objets du moteur, et retour vers les données Mo2-3D.
- `mo2_engine/engine.py` : session moteur initialisable même sans projet et sans code.
- `tests/test_engine_foundation.py` : tests des modèles, scènes, projets, chemins et de l'adaptateur.

## Format de projet

Un projet contient un fichier `NomDuProjet.mo2proj` et les dossiers :

```text
NomDuProjet/
├── NomDuProjet.mo2proj
├── Scenes/
│   └── Main.mo2scene
├── Assets/
│   ├── Models/
│   ├── Textures/
│   └── Audio/
├── Scripts/
└── Builds/
```

Le projet stocke ses paramètres de base (résolution, mode 2D/3D et scène de démarrage). Les scènes stockent leur identifiant, leur nom, leurs réglages et leurs objets. Les formats sont versionnés pour permettre des migrations futures.

## Principes de compatibilité

- Les données sources Mo2-3D sont conservées dans le composant `Mo2DSource`.
- Le libellé interne d'un objet dans l'éditeur ne crée pas de procédé `name=` dans le programme.
- La conversion ne modifie pas les dictionnaires de l'interpréteur.
- Les chemins de scènes et de ressources sont limités au dossier du projet.
- Le rendu et les moteurs physiques seront raccordés dans les phases suivantes. L'interface intégrée est ajoutée dans la phase 2 (voir `PHASE_2_EDITOR.md`).

## Limites volontaires de la phase 1

Aucun gizmo, aucun rendu 2D/3D réel, aucune simulation physique et aucune nouvelle syntaxe Mo2-3D ne sont ajoutés en phase 1. La session moteur démarre en mémoire avec une scène vide ; l'interface intégrée est maintenant décrite dans la phase 2.
