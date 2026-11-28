#!/usr/bin/env python3
"""gears-nx (2026-11-28): EpicLogo.bik.hevc with the StevensND intro (tools/intro/make_intro.py) in front of it.

The stand-in (tools/gears_bik_hevc_pack.py, RXSFDH01) stands for a Bink 1 movie made here, not for EpicLogo.bik as it
is: the intro's frames first, each with an empty packet on every audio track (as many of EpicLogo's own frames have)
and a tag where its video data starts, then EpicLogo's frames byte for byte. The header's size, frame count and largest
frame follow; the audio tracks and the frame rate are EpicLogo's. The game opens EpicLogo as before and plays the intro
first; its sound starts with the logo's first frame, which carries it as it did. The pictures are one H.265 stream: the
intro, taken frame for frame at EpicLogo's rate, then EpicLogo's own frames.

Without the port's Bink hook (the PC build) the intro's frames are zeros and show nothing, as every stand-in.

Game data: what this writes stays on the machine it is made on (never committed or shared).

  py tools/gears_intro_pack.py EpicLogo.bik INTRO.mp4 OUT/EpicLogo.bik.hevc [--kbps 2500] [--check]
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gears_bik_hevc_pack as pack  # noqa: E402

INTRO_VIDEO_BYTES = 16  # the tag and zeros


def count_frames(path):
    probe = pack.FFMPEG.replace('ffmpeg.exe', 'ffprobe.exe')
    out = subprocess.run([probe, '-v', 'error', '-count_frames', '-select_streams', 'v:0', '-show_entries',
                          'stream=nb_read_frames', '-of', 'csv=p=0', path], check=True, capture_output=True, text=True)
    return int(out.stdout.strip())


def build_bink(data, info, intro_frames):
    """The movie the stand-in stands for: the intro's frames, then the original's, with the header to match."""
    tracks = info['tracks']
    frames = intro_frames + info['frames']
    table_at = 44 + 12 * tracks
    first = table_at + 4 * (frames + 1)
    body = bytearray()
    offsets = []
    silent = b'\x00' * (4 * tracks) + b'\x00' * INTRO_VIDEO_BYTES
    for i in range(intro_frames):
        offsets.append((first + len(body)) | (1 if i == 0 else 0))
        body += silent
    for start, _, end, key in info['extents']:
        offsets.append((first + len(body)) | (1 if key else 0))
        body += data[start:end]
    offsets.append(first + len(body))
    largest = max(struct.unpack_from('<I', data, 12)[0], len(silent))
    out = bytearray(data[:table_at])
    total = table_at + 4 * len(offsets) + len(body)
    struct.pack_into('<IIII', out, 4, total - 8, frames, largest, frames)
    out += struct.pack('<%dI' % len(offsets), *offsets)
    out += body
    assert len(out) == total
    return bytes(out)


def encode(intro, bink, info, kbps):
    rate = '%d/%d' % (info['fps_num'], info['fps_den'])
    w, h = info['width'], info['height']
    fd, out = tempfile.mkstemp(suffix='.h265')
    os.close(fd)
    # Every frame one tick of EpicLogo's rate, so x265's rate control sees the movie's real length.
    tb = '%d/%d' % (info['fps_den'], info['fps_num'])
    graph = ('[0:v]scale=%d:%d:flags=lanczos,format=yuv420p,setsar=1,settb=%s,setpts=N[a];'
             '[1:v]format=yuv420p,setsar=1,settb=%s,setpts=N[b];[a][b]concat=n=2:v=1:a=0[v]' % (w, h, tb, tb))
    cmd = [pack.FFMPEG, '-v', 'error', '-y', '-i', intro, '-i', bink, '-filter_complex', graph, '-map', '[v]',
           '-r', rate, '-c:v', 'libx265', '-preset', 'slow', '-b:v', '%dk' % kbps, '-x265-params',
           'bframes=0:keyint=120:min-keyint=120:scenecut=0:open-gop=0:repeat-headers=1:aud=1:log-level=error',
           '-pix_fmt', 'yuv420p', '-fps_mode', 'cfr', '-f', 'hevc', out]
    subprocess.run(cmd, check=True)
    with open(out, 'rb') as fh:
        stream = fh.read()
    os.remove(out)
    return stream


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('epic_logo')
    ap.add_argument('intro')
    ap.add_argument('output')
    ap.add_argument('--kbps', type=int, default=2500)
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    with open(a.epic_logo, 'rb') as fh:
        original = fh.read()
    info0 = pack.parse_bink(original)
    intro_frames = count_frames(a.intro)
    data = build_bink(original, info0, intro_frames)
    info = pack.parse_bink(data)
    units = pack.split_access_units(encode(a.intro, a.epic_logo, info0, a.kbps))
    if len(units) != info['frames']:
        sys.exit('%d H.265 frames for %d Bink frames' % (len(units), info['frames']))
    if not units[0][1]:
        sys.exit('the first H.265 frame is not a keyframe with its parameter sets')
    segs, stored, pictures = pack.build_segments(data, info)
    pack.write_hevc(a.output, data, info, units, segs, stored, pictures)
    line = '%s: intro %d frames + logo %d frames at %.3f fps, %d kbit/s; %.1f MB' % (
        os.path.basename(a.output), intro_frames, info0['frames'], info['fps_num'] / info['fps_den'], a.kbps,
        os.path.getsize(a.output) / 2**20)
    if a.check:
        pack.check(a.output, data, info)
        tail = data[info['extents'][intro_frames][0]:]
        assert tail == original[info0['extents'][0][0]:], 'the logo\'s frames differ from EpicLogo.bik\'s'
        line += '; check: tags on every frame, the logo\'s frames and audio as in EpicLogo.bik'
    print(line)


if __name__ == '__main__':
    main()
