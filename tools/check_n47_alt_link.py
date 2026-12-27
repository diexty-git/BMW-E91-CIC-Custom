#!/usr/bin/env python3
"""Metadata receipt for alternate compiler link outputs; not runtime validation."""
import argparse
import hashlib
import json
from pathlib import Path

from build_n47_bench_bundle import read_elf
from check_elf import Elf
from check_n47_alt_probe import IMAGE_REF

LVGL = 'libcicfw-lvgl8.so.1'
UI = 'libcicfw-ui.so.1'
SYSTEM = {'libc.so.2', 'libm.so.2'}
EXPECTED = {
    LVGL: (3, {'libc.so.2'}, SYSTEM),
    UI: (3, {LVGL}, SYSTEM | {LVGL}),
    'n47-renderer.elf': (2, {'libc.so.2', LVGL}, SYSTEM | {LVGL, UI, 'libsocket.so.2'}),
    'n47-recovery.elf': (2, {'libc.so.2'}, {'libc.so.2'}),
}


def collect(directory, image):
    if not IMAGE_REF.fullmatch(image):
        raise ValueError('Expected immutable reference to experimental compiler image')
    result = {}
    for name, (kind, required, allowed) in EXPECTED.items():
        path = Path(directory) / name
        data, needed = read_elf(path, kind)
        if not required <= set(needed) <= allowed:
            raise ValueError(f'Unexpected dependencies in {name}: {needed}')
        elf = Elf(path)
        sysv = elf.section('.hash')
        if not sysv or not sysv[5]:
            raise ValueError(f'Missing SysV dynamic symbol hash: {name}')
        result[name] = {'sha256': hashlib.sha256(data).hexdigest(),
                        'needed': needed, 'bytes': len(data),
                        'elf': 'ELF32 little-endian SH ' + ('ET_EXEC' if kind == 2 else 'ET_DYN')}
    return {'format': 1, 'image': image, 'toolchain': 'experimental-clean-room-gcc',
            'installable': False, 'vehicle_validated': False, 'executed': False,
            'renderer_linked': True, 'binaries': result}


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('directory', type=Path)
    p.add_argument('image')
    args = p.parse_args()
    print(json.dumps(collect(args.directory, args.image), sort_keys=True, indent=2))
