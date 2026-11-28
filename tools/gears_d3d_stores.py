#!/usr/bin/env python3
"""gears-nx (2026-11-19): which Direct3D device fields each function of Gears of War's D3D library writes and reads, for
the hook map (tools/renut_hook_map_gears.txt): with the device layout (tools/gears_device_map.txt) a setter is found by
the field it stores. The device is r3 at entry; `mr rX,r3` copies are followed (a straight-line approximation: a
register taken over by another value stops being the device at its next write).

  python tools/gears_d3d_stores.py [--image out/renut_image.bin] [--lo 0x82230000 --hi 0x82252000]
      [--field 0x2F84 ...]   (only the functions that store one of these Gears offsets)
      [--func sub_8223D688]  (one function's stores and loads)
"""
import argparse
import bisect
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 0x82000000
STORES = {38: 1, 39: 1, 44: 2, 45: 2, 36: 4, 37: 4, 52: 4, 54: 8, 62: 8}
LOADS = {34: 1, 35: 1, 40: 2, 41: 2, 42: 2, 32: 4, 33: 4, 48: 4, 50: 8, 58: 8}


def functions():
    path = os.path.join(ROOT, 'out', 'fns.txt')
    return sorted(int(x, 16) for x in open(path).read().split())


def scan(img, start, end):
    dev = {3}
    stores, loads = set(), set()
    for a in range(start, end, 4):
        w = struct.unpack_from('>I', img, a - BASE)[0]
        op = w >> 26
        rt, ra = (w >> 21) & 31, (w >> 16) & 31
        d = w & 0xFFFF
        if op == 31 and ((w >> 1) & 0x3FF) == 444 and ((w >> 11) & 31) == rt:  # or ra,rs,rs = mr ra,rs
            if rt in dev:
                dev.add(ra)
            elif ra in dev:
                dev.discard(ra)
            continue
        if op in STORES and ra in dev:
            stores.add((STORES[op], d & ~3 if op == 62 else d))
            continue
        if op in LOADS and ra in dev:
            loads.add((LOADS[op], d & ~3 if op == 58 else d))
            if rt in dev and rt != ra:
                dev.discard(rt)
            continue
        if op in LOADS and rt in dev:
            dev.discard(rt)
        if op in (14, 15, 24, 25, 28, 21, 20) and rt in dev and op != 24:
            dev.discard(rt) if op != 14 or ra != rt else None
        if w == 0x4E800020:
            pass
    return stores, loads


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--image', default=os.path.join(ROOT, 'out', 'renut_image.bin'))
    ap.add_argument('--lo', type=lambda v: int(v, 16), default=0x82230000)
    ap.add_argument('--hi', type=lambda v: int(v, 16), default=0x82252000)
    ap.add_argument('--field', nargs='*', default=[])
    ap.add_argument('--func', default='')
    a = ap.parse_args()
    img = open(a.image, 'rb').read()
    fns = functions()
    fields = {int(f, 16) for f in a.field}
    targets = [int(a.func.replace('sub_', ''), 16)] if a.func else [f for f in fns if a.lo <= f < a.hi]
    for f in targets:
        i = bisect.bisect_left(fns, f)
        end = fns[i + 1] if i + 1 < len(fns) else f + 0x400
        stores, loads = scan(img, f, min(end, f + 0x2000))
        st = sorted({o for _, o in stores if o >= 0x100})
        if fields and not (fields & set(st)):
            continue
        n = (end - f) // 4
        print(f'sub_{f:08X} ({n} insns) stores ' + ' '.join(f'{o:#06x}' for o in st))
        if a.func:
            print('  loads ' + ' '.join(f'{o:#06x}' for o in sorted({o for _, o in loads if o >= 0x100})))


if __name__ == '__main__':
    sys.exit(main())
