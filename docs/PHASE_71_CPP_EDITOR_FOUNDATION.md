# Phase 71 — Fondations de l'éditeur natif C++

## Ajouts
- Ajout de `mo2::editor::EditorDocument` : document texte UTF-8/binaire, chemin, contenu, curseur, position ligne/colonne et indicateur de modification.
- Édition de base en mémoire : remplacement du contenu, insertion au curseur et suppression d'une plage.
- Ouverture, sauvegarde et sauvegarde sous un nouveau chemin, avec diagnostics d'erreur retournés à l'appelant.
- Ajout de `EditorWorkspace` : nouveaux documents, ouverture sans doublon du même chemin normalisé, sélection du document actif et fermeture avec protection contre la perte des modifications.
- Ajout de la cible CTest `mo2_editor_document_tests`.

## Portée réelle
Cette phase pose le noyau documentaire C++ sur lequel l'éditeur visuel sera construit. Elle ne fournit pas encore de fenêtre, de widgets, de coloration syntaxique, d'autocomplétion, de panneaux de scène ou de viewport 3D. Aucune dépendance GUI n'est ajoutée à ce stade ; les interfaces graphiques et le viewport arrivent dans les phases suivantes.
