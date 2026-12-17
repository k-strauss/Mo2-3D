# Phase 19 — Audio professionnel

Ajout d'une API audio native C++20 indépendante du périphérique audio, avec adaptateur backend.

- Sources audio : asset, bus, volume, pitch, boucle, autoplay descriptif, position.
- Spatialisation 3D : atténuation selon distance, rolloff et panoramique gauche/droite.
- Listener : position, direction avant et vecteur vertical.
- Bus de mixage : Master, Music, Sfx, Voice et Ambient.
- Contrôles de bus : volume, mute, fréquence de coupure passe-bas et envoi de réverbération.
- Voix : lecture, pause, arrêt, mise à jour de position et rafraîchissement du mix.
- Validation des paramètres et valeurs finies.

## Architecture et limites
AudioBackend est une interface : un backend de plateforme doit assurer ouverture du périphérique, décodage WAV/OGG/MP3, streaming, DSP réel (filtres/réverbération), gestion des threads et sortie audio. Aucun backend concret ni décodeur n'est inclus dans cette phase. Le moteur ne prétend donc pas produire du son tout seul et n'est pas encore relié à Pygame, à l'éditeur ou aux commandes Mo2-3D. L'occlusion, les zones acoustiques, le Doppler, le spatial audio binaural et les outils de mixage restent à faire.
