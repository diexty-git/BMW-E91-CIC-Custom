#!/usr/bin/env python3
"""Build timed N47 renderer for QNX SH4. Never deploy or install."""
from build import ROOT, Tool
from check_n47_qnx import verify
from build_ui import build
from build_n47_bench_bundle import collect, receipt_text

def main():
    out = ROOT / 'out/n47-sport-sh4'
    out.mkdir(parents=True, exist_ok=True)
    (out / 'receipt.txt').unlink(missing_ok=True)
    tool = Tool()
    verify(tool)
    ui, sdk = build(False)
    lvgl = sdk / 'lib/sh4/libcicfw-lvgl8.so.1'
    binary = out / 'n47-sport-smoke'
    tool.run('ntosh-gcc-3.3.5', [
        '-std=gnu99', '-Os', '-Wall', '-m4', '-ml', '-D_QNX_SOURCE',
        '-I' + str(sdk / 'include'), '-I' + str(ROOT / 'include'),
        str(ROOT / 'examples/n47-sport/main.c'), str(ui), str(lvgl),
        '-Wl,-rpath,/mnt/hbdebug/cicfw', '-lm', '-o', str(binary)])
    tool.run('ntosh-strip', [binary])
    recovery = out / 'n47-sport-recover'
    tool.run('ntosh-gcc-3.3.5', [
        '-std=gnu99', '-Os', '-Wall', '-m4', '-ml', '-D_QNX_SOURCE',
        '-I' + str(ROOT / 'include'),
        str(ROOT / 'examples/n47-sport/recover.c'), '-o', str(recovery)])
    tool.run('ntosh-strip', [recovery])
    _, manifest = collect(out, sdk / 'lib/sh4')
    receipt = receipt_text(manifest)
    (out / 'receipt.txt').write_bytes(receipt.encode('utf-8'))
    print(receipt)
if __name__ == '__main__':
    main()
