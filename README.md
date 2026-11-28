<h1 align=center>Gears of War — Nintendo Switch port</h1>

A native Nintendo Switch port of the Xbox 360 version of **Gears of War** (2006), title update 5.

It's not an emulator. The PowerPC code of the game's `default.xex` is statically recompiled to C++ with
[ReXGlue](https://github.com/rexglue/rexglue-sdk) and compiled for the Switch, and the game is drawn by
[reNut](https://github.com/masterspike52/reNut)'s Direct3D-level renderer on [deko3d](https://github.com/devkitPro/deko3d),
from [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base). It targets **30 FPS at the
console's stock clocks** with no overclock.

> [!NOTE]
> You need your own copy of the Xbox 360 game: a disc image (`.iso`) or the extracted disc (with `default.xex` and
> `WarGame/`), and **title update 5** (the `LIVE` package, named like `TU_...`). This repository holds no game files
> and no code generated from the game.

## How to install

1. Open the installer page: **https://stevensnd.github.io/Gears-NX/**
2. Choose your disc (**Disc image (.iso)** or the **extracted folder**) and title update 5, and make the package.
   Everything runs in your browser and the game files never leave your computer: the page checks your copy, downloads
   the port's build and makes the shaders from your game files. Keep the page open until it finishes.
3. Extract the downloaded `.zip` to the **root of the SD card**: it makes `switch/gears-nx/`.

Your `gears-nx` folder should look like this:

```text
/switch/gears-nx/
  gears-nx.nro
  gears.toml               (settings, written at the first start)
  deko3d_glsl.bin          (the shaders, made from your game files)
  deko3d_shaders.bin
  game_root/               (the files of your disc and title update)
```

Start the game with a **forwarder** from the Home screen. Make it with the latest
[Sphaira](https://github.com/NaGaa95/sphaira/releases): find the game, press **X**, choose **Install Forwarder**, set
**Address Space** to **39-bit** and choose **Create Forwarder**. The Album (applet mode) does not provide enough memory.

> [!NOTE]
> **Updating:** open the installer page again and make `gears-nx-update.zip`. It only replaces the port's files, so
> there is no need to copy the game files again: extract it over your existing folder.

## Controls

Each Switch button acts as the Xbox 360 button with the same letter, so the letter in the on-screen prompts is the
button to press.

<div align="center">

| Switch | Xbox 360 |
| --- | --- |
| A / B / X / Y | A / B / X / Y |
| ZR / ZL | RT / LT |
| R / L | RB / LB |
| + | Start |
| − | Back |
| Sticks / D-pad | Sticks / D-pad |

</div>

To use the face buttons by position instead, as on an Xbox pad, set `input_xbox_layout = true` in `gears.toml`. Each
button can also be remapped per player there (`[input_p1]`, `[input_p2]`).

### Gyro aiming

You can also aim by moving the controller. It is **off** by default: turn it on in the game's own controller options
(the **GIROSCOPIO** row, below Triggers) or in `gears.toml`:

```toml
gears_gyro_aiming = "aim"      # "off", "aim" (while ZL is held) or "always"
gears_gyro_sensitivity = 1.0   # view degrees for each degree the controller turns
```

How it was made: [docs/gyro.md](docs/gyro.md).

## Settings

`gears.toml`, next to the NRO, holds your options, each one described in the file: edge smoothing (`msaa_level`), the
frame rate cap (`frame_cap`), the language (`language`, the console's by default) and the button layout. Delete it and
the game writes it again at the next start. Every other setting is built into the NRO.

## State

- **Resolution:** 1280x720 in handheld **and docked** in this release (the Switch scales it to the TV). 1920x1080
  docked will come once the game is optimised for it.
- **Frame rate:** 30 FPS, with drops in the heaviest scenes.
- **Movies:** the original Bink movies play as they are; the port can also play smaller H.265 versions of them on the
  Switch's video decoder ([tools/gears_bik_hevc_pack.py](tools/gears_bik_hevc_pack.py)).
- The technical notes of the port, with every problem found and how it was fixed, are in
  [docs/gears-notes.md](docs/gears-notes.md).

## Building

See [docs/building.md](docs/building.md). You need your own copy of the game: the code generation reads its
`default.xex` (with title update 5 applied).

## Credits

- **StevensND**: the Gears of War port.
- **[ChanseyIsTheBest](https://github.com/ChanseyIsTheBest)**: [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base),
  the base this port is built on, its web installer and the media compression guide.
- **[masterspike52](https://github.com/masterspike52)**: [reNut](https://github.com/masterspike52/reNut), the renderer.
- **[ReXGlue](https://github.com/rexglue/rexglue-sdk)**: the recompiler and SDK.
- The authors of the other Renut ports whose fixes the base carries, and every library listed in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Disclaimer

This is a community-made port made by StevensND and is free. Selling it isn't allowed: if you paid for it or for having
it installed, you were scammed.

Gears of War is a trademark of Microsoft. This project is not affiliated with or endorsed by Microsoft, Epic Games or
Nintendo.
