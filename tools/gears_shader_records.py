#!/usr/bin/env python3
"""gears-nx (2026-11-27): where the web installer finds Gears of War's shaders in the player's game files.

Of the build's shaders (out/renut_shader_dump), a few are containers stored in default.xex; the rest are in the shader
caches inside the cooked packages (WarGame/CookedXenon/*.xxx and the title update's), in LZO1X blocks that each decode
on their own (tools/ue3_xxx_expand.c). Decoding every package in a browser is not needed: this lists records, each a run
of a stream's blocks (the package, the first block's offset, the blocks' sizes), that hold every shader, chosen to read
as few bytes as it can, and where each container is in its record's decoded bytes. The list holds numbers and hashes
only, no game data: it goes into the installer's release/manifest.json (tools/make_release.py --records). A shader in no
package and not in default.xex is one the game makes at run time: those are listed under "nro_shaders" for
tools/renut_release_shaders.py --keep.

  python tools/gears_shader_records.py --game D:/gears-nx/game --update D:/gears-nx/update \
      --out out/gears_shader_records.json

Record paths are the installer's: relative to the game folder (WarGame/CookedXenon/...), and update/<name> for the
title update's files.
"""
import argparse
import hashlib
import heapq
import json
import os
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from renut_shader_dump import find_shader_headers  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXPAND = os.path.join(ROOT, 'out', 'tools', 'ue3_xxx_expand.exe')


def packages(game, update):
    for base, prefix in ((game, ''), (update, 'update/')):
        if not base:
            continue
        for folder, _, names in os.walk(base):
            for n in sorted(names):
                if n.lower().endswith('.xxx'):
                    path = os.path.join(folder, n)
                    yield path, prefix + os.path.relpath(path, base).replace('\\', '/')


def scan(job):
    """One package: [(name, sha256, [(block offset, compressed, uncompressed)], at, length)] for each container, its
    blocks the run that holds it (all of one stream)."""
    import xxhash
    path, rel = job
    with tempfile.TemporaryDirectory() as tmp:
        out, idx = os.path.join(tmp, 'p.bin'), os.path.join(tmp, 'p.idx')
        r = subprocess.run([EXPAND, path, out, idx], capture_output=True, text=True)
        if r.returncode != 0:
            return rel, None, r.stderr.strip()[:200]
        data = open(out, 'rb').read()
        blocks = [tuple(int(x) for x in line.split()) for line in open(idx)]
    found = []
    starts = [b[4] for b in blocks]
    import bisect
    for h in find_shader_headers(data, aligned=False):
        virt, phys = struct.unpack_from('>II', data, h + 4)
        blob = data[h:h + virt + phys]
        if len(blob) != virt + phys:
            continue
        kind = 'vs' if struct.unpack_from('>I', data, h)[0] & 1 else 'ps'
        first = bisect.bisect_right(starts, h) - 1
        last = bisect.bisect_right(starts, h + len(blob) - 1) - 1
        run = blocks[first:last + 1]
        # one stream, each block right after the one before it in the package
        if any(b[0] != run[0][0] for b in run) or any(run[i + 1][1] != run[i][1] + run[i][2] for i in range(len(run) - 1)):
            continue
        found.append((f'{kind}_{xxhash.xxh3_64_hexdigest(blob)}', hashlib.sha256(blob).hexdigest(),
                      [(b[1], b[2], b[3]) for b in run], h - blocks[first][4], len(blob)))
    # gears-nx: containers stored as they are (a package without compression, or outside its streams): a raw record
    # of the container's own bytes, its "run" a single pseudo-block (offset, length, 0)
    raw = open(path, 'rb').read()
    for h in find_shader_headers(raw, aligned=False):
        virt, phys = struct.unpack_from('>II', raw, h + 4)
        blob = raw[h:h + virt + phys]
        if len(blob) != virt + phys:
            continue
        kind = 'vs' if struct.unpack_from('>I', raw, h)[0] & 1 else 'ps'
        found.append((f'{kind}_{xxhash.xxh3_64_hexdigest(blob)}', hashlib.sha256(blob).hexdigest(),
                      [(h, len(blob), 0)], 0, len(blob)))
    return rel, found, ''


