#!/usr/bin/env python3
"""Private intake of already-provided CIC SWFL files; no extraction or boot."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import sys

NAMES = ('swfl_000003a6.bin.008_090_002', 'swfl_00000417.bin.008_090_002')
MAX_BYTES = 1024 * 1024 * 1024


def fingerprint(path):
    before = path.lstat()
    if not stat.S_ISREG(before.st_mode) or not 0 < before.st_size <= MAX_BYTES:
        raise ValueError('Expected a bounded, nonempty, regular SWFL file')
    # In the Linux cloud, refuse a link or FIFO substitution even if the
    # pathname changes between lstat and open.
    fd = os.open(path, os.O_RDONLY | getattr(os, 'O_BINARY', 0) |
                 getattr(os, 'O_NOFOLLOW', 0) |
                 getattr(os, 'O_NONBLOCK', 0))
    with os.fdopen(fd, 'rb') as f:
        opened = f.fileno()
        initial = os.fstat(opened)
        if (before.st_dev, before.st_ino) != (initial.st_dev, initial.st_ino):
            raise ValueError('SWFL file changed before opening')
        if not stat.S_ISREG(initial.st_mode) or not 0 < initial.st_size <= MAX_BYTES:
            raise ValueError('Expected a bounded, nonempty, regular SWFL file')
        sha, count = hashlib.sha256(), 0
        for data in iter(lambda: f.read(1024 * 1024), b''):
            count += len(data)
            if count > initial.st_size or count > MAX_BYTES:
                raise ValueError('SWFL file grew while reading')
            sha.update(data)
        final = os.fstat(opened)
        if (count != initial.st_size or initial.st_size != final.st_size
                or initial.st_mtime_ns != final.st_mtime_ns
                or initial.st_ctime_ns != final.st_ctime_ns):
            raise ValueError('SWFL file changed while reading')
    return {'size_bytes': count, 'sha256': sha.hexdigest()}


def inspect(folder):
    folder = Path(folder)
    return {
        'format': 1,
        'expected_package_version': '008_090_002',
        'files': {name: fingerprint(folder/name) for name in NAMES},
        'expected_names_present': True,
        'authenticity_verified': False,
        'firmware_format_verified': False,
        'guest_boot_verified': False,
        'vehicle_validated': False,
    }


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder', type=Path, help='private directory containing the two SWFL files')
    args = p.parse_args()
    try:
        report = inspect(args.folder)
    except (OSError, ValueError):
        print('Missing, invalid or changed SWFL input; no firmware processed', file=sys.stderr)
        sys.exit(2)
    print(json.dumps(report, indent=2, sort_keys=True))
