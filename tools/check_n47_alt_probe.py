#!/usr/bin/env python3
"""Verify an experimental clean-room toolchain output; do not execute it."""
import argparse
import hashlib
import json
from pathlib import Path
import re

from build_n47_bench_bundle import read_elf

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


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('image')
    args = parser.parse_args()
    print(json.dumps(inspect(args.binary, args.image), sort_keys=True, indent=2))