def main():
    import xxhash
    ap = argparse.ArgumentParser()
    ap.add_argument('--game', required=True, help='the game folder (default.xex, WarGame/)')
    ap.add_argument('--update', default=None, help='the title update, extracted')
    ap.add_argument('--image', default=os.path.join(ROOT, 'out', 'renut_image.bin'))
    ap.add_argument('--wanted', default=os.path.join(ROOT, 'out', 'renut_shader_dump'))
    ap.add_argument('--out', required=True)
    ap.add_argument('--jobs', type=int, default=8)
    a = ap.parse_args()
    if not os.path.exists(EXPAND):
        sys.exit(f'build {EXPAND} first (tools/ue3_xxx_expand.c says how)')
    wanted = {n[:-4].lower() for n in os.listdir(a.wanted) if n.endswith('.bin')}
    image = open(a.image, 'rb').read()
    in_image = {}
    for h in find_shader_headers(image):
        virt, phys = struct.unpack_from('>II', image, h + 4)
        blob = image[h:h + virt + phys]
        kind = 'vs' if struct.unpack_from('>I', image, h)[0] & 1 else 'ps'
        in_image.setdefault(f'{kind}_{xxhash.xxh3_64_hexdigest(blob)}', hashlib.sha256(blob).hexdigest())
    rest = wanted - set(in_image)
    print(f'{len(wanted)} shaders: {len(wanted & set(in_image))} in the image, {len(rest)} to find in the packages',
          flush=True)

    # units: a run of blocks of one package -> {name: (sha256, at, length)}
    units = {}
    jobs = list(packages(a.game, a.update))
    with ProcessPoolExecutor(a.jobs) as pool:
        for i, (rel, found, err) in enumerate(pool.map(scan, jobs, chunksize=4)):
            if found is None:
                print(f'  {rel}: not expanded ({err})')
                continue
            for name, sha, run, at, length in found:
                if name in rest:
                    units.setdefault((rel, tuple(run)), {}).setdefault(name, (sha, at, length))
            if (i + 1) % 200 == 0:
                print(f'  {i + 1} of {len(jobs)} packages', flush=True)

    # Greedy cover, lazily re-scored: the run that holds the most still-missing shaders per compressed byte first.
    cost = {u: sum(b[1] for b in u[1]) for u in units}
    heap = [(-len(c) / cost[u], u) for u, c in units.items()]
    heapq.heapify(heap)
    missing = set(rest) & {n for c in units.values() for n in c}
    chosen = {}
    while missing and heap:
        score, u = heapq.heappop(heap)
        gain = len(missing.intersection(units[u]))
        if not gain:
            continue
        if -score > gain / cost[u] + 1e-15:
            heapq.heappush(heap, (-gain / cost[u], u))
            continue
        take = {n: v for n, v in units[u].items() if n in missing}
        missing -= set(take)
        chosen[u] = take

    # Records: the chosen runs of one package, merged when they share or touch blocks, so each block is read once.
    by_file = {}
    records = []
    for (rel, run), take in chosen.items():
        if run[0][2] == 0:  # stored as it is
            records.append({'file': rel, 'offset': run[0][0], 'stored': run[0][1], 'size': run[0][1], 'codec': 'raw',
                            'containers': [{'at': 0, 'length': ln, 'sha256': s} for s, _, ln in take.values()]})
            continue
        by_file.setdefault(rel, []).append((run, take))
    for rel, runs in sorted(by_file.items()):
        runs.sort(key=lambda r: r[0][0][0])
        merged = []
        for run, take in runs:
            if merged and run[0][0] <= merged[-1][0][-1][0] + merged[-1][0][-1][1]:
                prev_run, prev_take = merged[-1]
                blocks = {b[0]: b for b in prev_run}
                start = sum(b[2] for b in prev_run if b[0] < run[0][0])
                for b in run:
                    blocks[b[0]] = b
                merged[-1] = (tuple(sorted(blocks.values())),
                              prev_take + [(n, s, at + start, ln) for n, (s, at, ln) in take.items()])
            else:
                merged.append((run, [(n, s, at, ln) for n, (s, at, ln) in take.items()]))
        for run, take in merged:
            records.append({'file': rel, 'offset': run[0][0], 'stored': sum(b[1] for b in run),
                            'size': sum(b[2] for b in run), 'codec': 'ue3lzo',
                            'blocks': [[b[1], b[2]] for b in run],
                            'containers': [{'at': at, 'length': ln, 'sha256': s} for _, s, at, ln in
                                           sorted(take, key=lambda t: t[2])]})
    nro = sorted(rest - {n for t in chosen.values() for n in t})
    out = {'image_sha256': sorted(v for k, v in in_image.items() if k in wanted), 'files': records,
           'nro_shaders': {'runtime': nro}}
    with open(a.out, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(out, f, indent=1)
    records.sort(key=lambda r: (r['file'], r['offset']))
    print(f'{len(records)} records in {len({r["file"] for r in records})} packages hold {len(rest) - len(nro)} shaders: '
          f'{sum(r["stored"] for r in records) / 1e6:.1f} MB to read, {sum(r["size"] for r in records) / 1e6:.1f} MB '
          f'decoded; {len(nro)} in no package (nro_shaders) -> {a.out}')


if __name__ == '__main__':
    main()
