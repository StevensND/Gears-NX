#!/usr/bin/env python3
"""gears-nx (2026-11-28): a Bink 1 movie ('BIKi', Gears of War's WarGame/Movies/*.bik) as NAME.hevc, the base's
container-agnostic H.265 stand-in (sdk/include/rex/filesystem/sfd_hevc.h, RXSFDH01; docs/media-compression.md of
renut_nx_ultimate_base, "RAD Bink 1").

The game reads NAME as it was, byte for byte (the same size; the header, the frame offsets and every audio packet as
they are), except each frame's video data: a 10-byte tag at its start (the movie id the SDK gives when NAME.hevc is
opened, and the frame's display index) and zeros. The port's Bink hook finds the tag where Bink decodes a frame and
writes the H.265 picture of that index instead. Bink 1 has no reordering, so a frame's index is its display index.

The pictures: ffmpeg's binkvideo decode encoded with libx265 at a fraction of the Bink video's bitrate (22 %, Blur's;
at least 300 kbit/s, as blur-nx-installer), no B frames, a keyframe with its parameter sets every 120 frames, each frame
led by an access unit delimiter: the settings of the base's guide.

Game data: what this writes stays on the machine it is made on (never committed or shared).

  py tools/gears_bik_hevc_pack.py IN.bik OUT.bik.hevc [--fraction 0.22] [--min-kbps 300] [--check]
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile

TAG_BYTES = 10
KIND_STORED, KIND_ZEROS, KIND_TAG = 0, 1, 2
FFMPEG = os.environ.get('FFMPEG', r'C:\Users\Stevens\ffmpeg-vm\bin\ffmpeg.exe')


def make_tag(movie_id, display_index):
    """sfd_hevc.cpp's MakeSfdHevcTag: A5 5A C3, 3 bytes of id and 3 of index (7 bits each, high bit set), checksum."""
    body = [0xA5, 0x5A, 0xC3]
    six = [0x80 | ((movie_id >> 14) & 0x7F), 0x80 | ((movie_id >> 7) & 0x7F), 0x80 | (movie_id & 0x7F),
           0x80 | ((display_index >> 14) & 0x7F), 0x80 | ((display_index >> 7) & 0x7F), 0x80 | (display_index & 0x7F)]
    return bytes(body + six + [0x80 | (sum(six) & 0x7F)])


def parse_bink(data):
    """The frames' extents: [(start, video_start, end, keyframe)], and the header's fields."""
    if data[:4] != b'BIKi':
        raise ValueError('not a Bink 1 movie (BIKi)')
    frames, = struct.unpack_from('<I', data, 8)
    width, height, fps_num, fps_den = struct.unpack_from('<IIII', data, 20)
    tracks, = struct.unpack_from('<I', data, 40)
    table = 44 + 12 * tracks
    offsets = struct.unpack_from('<%dI' % (frames + 1), data, table)
    out = []
    for i in range(frames):
        start, end = offsets[i] & ~1, offsets[i + 1] & ~1
        p = start
        for _ in range(tracks):  # each audio track: a u32 size and its bytes
            size, = struct.unpack_from('<I', data, p)
            p += 4 + size
        if not start <= p <= end:
            raise ValueError('frame %d: its audio runs past its end' % i)
        out.append((start, p, end, bool(offsets[i] & 1)))
    return {'frames': frames, 'width': width, 'height': height, 'fps_num': fps_num, 'fps_den': fps_den,
            'tracks': tracks, 'extents': out}


def encode(path, info, video_bytes, fraction, min_kbps):
    seconds = info['frames'] * info['fps_den'] / info['fps_num']
    kbps = max(min_kbps, int(video_bytes * 8 / seconds / 1000 * fraction))
    fd, out = tempfile.mkstemp(suffix='.h265')
    os.close(fd)
    cmd = [FFMPEG, '-v', 'error', '-y', '-i', path, '-map', '0:v:0', '-an', '-c:v', 'libx265', '-preset', 'slow',
           '-b:v', '%dk' % kbps, '-x265-params',
           'bframes=0:keyint=120:min-keyint=120:scenecut=0:open-gop=0:repeat-headers=1:aud=1:log-level=error',
           '-pix_fmt', 'yuv420p', '-fps_mode', 'passthrough', '-f', 'hevc', out]
    subprocess.run(cmd, check=True)
    with open(out, 'rb') as fh:
        stream = fh.read()
    os.remove(out)
    return stream, kbps


def split_access_units(stream):
    """Annex B into access units, each starting at its access unit delimiter (NAL type 35)."""
    starts = []  # (offset of the start code, NAL type)
    i, n = 0, len(stream)
    while True:
        j = stream.find(b'\x00\x00\x01', i)
        if j < 0 or j + 3 >= n:
            break
        begin = j - 1 if j > 0 and stream[j - 1] == 0 else j
        starts.append((begin, (stream[j + 3] >> 1) & 0x3F))
        i = j + 3
    aud = [b for b, t in starts if t == 35]
    units = []
    for k, b in enumerate(aud):
        e = aud[k + 1] if k + 1 < len(aud) else n
        types = {t for s, t in starts if b <= s < e}
        units.append((stream[b:e], bool(types & {16, 17, 18, 19, 20, 21}) and 32 in types))
    return units


