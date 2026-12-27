"""Thread-safe lab lifecycle, review inventory and local diagnostic reports."""
from collections import deque
from datetime import datetime, timezone
import io
import json
from pathlib import Path
import re
import threading
import time
import zipfile

from . import __version__
from .review import review_archive

VIN = re.compile(r"\b[A-HJ-NPR-Z0-9]{17}\b", re.I)
TOKEN = re.compile(r"(?i)(password|token|secret|api[_-]?key)\s*[:=]\s*[^\s,;]+")
ABS_PATH = re.compile(r"(?:[A-Za-z]:[\\/]|/home/|/Users/|/workspace/|/mnt/)[^\s\x00]+")
MAX_TEXT = 32768

def redact(text):
    text = VIN.sub("[redacted-id]", str(text))
    text = TOKEN.sub(r"\1=[redacted]", text)
    return ABS_PATH.sub("[redacted-path]", text)

class Lab:
    def __init__(self, backend, work):
        self.backend = backend
        self.work = Path(work)
        self.work.mkdir(parents=True, exist_ok=True)
        self._lock = threading.RLock()
        self._state = "idle"
        self._error = None
        self._events = deque(maxlen=200)
        self._reviews = {}
        self._worker = None
        directory = self.work / "review"
        if directory.is_dir():
            for path in sorted(directory.glob("*.zip"))[:50]:
                try:
                    if path.is_symlink() or path.stat().st_size > 16 * 1024 * 1024:
                        continue
                    receipt = review_archive(path.read_bytes())
                    if path.stem == receipt["sha256"]:
                        self._reviews[path.stem] = receipt
                except (OSError, ValueError, zipfile.BadZipFile, RuntimeError):
                    continue

    def event(self, message):
        with self._lock:
            self._events.append({"time": datetime.now(timezone.utc).isoformat(),
                                 "message": redact(message)[:1000]})

    def _fail(self, error):
        self._state = "error"
        self._error = redact(error)[:1000]
        self.event(self._error)

    def prepare(self, folder):
        if not isinstance(folder, str) or not folder.strip() or len(folder) > 1024:
            raise ValueError("Enter the directory containing both SWFL packages")
        with self._lock:
            if self._state in ("preparing", "booting", "running", "stopping"):
                raise ValueError("Stop the current operation before preparing")
            self._state, self._error = "preparing", None
            self.event("Preparing private virtual firmware image")
            def worker():
                try:
                    self.backend.prepare(folder, self.event)
                    with self._lock:
                        self._state = "ready"
                        self.event("Virtual image is ready")
                except Exception as exc:
                    with self._lock:
                        self._fail(exc)
            self._worker = threading.Thread(target=worker, daemon=True)
            self._worker.start()

    def start(self):
        with self._lock:
            if self._state not in ("ready", "stopped"):
                raise ValueError("A prepared, stopped virtual image is required")
            self._state = "booting"
            self._error = None
            try:
                self.backend.start()
                self.event("Starting virtual CIC")
            except Exception as exc:
                self._fail(exc)
                try: self.backend.stop()
                except Exception: pass
                raise ValueError(self._error)

    def stop(self):
        with self._lock:
            if self._state == "preparing":
                raise ValueError("Wait for the firmware preparation to finish")
            if self._state in ("idle", "ready", "stopped"):
                return
            self._state = "stopping"
            try:
                self.backend.stop()
                self._state = "stopped"
                self.event("Virtual CIC stopped")
            except Exception as exc:
                self._fail(exc)
                raise ValueError(self._error)

    def status(self):
        with self._lock:
            vm = {}
            if self._state in ("booting", "running"):
                try:
                    vm = self.backend.status()
                    state = vm.get("state")
                    if state in ("running", "stopped", "error") and state != self._state:
                        self._state = state
                        self.event("Virtual CIC: " + state)
                    if state == "error":
                        self._error = redact(vm.get("error") or "Backend error")
                except Exception as exc:
                    self._fail(exc)
            info = self.backend.info()
            return {"version": __version__, "state": self._state, "error": self._error,
                    "boot_pct": vm.get("boot_pct") or 0, "frame_seq": vm.get("frame_seq") or 0,
                    "fps": vm.get("fps") or 0, "uptime": vm.get("uptime_s") or 0,
                    "engine": info, "reviews": list(self._reviews.values()),
                    "events": list(self._events)[-30:]}

    def screen(self):
        with self._lock:
            if self._state in ("booting", "running"):
                return self.backend.screen()
            return None

    def control(self, action, value):
        if type(value) is not int:
            raise ValueError("Invalid controller value")
        if action == "rotor":
            if value not in (-3, -2, -1, 1, 2, 3):
                raise ValueError("Rotor step out of range")
        elif action == "key":
            if not 1 <= value <= 12:
                raise ValueError("Unknown iDrive key")
        else:
            raise ValueError("Unknown control")
        with self._lock:
            if self._state != "running":
                raise ValueError("Virtual CIC is not running")
            self.backend.control(action, value)

    def stage(self, data):
        receipt = review_archive(data)
        with self._lock:
            directory = self.work / "review"
            directory.mkdir(exist_ok=True)
            if len(self._reviews) >= 50 and receipt["sha256"] not in self._reviews:
                raise ValueError("Review inventory is full; move old archives aside")
            dest = directory / (receipt["sha256"] + ".zip")
            if not dest.exists():
                with dest.open("xb") as f:
                    f.write(data)
            self._reviews[receipt["sha256"]] = receipt
            self.event("Review package received; execution is disabled")
        return receipt

    def logs(self):
        with self._lock:
            return {k: redact(v[-MAX_TEXT:]) for k, v in self.backend.logs().items()}

    def report(self, description):
        if not isinstance(description, str) or len(description) > 4000:
            raise ValueError("Bug description must be at most 4000 characters")
        state = self.status()
        logs = self.logs()
        report = {"format": 1, "created_utc": datetime.now(timezone.utc).isoformat(),
                  "description": redact(description), "lab": state,
                  "local_only": True, "firmware_included": False,
                  "plugin_binaries_included": False, "review_before_sharing": True}
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as z:
            z.writestr("report.json", json.dumps(report, indent=2, ensure_ascii=False))
            for name in ("console.log", "renderer.log", "qemu.log", "most.log"):
                if name in logs:
                    z.writestr("logs/" + name, logs[name])
        data = buf.getvalue()
        reports = self.work / "reports"
        reports.mkdir(exist_ok=True)
        name = f"cic-lab-report-{time.time_ns()}.zip"
        (reports / name).write_bytes(data)
        return name, data
