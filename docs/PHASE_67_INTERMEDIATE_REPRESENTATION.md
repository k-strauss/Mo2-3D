# Phase 67 — Représentation intermédiaire (IR)

## Ajouts
- Ajout de `IrOpcode`, `IrInstruction`, `IrModule` et `IrBuilder`.
- Abaissement des affectations en chargements de constantes/variables, opérations et stockage de variable.
- Première conversion des expressions en instructions linéaires orientées pile, avec classement des opérateurs arithmétiques, comparatifs et logiques.
- Instructions dédiées aux appels de fonctions/procédés, aux débuts/fins de fonctions et aux blocs de contrôle.
- Conservation des positions sources pour faciliter les diagnostics et le futur débogueur.
- Diagnostics I0000–I0002 et tests CTest `mo2_ir_tests`.

## Limites connues
Cette IR est une première représentation linéaire et pédagogique, pas encore une IR SSA ni un format LLVM. Les instructions de contrôle délimitent les blocs mais ne produisent pas encore de graphe de flot avec branches explicites et labels. Les appels et arguments sont encore partiellement représentés, les paramètres/retours ne sont pas typés et la validation complète des piles n'est pas faite. Les optimisations et la génération machine arrivent aux phases suivantes.
