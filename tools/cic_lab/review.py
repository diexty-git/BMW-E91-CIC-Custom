"""Review-only intake of a CIC framework build archive; never executes it."""
import hashlib
import io
import json
from pathlib import PurePosixPath
import re
import stat
import zipfile

MAX_ARCHIVE = 16 * 1024 * 1024
MAX_EXPANDED = 32 * 1024 * 1024
SHA = re.compile(r"[a-f0-9]{64}\Z")
EXPECTED = {"n47-sport-smoke", "n47-sport-recover"}
SDK = {"libcicfw-ui.so.1", "libcicfw-lvgl8.so.1"}

def review_archive(data):
    if not 0 < len(data) <= MAX_ARCHIVE:
        raise ValueError("Review archive exceeds 16 MiB or is empty")
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        entries = archive.infolist()
        names = {e.filename for e in entries}
        if len(entries) != len(names) or len(entries) > 8:
            raise ValueError("Unexpected or duplicate archive entries")
        for entry in entries:
            p = PurePosixPath(entry.filename)
            if (p.is_absolute() or ".." in p.parts or "\\" in entry.filename
                    or ":" in entry.filename or entry.is_dir() or entry.flag_bits & 1
                    or stat.S_ISLNK(entry.external_attr >> 16)):
                raise ValueError("Unsafe archive entry")
        if sum(e.file_size for e in entries) > MAX_EXPANDED:
            raise ValueError("Expanded review archive exceeds 32 MiB")
        if "review/manifest.json" not in names:
            raise ValueError("Missing review manifest")
        if archive.getinfo("review/manifest.json").file_size > 65536:
            raise ValueError("Oversized review manifest")
        manifest = json.loads(archive.read("review/manifest.json"))
        if (not isinstance(manifest, dict) or manifest.get("format") != 1
                or manifest.get("installable") is not False
                or manifest.get("vehicle_validated") is not False):
            raise ValueError("Only non-installable, unvalidated review archives are accepted")
        executables, sdk = manifest.get("executables"), manifest.get("required_sdk")
        if not isinstance(executables, dict) or set(executables) != EXPECTED:
            raise ValueError("Unexpected review executable set")
        if not isinstance(sdk, dict) or set(sdk) != SDK or any(
                not isinstance(v, str) or not SHA.fullmatch(v) for v in sdk.values()):
            raise ValueError("Invalid SDK fingerprint map")
        allowed = {"README.txt", "review/manifest.json", "review/receipt.txt"}
        components = []
        for label, item in sorted(executables.items()):
            if not isinstance(item, dict):
                raise ValueError("Invalid executable metadata")
            name = "review/" + label + ".elf"
            allowed.add(name)
            if item.get("path") != name or name not in names:
                raise ValueError("Unexpected executable path")
            binary = archive.read(name)
            digest = hashlib.sha256(binary).hexdigest()
            if digest != item.get("sha256"):
                raise ValueError("Executable fingerprint mismatch")
            if (len(binary) < 52 or binary[:7] != b"\x7fELF\x01\x01\x01"
                    or int.from_bytes(binary[16:18], "little") != 2
                    or int.from_bytes(binary[18:20], "little") != 42):
                raise ValueError("Expected ELF32 LE SH executable")
            components.append({"name": label, "sha256": digest, "bytes": len(binary)})
        if names != allowed or archive.testzip() is not None:
            raise ValueError("Archive content check failed")
    return {"sha256": hashlib.sha256(data).hexdigest(), "components": components,
            "required_sdk": sdk, "execution_allowed": False, "state": "review-only"}
