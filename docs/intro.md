# The StevensND intro

A 4-second intro plays before the Epic Games logo: the user's artwork (`tools/intro/stevensnd.webp`) drawn in glowing
red strokes, then shown in full colour with a flash, over red smoke and rising embers, then faded out. No sound. It is
the same idea as LM-NX's intro (the logo drawn in strokes, then filled), made for Gears.

## How it is played

The game's startup movies are set inside the executable, not in `Coalesced.ini`, so no movie is added to the list.
The intro goes inside `EpicLogo.bik.hevc` instead, the H.265 stand-in for `EpicLogo.bik` (see
`app/src/gears/gears_bink_hevc.cpp` and `tools/gears_bik_hevc_pack.py`):

- The stand-in stands for a Bink 1 movie made by `tools/gears_intro_pack.py`. It holds the intro's 120 frames, then
  EpicLogo's 179 frames byte for byte. Each intro frame has an empty packet on each of the 6 audio tracks (many of
  EpicLogo's own frames have them too) and a tag where its video data starts. The header's size, frame count and
  largest frame are updated to match; the audio tracks and the frame rate (29.97) are EpicLogo's.
- The H.265 pictures are one stream: the intro, taken frame for frame at EpicLogo's rate, then EpicLogo's own frames.
  Each frame is one tick of that rate, so x265's rate control sees the movie's real length. Without that it spent a
  tenth of the bitrate and the picture was blocky.
- No code changes: the existing Bink hook decodes the intro's frames like any other. The logo's sound starts with its
  first frame, as before.

Without the hook (the PC build), the intro's frames are zeros and the intro shows black for 4 s, as every stand-in does.

## Making it

```
py -3 tools/intro/make_intro.py tools/intro/stevensnd.webp out/intro/intro_720p30.mp4 1280 720 30
py -3 tools/gears_intro_pack.py <game>/WarGame/Movies/EpicLogo.bik out/intro/intro_720p30.mp4 out/intro/EpicLogo.bik.hevc --check
```

`--check` confirms that every frame has its tag and that the logo's frames and audio are the same as in `EpicLogo.bik`.
The result is 2.6 MB. It is game-derived, so it stays out of the repository. A 1080p60 preview comes from the same
generator with no size arguments.

## On the console (2026-11-28, B13)

Tested from the "Gears Of War" forwarder: the intro, the whole Epic logo, Microsoft Game Studios, then the title screen.
But the user sees the intro stutter, mostly before the artwork appears in full, with no screenshots being taken. That
part plays while the game is still loading its startup packages (the log's SLOW reads of DefaultUISkin, WarfareUISkin
and the rest happen at the same time). The Epic logo used to play during that load too, but it moves slowly, so
skipped frames show less. Until that is fixed the card is back on the old stand-in. The intro's version is kept as
`game_root/WarGame/Movies/EpicLogo.bik.hevc.intro`.

Next: measure one start with no screenshots and the log at info (`[gears hevc] EpicLogo...: N pictures written`; with
no skipped frames N is 299), then make the intro hold up under the load. `tools/sysbot_files.py` uploads (with a SHA-256 read-back) and renames files under
`/switch/gears-nx` through sys-botbase when ftpd does not answer.

The web installer makes the stand-ins in the browser, so it has to build EpicLogo this way too, or the intro is only
on cards set up by hand.
