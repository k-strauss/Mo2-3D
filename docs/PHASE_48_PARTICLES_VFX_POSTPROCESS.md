# Phase 48 — Particules, effets visuels et post-traitement

## Système de particules CPU
- `Particle` stocke position, vitesse, couleur RGBA, taille, âge et durée de vie.
- `ParticleEmitterSettings` valide les paramètres d'émission et la capacité.
- `ParticleSystem` gère une capacité fixe, l'émission bornée, l'intégration de la vitesse, le vieillissement et la suppression des particules expirées.
- Le delta d'update doit être fini et compris entre 0 et 1 seconde.

## Post-traitement
- `PostProcessSettings` décrit l'exposition, le bloom, le vignettage, l'aberration chromatique et la saturation.
- Modes de tone mapping : None, Reinhard et ACES.
- Validation des plages numériques et des valeurs non finies.

## Limites
Cette phase ne contient pas encore de rendu GPU des particules, compute shaders, billboards, collisions, sous-émetteurs, courbes d'animation, ni passes GPU de bloom/vignettage/tonemapping. Les structures constituent l'API CPU préparatoire à l'intégration des backends.
