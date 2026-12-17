"""Outils de diagnostic : débogage de session et profilage temporel."""
from __future__ import annotations
from collections import deque
from contextlib import contextmanager
from dataclasses import dataclass
from pathlib import Path
import threading
import time
import tracemalloc
from typing import Any, Iterator

@dataclass(frozen=True)
class Breakpoint:
    source: str
    line: int

class Debugger:
    """Contrôle le déroulement des frames et conserve les points d'arrêt source."""
    def __init__(self) -> None:
        self._lock = threading.RLock()
        self.breakpoints: set[Breakpoint] = set()
        self.paused = False
        self.pause_reason = ""
        self.frame_count = 0
        self._step_budget = 0
        self.last_source: str | None = None
        self.last_line: int | None = None
        self.last_variables: dict[str, Any] = {}

    @staticmethod
    def _source(source: str | Path) -> str:
        return str(Path(source).expanduser().resolve())

    def add_breakpoint(self, source: str | Path, line: int) -> Breakpoint:
        if not isinstance(line, int) or isinstance(line, bool) or line < 1:
            raise ValueError("La ligne du point d'arrêt doit être un entier positif.")
        item = Breakpoint(self._source(source), line)
        with self._lock:
            self.breakpoints.add(item)
        return item

    def remove_breakpoint(self, source: str | Path, line: int) -> bool:
        item = Breakpoint(self._source(source), line)
        with self._lock:
            if item not in self.breakpoints:
                return False
            self.breakpoints.remove(item)
            return True

    def clear_breakpoints(self) -> None:
        with self._lock:
            self.breakpoints.clear()

    def hit_breakpoint(self, source: str | Path, line: int,
                       variables: dict[str, Any] | None = None) -> bool:
        item = Breakpoint(self._source(source), int(line))
        with self._lock:
            if item not in self.breakpoints:
                return False
            self.last_source, self.last_line = item.source, item.line
            self.last_variables = dict(variables or {})
            self.paused = True
            self.pause_reason = f"Point d'arrêt : {item.source}:{item.line}"
            self._step_budget = 0
            return True

    def request_pause(self, reason: str = "Pause demandée") -> None:
        with self._lock:
            self.paused = True
            self.pause_reason = reason
            self._step_budget = 0

    def resume(self) -> None:
        with self._lock:
            self.paused = False
            self.pause_reason = ""
            self._step_budget = 0

    def step_frame(self) -> None:
        with self._lock:
            self.paused = False
            self.pause_reason = ""
            self._step_budget = 1

    def before_frame(self) -> bool:
        with self._lock:
            return not self.paused

    def after_frame(self) -> None:
        with self._lock:
            self.frame_count += 1
            if self._step_budget:
                self._step_budget -= 1
                self.paused = True
                self.pause_reason = "Pas-à-pas : frame terminée"

    def inspect_variables(self) -> dict[str, Any]:
        with self._lock:
            return dict(self.last_variables)

class Profiler:
    """Profiler léger des frames et des systèmes, sans dépendance externe."""
    def __init__(self, history_size: int = 240) -> None:
        if history_size < 1:
            raise ValueError("history_size doit être positif.")
        self._frames: deque[float] = deque(maxlen=history_size)
        self._systems: dict[str, deque[float]] = {}
        self._active: dict[str, int] = {}
        self._lock = threading.RLock()
        self._frame_started: int | None = None
        self._frame_count = 0
        self._memory_enabled = False

    def begin_frame(self) -> None:
        with self._lock:
            self._frame_started = time.perf_counter_ns()

    def end_frame(self) -> None:
        now = time.perf_counter_ns()
        with self._lock:
            if self._frame_started is not None:
                self._frames.append((now - self._frame_started) / 1_000_000.0)
                self._frame_started = None
                self._frame_count += 1

    @contextmanager
    def measure(self, name: str) -> Iterator[None]:
        started = time.perf_counter_ns()
        try:
            yield
        finally:
            elapsed = (time.perf_counter_ns() - started) / 1_000_000.0
            with self._lock:
                self._systems.setdefault(name, deque(maxlen=240)).append(elapsed)
                self._active[name] = self._active.get(name, 0) + 1

    def enable_memory_tracking(self, enabled: bool = True) -> None:
        self._memory_enabled = bool(enabled)
        if enabled and not tracemalloc.is_tracing():
            tracemalloc.start()
        elif not enabled and tracemalloc.is_tracing():
            tracemalloc.stop()

    def snapshot(self) -> dict[str, Any]:
        with self._lock:
            frames = list(self._frames)
            systems = {
                name: {"last_ms": values[-1],
                       "average_ms": sum(values) / len(values),
                       "max_ms": max(values),
                       "calls": self._active.get(name, 0)}
                for name, values in sorted(self._systems.items()) if values
            }
            result: dict[str, Any] = {
                "frames": self._frame_count,
                "frame_ms": frames[-1] if frames else 0.0,
                "average_frame_ms": sum(frames) / len(frames) if frames else 0.0,
                "max_frame_ms": max(frames) if frames else 0.0,
                "fps": 1000.0 / (sum(frames) / len(frames)) if frames and sum(frames) > 0 else 0.0,
                "systems": systems,
            }
        if self._memory_enabled and tracemalloc.is_tracing():
            current, peak = tracemalloc.get_traced_memory()
            result["memory_current_mb"] = current / (1024 * 1024)
            result["memory_peak_mb"] = peak / (1024 * 1024)
        return result

    def reset(self) -> None:
        with self._lock:
            self._frames.clear()
            self._systems.clear()
            self._active.clear()
            self._frame_count = 0
            self._frame_started = None
