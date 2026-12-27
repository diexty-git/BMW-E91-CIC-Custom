"""Private-input receipt tests use synthetic non-firmware bytes only."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from check_idemu_inputs import inspect, NAMES


class IdeMuInputsTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for name in NAMES:
            (self.root/name).write_bytes(b'synthetic-not-firmware')

    def test_receipt_not_authentication(self):
        report = inspect(self.root)
        self.assertTrue(report['expected_names_present'])
        self.assertFalse(report['authenticity_verified'])
        self.assertFalse(report['firmware_format_verified'])
        self.assertFalse(report['guest_boot_verified'])
        self.assertEqual(report['files'][NAMES[0]]['sha256'],
                         hashlib.sha256(b'synthetic-not-firmware').hexdigest())

    def test_missing(self):
        (self.root/NAMES[1]).unlink()
        with self.assertRaises(FileNotFoundError):
            inspect(self.root)

    def test_empty(self):
        (self.root/NAMES[1]).write_bytes(b'')
        with self.assertRaises(ValueError):
            inspect(self.root)

    def test_size_cap(self):
        with patch('check_idemu_inputs.MAX_BYTES', 4), self.assertRaises(ValueError):
            inspect(self.root)

    def test_symlink(self):
        (self.root/NAMES[1]).unlink()
        (self.root/NAMES[1]).symlink_to(self.root/NAMES[0])
        with self.assertRaises(ValueError):
            inspect(self.root)


if __name__ == '__main__':
    unittest.main()
