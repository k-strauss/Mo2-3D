# Phase 88 — Runtime de scripting et extensions natives

## Ajouts
- `mo2::scripting::ScriptValue` : nil, booléen, nombre flottant et chaîne.
- `ScriptRuntime` : registre de fonctions natives par module, unicité des noms, désenregistrement d'un module et inventaire déterministe.
- Appels avec contrôle du nombre d'arguments, de la taille des chaînes et des nombres non finis.
- `ScriptExecutionContext` fournit un budget d'étapes que les fonctions natives coopératives doivent consommer.
- Exceptions des fonctions interceptées ; résultat validé avant publication.
- Synchronisation du registre et copie du callback avant invocation afin de ne pas conserver le verrou pendant le code d'extension.
- Cible CTest `mo2_script_runtime_tests`.

## Limites
Cette étape fournit le runtime d'extension native et le contrat d'appel, pas encore l'interpréteur du langage Mo2 : les fichiers source ne sont pas analysés/exécutés par ce runtime et l'IR/compiler existant n'est pas encore relié à lui. Le budget est coopératif : il ne peut pas interrompre une fonction native qui ne consomme pas ses étapes ou qui bloque. Pas de garbage collector, bytecode VM, sandbox de processus, async scheduler, sérialisation des valeurs ou bridge Python/C# automatique.
