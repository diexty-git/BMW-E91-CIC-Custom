#!/usr/bin/env python3
"""Verify an experimental clean-room toolchain output; do not execute it."""
import argparse
import hashlib
import json
from pathlib import Path
import re

from build_n47_bench_bundle import read_elf
from check_elf import Elf, EM_SH

IMAGE_REF = re.compile(r'ghcr\.io/ubis/qnx6-sh4-toolchain@sha256:[0-9a-f]{64}')
ALLOWED = {'libc.so.2', 'libm.so.2'}


def inspect(binary, image):
    if not IMAGE_REF.fullmatch(image):
        raise ValueError('Expected immutable reference to the experimental compiler image')
    data, needed = read_elf(Path(binary), 2)
    if 'libc.so.2' not in needed or not set(needed) <= ALLOWED:
        raise ValueError('Unexpected dependencies in compiler probe')
    return {
        'format': 1,
        'toolchain': 'experimental-clean-room-gcc',
        'image': image,
        'probe': 'N47 math compile/link only',
        'elf': 'ELF32 little-endian SH ET_EXEC',
        'sha256': hashlib.sha256(data).hexdigest(),
        'needed': needed,
        'probe_executed': False,
        'installable': False,
        'vehicle_validated': False,
    }


def inspect_object(binary):
    path = Path(binary)
    if path.is_symlink() or not path.is_file():
        raise ValueError('Expected regular compiler object')
    e = Elf(path)
    if (e.cls, e.endian, e.machine, e.type) != (1, 1, EM_SH, 1):
        raise ValueError('Expected ELF32 LE SH relocatable object')
    # GCC may emit .text.startup, .text.unlikely, or per-function text
    # rather than a nonempty .text. Require real file-backed executable code.
    code = [s for s in e.sh if s[1] == 1 and s[2] & 4 and s[5]]
    if not code or any(s[4] + s[5] > len(e.d) for s in code):
        raise ValueError('Missing or invalid object code section')
    return {'name': path.name, 'elf': 'ELF32 little-endian SH ET_REL',
            'sha256': hashlib.sha256(e.d).hexdigest(),
            'text_bytes': sum(s[5] for s in code)}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('image')
    parser.add_argument('--object', type=Path, action='append', default=[])
    args = parser.parse_args()
    report = inspect(args.binary, args.image)
    if args.object:
        report['compile_only_objects'] = [inspect_object(path) for path in args.object]
        report['renderer_linked'] = False
    print(json.dumps(report, sort_keys=True, indent=2))
