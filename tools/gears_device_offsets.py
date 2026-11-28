#!/usr/bin/env python3
"""gears-nx (2026-11-19): pairs the Direct3D device fields Renut's state setters write (Katamari's layout, XDK 2.0.5632:
app/src/renut_engine/gpu/d3d/d3d_native_state.cpp and d3d_native.h) with the fields Gears of War's own setters write
(XDK 2.0.3529, title update 5), state by state, for the device layout (docs/gears-notes.md, "The device layout").

Renut's side: the body of each kRenderStateFns / kSamplerStateFns entry, its SetB / SetH / SetW / SetF / SetD stores
(off::Name and kName resolved; template parameters followed for the RsDepthControlField-style helpers). Gears' side: the
setter of the same index in the state tables (0x82F9C850, 0x82F9CD10), disassembled to its first blr, its stores
relative to the device (r3). Prints both per state and the deltas (Gears - Katamari) by size.

  python tools/gears_device_offsets.py [--image out/renut_image.bin] [--state render|sampler] [--only 10-56]
"""
import argparse
import collections
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D3D = os.path.join(ROOT, 'app', 'src', 'renut_engine', 'gpu', 'd3d')
BASE = 0x82000000
TABLES = {'render': (0x82F9C850, 10, 97), 'sampler': (0x82F9CD10, 0, 20)}

NUM = r'(?:0x[0-9A-Fa-f]+|\d+)'


def constants():
    """off::Name and kName values from d3d_native.h and d3d_native_state.cpp."""
    out = {}
    for name in ('d3d_native.h', 'd3d_native_state.cpp', 'd3d.h'):
        text = open(os.path.join(D3D, name), encoding='utf-8').read()
        for m in re.finditer(r'constexpr u32 (\w+) = (' + NUM + r')\s*;', text):
            out[m.group(1)] = int(m.group(2), 0)
    return out


def renut_side(kind):
    text = open(os.path.join(D3D, 'd3d_native_state.cpp'), encoding='utf-8').read()
    consts = constants()
    arr = 'kRenderStateFns' if kind == 'render' else 'kSamplerStateFns'
    body = re.search(arr + r'\[[^\]]*\]\s*=\s*\{(.*?)\};', text, re.S).group(1)
    entries, depth, cur = [], 0, ''
    for ch in re.sub(r'//[^\n]*', '', body):
        depth += (ch == '<') - (ch == '>')
        if ch == ',' and depth == 0:
            entries.append(cur.strip())
            cur = ''
        else:
            cur += ch
    entries = [e for e in entries + [cur.strip()] if e]
    funcs = {}
    for m in re.finditer(r'(?:template\s*<([^>]*)>\s*)?void (\w+)\(Device d[^)]*\)\s*\{(.*?)\n\}', text, re.S):
        funcs[m.group(2)] = (m.group(1) or '', m.group(3))

    def value(expr, params):
        expr = expr.strip()
        expr = re.sub(r'off::(\w+)', lambda x: str(consts.get(x.group(1), 'X')), expr)
        expr = re.sub(r'\b(k\w+)\b', lambda x: str(consts.get(x.group(1), 'X')), expr)
        for p, v in params.items():
            expr = re.sub(r'\b' + p + r'\b', str(v), expr)
        try:
            return int(eval(expr, {}, {}))
        except Exception:
            return None

    out = []
    for e in entries:
        m = re.match(r'(\w+)(?:<(.*)>)?$', e)
        name, args = m.group(1), m.group(2)
        tparams, fbody = funcs.get(name, ('', ''))
        params = {}
        if args and tparams:
            names = [p.split()[-1] for p in tparams.split(',')]
            for n, a in zip(names, args.split(',')):
                v = value(a, {})
                if v is not None:
                    params[n] = v
        stores = set()
        for s in re.finditer(r'\.Set([BHWFD])\(([^,]+),', fbody):
            v = value(s.group(2), params)
            if v is not None:
                stores.add(({'B': 1, 'H': 2, 'W': 4, 'F': 4, 'D': 8}[s.group(1)], v))
        out.append((e, sorted(stores, key=lambda x: x[1])))
    return out


def gears_side(img, kind):
    table, first, count = TABLES[kind]
    out = {}
    for i in range(count):
        setter = struct.unpack_from('>I', img, table + 12 * i + 4 - BASE)[0]
        stores = set()
        a = setter
        for _ in range(200):
            w = struct.unpack_from('>I', img, a - BASE)[0]
            op = w >> 26
            ra, d = (w >> 16) & 31, w & 0xFFFF
            d = d - 0x10000 if d & 0x8000 else d
            if w == 0x4E800020:
                break
            size = {38: 1, 39: 1, 44: 2, 45: 2, 36: 4, 37: 4, 52: 4, 54: 8}.get(op)
            if op == 62 and (w & 3) == 0:
                size, d = 8, d & ~3
            if size and ra == 3:
                stores.add((size, d))
            a += 4
        out[i] = (setter, sorted(stores, key=lambda x: x[1]))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--image', default=os.path.join(ROOT, 'out', 'renut_image.bin'))
    ap.add_argument('--state', default='render', choices=('render', 'sampler'))
    ap.add_argument('--only', default='')
    a = ap.parse_args()
    img = open(a.image, 'rb').read()
    renut, gears = renut_side(a.state), gears_side(img, a.state)
    lo, hi = (map(int, a.only.split('-')) if a.only else (0, 999))
    deltas = collections.Counter()
    for i, (name, rs) in enumerate(renut):
        if i not in gears or not (lo <= i <= hi):
            continue
        setter, gs = gears[i]
        rtxt = ' '.join(f'{s}@{o:#06x}' for s, o in rs) or '-'
        gtxt = ' '.join(f'{s}@{o:#06x}' for s, o in gs) or '-'
        print(f'{i:3} {name:38} katamari {rtxt:40} gears sub_{setter:08X} {gtxt}')
        for s, o in rs:
            for gs_, go in gs:
                if gs_ == s and abs(go - o) < 0x400:
                    deltas[(s, go - o)] += 1
    print('\ndeltas (gears - katamari) by store size, most common first:')
    for (s, d), c in deltas.most_common(25):
        print(f'  size {s}: {d:+#x} x{c}')


if __name__ == '__main__':
    sys.exit(main())
