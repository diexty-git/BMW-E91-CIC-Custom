#!/usr/bin/env python3
"""Create a review-only archive after a real SH4 build. Not an installer."""
import hashlib
import json
import os
from pathlib import Path
import struct
import tempfile
import zipfile

from check_elf import Elf, EM_SH

BINARIES = {
    'n47-sport-smoke': ({'libc.so.2', 'libcicfw-lvgl8.so.1'},
                        {'libc.so.2', 'libm.so.2', 'libcicfw-ui.so.1', 'libcicfw-lvgl8.so.1'}),
    'n47-sport-recover': ({'libc.so.2'}, {'libc.so.2'}),
}
LIBRARIES = ('libcicfw-ui.so.1', 'libcicfw-lvgl8.so.1')
WARNING = 'BUILD ONLY; NOT VEHICLE VALIDATED'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def read_elf(path, kind):
    if path.is_symlink() or not path.is_file():
        raise ValueError(f'Expected regular ELF file: {path}')
    e = Elf(path)
    if (e.cls, e.endian, e.machine, e.type) != (1, 1, EM_SH, kind):
        raise ValueError(f'Unexpected ELF ABI: {path}')
    entry, phoff = struct.unpack_from('<II', e.d, 24)
    phentsize, phnum = struct.unpack_from('<HH', e.d, 42)
    if phentsize != 32 or not phnum or phoff < 52 or phoff + phnum * phentsize > len(e.d):
        raise ValueError(f'Invalid program table: {path}')
    loads, dynamic = [], []
    for i in range(phnum):
        typ, off, addr, _, filesz, memsz, flags, _ = struct.unpack_from(
            '<8I', e.d, phoff + i * phentsize)
        if typ in (1, 2):
            if filesz > memsz or off + filesz > len(e.d) or addr + memsz > 0x100000000:
                raise ValueError(f'Invalid segment: {path}')
            (loads if typ == 1 else dynamic).append((off, addr, filesz, flags))
    if not loads or not dynamic or not any(l[2] for l in loads):
        raise ValueError(f'Missing load/dynamic segments: {path}')
    if kind == 2 and (not entry or not any(flags & 1 and addr <= entry < addr + size
                                            for _, addr, size, flags in loads)):
        raise ValueError(f'Entrypoint not in file-backed executable segment: {path}')
    section = e.section('.dynamic')
    if not section or not any(off <= section[4] and section[4] + section[5] <= off + size
                              for off, _, size, _ in dynamic):
        raise ValueError(f'Dynamic section not covered by segment: {path}')
    needed = sorted(set(e.needed()))
    return e.d, needed


def collect(out, libs):
    payload = {}
    manifest = {'format': 1, 'installable': False, 'vehicle_validated': False,
                'target': 'QNX 6.3 SH4 ELF32 LE', 'executables': {}, 'required_sdk': {}}
    for name, (required, allowed) in BINARIES.items():
        data, needed = read_elf(out / name, 2)
        if not required <= set(needed) <= allowed:
            raise ValueError(f'Unexpected dependencies in {name}: {needed}')
        path = 'review/' + name + '.elf'
        payload[path] = data
        manifest['executables'][name] = {'path': path, 'sha256': digest(data), 'needed': needed}
    for name in LIBRARIES:
        data, _ = read_elf(libs / name, 3)
        manifest['required_sdk'][name] = digest(data)
    return payload, manifest


def receipt_text(manifest):
    lines = [WARNING, 'ELF32 LE SH ET_EXEC']
    for name, info in manifest['executables'].items():
        lines.append('Dependencies ' + name + ': ' + ', '.join(info['needed']))
        lines.append(info['sha256'] + '  ' + name)
    for name, sha in manifest['required_sdk'].items():
        lines.append(sha + '  sdk/lib/sh4/' + name)
    return '\n'.join(lines) + '\n'


def bundle(out, libs, destination):
    # No arbitrary file inclusion, no install script, no SDK library copies.
    out, libs, destination = map(Path, (out, libs, destination))
    if destination.exists() or destination.is_symlink():
        raise ValueError('Refusing to overwrite an existing review archive')
    payload, manifest = collect(out, libs)
    receipt = out / 'receipt.txt'
    if receipt.is_symlink() or not receipt.is_file():
        raise ValueError('Missing regular build receipt')
    recorded = receipt.read_bytes()
    if recorded != receipt_text(manifest).encode('utf-8'):
        raise ValueError('Build receipt does not match binaries and SDK libraries')
    payload['review/receipt.txt'] = recorded
    payload['review/manifest.json'] = (json.dumps(manifest, indent=2, sort_keys=True) + '\n').encode()
    payload['README.txt'] = (
        'REVIEW ONLY - NOT A USB OR CIC INSTALLER.\n'
        'Do not copy to a vehicle or execute on hardware.\n'
        'No SDK libraries, firmware, installation scripts or target activation included.\n'
        'A licensed target build and separate bench recovery validation are required.\n'
    ).encode()
    destination.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp = tempfile.mkstemp(prefix='.n47-review-', dir=destination.parent)
    os.close(fd)
    try:
        with zipfile.ZipFile(tmp, 'w', compression=zipfile.ZIP_DEFLATED) as z:
            for name, data in sorted(payload.items()):
                z.writestr(name, data)
        with zipfile.ZipFile(tmp) as z:
            if z.namelist() != sorted(payload) or z.testzip() is not None:
                raise ValueError('Review archive structure failed validation')
            if any(z.read(name) != data for name, data in payload.items()):
                raise ValueError('Review archive content failed validation')
        # Link publishes the complete file without replacing an existing one.
        os.link(tmp, destination)
    finally:
        os.unlink(tmp)
    return destination


if __name__ == '__main__':
    root = Path(__file__).resolve().parents[1]
    out = root / 'out/n47-sport-sh4'
    print(bundle(out, root / 'out/sdk/lib/sh4', out / 'n47-bench-review.zip'))
