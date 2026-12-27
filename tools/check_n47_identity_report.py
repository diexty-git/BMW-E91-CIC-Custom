#!/usr/bin/env python3
"""Offline structural validation of the experimental N47 raw identity report.

Does not identify the ECU, authenticate the report, send diagnostic requests,
or authorize a live profile. Does not output the opaque response bytes.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

PREFIX = b'DDE candidate 12/F7; raw response: '
DIAG_MAX = 512  # CICFW_DIAG_MAX in include/cicfw/diag.h.
MAX_REPORT = len(PREFIX) + 2 * DIAG_MAX + 2
HEX = re.compile(rb'[0-9A-F]+')


def inspect_report(data):
    if len(data) > MAX_REPORT:
        raise ValueError('report exceeds size limit')
    # Exporter writes one line with LF (or CRLF on a text-mode host).
    if data.endswith(b'\r\n'):
        data = data[:-2]
    elif data.endswith(b'\n'):
        data = data[:-1]
    else:
        raise ValueError('report must end with a newline')
    if not data.startswith(PREFIX):
        raise ValueError('unexpected report header or candidate route')
    encoded = data[len(PREFIX):]
    if not 6 <= len(encoded) <= 2 * DIAG_MAX or len(encoded) % 2 or not HEX.fullmatch(encoded):
        raise ValueError('invalid canonical response encoding or size')
    response = bytes.fromhex(encoded.decode('ascii'))
    if response[:2] != b'\x5a\x80':
        raise ValueError('not a candidate positive identity response')
    return {
        'format': 'n47-candidate-identity-v1',
        'structure_valid': True,
        'candidate_route': '12/F7',
        'response_size_bytes': len(response),
        'response_sha256': hashlib.sha256(response).hexdigest(),
        'provenance_verified': False,
        'dde_variant': None,
        'cic_firmware': None,
        'live_data_authorized': False,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report', type=Path, help='existing N47_DDE_IDENTITY.TXT export')
    args = parser.parse_args()
    try:
        # Bounded read: never include opaque vehicle data in diagnostics.
        with args.report.open('rb') as f:
            report = inspect_report(f.read(MAX_REPORT + 1))
    except (OSError, ValueError):
        print('Invalid or unreadable N47 candidate identity report', file=sys.stderr)
        return 2
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0


if __name__ == '__main__':
    sys.exit(main())
