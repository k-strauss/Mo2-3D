"""Réseau multijoueur TCP pour Mo2-3D (protocole JSON ligne par ligne).

Le transport est indépendant du rendu et du langage de script. Le serveur
reste autoritaire : les messages reçus sont des événements à valider par le jeu.
"""
from __future__ import annotations

import json
import hmac
import socket
import socketserver
import threading
import queue
from dataclasses import dataclass, field
from typing import Any
from uuid import uuid4

PROTOCOL_VERSION = 1
MAX_MESSAGE_BYTES = 1_048_576


class NetworkError(RuntimeError):
    """Erreur de connexion ou de protocole réseau."""


@dataclass(frozen=True)
class NetworkEvent:
    type: str
    peer_id: str
    payload: dict[str, Any] = field(default_factory=dict)


def _encode(message: dict[str, Any]) -> bytes:
    try:
        raw = json.dumps(message, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    except (TypeError, ValueError) as exc:
        raise NetworkError(f"Message réseau non sérialisable : {exc}") from exc
    if len(raw) > MAX_MESSAGE_BYTES:
        raise NetworkError("Message réseau trop volumineux.")
    return raw + b"\n"


def _decode(raw: bytes) -> dict[str, Any]:
    if len(raw) > MAX_MESSAGE_BYTES:
        raise NetworkError("Message réseau trop volumineux.")
    try:
        value = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise NetworkError(f"Message JSON invalide : {exc}") from exc
    if not isinstance(value, dict) or value.get("protocol") != PROTOCOL_VERSION:
        raise NetworkError("Version de protocole ou format de message incompatible.")
    kind = value.get("type")
    payload = value.get("payload", {})
    if not isinstance(kind, str) or not kind or len(kind) > 64 or not isinstance(payload, dict):
        raise NetworkError("Structure de message réseau invalide.")
    return value


class _ThreadingServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


class NetworkServer:
    """Serveur TCP multi-clients. Les événements sont consommés via poll_events()."""

    def __init__(self, host: str = "0.0.0.0", port: int = 0, *, max_clients: int = 16,
                 auth_token: str | None = None):
        if not 1 <= max_clients <= 256:
            raise ValueError("max_clients doit être compris entre 1 et 256.")
        if auth_token is not None and (not isinstance(auth_token, str) or len(auth_token) < 16):
            raise ValueError("Le jeton d'authentification doit contenir au moins 16 caractères.")
        self.host, self.port, self.max_clients = host, int(port), max_clients
        self.auth_token = auth_token
        self.server: _ThreadingServer | None = None
        self._thread: threading.Thread | None = None
        self._clients: dict[str, socket.socket] = {}
        self._lock = threading.RLock()
        self._events: queue.Queue[NetworkEvent] = queue.Queue()

    @property
    def address(self) -> tuple[str, int] | None:
        if self.server is None:
            return None
        return self.server.server_address[:2]

    @property
    def client_count(self) -> int:
        with self._lock:
            return len(self._clients)

    def start(self) -> tuple[str, int]:
        if self.server is not None:
            raise NetworkError("Le serveur est déjà démarré.")
        owner = self

        class Handler(socketserver.BaseRequestHandler):
            def handle(self):
                peer_id = uuid4().hex
                with owner._lock:
                    if len(owner._clients) >= owner.max_clients:
                        try:
                            self.request.sendall(_encode({"protocol": PROTOCOL_VERSION,
                                "type": "error", "payload": {"reason": "server_full"}}))
                        except OSError:
                            pass
                        return
                    owner._clients[peer_id] = self.request
                authenticated = owner.auth_token is None
                if authenticated:
                    owner._events.put(NetworkEvent("connected", peer_id))
                buffer = self.request.makefile("rb")
                try:
                    while True:
                        raw = buffer.readline(MAX_MESSAGE_BYTES + 1)
                        if not raw:
                            break
                        if len(raw) > MAX_MESSAGE_BYTES or not raw.endswith(b"\n"):
                            owner._events.put(NetworkEvent("protocol_error", peer_id,
                                {"reason": "message_too_large_or_unterminated"}))
                            break
                        try:
                            message = _decode(raw.rstrip(b"\r\n"))
                        except NetworkError as exc:
                            owner._events.put(NetworkEvent("protocol_error", peer_id,
                                {"reason": str(exc)}))
                            break
                        if not authenticated:
                            supplied = message["payload"].get("token", "")
                            if (message["type"] != "authenticate"
                                    or not isinstance(supplied, str)
                                    or not hmac.compare_digest(supplied, owner.auth_token)):
                                try:
                                    self.request.sendall(_encode({"protocol": PROTOCOL_VERSION,
                                        "type": "error", "payload": {"reason": "authentication_failed"}}))
                                except OSError:
                                    pass
                                owner._events.put(NetworkEvent("authentication_failed", peer_id))
                                break
                            authenticated = True
                            owner._events.put(NetworkEvent("connected", peer_id))
                            continue
                        owner._events.put(NetworkEvent(message["type"], peer_id, message["payload"]))
                finally:
                    buffer.close()
                    with owner._lock:
                        owner._clients.pop(peer_id, None)
                    owner._events.put(NetworkEvent("disconnected", peer_id))

        self.server = _ThreadingServer((self.host, self.port), Handler)
        self.port = self.server.server_address[1]
        self._thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self._thread.start()
        return self.address

    def broadcast(self, message_type: str, payload: dict[str, Any] | None = None) -> int:
        data = _encode({"protocol": PROTOCOL_VERSION, "type": message_type,
                        "payload": payload or {}})
        failed = []
        sent = 0
        with self._lock:
            for peer_id, client in self._clients.items():
                try:
                    client.sendall(data)
                    sent += 1
                except OSError:
                    failed.append(peer_id)
            for peer_id in failed:
                self._clients.pop(peer_id, None)
        return sent

    def send_to(self, peer_id: str, message_type: str, payload: dict[str, Any] | None = None) -> bool:
        data = _encode({"protocol": PROTOCOL_VERSION, "type": message_type,
                        "payload": payload or {}})
        with self._lock:
            client = self._clients.get(peer_id)
            if client is None:
                return False
            try:
                client.sendall(data)
                return True
            except OSError:
                self._clients.pop(peer_id, None)
                return False

    def poll_events(self, limit: int = 100) -> list[NetworkEvent]:
        if limit <= 0:
            return []
        events = []
        for _ in range(limit):
            try:
                events.append(self._events.get_nowait())
            except queue.Empty:
                break
        return events

    def stop(self) -> None:
        server, self.server = self.server, None
        if server is None:
            return
        server.shutdown()
        server.server_close()
        with self._lock:
            clients = list(self._clients.values())
            self._clients.clear()
        for client in clients:
            try:
                client.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            try:
                client.close()
            except OSError:
                pass
        if self._thread and self._thread.is_alive():
            self._thread.join(timeout=2)
        self._thread = None


class NetworkClient:
    """Client TCP avec réception en arrière-plan et envoi thread-safe."""

    def __init__(self):
        self.socket: socket.socket | None = None
        self.peer_id = uuid4().hex
        self._reader: threading.Thread | None = None
        self._events: queue.Queue[NetworkEvent] = queue.Queue()
        self._send_lock = threading.Lock()
        self._stop = threading.Event()

    @property
    def connected(self) -> bool:
        return self.socket is not None and not self._stop.is_set()

    def connect(self, host: str, port: int, *, timeout: float = 5.0,
                auth_token: str | None = None) -> None:
        if self.socket is not None:
            raise NetworkError("Le client est déjà connecté.")
        if not 0 < int(port) < 65536 or timeout <= 0:
            raise ValueError("Port ou délai de connexion invalide.")
        if auth_token is not None and not isinstance(auth_token, str):
            raise ValueError("Le jeton d'authentification doit être un texte.")
        sock = socket.create_connection((host, int(port)), timeout=timeout)
        if auth_token is not None:
            try:
                sock.sendall(_encode({"protocol": PROTOCOL_VERSION, "type": "authenticate",
                                      "payload": {"token": auth_token}}))
            except OSError:
                sock.close()
                raise
        sock.settimeout(None)
        self.socket = sock
        self._stop.clear()
        self._reader = threading.Thread(target=self._read_loop, daemon=True)
        self._reader.start()

    def _read_loop(self) -> None:
        sock = self.socket
        if sock is None:
            return
        buffer = sock.makefile("rb")
        try:
            while not self._stop.is_set():
                raw = buffer.readline(MAX_MESSAGE_BYTES + 1)
                if not raw:
                    break
                if len(raw) > MAX_MESSAGE_BYTES or not raw.endswith(b"\n"):
                    self._events.put(NetworkEvent("protocol_error", self.peer_id,
                                                   {"reason": "message_too_large_or_unterminated"}))
                    break
                try:
                    message = _decode(raw.rstrip(b"\r\n"))
                except NetworkError as exc:
                    self._events.put(NetworkEvent("protocol_error", self.peer_id, {"reason": str(exc)}))
                    break
                self._events.put(NetworkEvent(message["type"], self.peer_id, message["payload"]))
        except OSError as exc:
            if not self._stop.is_set():
                self._events.put(NetworkEvent("connection_error", self.peer_id, {"reason": str(exc)}))
        finally:
            buffer.close()
            self._stop.set()
            self._events.put(NetworkEvent("disconnected", self.peer_id))

    def send(self, message_type: str, payload: dict[str, Any] | None = None) -> None:
        sock = self.socket
        if sock is None or self._stop.is_set():
            raise NetworkError("Le client n'est pas connecté.")
        data = _encode({"protocol": PROTOCOL_VERSION, "type": message_type,
                        "payload": payload or {}})
        try:
            with self._send_lock:
                sock.sendall(data)
        except OSError as exc:
            raise NetworkError(f"Échec d'envoi : {exc}") from exc

    def poll_events(self, limit: int = 100) -> list[NetworkEvent]:
        if limit <= 0:
            return []
        events = []
        for _ in range(limit):
            try:
                events.append(self._events.get_nowait())
            except queue.Empty:
                break
        return events

    def close(self) -> None:
        self._stop.set()
        sock, self.socket = self.socket, None
        if sock is not None:
            try:
                sock.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            sock.close()
        if self._reader and self._reader.is_alive():
            self._reader.join(timeout=2)
        self._reader = None


class MultiplayerSession:
    """Façade serveur/client : état autoritaire et messages de gameplay."""

    def __init__(self):
        self.server: NetworkServer | None = None
        self.client: NetworkClient | None = None
        self.last_state: dict[str, Any] | None = None

    def host(self, host: str = "0.0.0.0", port: int = 0, *, max_clients: int = 16,
             auth_token: str | None = None):
        self.close()
        self.server = NetworkServer(host, port, max_clients=max_clients, auth_token=auth_token)
        return self.server.start()

    def join(self, host: str, port: int, *, timeout: float = 5.0,
             auth_token: str | None = None):
        self.close()
        self.client = NetworkClient()
        self.client.connect(host, port, timeout=timeout, auth_token=auth_token)

    def send_input(self, action: str, data: dict[str, Any] | None = None) -> None:
        if not action or len(action) > 128:
            raise ValueError("Nom d'action invalide.")
        if self.client is None:
            raise NetworkError("Cette session n'est pas cliente.")
        self.client.send("input", {"action": action, "data": data or {}})

    def publish_state(self, state: dict[str, Any]) -> int:
        if self.server is None:
            raise NetworkError("Seul l'hôte peut publier l'état autoritaire.")
        # Valide le JSON et la taille avant toute diffusion.
        _encode({"protocol": PROTOCOL_VERSION, "type": "state", "payload": state})
        self.last_state = state
        return self.server.broadcast("state", state)

    def poll_events(self, limit: int = 100) -> list[NetworkEvent]:
        if self.server is not None:
            return self.server.poll_events(limit)
        if self.client is not None:
            events = self.client.poll_events(limit)
            for event in events:
                if event.type == "state":
                    self.last_state = event.payload
            return events
        return []

    def close(self) -> None:
        if self.client is not None:
            self.client.close()
            self.client = None
        if self.server is not None:
            self.server.stop()
            self.server = None
