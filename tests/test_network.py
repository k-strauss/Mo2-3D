"""Tests du transport multijoueur Mo2-3D."""
import time
import unittest

from mo2_engine.network import MultiplayerSession, NetworkError, NetworkServer, _encode


def wait_events(owner, wanted, timeout=2.0):
    deadline = time.monotonic() + timeout
    found = []
    while time.monotonic() < deadline:
        found.extend(owner.poll_events())
        if any(event.type == wanted for event in found):
            return found
        time.sleep(0.01)
    return found


class MultiplayerTests(unittest.TestCase):
    def test_client_connects_and_sends_input_to_host(self):
        host = MultiplayerSession()
        client = MultiplayerSession()
        try:
            address = host.host("127.0.0.1", 0)
            client.join(*address)
            events = wait_events(host, "connected")
            connected = next(event for event in events if event.type == "connected")
            client.send_input("move", {"x": 1, "y": 0})
            received = wait_events(host, "input")
            message = next(event for event in received if event.type == "input")
            self.assertEqual(message.peer_id, connected.peer_id)
            self.assertEqual(message.payload, {"action": "move", "data": {"x": 1, "y": 0}})
        finally:
            client.close()
            host.close()

    def test_host_broadcasts_authoritative_state(self):
        host = MultiplayerSession()
        client = MultiplayerSession()
        try:
            client.join(*host.host("127.0.0.1", 0))
            wait_events(host, "connected")
            sent = host.publish_state({"tick": 42, "players": [{"x": 2}]})
            self.assertEqual(sent, 1)
            events = wait_events(client, "state")
            state = next(event for event in events if event.type == "state")
            self.assertEqual(state.payload["tick"], 42)
            self.assertEqual(client.last_state["players"][0]["x"], 2)
        finally:
            client.close()
            host.close()

    def test_server_enforces_client_limit(self):
        host = MultiplayerSession()
        first = MultiplayerSession()
        second = MultiplayerSession()
        try:
            address = host.host("127.0.0.1", 0, max_clients=1)
            first.join(*address)
            wait_events(host, "connected")
            second.join(*address)
            events = wait_events(second, "error")
            self.assertTrue(any(event.payload.get("reason") == "server_full" for event in events))
        finally:
            second.close()
            first.close()
            host.close()

    def test_server_accepts_correct_authentication_token(self):
        host = MultiplayerSession()
        client = MultiplayerSession()
        try:
            address = host.host("127.0.0.1", 0, auth_token="correct-token-123")
            client.join(*address, auth_token="correct-token-123")
            events = wait_events(host, "connected")
            self.assertTrue(any(event.type == "connected" for event in events))
        finally:
            client.close()
            host.close()

    def test_server_rejects_incorrect_authentication_token(self):
        host = MultiplayerSession()
        client = MultiplayerSession()
        try:
            address = host.host("127.0.0.1", 0, auth_token="correct-token-123")
            client.join(*address, auth_token="wrong-token-000")
            events = wait_events(client, "error")
            self.assertTrue(any(event.payload.get("reason") == "authentication_failed"
                                for event in events))
            self.assertFalse(any(event.type == "connected" for event in host.poll_events()))
        finally:
            client.close()
            host.close()

    def test_authentication_token_must_be_long_enough(self):
        with self.assertRaises(ValueError):
            NetworkServer(auth_token="short")

    def test_invalid_payload_size_is_rejected(self):
        with self.assertRaises(NetworkError):
            _encode({"protocol": 1, "type": "state", "payload": {"data": "x" * 1_100_000}})

    def test_invalid_client_limit_is_rejected(self):
        with self.assertRaises(ValueError):
            NetworkServer(max_clients=0)

    def test_engine_session_multiplayer_api(self):
        from mo2_engine import EngineSession
        session = EngineSession()
        address = session.host_multiplayer("127.0.0.1", 0)
        self.assertEqual(address[0], "127.0.0.1")
        self.assertGreater(address[1], 0)
        self.assertEqual(session.publish_multiplayer_state(), 0)
        session.close_multiplayer()


if __name__ == "__main__":
    unittest.main()
