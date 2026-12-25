#!/usr/bin/env python3
"""Build timed N47 renderer for QNX SH4. Never deploy or install."""
from build import ROOT, Tool
from check_n47_qnx import verify
from build_ui import build
from check_elf import Elf, EM_SH
import struct
import hashlib

def main():
    tool = Tool()
    verify(tool)
    ui, sdk = build(False)
    lvgl = sdk / 'lib/sh4/libcicfw-lvgl8.so.1'
    out = ROOT / 'out/n47-sport-sh4'
    out.mkdir(parents=True, exist_ok=True)
    binary = out / 'n47-sport-smoke'
    tool.run('ntosh-gcc-3.3.5', [
        '-std=gnu99', '-Os', '-Wall', '-m4', '-ml', '-D_QNX_SOURCE',
        '-I' + str(sdk / 'include'), '-I' + str(ROOT / 'include'),
        str(ROOT / 'examples/n47-sport/main.c'), str(ui), str(lvgl),
        '-Wl,-rpath,/mnt/hbdebug/cicfw', '-lm', '-o', str(binary)])
    tool.run('ntosh-strip', [binary])
    elf = Elf(binary)
    if (elf.cls, elf.endian, elf.machine, elf.type) != (1, 1, EM_SH, 2):
        raise ValueError('Expected ELF32 little-endian SH executable')
    if not struct.unpack_from('<I', elf.d, 24)[0]:
        raise ValueError('Zero entrypoint')
    needed = set(elf.needed())
    allowed = {'libc.so.2', 'libm.so.2', 'libcicfw-ui.so.1', 'libcicfw-lvgl8.so.1'}
    if not needed <= allowed or 'libcicfw-lvgl8.so.1' not in needed:
        raise ValueError('Unexpected dependencies: ' + repr(sorted(needed)))
    recovery = out / 'n47-sport-recover'
    tool.run('ntosh-gcc-3.3.5', [
        '-std=gnu99', '-Os', '-Wall', '-m4', '-ml', '-D_QNX_SOURCE',
        '-I' + str(ROOT / 'include'),
        str(ROOT / 'examples/n47-sport/recover.c'), '-o', str(recovery)])
    tool.run('ntosh-strip', [recovery])
    re = Elf(recovery)
    if (re.cls, re.endian, re.machine, re.type) != (1, 1, EM_SH, 2):
        raise ValueError('Recovery helper must be ELF32 LE SH executable')
    if not struct.unpack_from('<I', re.d, 24)[0]:
        raise ValueError('Recovery helper has zero entrypoint')
    if not set(re.needed()) <= {'libc.so.2'}:
        raise ValueError('Unexpected recovery dependencies: ' + repr(re.needed()))
    receipt = ('BUILD ONLY; NOT VEHICLE VALIDATED\n'
               + 'ELF32 LE SH ET_EXEC\n'
               + 'Dependencies: ' + ', '.join(sorted(needed)) + '\n'
               + hashlib.sha256(binary.read_bytes()).hexdigest() + '  ' + binary.name + '\n')
    receipt += hashlib.sha256(recovery.read_bytes()).hexdigest() + '  ' + recovery.name + '\n'
    (out / 'receipt.txt').write_text(receipt, encoding='utf-8')
    print(receipt)
if __name__ == '__main__':
    main()
