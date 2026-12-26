# Phase 97 — Optimisation mesurée et benchmarks reproductibles

## Objectif

Améliorer la qualité des mesures de performance avant toute optimisation ciblée. Le dépôt possédait déjà un microbenchmark optionnel pour MemoryArena, ECS et EventBus ; cette phase conserve ces scénarios et fiabilise leur exécution plutôt que de prétendre accélérer du code sans mesure de référence.

## Changements

- Le binaire `mo2_native_benchmarks` accepte `--iterations N`, `--rounds N` et `--csv`.
- Chaque scénario exécute une passe d'échauffement puis plusieurs passes mesurées avec `std::chrono::steady_clock`.
- Les résultats présentent minimum, médiane, maximum, opérations/seconde et checksum.
- Le checksum doit rester identique entre les passes ; une divergence fait échouer le benchmark.
- Les limites de paramètres empêchent les valeurs nulles et les demandes démesurées.
- Le format CSV facilite l'archivage et la comparaison externe des résultats.
- Le workflow manuel / ciblé `.github/workflows/native-benchmarks.yml` compile en Release sur Ubuntu et exécute un smoke benchmark.

## Utilisation

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release \
  -DMO2_BUILD_NATIVE_TESTS=OFF -DMO2_BUILD_BENCHMARKS=ON \
  -DMO2_ENABLE_VULKAN=OFF -DMO2_ENABLE_ASSIMP=OFF
cmake --build build/native --target mo2_native_benchmarks --parallel
./build/native/mo2_native_benchmarks --iterations 200000 --rounds 7
./build/native/mo2_native_benchmarks --iterations 200000 --rounds 7 --csv
```

## Interprétation et limites

Ces mesures restent des microbenchmarks indicatifs, pas une preuve de performance du moteur complet. Les valeurs dépendent du processeur, du système, du compilateur, des options et de la charge de la machine. Le workflow vérifie que le programme démarre et produit des mesures ; il ne compare pas des seuils de performance et ne remplace pas un profilage de jeu réel. Aucun gain chiffré ni optimisation de hot path n'est revendiqué dans cette phase.

La compilation multiplateforme complète demeure réservée à la phase 100.
