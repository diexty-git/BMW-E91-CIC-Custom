import hashlib
import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]

class SHA256Tests(unittest.TestCase):
    def test_reference_vectors(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            tool = root / "cfwtool"
            subprocess.run(["gcc", "-std=c89", "-Wall", "-Werror",
                            str(ROOT / "src/tools/cfwtool.c"), "-o", str(tool)], check=True)
            data = root / "payload"
            vectors = [b"", b"abc", b"a" * 1000000]
            vectors += [bytes((i * 73 + 19) % 256 for i in range(n))
                        for n in (1, 55, 56, 57, 63, 64, 65, 119, 120, 127, 128, 129, 4096, 65537)]
            for payload in vectors:
                with self.subTest(length=len(payload)):
                    data.write_bytes(payload)
                    actual = subprocess.check_output([str(tool), "sha256", str(data)], text=True).strip()
                    self.assertEqual(actual, hashlib.sha256(payload).hexdigest())
            result = subprocess.run([str(tool), "sha256", str(root / "missing")], capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(result.stdout, b"")

    def test_bit_counter_rollover(self):
        # 2**32 bits = 512 MiB. Sparse file avoids allocating that much RAM.
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            tool = root / "cfwtool"
            subprocess.run(["gcc", "-O2", "-std=c89", "-Wall", "-Werror",
                            str(ROOT / "src/tools/cfwtool.c"), "-o", str(tool)], check=True)
            data = root / "payload"
            boundary = 1 << 29
            for length in (boundary - 1, boundary, boundary + 1):
                with self.subTest(length=length):
                    with data.open("wb") as f:
                        f.truncate(length)
                    expected = hashlib.sha256()
                    with data.open("rb") as f:
                        for chunk in iter(lambda: f.read(1024 * 1024), b""):
                            expected.update(chunk)
                    actual = subprocess.check_output(
                        [str(tool), "sha256", str(data)], text=True, timeout=120).strip()
                    self.assertEqual(actual, expected.hexdigest())

if __name__ == "__main__":
    unittest.main()
