#!/usr/bin/env python3
"""gears-nx (2026-11-28): files in the port's folder on the card through sys-botbase's file commands (the user's
2.6-files-kill build, D:/GC Ports/sys-botbase-lmnx/commands.md), for when ftpd does not answer. Only paths under
/switch/gears-nx are taken.

  py tools/sysbot_files.py get /switch/gears-nx/... LOCAL
  py tools/sysbot_files.py put LOCAL /switch/gears-nx/...     (written, then read back and compared by SHA-256)
  py tools/sysbot_files.py mv /switch/gears-nx/A /switch/gears-nx/B
  py tools/sysbot_files.py size /switch/gears-nx/...
"""
import hashlib
import socket
import sys

HOST, PORT = '192.168.18.134', 6000
ROOT = '/switch/gears-nx/'


def checked(path):
    if not path.startswith(ROOT) or '..' in path or ' ' in path:
        sys.exit('refused: %s (only %s..., no spaces)' % (path, ROOT))
    return path


def connect():
    s = socket.create_connection((HOST, PORT), timeout=30)
    s.settimeout(120)
    return s


def line(s):
    data = b''
    while not data.endswith(b'\n'):
        chunk = s.recv(1)
        if not chunk:
            raise ConnectionError('closed')
        data += chunk
    return data.decode('ascii', 'replace').strip()


def exact(s, n):
    buf = bytearray()
    while len(buf) < n:
        chunk = s.recv(min(1 << 20, n - len(buf)))
        if not chunk:
            raise ConnectionError('closed')
        buf += chunk
    return bytes(buf)


def ask(cmd):
    with connect() as s:
        s.sendall(cmd.encode('ascii') + b'\r\n')
        return line(s)


def put(local, remote):
    data = open(local, 'rb').read()
    with connect() as s:
        s.sendall(b'fileWrite %s %d\r\n' % (remote.encode('ascii'), len(data)) + data)
        reply = line(s)
    if reply != 'ok %d' % len(data):
        sys.exit('fileWrite: %s' % reply)
    with connect() as s:
        s.sendall(b'fileRead %s\r\n' % remote.encode('ascii'))
        n = int(line(s))
        back = exact(s, n) if n >= 0 else b''
    if hashlib.sha256(back).digest() != hashlib.sha256(data).digest():
        sys.exit('read back differs (%d bytes)' % n)
    print('put', local, '->', remote, len(data), 'bytes, SHA-256 equal')


def get(remote, local):
    with connect() as s:
        s.sendall(b'fileRead %s\r\n' % remote.encode('ascii'))
        n = int(line(s))
        if n < 0:
            sys.exit('fileRead: no %s' % remote)
        data = exact(s, n)
    open(local, 'wb').write(data)
    print('get', remote, '->', local, n, 'bytes')


def main():
    a = sys.argv[1:]
    if len(a) == 3 and a[0] == 'get':
        get(checked(a[1]), a[2])
    elif len(a) == 3 and a[0] == 'put':
        put(a[1], checked(a[2]))
    elif len(a) == 3 and a[0] == 'mv':
        print(ask('fileRename %s %s' % (checked(a[1]), checked(a[2]))))
    elif len(a) == 2 and a[0] == 'size':
        print(ask('fileSize %s' % checked(a[1])))
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
