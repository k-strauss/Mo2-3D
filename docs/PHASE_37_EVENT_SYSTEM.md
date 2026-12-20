# Phase 37 — Système d'événements natif

Cette phase ajoute `mo2::EventBus`, un bus d'événements C++20 typé et synchronisé.

## API

- `subscribe<Event>(callback)` : inscrit un callback recevant `const Event&` et renvoie un identifiant de souscription.
- `unsubscribe(id)` : retire une souscription et renvoie `false` si l'identifiant est inconnu.
- `publish(event)` : appelle les abonnés du type exact de l'événement et renvoie le nombre de callbacks invoqués.
- `subscriber_count<Event>()` et `subscriber_count()` : comptent les abonnés d'un type ou tous les abonnés.
- `clear()` : retire toutes les souscriptions.

## Comportement et concurrence

Le bus protège ses structures internes avec un mutex. Lors d'une publication, il copie les callbacks sous verrou puis les appelle après avoir libéré le verrou. Un callback peut donc publier un autre événement, s'abonner ou se désabonner sans verrouillage récursif du bus.

La publication utilise une photographie des abonnés : si un callback est désabonné pendant qu'une publication a déjà copié sa liste, il peut encore être appelé une dernière fois par cette publication. Deux publications concurrentes peuvent exécuter les callbacks en parallèle ; les callbacks et les données qu'ils partagent doivent donc gérer leur propre synchronisation. Les exceptions des callbacks remontent à l'appelant et interrompent la publication en cours.

Les identifiants sont monotones et ne sont pas réutilisés. En cas d'épuisement de l'espace des identifiants, `subscribe` lève `std::overflow_error`.

## Limites de cette phase

Le bus est une primitive native autonome. Il n'est pas encore raccordé automatiquement aux événements de scène, de physique, d'animation, de réseau, à l'éditeur ou aux procédés du langage Mo2-3D. Il n'ajoute pas de file d'événements différés, de priorités, de filtrage, de routage par scène ni de garantie d'ordre entre publications concurrentes.

## Tests

Les tests natifs couvrent les abonnements typés, plusieurs abonnés, le désabonnement, les types distincts, le comptage, la suppression globale et la réentrance d'un callback qui publie un autre événement.

