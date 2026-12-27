#!/usr/bin/env python3
"""Check paused CIC machine initialization over QMP stdio, without firmware."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

REQUESTS = [
    dict(execute='qmp_capabilities', id='cap'),
    dict(execute='query-status', id='status'),
    dict(execute='query-cpus-fast', id='cpu'),
    dict(execute='quit', id='quit'),
]


def check(qemu):
    env = {k: v for k, v in os.environ.items() if not k.startswith('CIC_')}
    cmd = [str(Path(qemu).resolve()), '-machine', 'cic', '-m', '384',
           '-S', '-nodefaults', '-display', 'none', '-monitor', 'none',
           '-serial', 'none', '-nic', 'none', '-qmp', 'stdio',
           '-no-user-config']
    result = subprocess.run(
        cmd, text=True, capture_output=True, timeout=30, env=env,
        input=''.join(json.dumps(request) + '\n' for request in REQUESTS))
    if result.returncode:
        raise ValueError(f'Host emulator exited with code {result.returncode}')
    rows = [json.loads(line) for line in result.stdout.splitlines() if line.strip()]
    greeting = next(row['QMP'] for row in rows if 'QMP' in row)
    replies = {row['id']: row for row in rows if 'id' in row}
    if set(replies) != {request['id'] for request in REQUESTS}:
        raise ValueError('Incomplete QMP replies')
    if any('error' in row or 'return' not in row for row in replies.values()):
        raise ValueError('QMP command failed')
    status = replies['status']['return']
    cpus = replies['cpu']['return']
    if (status['running'] is not False or status['status'] != 'prelaunch'
            or len(cpus) != 1 or cpus[0]['target'] != 'sh4'
            or cpus[0]['qom-type'] != 'sh7785-superh-cpu'):
        raise ValueError('Expected paused SH7785 CIC system')
    return {'version': greeting['version']['qemu'], 'machine': 'cic',
            'cpu': cpus[0]['qom-type'], 'state': status['status'],
            'qmp_quit_verified': True, 'firmware_loaded': False,
            'guest_boot_verified': False, 'vehicle_validated': False}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('qemu', type=Path)
    try:
        receipt = check(parser.parse_args().qemu)
    except (OSError, ValueError, KeyError, TypeError, StopIteration,
            subprocess.TimeoutExpired) as exc:
        print(f'Paused CIC smoke failed: {exc}', file=sys.stderr)
        sys.exit(1)
    print(json.dumps(receipt, sort_keys=True, indent=2))