def build_segments(data, info):
    """NAME's segments, back to back, and the stored bytes; kind 2 segments name their picture (a frame's index)."""
    segs, stored = [], bytearray()
    pictures = []

    def store(lo, hi):
        if hi <= lo:
            return
        if segs and segs[-1][2] == KIND_STORED and segs[-1][0] + segs[-1][1] == lo:
            segs[-1][1] += hi - lo  # the stored bytes are kept in NAME's order: one run stays one segment
        else:
            segs.append([lo, hi - lo, KIND_STORED, 0, len(stored)])
        stored.extend(data[lo:hi])

    pos = 0
    for index, (start, video, end, _) in enumerate(info['extents']):
        store(pos, video)
        if end - video >= TAG_BYTES:
            segs.append([video, TAG_BYTES, KIND_TAG, len(pictures), 0])
            pictures.append(index)
            if end - video > TAG_BYTES:
                segs.append([video + TAG_BYTES, end - video - TAG_BYTES, KIND_ZEROS, 0, 0])
            pos = end
        else:
            pos = video  # too short for a tag: left as it is (stored with what follows)
    store(pos, len(data))
    return segs, bytes(stored), pictures


def write_hevc(out_path, data, info, units, segs, stored, pictures):
    fps_milli = round(info['fps_num'] * 1000 / info['fps_den'])
    segments_offset = 96
    pictures_offset = segments_offset + 32 * len(segs)
    frames_offset = pictures_offset + 4 * len(pictures)
    stored_offset = frames_offset + 16 * len(units)
    frame_at = stored_offset + len(stored)
    table, blob = bytearray(), bytearray()
    for unit, key in units:
        table += struct.pack('<QII', frame_at + len(blob), len(unit), 1 if key else 0)
        blob += unit
    header = struct.pack('<8sIIQQQQIIQIIIIQQ', b'RXSFDH01', 1, len(segs), len(data), segments_offset, stored_offset,
                         len(stored), len(pictures), 0, pictures_offset, info['width'], info['height'], len(units),
                         fps_milli, frames_offset, 0)
    assert len(header) == 96
    with open(out_path, 'wb') as fh:
        fh.write(header)
        for s in segs:
            fh.write(struct.pack('<QQIIQ', *s))
        fh.write(struct.pack('<%dI' % len(pictures), *pictures))
        fh.write(table)
        fh.write(stored)
        fh.write(blob)


def check(out_path, data, info):
    """The movie the game would read (movie id 1), against the original: every byte outside the video data equal,
    every tag where a frame's video data starts, the rest of the video data zero."""
    with open(out_path, 'rb') as fh:
        f = fh.read()
    (magic, version, nseg, size, seg_off, st_off, st_len, npic, _, pic_off, w, h, nfr, fps, fr_off,
     _) = struct.unpack_from('<8sIIQQQQIIQIIIIQQ', f, 0)
    assert magic == b'RXSFDH01' and version == 1 and size == len(data)
    pics = struct.unpack_from('<%dI' % npic, f, pic_off)
    game = bytearray(size)
    at = 0
    for k in range(nseg):
        o, ln, kind, pic, src = struct.unpack_from('<QQIIQ', f, seg_off + 32 * k)
        assert o == at, 'segments out of order'
        if kind == KIND_STORED:
            game[o:o + ln] = f[st_off + src:st_off + src + ln]
        elif kind == KIND_TAG:
            game[o:o + ln] = make_tag(1, pics[pic])[src:src + ln]
        at = o + ln
    assert at == size, 'segments do not end at the size'
    video = bytearray(size)  # 1 where the game reads video data
    for index, (start, v, end, _) in enumerate(info['extents']):
        if end - v >= TAG_BYTES:
            assert game[v:v + TAG_BYTES] == make_tag(1, index), 'frame %d: no tag' % index
            assert not any(game[v + TAG_BYTES:end]), 'frame %d: video data not zero' % index
            video[v:end] = b'\x01' * (end - v)
    diff = sum(1 for i in range(size) if not video[i] and game[i] != data[i])
    assert diff == 0, '%d bytes outside the video data differ' % diff
    sizes = [struct.unpack_from('<QII', f, fr_off + 16 * k)[1] for k in range(nfr)]
    keys = sum(struct.unpack_from('<QII', f, fr_off + 16 * k)[2] & 1 for k in range(nfr))
    return nfr, keys, sum(sizes)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('input')
    ap.add_argument('output')
    ap.add_argument('--fraction', type=float, default=0.22)
    ap.add_argument('--min-kbps', type=int, default=300)
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    with open(a.input, 'rb') as fh:
        data = fh.read()
    info = parse_bink(data)
    video_bytes = sum(e - v for _, v, e, _ in info['extents'])
    stream, kbps = encode(a.input, info, video_bytes, a.fraction, a.min_kbps)
    units = split_access_units(stream)
    if len(units) != info['frames']:
        sys.exit('%s: %d H.265 frames for %d Bink frames' % (a.input, len(units), info['frames']))
    if not units[0][1]:
        sys.exit('%s: the first H.265 frame is not a keyframe with its parameter sets' % a.input)
    segs, stored, pictures = build_segments(data, info)
    write_hevc(a.output, data, info, units, segs, stored, pictures)
    out = os.path.getsize(a.output)
    line = '%s: %d frames %dx%d, Bink video %.1f MB -> H.265 %d kbit/s; file %.1f MB -> %.1f MB (%.0f %%)' % (
        os.path.basename(a.input), info['frames'], info['width'], info['height'], video_bytes / 2**20, kbps,
        len(data) / 2**20, out / 2**20, 100 * out / len(data))
    if a.check:
        nfr, keys, _ = check(a.output, data, info)
        line += '; check: the game reads it as the original outside the video data, %d tags, %d keyframes' % (
            len(pictures), keys)
    print(line)


if __name__ == '__main__':
    main()
