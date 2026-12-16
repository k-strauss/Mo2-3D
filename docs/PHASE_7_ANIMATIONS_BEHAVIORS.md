# Phase 7 — Animations et comportements

La phase 7 ajoute deux systèmes sérialisables et intégrés à `EngineSession`.

## Animations

Chaque objet peut recevoir un composant `Animator` avec des clips nommés. Un clip contient une durée, une option de boucle et des pistes à images clés. L'interpolation numérique est linéaire.

Pistes prises en charge :
- `position.x/y/z`
- `rotation.x/y/z`
- `size.x/y/z`
- `frame` pour contrôler l'image affichée d'un `SpriteRenderer`

Exemple de données de clip :

```python
animator = ensure_animator(obj)
animator.properties["clips"]["marche"] = {
    "duration": 0.5,
    "loop": True,
    "tracks": [{
        "path": "position.x",
        "keys": [
            {"time": 0.0, "value": 0.0},
            {"time": 0.5, "value": 32.0}
        ]
    }]
}
engine.animations.play(obj, "marche")
```

Les chemins de piste sont limités à une liste autorisée : aucune expression ou code arbitraire n'est évalué.

## Comportements

Le composant `Behavior` contient des actions déclaratives dans trois événements :
- `on_start` : une fois au premier tick actif.
- `on_update` : à chaque tick.
- `on_collision` : lorsqu'un contact physique est signalé.

Actions intégrées :
- `move` : déplacement avec une vitesse X/Y/Z.
- `rotate` : rotation autour de Z.
- `follow` : suivre un objet par son identifiant.
- `set_active` : activer/désactiver l'objet.
- `set_visible` : afficher/masquer son renderer.

Exemple :

```python
behavior = ensure_behavior(obj)
behavior.properties["on_update"] = [
    {"type": "move", "velocity": {"x": 30, "y": 0, "z": 0}},
    {"type": "rotate", "speed": 45}
]
```

Les comportements sont des données JSON et n'exécutent pas de scripts Python arbitraires.

## Éditeur

Deux panneaux sont disponibles :
- **Animations** : créer un clip de déplacement de démonstration, lire et arrêter le clip de l'objet sélectionné.
- **Comportements** : ajouter un déplacement automatique ou une rotation automatique à l'objet sélectionné.

Le bouton **Jouer / Arrêter** démarre l'aperçu des animations et comportements. Les composants et leurs clips/actions sont enregistrés avec les données de scène existantes.

## API moteur

```python
engine.step_runtime(1 / 60)
engine.play_animation(object_id, "marche", loop=True)
```

## Limites

- Interpolation linéaire seulement : pas encore de courbes Bézier, easing ou blending entre plusieurs clips.
- Pas encore de squelette, d'os, de skinning ou d'animation 3D importée.
- L'éditeur propose une création de clip simple ; l'édition visuelle de pistes et de clés dans une timeline complète reste à faire.
- Les comportements intégrés sont volontairement limités et déclaratifs ; pas encore de langage de script dédié ni d'éditeur de graphes.
- L'aperçu de l'éditeur n'est pas encore le runtime de jeu exporté complet.
