"""Tests du gestionnaire d'extensions Mo2-3D."""
import json
from pathlib import Path
import tempfile
import unittest
from mo2_engine.plugins import PluginError, PluginManager

class PluginManagerTests(unittest.TestCase):
    def make_plugin(self, root: Path, plugin_id="example", *, code=None, dependencies=None, enabled=True):
        folder = root / plugin_id
        folder.mkdir(parents=True)
        manifest = {"id": plugin_id, "name": plugin_id.title(), "version": "1.0.0",
                    "api_version": 1, "entry_point": "plugin.py",
                    "dependencies": dependencies or {}, "enabled": enabled}
        (folder / "plugin.json").write_text(json.dumps(manifest), encoding="utf-8")
        (folder / "plugin.py").write_text(code or """
class Plugin:
    def on_load(self, context):
        context.register_command('example.ping', lambda value='pong': value)
        context.register_component_type('ExampleComponent')
        context.on_event('game.started', lambda payload: payload)
""", encoding="utf-8")
        return folder

    def test_discovery_and_lifecycle_registrations(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp); self.make_plugin(root)
            manager = PluginManager([root], data_dir=root / "data")
            self.assertEqual([item.id for item in manager.discover()], ["example"])
            self.assertTrue(manager.load("example").enabled)
            self.assertEqual(manager.execute_command("example.ping"), "pong")
            self.assertEqual(manager.dispatch_event("game.started", {"ok": True}), [{"ok": True}])
            self.assertEqual(manager.registered_components(), ["ExampleComponent"])
            manager.disable("example")
            with self.assertRaises(PluginError): manager.execute_command("example.ping")
            manager.enable("example"); manager.unload("example")
            self.assertEqual(manager.commands(), [])
            self.assertEqual(manager.registered_components(), [])

    def test_dependencies_and_unload_protection(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_plugin(root, "base")
            self.make_plugin(root, "addon", dependencies={"base": "1.0.0"}, code="class Plugin:\n    pass\n")
            manager = PluginManager([root], data_dir=root / "data")
            manager.discover(); manager.load("addon")
            self.assertEqual({item.id for item in manager.loaded_plugins()}, {"base", "addon"})
            with self.assertRaises(PluginError): manager.unload("base")
            manager.unload_all()
            self.assertEqual(manager.loaded_plugins(), [])

    def test_dependency_cycle_is_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_plugin(root, "alpha", dependencies={"beta": "*"})
            self.make_plugin(root, "beta", dependencies={"alpha": "*"})
            manager = PluginManager([root], data_dir=root / "data")
            manager.discover()
            with self.assertRaises(PluginError): manager.load("alpha")

    def test_incompatible_api_and_path_traversal_are_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp); folder = self.make_plugin(root)
            path = folder / "plugin.json"
            data = json.loads(path.read_text(encoding="utf-8"))
            data["api_version"] = 999; path.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaises(PluginError): PluginManager.read_manifest(path)
            data["api_version"] = 1; data["entry_point"] = "../outside.py"
            path.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaises(PluginError): PluginManager.read_manifest(path)

    def test_duplicate_contributions_do_not_leak_failed_plugin(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            self.make_plugin(root, "one")
            self.make_plugin(root, "two", code="""
class Plugin:
    def on_load(self, context):
        context.register_command('example.ping', lambda: 'bad')
""")
            manager = PluginManager([root], data_dir=root / "data")
            manager.discover(); manager.load("one")
            with self.assertRaises(PluginError): manager.load("two")
            self.assertEqual(manager.loaded_plugins()[0].id, "one")
            self.assertEqual(manager.execute_command("example.ping"), "pong")
            manager.close()

    def test_disabled_manifest_is_not_loaded_automatically(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp); self.make_plugin(root, enabled=False)
            manager = PluginManager([root], data_dir=root / "data")
            manager.discover()
            self.assertEqual(manager.load_all(), [])
            self.assertEqual(manager.loaded_plugins(), [])

if __name__ == "__main__":
    unittest.main()
