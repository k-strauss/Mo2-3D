# Phase 25 — Multijoueur et réseau

## Objectif

Ajouter un transport multijoueur client/serveur indépendant du moteur de rendu, avec un protocole JSON versionné et des événements que le jeu peut valider.

## Fonctions livrées

- Serveur TCP acceptant plusieurs clients et limitant le nombre de connexions.
- Client TCP avec réception en arrière-plan.
- Protocole JSON délimité par lignes, versionné (version 1).
- Limite de taille des messages à 1 Mio.
- Événements de connexion, déconnexion, messages, erreurs de protocole.
- Envoi à un client et diffusion à tous les clients.
- API de session hôte/client, envoi d'actions de jeu et diffusion d'état autoritaire.
- Façade dans `EngineSession` : héberger, rejoindre, publier un instantané de scène, lire les événements et fermer le réseau.

## Exemple

```python
from mo2_engine import EngineSession

# Machine hôte
game = EngineSession()
ip, port = game.host_multiplayer("0.0.0.0", 7777)

# À chaque tick côté hôte :
for event in game.poll_network_events():
    if event.type == "input":
        # Vérifier le joueur, l'action et les valeurs avant de modifier la scène.
        print(event.peer_id, event.payload)

game.publish_multiplayer_state()
```

Côté client :

```python
from mo2_engine import EngineSession

game = EngineSession()
game.join_multiplayer("127.0.0.1", 7777)
game.multiplayer.send_input("move", {"axis_x": 1, "axis_y": 0})
```

## Sécurité et limites

Le serveur est conçu comme autorité : les messages `input` sont des demandes, pas des modifications de scène exécutées automatiquement. Le jeu doit valider chaque action, les identifiants, les limites et les droits. Le transport ne fournit pas encore de chiffrement TLS, d'authentification de compte, de matchmaking, de prédiction/réconciliation, de synchronisation delta, de rollback, de réplication automatique des composants ni de relais NAT. Ne pas exposer un serveur sur Internet sans ajouter authentification, chiffrement et validation côté serveur.

Le transport est TCP et convient à un premier socle fiable, mais ne remplace pas un protocole temps réel UDP pour les jeux très sensibles à la latence. Les instantanés sont actuellement des dictionnaires JSON et ne remplacent pas une réplication optimisée.

## Tests

`tests/test_network.py` vérifie connexion, envoi d'actions, diffusion d'état, limite de clients, limite de taille et intégration à `EngineSession`.
