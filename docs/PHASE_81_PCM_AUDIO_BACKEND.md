# Phase 81 — Backend audio PCM natif

## Ajouts

- Ajout de PcmAudioClip, un conteneur PCM flottant entrelacé mono/stéréo avec validation du taux d'échantillonnage, du nombre de canaux, de la taille et des valeurs finies.
- Ajout de PcmAudioBackend, implémentation concrète de l'interface AudioBackend.
- Enregistrement et retrait contrôlés de clips décodés, avec refus de retirer un clip encore utilisé par une voix.
- Gestion des voix : lecture, arrêt, pause/reprise et mise à jour des paramètres.
- Mixage logiciel à la demande : conversion de fréquence par interpolation linéaire, pitch, gain, panoramique stéréo, filtre passe-bas unipolaire, lecture en boucle et mixage mono/stéréo.
- Saturation de la sortie dans [-1, 1] et suppression des voix terminées.
- Ajout de la cible CTest mo2_pcm_audio_backend_tests.

## Limites explicites

Ce backend est un mixer PCM concret, pas encore un système audio de bureau autonome : l'hôte doit fournir les échantillons déjà décodés et appeler mix() depuis son callback audio ou sa propre boucle de sortie. Aucun périphérique WASAPI/CoreAudio/ALSA/PulseAudio n'est ouvert automatiquement. Les formats WAV/MP3/OGG/FLAC, le streaming depuis disque, l'enregistrement, la réverbération DSP et le mixage multithread sécurisé restent à intégrer. L'accès au backend doit être sérialisé par l'hôte ; il n'est pas conçu pour des appels concurrents.
