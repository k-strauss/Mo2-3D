# Phase 28 — Débogueur et profiler professionnel

## Fonctionnalités ajoutées

- Contrôleur de débogage Debugger : pause, reprise et pas-à-pas d'une frame.
- Points d'arrêt source identifiés par chemin et numéro de ligne.
- Hook hit_breakpoint(source, line, variables) destiné aux interpréteurs et machines virtuelles ; conservation du dernier emplacement et d'un instantané de variables.
- Inspection des variables enregistrées au point d'arrêt.
- Profiler Profiler : durée de frame, moyenne et maximum, FPS estimés, mesures par système et historique borné.
- Mesure séparée de la physique, des animations, des comportements, des particules, de l'interface et des plugins dans EngineSession.
- Suivi mémoire facultatif via tracemalloc.
- Dock Débogueur / Profiler dans l'éditeur avec commandes pause, continuer, pas-à-pas, ajout de points d'arrêt et statistiques.
- Tests unitaires dans tests/test_diagnostics.py.

## API rapide

    debugger.add_breakpoint("Scripts/jeu.mo2", 18)
    debugger.hit_breakpoint("Scripts/jeu.mo2", 18, {"score": 120})
    variables = debugger.inspect_variables()
    debugger.resume()

    profiler = Profiler()
    with profiler.measure("physics"):
        update_physics()
    print(profiler.snapshot())

## Limites actuelles

Le pas-à-pas disponible dans l'éditeur porte sur les frames du moteur. Le hook de points d'arrêt source est exposé pour les interpréteurs/VM, mais il n'est pas encore branché à toutes les instructions du langage Mo2-3D ni au runtime C#. Il n'y a pas encore de pile d'appels interactive, d'évaluation d'expressions arbitraires, de points d'arrêt conditionnels, de profiling GPU, de capture de traces distribuées ou d'analyseur mémoire détaillé. Les temps mesurés sont des mesures CPU côté Python et ne remplacent pas un profiler natif spécialisé.
