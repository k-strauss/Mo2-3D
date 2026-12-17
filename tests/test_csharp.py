import unittest
from unittest.mock import patch

from mo2_engine.csharp import CSharpRuntime, CSharpRuntimeError
from mo2_engine.engine import apply_csharp_commands
from mo2_engine.models import GameObject, Scene


class FakeProcess:
    def __init__(self, responses):
        import io
        self.stdin = io.StringIO()
        self.stdout = io.StringIO("\n".join(responses) + "\n")
        self.stderr = None
        self._returncode = None
    def poll(self):
        return self._returncode
    def wait(self, timeout=None):
        self._returncode = 0
        return 0
    def kill(self):
        self._returncode = -9


class CSharpBridgeTests(unittest.TestCase):
    def test_command_application(self):
        scene = Scene()
        player = scene.add_object(GameObject(label="joueur"))
        logs = []
        apply_csharp_commands(scene, [
            {"type": "log", "message": "ready"},
            {"type": "set_property", "object_id": player.id, "property": "score", "value": 12},
            {"type": "spawn", "name": "ennemi"},
        ], logger=logs.append)
        self.assertEqual(logs, ["ready"])
        self.assertEqual(player.get_component("CSharpProperties").properties["score"], 12)
        self.assertIsNotNone(next((obj for obj in scene.objects if obj.label == "ennemi"), None))

    def test_destroy_command(self):
        scene = Scene()
        obj = scene.add_object(GameObject(label="temp"))
        apply_csharp_commands(scene, [{"type": "destroy", "object_id": obj.id}])
        self.assertIsNone(scene.find_object(obj.id))

    def test_unknown_command_is_rejected(self):
        with self.assertRaises(CSharpRuntimeError):
            apply_csharp_commands(Scene(), [{"type": "execute_shell"}])

    def test_response_parser(self):
        runtime = CSharpRuntime(host_dll="host.dll", script_dll="script.dll")
        fake = FakeProcess(['{"ok":true,"commands":[{"type":"log","message":"ok"}]}'])
        runtime._process = fake
        self.assertEqual(runtime._request("update", 0.016, []), [{"type": "log", "message": "ok"}])


if __name__ == "__main__":
    unittest.main()
