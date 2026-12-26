# Phase 80 — Historique, restauration et extensions de l'éditeur

- EditorDocument conserve des instantanés du texte et du curseur.
- undo/redo restaure le contenu et la position du curseur.
- Une nouvelle modification après undo supprime la branche redo devenue obsolète.
- Historique borné configurable (100 états par défaut).
- L'indicateur modified est recalculé par comparaison avec le dernier contenu enregistré.
- Un chargement réussi réinitialise l'historique ; une sauvegarde fixe le contenu de référence.
- EditorExtensionRegistry enregistre, exécute, interroge et désinscrit des commandes nommées.
- Les commandes d'extension modifiant le document utilisent le même historique undo/redo.

## Tests
La cible CTest mo2_editor_history_tests couvre undo/redo, sauvegarde, restauration, limite d'historique, branche redo et registre d'extensions.

## Limites
Pas encore d'auto-save, récupération après crash, format de projet multi-ressources, undo global multi-documents, transactions composites ou chargement dynamique/sandbox des extensions.