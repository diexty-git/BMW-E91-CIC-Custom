#!/usr/bin/env python3
"""Experimental container-only link check; never build an installer or run binaries."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess

CC = 'qnx6-sh4-gcc'
SRC = Path('/src')
OUT = Path('/out')
FLAGS = ['-std=gnu99', '-Os', '-m4', '-ml', '-D_QNX_SOURCE',
         '-DLV_CONF_INCLUDE_SIMPLE', '-I/src/include', '-I/src/include/lvgl']
LINK = ['-m4', '-ml', '-Wl,--hash-style=sysv']


def run(args):
    subprocess.run([CC, *map(str, args)], check=True)


def objects(sources, group):
    sources = list(sources)
    if not sources:
        raise ValueError(f'No {group} sources')
    directory = OUT / group
    directory.mkdir()
    def compile_one(item):
        i, src = item
        dst = directory / f'{i:03d}.o'
        run([*FLAGS, '-fPIC', '-c', src, '-o', dst])
        return dst
    with ThreadPoolExecutor(max_workers=4) as pool:
        return list(pool.map(compile_one, enumerate(sources)))


def shared(name, sources, group, libraries):
    output = OUT / name
    run([*LINK, '-shared', '-Wl,-z,defs', '-Wl,-soname,'+name,
         *objects(sources, group), *libraries, '-lm', '-o', output])
    return output


def main():
    if not SRC.is_dir() or not OUT.is_dir():
        raise ValueError('Run only in the experimental compiler container')
    lvgl = shared('libcicfw-lvgl8.so.1',
                  [*sorted((SRC/'lvgl/src').rglob('*.c')), SRC/'contract.c'],
                  'lvgl-objects', [])
    ui = shared('libcicfw-ui.so.1', sorted((SRC/'ui').glob('*.c')), 'ui-objects', [lvgl])
    run([*FLAGS, '-Wno-unused-function', '-c', SRC/'n47-sport/main.c', '-o', OUT/'renderer.o'])
    run([*FLAGS, '-Wno-unused-function', '-c', SRC/'n47-sport/recover.c', '-o', OUT/'recovery.o'])
    run([*LINK, '-Wl,-rpath,/mnt/hbdebug/cicfw', OUT/'renderer.o', ui, lvgl,
         '-lsocket', '-lm', '-o', OUT/'n47-renderer.elf'])
    run([*LINK, OUT/'recovery.o', '-o', OUT/'n47-recovery.elf'])


if __name__ == '__main__':
    main()
