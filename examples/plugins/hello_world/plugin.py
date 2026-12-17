"""Exemple d'extension Mo2-3D Engine."""
class Plugin:
    def on_load(self, context):
        self.context = context
        context.register_command("hello_world.greet", self.greet)
        context.on_event("game.started", self.on_game_started)
        context.logger.info("Extension Hello World chargée.")

    def greet(self, name="joueur"):
        return f"Bonjour {name} depuis Mo2-3D !"

    def on_game_started(self, payload):
        self.context.logger.info("La partie a démarré.")
