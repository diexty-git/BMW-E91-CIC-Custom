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

if __name__ == "__main__":
    unittest.main()
