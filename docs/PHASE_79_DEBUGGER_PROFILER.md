# Phase 79 — Débogueur et profiler natifs

Cette phase ajoute un premier modèle C++ indépendant de l'interface graphique pour préparer les outils de diagnostic de l'éditeur.

## Débogueur
- DebuggerDocument gère les points d'arrêt par fichier et ligne.
- Déduplication, activation/désactivation et suppression des points d'arrêt.
- États Detached, Ready, Running et Paused, transitions attach/start/pause/resume/detach et commandes step into/over/out.
- Compteur de commandes de pas à pas.

## Profiler
- ProfilerDocument conserve un historique borné de frames.
- Mesures CPU et mesures GPU facultatives fournies par l'appelant.
- Scopes nommés et catégorisés attachés à une frame.
- Budget de frame configurable, nombre de dépassements, moyenne et maximum CPU/GPU.
- Capacité réglable, suppression des anciennes frames et remise à zéro.
- Validation des durées finies et positives ou nulles.

## Vérification
La cible CTest mo2_debugger_profiler_document_tests couvre les points d'arrêt, transitions, pas à pas, historique borné, scopes, statistiques et entrées invalides.

## Limites explicites
Ce modèle n'est pas encore connecté à la VM Mo2-3D : aucun arrêt réel sur instruction, pile d'appels, inspection de variables ou évaluation d'expressions. Les commandes de pas à pas ne pilotent pas l'exécution. Les durées GPU doivent être injectées par un backend instrumenté. Pas encore d'interface graphique, capture de trace persistante ni profilage multi-thread.
