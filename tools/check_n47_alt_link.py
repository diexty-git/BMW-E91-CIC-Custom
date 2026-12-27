#!/usr/bin/env python3
"""Metadata receipt for alternate compiler link outputs; not runtime validation."""
import argparse
import hashlib
import json
import struct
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


def link_abi(elf):
    """Report only symbols and ELF ABI metadata from our own link outputs."""
    section = elf.section('.dynsym')
    if section is None or section[9] != 16 or section[5] % 16:
        raise ValueError('Missing or malformed .dynsym')
    if section[6] >= len(elf.sh):
        raise ValueError('Invalid dynamic string table index')
    strings = elf.sh[section[6]]
    table = elf.d[strings[4]:strings[4] + strings[5]]
    if (section[4] + section[5] > len(elf.d)
            or strings[4] + strings[5] > len(elf.d)):
        raise ValueError('Dynamic symbol table outside ELF')
    required, weak, exports = set(), set(), set()
    for off in range(section[4], section[4] + section[5], 16):
        idx, _, _, info, other, shndx = struct.unpack_from('<IIIBBH', elf.d, off)
        if not idx:
            continue
        if idx >= len(table):
            raise ValueError('Dynamic symbol name outside string table')
        end = table.find(b'\0', idx)
        if end < 0:
            raise ValueError('Unterminated dynamic symbol name')
        name = table[idx:end].decode('ascii')
        binding, visibility = info >> 4, other & 3
        if binding not in (1, 2):
            continue
        if shndx == 0:
            (required if binding == 1 else weak).add(name)
        elif visibility in (0, 3):
            exports.add(name)
    flags, = struct.unpack_from('<I', elf.d, 36)
    phoff, = struct.unpack_from('<I', elf.d, 28)
    phentsize, phnum = struct.unpack_from('<HH', elf.d, 42)
    interpreters = []
    for i in range(phnum):
        typ, off, _, _, filesz, _, _, _ = struct.unpack_from(
            '<8I', elf.d, phoff + i * phentsize)
        if typ == 3:
            raw = elf.d[off:off + filesz]
            if not raw or len(raw) != filesz or raw[-1:] != b'\0' or b'\0' in raw[:-1]:
                raise ValueError('Invalid program interpreter')
            interpreters.append(raw[:-1].decode('ascii'))
    if len(interpreters) > 1:
        raise ValueError('Multiple program interpreters')
    return {'elf_flags': flags, 'interpreter': interpreters[0] if interpreters else None,
            'required_imports': sorted(required), 'weak_imports': sorted(weak),
            'exports': sorted(exports),
            'relocation_types': sorted({typ for typ, _ in elf.relocs().values()})}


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
                        'elf': 'ELF32 little-endian SH ' + ('ET_EXEC' if kind == 2 else 'ET_DYN'),
                        'abi': link_abi(elf)}
    return {'format': 1, 'image': image, 'toolchain': 'experimental-clean-room-gcc',
            'installable': False, 'vehicle_validated': False, 'executed': False,
            'renderer_linked': True, 'binaries': result}


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('directory', type=Path)
    p.add_argument('image')
    args = p.parse_args()
    print(json.dumps(collect(args.directory, args.image), sort_keys=True, indent=2))
