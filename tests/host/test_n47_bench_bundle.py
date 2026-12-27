"""Synthetic ELF metadata tests; never produce usable target code."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from build_n47_bench_bundle import bundle, collect, receipt_text


def synthetic_elf(kind, needed, machine=42, entry=0x1000):
    # Synthetic metadata and inert bytes only: no real instructions.
    names = b'\0.shstrtab\0.dynstr\0.dynamic\0'
    strings = b'\0'
    dynamic = b''
    for name in needed:
        dynamic += struct.pack('<II', 1, len(strings))
        strings += name.encode() + b'\0'
    dynamic += bytes(8)
    start = 52 + 2 * 32
    dynoff = start + len(names) + len(strings)
    shoff = dynoff + len(dynamic)
    ident = b'\x7fELF\x01\x01\x01' + bytes(9)
    header = ident + struct.pack('<HHIIIIIHHHHHH', kind, machine, 1, entry, 52,
                                  shoff, 0, 52, 32, 2, 40, 4, 1)
    # Metadata describes a synthetic file-backed load and dynamic segment.
    base = entry if entry else 0x1000
    ph = (struct.pack('<8I', 1, start, base, base, shoff-start, shoff-start, 5, 1)
          + struct.pack('<8I', 2, dynoff, base+dynoff-start, base+dynoff-start,
                        len(dynamic), len(dynamic), 4, 1))
    def section(name, typ, off, size, link=0, entsize=0):
        return struct.pack('<10I', names.index(name), typ, 0, 0, off, size,
                           link, 0, 1, entsize)
    return (header + ph + names + strings + dynamic + bytes(40)
            + section(b'.shstrtab', 3, start, len(names))
            + section(b'.dynstr', 3, start + len(names), len(strings))
            + section(b'.dynamic', 6, dynoff, len(dynamic), 2, 8))


class BenchBundleTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.out, self.libs = self.root / 'out', self.root / 'libs'
        self.out.mkdir()
        self.libs.mkdir()
        self.dest = self.root / 'review.zip'
        self.smoke = self.out / 'n47-sport-smoke'
        self.recover = self.out / 'n47-sport-recover'
        self.smoke.write_bytes(synthetic_elf(2, ['libc.so.2', 'libcicfw-lvgl8.so.1']))
        self.recover.write_bytes(synthetic_elf(2, ['libc.so.2']))
        for name in ['libcicfw-lvgl8.so.1', 'libcicfw-ui.so.1']:
            (self.libs / name).write_bytes(synthetic_elf(3, ['libc.so.2']))
        _, manifest = collect(self.out, self.libs)
        (self.out / 'receipt.txt').write_bytes(receipt_text(manifest).encode())

    def test_exact_review_contents(self):
        (self.out / 'copie_scr.sh').write_text('not included')
        bundle(self.out, self.libs, self.dest)
        with zipfile.ZipFile(self.dest) as z:
            self.assertEqual(set(z.namelist()), {'README.txt', 'review/manifest.json',
                'review/receipt.txt', 'review/n47-sport-smoke.elf', 'review/n47-sport-recover.elf'})
            self.assertFalse(json.loads(z.read('review/manifest.json'))['installable'])
            self.assertFalse(json.loads(z.read('review/manifest.json'))['vehicle_validated'])
        before = self.dest.read_bytes()
        with self.assertRaises(ValueError):
            bundle(self.out, self.libs, self.dest)
        self.assertEqual(self.dest.read_bytes(), before)

    def rejected(self):
        with self.assertRaises(ValueError):
            bundle(self.out, self.libs, self.dest)
        self.assertFalse(self.dest.exists())

    def test_bad_architecture(self):
        self.smoke.write_bytes(synthetic_elf(2, ['libc.so.2', 'libcicfw-lvgl8.so.1'], 3))
        self.rejected()

    def test_bad_dependency(self):
        self.recover.write_bytes(synthetic_elf(2, ['libc.so.2', 'libunexpected.so']))
        self.rejected()

    def test_missing_program_table(self):
        data = bytearray(self.recover.read_bytes())
        struct.pack_into('<H', data, 44, 0)
        self.recover.write_bytes(data)
        self.rejected()

    def test_bad_entry(self):
        self.recover.write_bytes(synthetic_elf(2, ['libc.so.2'], entry=0))
        self.rejected()

    def test_modified_binary(self):
        self.recover.write_bytes(synthetic_elf(2, ['libc.so.2'], entry=0x2000))
        self.rejected()

    def test_modified_sdk(self):
        (self.libs / 'libcicfw-ui.so.1').write_bytes(synthetic_elf(3, ['libc.so.2'], entry=0))
        self.rejected()

    def test_missing_receipt(self):
        (self.out / 'receipt.txt').unlink()
        self.rejected()

    def test_symlink(self):
        self.smoke.unlink()
        self.smoke.symlink_to(self.recover)
        self.rejected()


if __name__ == '__main__':
    unittest.main()
