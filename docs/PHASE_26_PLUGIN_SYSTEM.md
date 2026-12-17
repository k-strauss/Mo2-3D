# Phase 26 — Système de plugins et extensions

## Ajouts

- Gestionnaire Python mo2_engine.plugins.PluginManager avec découverte dans des dossiers configurables.
- Manifeste JSON plugin.json : identifiant, nom, version, version d'API, point d'entrée, dépendances et activation automatique.
- Validation des identifiants, de la version d'API, des dépendances et des chemins du point d'entrée.
- Chargement dynamique et cycle de vie on_load, on_enable, on_disable, on_unload.
- Résolution des dépendances, contrôle des versions exactes, détection des cycles et protection contre le déchargement d'une dépendance encore utilisée.
- API PluginContext : journalisation, dossier de données privé, commandes, types de composants, écoute et émission d'événements.
- Nettoyage des commandes, composants et événements enregistrés lors du déchargement.
- Intégration dans EngineSession avec chargement explicite et fermeture propre.
- Exemple d'extension et tests unitaires.

## Structure

    Plugins/
      mon_extension/
        plugin.json
        plugin.py

Exemple de manifeste :

    {
      "id": "mon_extension",
      "name": "Mon extension",
      "version": "1.0.0",
      "api_version": 1,
      "entry_point": "plugin.py",
      "dependencies": {},
      "enabled": true
    }

Exemple Python :

    class Plugin:
        def on_load(self, context):
            context.register_command("mon_extension.saluer", self.saluer)
            context.on_event("game.started", self.au_demarrage)

        def saluer(self, nom="joueur"):
            return f"Bonjour {nom}"

## Utilisation

    from mo2_engine import EngineSession
    session = EngineSession()
    session.open_project("MonProjet/MonProjet.mo2proj")
    session.load_plugins()
    session.plugins.execute_command("mon_extension.saluer", "joueur")
    session.close_plugins()

## Sécurité et limites

Un plugin Python ou C++ est du code exécutable et peut accéder aux fichiers, au réseau et aux ressources du compte utilisateur. Le gestionnaire n'est pas un bac à sable : ne chargez que des extensions fiables. Le chargement est explicite ; ouvrir un projet ne lance pas son code tiers.

La résolution des dépendances accepte pour l'instant * ou une version exacte, pas les plages semver. Il n'y a pas encore de catalogue en ligne, signature cryptographique, installation/mise à jour automatique, isolation par processus, permissions granulaires ni interface graphique dédiée.
