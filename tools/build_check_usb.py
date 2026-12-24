#!/usr/bin/env python3
"""Build a diagnostic ZIP with no installation or reboot code."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from encdec_sh import transform

ROOT = Path(__file__).resolve().parents[1]

def build(output):
    source = (ROOT / 'packaging/installer/copie_scr.plain.sh').read_text(encoding='utf-8')
    start = source.index('if [ -f "$PAY/check_only" ]; then')
    end = source.index('\nfi', start) + len('\nfi')
    # Only the read-only branch is included; no installer fallback exists.
    script = """#!/bin/ksh
PATH=/bin:/usr/bin:/sbin:/usr/sbin:/opt/bin:/proc/boot
export PATH
USB=/fs/usb0
PAY="$USB/CFW"
DIR=/mnt/hbdebug/cicfw
EFS=/mnt/EFS_RO
PLUG=$EFS/Hmi/data/ro/Plugins
TARGET="$PLUG/CFW"
SLOTS="R00 R01 R02 R03 R04 R05 R06 R07 R08 R09 R10 R11 R12 R13 R14 R15"
[ -f "$PAY/check_only" ] || exit 0
exec > "$USB/CFWINSTALL.TXT" 2>&1
flush() { /bin/sync 2>/dev/null; sync 2>/dev/null; }
""" + source[start:end] + '\nexit 0\n'
    output.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(output, 'w', ZIP_DEFLATED) as z:
        z.writestr('copie_scr.sh', transform(script.encode('utf-8')))
        z.writestr('CFW/check_only', b'')
        z.writestr('README.txt', 'Diagnostic only. Extract to FAT32 USB root. '
                   'No CFW installation. Report: CFWINSTALL.TXT. '
                   'Hardware compatibility not yet certified.\n')
    return output

if __name__ == '__main__':
    print(build(ROOT / 'out/CFW-check-only-usb.zip'))
