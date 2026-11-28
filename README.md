<div align=center>

<img src="extras/banner.png" alt="Gears of War" width="60%">

![Nintendo Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-E60012)
![deko3d](https://img.shields.io/badge/graphics-deko3d-5E5E5E)
[![Discord](https://img.shields.io/badge/Discord-join-5865F2?logo=discord&logoColor=white)](https://discord.gg/aCaza7xDZH)

### [Download](https://stevensnd.github.io/Gears-NX/) · [Report a problem](https://github.com/StevensND/Gears-NX/issues) · [Discord](https://discord.gg/aCaza7xDZH)

</div>
<h1 align=center>Gears of War — Nintendo Switch port</h1>

A native Nintendo Switch port of the Xbox 360 version of **Gears of War** (2006), title update 5.

It's not an emulator. The PowerPC code of the game's `default.xex` is statically recompiled to C++ with
[ReXGlue](https://github.com/rexglue/rexglue-sdk) and compiled for the Switch, and the game is drawn by
[reNut](https://github.com/masterspike52/reNut)'s Direct3D-level renderer on [deko3d](https://github.com/devkitPro/deko3d),
from [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base). It targets **30 FPS at the
console's stock clocks** with no overclock.

> [!NOTE]
> You need your own copy of the Xbox 360 game: a disc image (`.iso`) or the extracted disc (with `default.xex` and
> `WarGame/`), and **title update 5** (the `LIVE` package, named like `TU_...`).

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

Launch it with a **forwarder**. Album applet mode does not provide enough memory. Set the forwarder to a
**39-bit address space**.

I suggest using the latest version of [Sphaira](https://github.com/NaGaa95/sphaira/releases) to generate the forwarder:
find the game, press **X**, choose **Install Forwarder**, set **Address Space** to **39-bit** and choose
**Create Forwarder**.

> [!NOTE]
> **Updating:** open the installer page again and make the update package. It only replaces the port's files, so there
> is no need to copy the game files again: extract it over your existing folder.

## Controls

Each Switch button acts as the Xbox 360 button with the same letter, so the letter in the on-screen prompts is the
button to press: **A** accepts and **B** goes back, as in other Switch games.

<div align="center">

| Switch | Xbox 360 |
| --- | --- |
| A | A |
| B | B |
| X | X |
| Y | Y |
| ZR / ZL | RT / LT |
| R / L | RB / LB |
| + | Start |
| − | Back |
| Sticks / D-pad | Sticks / D-pad |

</div>

To use the face buttons by position instead, as on an Xbox pad (B acts as A, A as B, Y as X and X as Y), set
`input_xbox_layout = true` in `gears.toml`. Each button can also be remapped per player there (`[input_p1]`,
`[input_p2]`).

### Gyro aiming

You can also aim by moving the controller. It is **off** by default: turn it on in the game's own controller options
(the **GIROSCOPIO** row, below Triggers) or in `gears.toml`:

```toml
gears_gyro_aiming = "aim"      # "off", "aim" (while ZL is held) or "always"
gears_gyro_sensitivity = 1.0   # view degrees for each degree the controller turns
```

How it was made: [docs/gyro.md](docs/gyro.md).

## Settings

`gears.toml`, next to the NRO, holds your options and each one is described in the file: edge smoothing
(`msaa_level`), the frame rate cap (`frame_cap`), the language (`language`, the console's by default) and the button
layout. Delete it and the game writes it again at the next start. Every other setting is built into the NRO.

## Resolution

**1280x720 in handheld mode and docked** in this release: docked, the Switch scales it to the TV. 1920x1080 docked will
come once the game is optimised for it.

ReverseNX-RT is supported: the mode saved in its overlay ("Save current settings") is used from the game's start.

## Performance

In handheld mode the port asks the system for its official 460.8 MHz GPU mode, a standard performance configuration
of the console and not an overclock. The game targets 30 FPS, with drops in the heaviest scenes.

The technical notes of the port, with every problem found and how it was fixed, are in
[docs/gears-notes.md](docs/gears-notes.md).

## Overclocking

The port is made to run at the console's stock clocks **with no overclock**. These are the clocks it runs at by default:

<div align="center">

| Mode | CPU | GPU | Memory |
| --- | --- | --- | --- |
| Handheld | 1020 MHz | 460.8 MHz | 1331.2 MHz |
| Docked | 1020 MHz | 768 MHz | 1600 MHz |

</div>

**[GAMEPLAY USING THE DEFAULT CLOCKS](https://youtu.be/V791ANVDFxQ?si=GRXyp_niMtrxUuX9)**

> [!CAUTION]
> Overclocking pushes the console beyond what it was designed for and you do it at your own risk. An unstable memory
> overclock can corrupt the NAND or the SD card: make a backup first and test every change.

These guides explain how to do it:

- **[How to get 60 FPS](https://rentry.org/howtoget60fps)**: the tools you need (Horizon OC, Ultrahand, Status
  Monitor...) and how to set them up.
- **[Mariko guide](https://rentry.co/mariko)**: overclocking the Switch V2, Lite and OLED.
- **[Erista guide](https://rentry.co/erista)**: overclocking the original 2017 Switch.
- **[How to test stability](https://rentry.co/howtoteststability)**: how to check that your CPU, GPU and memory clocks
  are stable.

For this port:

- In Horizon OC, set the clocks with **Edit App Profile** while the game is running. The App ID is your forwarder's.
- Status Monitor shows the port's frame rate and resolution if SaltyNX is installed.

## How it works

- **The game's code is translated, not emulated.** [ReXGlue](https://github.com/rexglue/rexglue-sdk) translates every
  function of the game's program (`default.xex`, with title update 5 applied) to C++, which is then compiled for the
  Switch. ReXGlue also gives the game what it expects from an Xbox 360: its system, files, audio and controllers.
- **Its own renderer.** The port reads the commands the game sends to the GPU and draws the same frame with
  [reNut](https://github.com/masterspike52/reNut)'s renderer on deko3d, the Switch's native graphics API, with every fix
  and optimisation of the other Renut ports gathered in
  [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base).
- **Shaders made from your game.** The game's GPU programs are in its files; the installer page finds them and
  translates them for the Switch in your browser, so the first start only loads them.
- **Optimization.** The code is built with LTO and PGO, and the busiest game functions run as native code.

## Build

devkitA64 and libnx from [devkitPro](https://devkitpro.org), CMake, Ninja, Python, and your own copy of the game for the
code generator (its `default.xex` with title update 5 applied). The whole process is in
[docs/building.md](docs/building.md).

<div align="center">

| Folder | Contents |
| --- | --- |
| `app/` | The game: hooks, the renderer, audio, video, configuration, CMake project |
| `sdk/` | ReXGlue SDK with the Horizon layer |
| `shaders/` | XenosRecomp and the shader tools |
| `pgo-inplace/` | The profile for profile guided optimization |
| `tools/` | Code generation steps, build scripts, the movie packer |
| `docs/` | Documentation |

</div>

## Credits

- **Epic Games and Microsoft** — creators of Gears of War. This is an unofficial, fan-made port with no affiliation.
- **[ChanseyIsTheBest](https://github.com/ChanseyIsTheBest)** — [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base),
  the base this port is built on, its web installer and the media compression guide.
- **[masterspike52](https://github.com/masterspike52)** — [reNut](https://github.com/masterspike52/reNut), the renderer.
- **[Tom Clay](https://github.com/rexglue/rexglue-sdk)** — the ReXGlue SDK, built on the work of the
  **[Xenia](https://xenia.jp)** team.
- **[hedge-dev](https://github.com/hedge-dev/XenosRecomp)** — XenosRecomp, the Xenos shader translator.
- **[devkitPro](https://devkitpro.org) and [switchbrew](https://github.com/switchbrew/libnx)** — devkitA64, libnx and
  deko3d.
- The authors of the other Renut ports whose fixes the base carries, and the other libraries listed in
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Support

**[HERE](https://linktr.ee/stevensmods)** are my social media

If you enjoy my work and want to support me:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/stevenss)

## Legal

This is a community-made port made by StevensND and is free. Selling it isn't allowed: if you paid for it or for having
it installed, you were scammed.

No affiliation with Microsoft or Epic Games. "Gears of War" is a trademark of Microsoft Corporation. This repository
contains no assets from the original game. Users must provide their own legally obtained copy, and the installer page
makes the package from it on their own computer. Running homebrew requires custom firmware, which violates Nintendo's
ToS and can get a console banned — your call.

Source code is provided under the GPL-3.0 License (see [LICENSE](LICENSE)). The libraries it uses keep their own
licenses (see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)).
