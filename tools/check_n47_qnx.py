"""Validate the N47 cross compiler and link a disposable probe. Never run it."""
from pathlib import Path
from tempfile import TemporaryDirectory
from build import Tool, exe
from check_elf import Elf, EM_SH


def verify(tool):
    paths = [tool.bin / exe(name) for name in
             ('ntosh-gcc-3.3.5', 'ntosh-as', 'ntosh-ld', 'ntosh-strip')]
    paths += [tool.libgcc, tool.libc, tool.target / 'shle/lib/libm.so.2']
    missing = [str(p) for p in paths if not p.is_file()]
    if missing:
        raise SystemExit('Missing QNX SDK files:\n' + '\n'.join(missing))
    with TemporaryDirectory() as tmp:
        src = Path(tmp) / 'probe.c'
        binary = Path(tmp) / 'probe'
        src.write_text(
            '#ifndef __QNXNTO__\n#error Expected QNX Neutrino\n#endif\n'
            '#include <math.h>\n#include <stdio.h>\n'
            'int main(int argc, char **argv) { printf("%f", sin((double)argc)); return 0; }\n',
            encoding='ascii')
        tool.run('ntosh-gcc-3.3.5', ['-std=gnu99', '-m4', '-ml', '-D_QNX_SOURCE',
                                     '-fno-builtin', src, '-lm', '-o', binary])
        tool.run('ntosh-strip', [binary])
        elf = Elf(binary)
        if (elf.cls, elf.endian, elf.machine, elf.type) != (1, 1, EM_SH, 2):
            raise SystemExit('Probe is not an ELF32 little-endian SH executable')
        deps = set(elf.needed())
        if deps != {'libc.so.2', 'libm.so.2'}:
            raise SystemExit('Unexpected probe dependencies: ' + repr(sorted(deps)))
    print('QNX SH4 compiler and link probe passed')


if __name__ == '__main__':
    verify(Tool())
