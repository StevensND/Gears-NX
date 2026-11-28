#!/usr/bin/env python3
"""gears-nx (2026-11-19): moves Renut's Direct3D hooks (app/src/renut_engine/gpu/**, at Beautiful Katamari's addresses,
XDK 2.0.5632) to Gears of War's title update 5 image (XDK 2.0.3529). docs/gears-notes.md, "Renut's renderer at Gears'
addresses", has the evidence.

Sources:
  1. The render and sampler state tables ({getter, setter, default} records, 12 bytes) at 0x82F9C850 (97 records, D3DRS
     value / 4; 0-9 unused, 10-96 the states) and 0x82F9CD10 (20 records). Their defaults match the base's state names
     index for index, so Set/GetRenderStateHook<i> and Set/GetSamplerStateHook<i> take record i's setter / getter.
     Katamari's render states 97-100 (HiZWriteEnable, LastPixel, LineWidth, Buffer2Frames) are not in this XDK.
  2. tools/renut_hook_map_gears.txt: `<Katamari sub> <Gears address or -> <evidence>` lines written by hand.
Everything else stays registered nowhere: BANJO_RENUT_HOOK -> BANJO_RENUT_UNHOOKED_HOOK, BANJO_RENUT_HOOK_RAW ->
BANJO_RENUT_UNHOOKED_HOOK_RAW (the handler compiles; a Katamari address is another function here). A target must be the
start of a generated function, and two hooks may not take one address (the second stays unhooked; both reported).
The _SHARED forms only define renut_native_sub_X for another hook to call (they override nothing) and are left alone.

Each processed line keeps its Katamari address in a `(katamari sub_X)` note, so a second run starts from the same keys.

  python tools/renut_hook_remap_gears.py [--dry-run]
"""
import argparse
import glob
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GPU = os.path.join(ROOT, 'app', 'src', 'renut_engine', 'gpu')
IMAGE = os.path.join(ROOT, 'out', 'renut_image.bin')
GENERATED = os.path.join(ROOT, 'app', 'generated')
HAND = os.path.join(ROOT, 'tools', 'renut_hook_map_gears.txt')
BASE = 0x82000000
RENDER_TABLE, RENDER_FIRST, RENDER_LAST = 0x82F9C850, 10, 96
SAMPLER_TABLE, SAMPLER_COUNT = 0x82F9CD10, 20

LINE = re.compile(r'^(?P<lead>\s*)BANJO_RENUT_(?P<un>UNHOOKED_)?HOOK(?P<raw>_RAW)?\((?P<sub>sub_[0-9A-F]{8})'
                  r'(?P<rest>.*)$')
TABLE_FN = re.compile(r',\s*(?P<kind>Set|Get)(?P<what>RenderState|SamplerState)Hook<(?P<i>\d+)>')
KEY = re.compile(r'\(katamari (sub_[0-9A-F]{8})\)')


def functions():
    out = set()
    for path in glob.glob(os.path.join(GENERATED, 'renut_recomp.*.cpp')):
        for line in open(path, encoding='utf-8', errors='replace'):
            if line.startswith('DEFINE_REX_FUNC(sub_'):
                out.add(line[20:28])
    return out


def tables():
    img = open(IMAGE, 'rb').read()
    rec = lambda a: struct.unpack_from('>III', img, a - BASE)
    render = {i: rec(RENDER_TABLE + 12 * i)[:2] for i in range(RENDER_FIRST, RENDER_LAST + 1)}
    sampler = {i: rec(SAMPLER_TABLE + 12 * i)[:2] for i in range(SAMPLER_COUNT)}
    return render, sampler


def hand_map():
    out = {}
    if os.path.exists(HAND):
        for line in open(HAND, encoding='utf-8'):
            if not line.strip() or line.startswith('#'):
                continue
            kat, game, why = line.split(None, 2)
            out[kat] = (None if game == '-' else 'sub_' + game[-8:].upper(), why.strip())
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    funcs, (render, sampler), hand = functions(), tables(), hand_map()
    getters = {}
    for g, _ in list(render.values()) + list(sampler.values()):
        getters[g] = getters.get(g, 0) + 1

    taken, report, counts = {}, [], {'table': 0, 'hand': 0, 'unhooked': 0}
    edits = {}
    for path in sorted(glob.glob(os.path.join(GPU, '**', '*.*'), recursive=True)):
        if not path.endswith(('.cpp', '.h')):
            continue
        lines = open(path, encoding='utf-8').read().split('\n')
        changed = False
        for n, line in enumerate(lines):
            m = LINE.match(line)
            if not m or m.group('rest').lstrip().startswith(('_SHARED', ')_SHARED')):
                continue
            rest = m.group('rest')
            if rest.startswith('_SHARED'):
                continue
            km = KEY.search(rest)
            kat = km.group(1) if km else m.group('sub')
            rest = KEY.sub('', rest).rstrip()
            rest = re.sub(r'\s*// gears-nx:.*$', '', rest)
            target, why = None, None
            t = TABLE_FN.search(rest) if not m.group('raw') else None
            if t:
                i = int(t.group('i'))
                table = render if t.group('what') == 'RenderState' else sampler
                if i in table:
                    g, s = table[i]
                    addr = s if t.group('kind') == 'Set' else g
                    if t.group('kind') == 'Get' and getters.get(g, 0) > 1:
                        why = f'{t.group("what").lower()} {i} getter 0x{g:08X} is shared by {getters[g]} states'
                    else:
                        target = f'sub_{addr:08X}'
                        why = f'{t.group("what").lower()} state {i} {t.group("kind").lower()}ter (state table)'
                else:
                    why = f'{t.group("what").lower()} state {i} is not in XDK 2.0.3529'
            elif kat in hand:
                target, why = hand[kat]
            if target and target[4:] not in funcs:
                report.append(f'{os.path.relpath(path, ROOT)}:{n + 1}: {target} is not a generated function start')
                target = None
            if target and target in taken:
                report.append(f'{os.path.relpath(path, ROOT)}:{n + 1}: {target} already taken by {taken[target]}')
                target = None
            raw = m.group('raw') or ''
            if target:
                taken[target] = f'{os.path.relpath(path, ROOT)}:{n + 1}'
                counts['table' if t else 'hand'] += 1
                new = f'{m.group("lead")}BANJO_RENUT_HOOK{raw}({target}{rest}  // gears-nx: {why} (katamari {kat})'
            else:
                counts['unhooked'] += 1
                note = f'  // gears-nx: unhooked{": " + why if why else ""} (katamari {kat})'
                new = f'{m.group("lead")}BANJO_RENUT_UNHOOKED_HOOK{raw}({kat}{rest}{note}'
            if new != line:
                lines[n] = new
                changed = True
        if changed:
            edits[path] = '\n'.join(lines)

    for line in report:
        print(line)
    print(f"table hooks {counts['table']}, hand-mapped {counts['hand']}, unhooked {counts['unhooked']}; "
          f"{len(edits)} files to write")
    if not args.dry_run:
        for path, text in edits.items():
            open(path, 'w', encoding='utf-8', newline='\n').write(text)


if __name__ == '__main__':
    sys.exit(main())
