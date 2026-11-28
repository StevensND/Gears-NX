#!/usr/bin/env python3
"""gears-nx (2026-11-20): every shader container of Gears of War's cooked packages, for Renut's shader cache.

UE3 keeps the compiled shaders of each map's materials (and the global ones) in shader caches inside the packages
(WarGame/CookedXenon/*.xxx, and the title update's), as the containers D3DDevice_Create*Shader receives. The packages
are compressed (LZO1X blocks): tools/ue3_xxx_expand.exe expands each into a temporary file, which is scanned at every
byte with renut_shader_dump.find_shader_headers; each container is written once as <out>/{vs,ps}_<xxh3_64>.bin, the name
Renut's renderer looks shaders up by (out/renut_shader_dump, then the shader cache's build). Without it the cache only
holds the shaders runs met so far, and a draw whose shader is missing is not drawn (black ground and walls in the user's
runs). The game's data and the containers stay out of git.

  python tools/gears_package_shaders.py --out out/renut_shader_dump D:/gears-nx/game/WarGame D:/gears-nx/update
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile

import xxhash

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from renut_shader_dump import find_shader_headers  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXPAND = os.path.join(ROOT, 'out', 'tools', 'ue3_xxx_expand.exe')


def packages(paths):
    for p in paths:
        if os.path.isfile(p):
            yield p
            continue
        for folder, _, names in os.walk(p):
            for n in sorted(names):
                if n.lower().endswith('.xxx'):
                    yield os.path.join(folder, n)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', required=True)
    ap.add_argument('paths', nargs='+')
    a = ap.parse_args()
    if not os.path.exists(EXPAND):
        sys.exit('build %s first (its header says how)' % EXPAND)
    os.makedirs(a.out, exist_ok=True)
    have = set(os.listdir(a.out))
    files = found = new = failed_blocks = 0
    with tempfile.TemporaryDirectory() as tmp:
        expanded = os.path.join(tmp, 'package.bin')
        for path in packages(a.paths):
            files += 1
            r = subprocess.run([EXPAND, path, expanded], capture_output=True, text=True)
            report = r.stdout.split()
            if r.returncode != 0 or len(report) < 8:
                print('  %s: not expanded (%s)' % (path, r.stderr.strip()[:200]))
                continue
            failed_blocks += int(report[5])
            data = open(expanded, 'rb').read()
            here = 0
            for h in find_shader_headers(data, aligned=False):
                virt, phys = struct.unpack_from('>II', data, h + 4)
                blob = data[h:h + virt + phys]
                if len(blob) != virt + phys:
                    continue
                kind = 'vs' if struct.unpack_from('>I', data, h)[0] & 1 else 'ps'
                name = '%s_%s.bin' % (kind, xxhash.xxh3_64_hexdigest(blob))
                found += 1
                if name not in have:
                    open(os.path.join(a.out, name), 'wb').write(blob)
                    have.add(name)
                    new += 1
                    here += 1
            if files % 100 == 0:
                print('  %d packages, %d containers, %d new' % (files, found, new), flush=True)
    print('gears_package_shaders: %d packages (%d blocks not decoded), %d containers found, %d new; %d in %s'
          % (files, failed_blocks, found, new, len([n for n in have if n.endswith('.bin')]), a.out))


if __name__ == '__main__':
    sys.exit(main())
