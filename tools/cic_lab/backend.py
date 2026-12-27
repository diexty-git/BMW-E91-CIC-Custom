"""Pinned IDEmu engine adapter; no APIs for physical hardware or guest plugin execution."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile
import time

from . import ENGINE_REVISION
from .headless import HeadlessGuest
from check_idemu_inputs import inspect, NAMES

class IDEmuBackend:
    def __init__(self, engine, work, headless=False):
        self.engine = Path(engine).resolve()
        self.work = Path(work).resolve()
        self.work.mkdir(parents=True, exist_ok=True)
        self.app = None
        self.eid = "cic-lab"
        self.receipt = None
        self.headless = headless
        self.guest = None
        self.qemu_sha256 = None

    def _modules(self):
        if self.app is None:
            if not (self.engine / "idemu/cic.py").is_file():
                raise RuntimeError("Pinned IDEmu engine sources are missing")
            sys.path.insert(0, str(self.engine))
            from idemu import cic, catalog, server
            if Path(cic.ROOT).resolve() != self.engine:
                raise RuntimeError("Unexpected IDEmu engine import")
            if not Path(cic.QEMU).is_file():
                raise RuntimeError("Native CIC QEMU executable is missing")
            self.qemu_sha256 = hashlib.sha256(Path(cic.QEMU).read_bytes()).hexdigest()
            cic.OUT = str(self.work / "cic")
            cic.DEV_QEMU = str(self.work / ".no-external-qemu")
            catalog.STAGE = str(self.work / "packages")
            catalog.SETTINGS = str(self.work / "settings.json")
            server.ENVS = str(self.work / "environments")
            self.app = server.App()
            self.cic, self.catalog = cic, catalog
        return self.cic, self.catalog

    def prepare(self, folder, log):
        cic, catalog = self._modules()
        source = Path(folder).resolve(strict=True)
        receipt = inspect(source)
        copies = self.work / "inputs"
        copies.mkdir(exist_ok=True)
        for name in NAMES:
            dest = copies / name
            if not dest.exists():
                fd, temp = tempfile.mkstemp(dir=copies)
                os.close(fd)
                try:
                    shutil.copyfile(source / name, temp)
                    os.replace(temp, dest)
                finally:
                    Path(temp).unlink(missing_ok=True)
        if inspect(copies)["files"] != receipt["files"]:
            raise ValueError("Private input copies differ. Use a fresh lab work directory.")
        output = Path(cic.OUT)
        stamp = output / "lab-input.json"
        if output.exists():
            if not cic.image_ready() or not stamp.is_file():
                raise ValueError("Incomplete existing virtual image. Move the lab work folder aside.")
            if json.loads(stamp.read_text())["files"] != receipt["files"]:
                raise ValueError("A different SWFL pair needs a separate work directory")
        else:
            for key in list(os.environ):
                if key.startswith("CIC_"):
                    os.environ.pop(key)
            os.environ["CIC_IONET"] = "1"  # guest-internal loopback only
            cic.build(str(copies), log=log)
            stamp.write_text(json.dumps(receipt, indent=2))
        for name in NAMES:
            ok, msg = catalog.stage_file(str(copies / name), "cic")
            if not ok:
                raise ValueError("Package staging failed: " + msg)
        if not self.app.env_kind(self.eid):
            result = self.app.create({"name": "CIC Lab", "kind": "cic",
                                      "coding": {"language": "ru_RU"}})
            if result["id"] != self.eid:
                raise RuntimeError("Unexpected CIC environment identity")
        if self.app.build_info(self.eid)["state"] != "ready":
            raise RuntimeError("Virtual image is not ready")
        self.receipt = receipt
        log("Virtual image prepared; original firmware unchanged")

    def start(self):
        self._modules()
        if self.receipt is None:
            raise ValueError("Prepare firmware first")
        for key in list(os.environ):
            if key.startswith("CIC_"):
                os.environ.pop(key)
        os.environ["CIC_XARGS"] = "-nic none"
        os.environ["IDEMU_CIC_NOGPS"] = "1"
        if self.headless:
            self.guest = HeadlessGuest(self.cic.QEMU, self.cic.OUT, self.work)
            self.guest.start()
        else:
            self.app.start(self.eid)

    def stop(self):
        if self.guest:
            self.guest.stop()
        elif self.app:
            self.app.stop()

    def status(self):
        if self.guest:
            return self.guest.status()
        if not self.app or not self.app.rt:
            return {"state": "ready", "boot_pct": 0, "frame_seq": 0}
        s = self.app.rt.status()
        return {key: s.get(key) for key in
                ("state", "boot_pct", "boot_step", "frame_seq", "fps", "uptime_s", "error", "marks")}

    def screen(self):
        if self.guest:
            return self.guest.screen()
        if self.app and self.app.rt:
            return self.app.rt.screen_png()[0]
        return None

    def control(self, action, value):
        if self.headless:
            raise ValueError("Controller is unavailable in file-only headless mode")
        rt = self.app.rt if self.app else None
        if not rt or rt.state != "running":
            raise ValueError("CIC is not running")
        if action == "rotor":
            rt.rotor(value)
        else:
            rt.key(value, 1)
            try:
                time.sleep(0.06)
            finally:
                rt.key(value, 0)

    def logs(self):
        if self.guest:
            return self.guest.logs()
        if not self.app or not self.app.rt:
            return {}
        root = Path(self.app.rt.logd)
        result = {}
        for name in ("console.log", "renderer.log", "qemu.log", "most.log"):
            path = root / name
            try:
                with path.open("rb") as f:
                    f.seek(max(0, path.stat().st_size - 32768))
                    result[name] = f.read(32768).decode("utf-8", "replace")
            except OSError:
                continue
        return result

    def info(self):
        return {"engine": "IDEmu", "revision": ENGINE_REVISION,
                "interactive": not self.headless, "mode": "headless" if self.headless else "interactive",
                "qemu_sha256": self.qemu_sha256,
                "firmware": {"version": "008_090_002",
                             "validated": self.receipt is not None,
                             "files": self.receipt["files"] if self.receipt else {}},
                "vehicle_validated": False}
