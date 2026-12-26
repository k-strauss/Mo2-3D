# Phase 78 — Éditeur audio natif

## Ajouts

- `mo2::editor::AudioDocument`, modèle natif de session de montage audio.
- Pistes audio avec source existante du moteur, bus, volume, pitch, boucle et paramètres spatiaux.
- Position et durée de clip sur une timeline, nommage, mute, solo, sélection et suppression.
- Cinq bus configurables : Master, Music, Sfx, Voice et Ambient.
- Réglage des bus : volume, mute, filtre passe-bas et envoi de réverbération, validés par le moteur audio.
- Suivi de l'état modifié et du compteur de révision.
- Tests natifs dédiés enregistrés dans CTest.

## Limites connues

Cette phase ajoute un modèle de document, pas une interface graphique de mixage. La timeline ne décode ni ne lit les fichiers et ne calcule pas encore de formes d'onde. Le moteur conserve son backend abstrait : aucun backend matériel, décodeur, enregistrement, automation, effets DSP temps réel ou sérialisation de session n'est ajouté ici.
