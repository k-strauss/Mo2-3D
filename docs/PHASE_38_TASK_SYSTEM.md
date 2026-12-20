# Phase 38 — Multithreading et système de tâches natif

Cette phase ajoute `mo2::TaskSystem`, un pool de travailleurs C++20 à taille fixe, dans `native/include/mo2/core/task_system.hpp`.

## API

- Constructeur `TaskSystem(worker_count)` : démarre le nombre demandé de travailleurs. La valeur zéro sélectionne un seul worker ; la valeur par défaut utilise `std::thread::hardware_concurrency()` avec un minimum de un.
- `submit(callable, args...)` : place un travail dans la file et renvoie un `std::future` typé.
- `wait_idle()` : attend que la file soit vide et que tous les travaux actifs soient terminés.
- `shutdown()` : arrête l'acceptation de nouveaux travaux, vide la file en terminant les travaux déjà acceptés, puis rejoint les threads.
- `worker_count()`, `pending_count()`, `active_count()` et `stopping()` : exposent l'état du pool.

Les exceptions levées par une tâche sont conservées dans son future et réémises lors de `future.get()`. Une soumission après le début de l'arrêt lève `std::runtime_error`. Le destructeur appelle `shutdown()`.

## Sécurité et limites

La file et les compteurs sont protégés par un mutex ; les workers dorment sur une condition variable plutôt que de faire du polling. Les tâches sont exécutées hors du verrou.

L'arrêt termine les tâches déjà acceptées ; il ne les annule pas. `shutdown()` doit être appelé depuis un thread propriétaire externe, pas depuis un worker de ce même pool. L'objet doit rester vivant tant que ses tâches utilisent ses dépendances. Les tâches qui attendent elles-mêmes un travail soumis au même pool peuvent provoquer une saturation ou un interblocage si tous les workers sont occupés.

Cette phase fournit le pool de base, pas encore un ordonnanceur de tâches avec priorités, dépendances, groupes, affinité CPU, work-stealing ou intégration automatique aux systèmes de rendu, physique, ressources et ECS.

## Tests

Les tests natifs couvrent les résultats asynchrones, les arguments, la propagation d'exceptions via les futures, l'attente de l'inactivité, le rejet des soumissions après arrêt et la terminaison de tous les travaux acceptés pendant l'arrêt.
