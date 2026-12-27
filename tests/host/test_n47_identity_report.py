"""Offline inspection with synthetic reports; no car-specific identifiers."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from check_n47_identity_report import DIAG_MAX, PREFIX, inspect_report


class IdentityReportTests(unittest.TestCase):
    def test_candidate_not_identity(self):
        data = b'\x5a\x80\x41'
        report = inspect_report(PREFIX + b'5A8041\n')
        self.assertEqual(report['response_sha256'], hashlib.sha256(data).hexdigest())
        self.assertEqual(report['response_size_bytes'], 3)
        self.assertTrue(report['structure_valid'])
        self.assertFalse(report['provenance_verified'])
        self.assertFalse(report['live_data_authorized'])
        self.assertIsNone(report['dde_variant'])
        self.assertIsNone(report['cic_firmware'])
        self.assertNotIn('5A8041', json.dumps(report))

    def test_crlf_and_max(self):
        payload = b'\x5a\x80' + bytes(DIAG_MAX - 2)
        data = PREFIX + payload.hex().upper().encode('ascii')
        self.assertEqual(inspect_report(data + b'\n'), inspect_report(data + b'\r\n'))
        self.assertEqual(inspect_report(data + b'\n')['response_size_bytes'], DIAG_MAX)

    def test_invalid_reports(self):
        for body in (b'5A80', b'5A804', b'5a8041', b'5A81FF', b'7F1A78',
                     b'5A80 41', b'5A804G', b'5A8041\x00', b'5A8041\nextra',
                     b'5A80' + b'00' * (DIAG_MAX - 1)):
            with self.subTest(body=body[:20]), self.assertRaises(ValueError):
                inspect_report(PREFIX + body + b'\n')
        for data in (PREFIX + b'5A8041', b'12/F7: 5A8041\n',
                     PREFIX.replace(b'12/F7', b'12/FA') + b'5A8041\n'):
            with self.assertRaises(ValueError):
                inspect_report(data)

    def test_c_exporter_roundtrip(self):
        source = r'''
#include <stdio.h>
#include "cicfw/n47_report.h"
int main(void) {
    CicFwDiagFrame f;
    char out[CICFW_N47_REPORT_CAP];
    memset(&f, 0, sizeof f);
    f.source=0x12; f.target=0xf7; f.size=3;
    f.bytes[0]=0x5a; f.bytes[1]=0x80; f.bytes[2]=0x41;
    if(cicfw_n47_report(&f,out,sizeof out)) return 1;
    puts(out);
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / 'emit.c'
            exe = Path(tmp) / 'emit'
            src.write_text(source)
            subprocess.run(['gcc', '-std=c89', '-Wall', '-Wextra', '-Werror',
                            '-I'+str(ROOT/'include'), str(src), '-o', str(exe)], check=True)
            data = subprocess.check_output([str(exe)])
            self.assertEqual(inspect_report(data), inspect_report(PREFIX+b'5A8041\n'))

    def test_cli_no_raw_data_or_output_on_error(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / 'N47_DDE_IDENTITY.TXT'
            command = [sys.executable, str(ROOT/'tools/check_n47_identity_report.py'), str(p)]
            p.write_bytes(PREFIX + b'5A8041\n')
            ok = subprocess.run(command, capture_output=True, check=True)
            self.assertFalse(json.loads(ok.stdout)['live_data_authorized'])
            self.assertNotIn(b'5A8041', ok.stdout)
            p.write_bytes(PREFIX + b'private-invalid-value\n')
            bad = subprocess.run(command, capture_output=True)
            self.assertEqual(bad.returncode, 2)
            self.assertFalse(bad.stdout)
            self.assertNotIn(b'private-invalid-value', bad.stderr)


if __name__ == '__main__':
    unittest.main()
