"""Metadata-only validation; fixtures are synthetic and never executable."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from check_n47_alt_probe import inspect
from test_n47_bench_bundle import synthetic_elf

REF = 'ghcr.io/ubis/qnx6-sh4-toolchain@sha256:' + '1' * 64


class AltProbeTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.binary = Path(self.temp.name) / 'probe'
        self.binary.write_bytes(synthetic_elf(2, ['libc.so.2', 'libm.so.2']))

    def test_metadata_only(self):
        data = inspect(self.binary, REF)
        self.assertEqual(data['image'], REF)
        self.assertFalse(data['probe_executed'])
        self.assertFalse(data['installable'])
        self.assertFalse(data['vehicle_validated'])

    def test_unpinned_or_unexpected_image(self):
        for ref in ('ghcr.io/ubis/qnx6-sh4-toolchain:latest', 'other@sha256:'+'1'*64, REF+'x'):
            with self.subTest(ref=ref), self.assertRaises(ValueError):
                inspect(self.binary, ref)

    def test_wrong_architecture(self):
        self.binary.write_bytes(synthetic_elf(2, ['libc.so.2'], machine=3))
        with self.assertRaises(ValueError):
            inspect(self.binary, REF)

    def test_wrong_libraries(self):
        for libs in (['libm.so.2'], ['libc.so.2', 'libunexpected.so']):
            with self.subTest(libs=libs), self.assertRaises(ValueError):
                self.binary.write_bytes(synthetic_elf(2, libs))
                inspect(self.binary, REF)


if __name__ == '__main__':
    unittest.main()
