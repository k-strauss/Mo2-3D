# Phase 8 — Audio, éclairage, matériaux et particules

La phase 8 ajoute quatre systèmes au moteur et un panneau de configuration intégré à l'éditeur.

## Audio

Le composant **AudioSource** conserve le chemin de ressource, le volume, la boucle, l'autoplay et le mode spatial. **AudioSystem** utilise pygame.mixer pour charger et jouer les sons WAV, OGG et MP3, avec commandes lecture, pause, reprise, arrêt et volume. L'absence de périphérique audio ou un fichier non lisible est géré sans faire planter l'éditeur.

Dans l'éditeur : importer/associer un son, lire, mettre en pause, arrêter et régler le volume.

## Éclairage

Le composant **Light** prend en charge les lumières ponctuelles et directionnelles, avec couleur, intensité, portée et option d'ombre conservée dans les données. **LightingSystem** calcule une atténuation simple par distance et une contribution ambiante. Les lumières sont visualisées dans la vue de scène et éclairent les couleurs des objets dans l'aperçu.

Réglage ambiant stocké dans Scene.settings['ambient_light'].

## Matériaux et textures

Le composant **Material** stocke la couleur de base, le chemin de texture, la metallicité, la rugosité, l'émissivité et l'opacité. L'éditeur permet de régler couleur, metallicité et rugosité, et d'importer/assigner une texture. Les textures assignées sont affichées sur les objets 2D.

## Particules

Le composant **ParticleEmitter** gère le débit, la durée de vie, la vitesse, la taille, la couleur, la dispersion et le nombre maximal. **ParticleSystem** génère, déplace et supprime les particules au fil du temps. La vue de scène affiche les particules actives.

## API moteur

Les méthodes disponibles comprennent audio.play/pause/resume/stop, engine.step_runtime(1 / 60), lighting.intensity_at(scene, object) et particles.count().

Helpers : ensure_audio_source, ensure_light, ensure_material et ensure_particle_emitter.

## Limites de cette phase

- L'éclairage est un modèle d'aperçu simplifié, pas un rendu physique temps réel ni un système de cartes d'ombres.
- L'option shadows est stockée mais les ombres réelles ne sont pas encore calculées.
- Les textures sont affichées sur les objets 2D ; le mapping UV des modèles 3D n'est pas encore implémenté.
- Metallicité, rugosité, émissivité et opacité sont stockées ; le rendu PBR complet reste à faire.
- Le son est lu par le mixer 2D de Pygame : pas encore de spatialisation 3D, atténuation par distance ou système de mixage avancé.
- Les particules sont des sprites simples en aperçu de la vue ; pas encore de collision, turbulence, formes 3D ou éditeur de courbes.
- L'autoplay est stocké mais n'est pas encore déclenché automatiquement au chargement d'une scène.
