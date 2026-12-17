"""Pont JSON ligne par ligne entre le runtime Mo2-3D et les scripts C# .NET 8."""
from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path
from typing import Any


class CSharpRuntimeError(RuntimeError):
    """Raised when the external .NET script host cannot be used."""


class CSharpRuntime:
    def __init__(self, *, host_dll: str | Path, script_dll: str | Path,
                 dotnet: str = "dotnet", cwd: str | Path | None = None):
        self.host_dll = Path(host_dll).resolve()
        self.script_dll = Path(script_dll).resolve()
        self.dotnet = dotnet
        self.cwd = Path(cwd).resolve() if cwd else None
        self._process: subprocess.Popen[str] | None = None

    @property
    def running(self) -> bool:
        return self._process is not None and self._process.poll() is None

    def start(self, *, objects: list[dict[str, Any]] | None = None) -> list[dict[str, Any]]:
        if self.running:
            raise CSharpRuntimeError("Le runtime C# est déjà démarré.")
        if shutil.which(self.dotnet) is None:
            raise CSharpRuntimeError("Le SDK/runtime .NET est introuvable. Installe .NET 8 et vérifie PATH.")
        if not self.host_dll.is_file():
            raise CSharpRuntimeError(f"Host .NET introuvable : {self.host_dll}. Construis Mo2.Host avec dotnet build.")
        if not self.script_dll.is_file():
            raise CSharpRuntimeError(f"Assembly C# introuvable : {self.script_dll}. Construis ton script avec dotnet build.")
        self._process = subprocess.Popen(
            [self.dotnet, str(self.host_dll), str(self.script_dll)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
            text=True, encoding="utf-8", bufsize=1, cwd=str(self.cwd) if self.cwd else None,
        )
        try:
            return self._request("start", 0.0, objects or [])
        except Exception:
            self._close()
            raise

    def update(self, delta_time: float, *,
               objects: list[dict[str, Any]] | None = None) -> list[dict[str, Any]]:
        if delta_time < 0:
            raise ValueError("delta_time doit être positif ou nul.")
        return self._request("update", float(delta_time), objects or [])

    def stop(self, *, objects: list[dict[str, Any]] | None = None) -> list[dict[str, Any]]:
        if not self.running:
            self._close()
            return []
        try:
            commands = self._request("stop", 0.0, objects or [])
        finally:
            self._close()
        return commands

    def _request(self, event: str, delta_time: float,
                 objects: list[dict[str, Any]]) -> list[dict[str, Any]]:
        process = self._process
        if process is None or process.poll() is not None or process.stdin is None or process.stdout is None:
            raise CSharpRuntimeError("Le processus C# n'est pas actif.")
        request = {"event": event, "delta_time": delta_time, "objects": objects}
        try:
            process.stdin.write(json.dumps(request, ensure_ascii=False) + "\n")
            process.stdin.flush()
            line = process.stdout.readline()
        except (BrokenPipeError, OSError) as exc:
            raise CSharpRuntimeError("Communication interrompue avec le host C#.") from exc
        if not line:
            raise CSharpRuntimeError("Le host C# s'est arrêté sans réponse.")
        try:
            response = json.loads(line)
        except json.JSONDecodeError as exc:
            raise CSharpRuntimeError("Réponse JSON invalide du host C#.") from exc
        if not isinstance(response, dict) or not response.get("ok"):
            message = response.get("error", "Erreur inconnue du script C#") if isinstance(response, dict) else "Réponse invalide"
            raise CSharpRuntimeError(str(message))
        commands = response.get("commands", [])
        if not isinstance(commands, list) or not all(isinstance(item, dict) for item in commands):
            raise CSharpRuntimeError("La liste des commandes C# est invalide.")
        return commands

    def _close(self) -> None:
        process, self._process = self._process, None
        if process is None:
            return
        if process.stdin:
            process.stdin.close()
        try:
            process.wait(timeout=3)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=3)

    def __enter__(self) -> "CSharpRuntime":
        return self

    def __exit__(self, exc_type, exc, traceback) -> None:
        self.stop()
