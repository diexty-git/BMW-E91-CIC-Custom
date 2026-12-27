#!/usr/bin/env python3
"""Check paused CIC machine initialization over private loopback QMP, without firmware."""
import argparse
import json
import os
from pathlib import Path
import socket
import time
import tempfile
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
    with socket.socket() as reserve:
        reserve.bind(('127.0.0.1', 0))
        port = reserve.getsockname()[1]
    cmd = [str(Path(qemu).resolve()), '-machine', 'cic', '-m', '384',
           '-S', '-nodefaults', '-display', 'none', '-monitor', 'none',
           '-serial', 'none', '-nic', 'none', '-qmp', f'tcp:127.0.0.1:{port},server=on,wait=off',
           '-no-user-config']
    rows = []
    with tempfile.TemporaryFile() as err:
        proc = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                stderr=err, env=env)
        try:
            deadline = time.monotonic() + 30
            while True:
                try:
                    sock = socket.create_connection(('127.0.0.1', port), timeout=1)
                    break
                except OSError:
                    if proc.poll() is not None or time.monotonic() >= deadline:
                        err.seek(0)
                        raise ValueError('QMP unavailable: ' + err.read(2000).decode(errors='replace'))
                    time.sleep(.15)
            with sock:
                sock.settimeout(10)
                with sock.makefile('rwb') as stream:
                    rows.append(json.loads(stream.readline()))
                    for request in REQUESTS:
                        stream.write((json.dumps(request) + '\n').encode())
                        stream.flush()
                        while True:
                            line = stream.readline()
                            if not line:
                                raise ValueError('QMP connection closed before reply')
                            row = json.loads(line)
                            rows.append(row)
                            if row.get('id') == request['id']:
                                break
            if proc.wait(timeout=10):
                raise ValueError('Host emulator failed to quit')
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait()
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
