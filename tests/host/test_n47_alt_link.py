"""Experimental link receipt tests with inert synthetic ELF metadata."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from check_n47_alt_link import collect, EXPECTED

REF = 'ghcr.io/ubis/qnx6-sh4-toolchain@sha256:' + '1' * 64


def metadata(kind, needed, hash_section=True):
    names = b'\0.shstrtab\0.dynstr\0.dynamic\0.hash\0'
    strings = b'\0'
    dynamic = b''
    for item in needed:
        dynamic += struct.pack('<II', 1, len(strings))
        strings += item.encode() + b'\0'
    dynamic += bytes(8)
    start = 52 + 2 * 32
    dynoff = start + len(names) + len(strings)
    hashoff = dynoff + len(dynamic)
    hashdata = bytes(16)
    shoff = hashoff + len(hashdata)
    ident = b'\x7fELF\x01\x01\x01' + bytes(9)
    hdr = ident + struct.pack('<HHIIIIIHHHHHH', kind, 42, 1, 0x1000, 52,
                              shoff, 0, 52, 32, 2, 40, 5, 1)
    ph = (struct.pack('<8I', 1, start, 0x1000, 0x1000, shoff-start, shoff-start, 5, 1)
          + struct.pack('<8I', 2, dynoff, 0x1000+dynoff-start, 0x1000+dynoff-start,
                        len(dynamic), len(dynamic), 4, 1))
    def section(name, typ, off, size):
        return struct.pack('<10I', names.index(name), typ, 0, 0, off, size, 0, 0, 1, 0)
    return (hdr + ph + names + strings + dynamic + hashdata + bytes(40)
            + section(b'.shstrtab', 3, start, len(names))
            + section(b'.dynstr', 3, start+len(names), len(strings))
            + section(b'.dynamic', 6, dynoff, len(dynamic))
            + section(b'.hash', 5, hashoff, len(hashdata) if hash_section else 0))


class LinkReceiptTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for name, (kind, required, _) in EXPECTED.items():
            (self.root/name).write_bytes(metadata(kind, sorted(required)))

    def test_receipt_only(self):
        manifest = collect(self.root, REF)
        self.assertEqual(set(manifest['binaries']), set(EXPECTED))
        self.assertTrue(manifest['renderer_linked'])
        self.assertFalse(manifest['installable'])
        self.assertFalse(manifest['executed'])

    def test_unexpected_dependency(self):
        (self.root/'n47-recovery.elf').write_bytes(metadata(2, ['libc.so.2', 'libx.so']))
        with self.assertRaises(ValueError):
            collect(self.root, REF)

    def test_missing_hash(self):
        (self.root/'n47-recovery.elf').write_bytes(metadata(2, ['libc.so.2'], False))
        with self.assertRaises(ValueError):
            collect(self.root, REF)

    def test_missing_library(self):
        (self.root/'libcicfw-ui.so.1').unlink()
        with self.assertRaises(ValueError):
            collect(self.root, REF)


if __name__ == '__main__':
    unittest.main()
