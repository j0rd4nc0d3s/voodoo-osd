<h1 align="center">
  <img src="img/header.jpg" alt="voodoo-osd: on-screen stats overlay for 3dfx Glide games on Windows 9x" width="100%">
</h1>

<p align="center">
  <b>On-screen stats overlay, benchmarks and screenshots for 3dfx Glide 2.x and 3.x games on Windows 9x/ME</b><br>
  FPS · 1% lows · memory · Glide version · card and SLI — as drop-in <code>glide2x.dll</code> / <code>glide3x.dll</code>, no driver changes.
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/j0rd4nc0d3s/voodoo-osd?include_prereleases&sort=semver&display_name=tag&logo=github"></a>
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/github/license/j0rd4nc0d3s/voodoo-osd"></a>
  <img alt="Platform: Windows 9x / ME" src="https://img.shields.io/badge/platform-Windows%209x%20%2F%20ME-0078d4">
  <img alt="3dfx cards, Glide 2.x and 3.x" src="https://img.shields.io/badge/3dfx-Glide%202.x%20%2F%203.x-e2231a">
  <img alt="Version 1.0" src="https://img.shields.io/badge/version-1.0-brightgreen">
</p>

<p align="center">
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/ci.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml"><img alt="CodeQL" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/codeql.yml/badge.svg?branch=main"></a>
  <a href="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml"><img alt="Workflow lint" src="https://github.com/j0rd4nc0d3s/voodoo-osd/actions/workflows/workflow-lint.yml/badge.svg?branch=main"></a>
</p>

<p align="center">
  <a href="SECURITY.md"><img alt="Security policy" src="https://img.shields.io/badge/security-policy%20%2B%20private%20reporting-2ea44f?logo=github"></a>
  <a href=".github/dependabot.yml"><img alt="Dependabot: GitHub Actions" src="https://img.shields.io/badge/dependabot-actions%20updates-025e8c?logo=dependabot"></a>
  <img alt="Actions pinned by commit SHA" src="https://img.shields.io/badge/actions-pinned%20by%20SHA-2ea44f">
  <a href="https://scorecard.dev/viewer/?uri=github.com/j0rd4nc0d3s/voodoo-osd"><img alt="OpenSSF Scorecard" src="https://api.securityscorecards.dev/projects/github.com/j0rd4nc0d3s/voodoo-osd/badge"></a>
  <img alt="Signed build provenance and immutable releases" src="https://img.shields.io/badge/releases-attested%20%2B%20immutable-2ea44f">
</p>

> **Status: 1.0.** The latest version is on the [Releases page](https://github.com/j0rd4nc0d3s/voodoo-osd/releases). Real hardware testing covers Windows 98 SE with a Voodoo2 12 MB SLI pair and `glide2x.dll`, with six games; see [Compatibility](#compatibility). The configuration tool has been used on Windows 98 SE with those games, and it opens on Windows 11; Windows 95, ME, 2000 and XP are not tested. `glide3x.dll` and the other card families have only been tested against a fake Glide; see [Supported cards](#supported-cards). Results with other games and cards are welcome.

*(Resumen en español al final.)*

<p align="center">
  <img src="img/overlay-unreal.jpg" alt="The overlay in Unreal Gold: FPS, 1% and 0.1% lows, texture and frame buffer memory, Glide version and card, in the top left corner" width="100%">
  <br>
  <i>Unreal Gold at 1024x768 on a Voodoo2 SLI pair, saved with the screenshot key and <code>include_overlay=1</code>. The lows show <code>--</code> during the first 20 seconds.</i>
</p>

<p align="center">
  <img src="img/overlay-quake2.jpg" alt="Quake II with a minimal overlay in the top right corner: FPS, Glide version and card" width="49%">
  <img src="img/overlay-croc.jpg" alt="Croc with every line of the overlay in the top left corner: FPS, lows, memory, resolution, RAM, Glide version and card" width="49%">
  <br>
  <i>Left: Quake II (800x600), with only the FPS and info lines, in the top right corner (<code>corner=tr</code>). Right: Croc (800x600) with every line on. Same Voodoo2 SLI pair, same screenshot key.</i>
</p>

## Contents

[Features](#features) · [Cards](#supported-cards) · [Install](#installation) · [Configuration tool](#configuration-tool) · [Using it](#using-it) · [Performance](#performance-impact) · [Statistics](#session-statistics) · [Benchmarks](#benchmark-recording) · [Screenshots](#screenshots-and-gamma) · [Drawing](#how-the-overlay-is-drawn) · [Cost](#measuring-the-overlays-cost) · [Configuration](#configuration-glideovlini) · [Verify a download](#verifying-a-download) · [Compatibility](#compatibility) · [Building](#building) · [Security](#security) · [Español](#resumen-en-español)

## Features

- **Small:** proxies that forward every Glide call to the real DLL and draw 5×7 bitmap text in a corner of the screen just before each buffer swap, with Glide's own triangles. No C runtime, no FPU instructions in the proxy, no textures, and no frame-buffer lock for the overlay. Drawing has a [measured cost](#performance-impact).
- **Configuration tool:** `voodoo-osd.exe` installs the proxies in a game folder and edits `glideovl.ini` with a live preview of the overlay. Classic Win32 window, no installer, nothing stays running. See [below](#configuration-tool).
- **Safe by design:** loads the real Glide DLL only by absolute path, never touches the network, writes only its size-limited log next to the DLL and its own files in the [output folders](#output-folders), validates every value of its INI, and if anything it needs is missing it falls back to a pure pass-through.
- **What it shows:** FPS, 1% and 0.1% lows, texture and frame-buffer memory, real Glide version, card with its memory, SLI state or chip count and the board in use. Optionally frame time, resolution and system RAM.
- **Benchmarks:** a key records every frame time to a Fraps style CSV with a text summary.
- **Screenshots:** a key saves the frame as BMP or PNG, with the card's gamma applied so the picture is not darker than what the monitor showed.
- **Verifiable releases:** deterministic zip packaging, `SHA256SUMS`, GitHub build-provenance attestation, immutable GitHub releases.

How it works:

```
 game  ──►  glide2x.dll or glide3x.dll (voodoo-osd)  ──►  real DLL (C:\WINDOWS\SYSTEM)  ──►  3dfx card
                 │  forwards every export of every family's driver
                 └─ on grBufferSwap: time the frame, draw the overlay into the back buffer
```

## Supported cards

| Card | Glide 2.x | Glide 3.x | Tested |
|------|-----------|-----------|--------|
| Voodoo Graphics | yes | yes | fake Glide only |
| Voodoo Rush | yes | no driver DLL to check against | fake Glide only |
| Voodoo2, single | yes | yes | fake Glide only |
| Voodoo2, SLI | yes | yes | **real hardware** with `glide2x.dll`; `glide3x.dll` fake Glide only |
| Two Voodoo2 without SLI | yes | yes | fake Glide only |
| Banshee | yes | yes | fake Glide only |
| Voodoo3 | yes | yes | fake Glide only |
| Voodoo4 / Voodoo5 | yes | yes | fake Glide only |

Glide 1.x (`glide.dll`) is not supported. Details, special cases (32 bpp, FSAA, OpenGL games, Windows 2000/XP) and the test matrix are in [docs/HARDWARE.md](docs/HARDWARE.md).

### Limitations

- **32 bpp (Voodoo4/5):** `renderer=lfb` draws nothing; it only writes 16 bpp RGB565. Use the default renderer.
- **FSAA (Voodoo4/5):** `renderer=lfb` is turned off when `FX_GLIDE_AA_SAMPLE` is above 1. FSAA enabled only from the driver's control panel is **not detected**: do not use `lfb` with it.
- **Banshee and later with Glide 2.x:** no memory size or chip count is shown (the driver does not report real ones).

## Requirements

- Windows 95/98/ME (2000/XP may work if the 3dfx driver provides Glide; not tested)
- A 3dfx card with its Glide driver installed
- A game that uses Glide 2.x (`glide2x.dll`) or Glide 3.x (`glide3x.dll`)

## Installation

1. Download the release zip and **verify it** (see [below](#verifying-a-download)).
2. Install it **with the [configuration tool](#configuration-tool)** (recommended) or **by hand**:

   **With the tool.** Unzip the whole folder somewhere of your own, for example `C:\Software\voodoo-osd` (not `C:\WINDOWS`), open `voodoo-osd.exe`, go to the *Install* tab, choose the game's `.exe` and press *Install*. The tool reads which Glide DLL the game uses, shows what it will do to each file before you press the button, and copies `glide2x.dll` and/or `glide3x.dll` and a `glideovl.ini` to the game folder.

   **By hand.** Copy `glideovl.ini` into the **game's own folder**, next to the game's `.exe` (for some games that is a `System` subfolder, e.g. Unreal Gold), plus the DLL the game uses:
   - `glide2x.dll` for Glide 2.x games (most Glide games);
   - `glide3x.dll` for Glide 3.x games.

   If you do not know which, copy both: the one the game does not load does nothing.
3. Start the game. The overlay appears in the corner you chose (top left by default; see `corner` [below](#configuration-glideovlini)). `glideovl.log` says which API is active (`api: glide2x` or `api: glide3x`).

> **Never replace the DLLs in `C:\WINDOWS\SYSTEM`.** Those are the real driver runtime, and the proxies need them. Only ever place the proxies in the game folder. The tool refuses to.

> **A game that already has its own `glide2x.dll` in its folder** (some do): the tool stops and tells you, because that file is not voodoo-osd and it never replaces or deletes a file that is not its own. Move the game's DLL away by hand first; then point `real_dll` (or `real_dll3`) in `glideovl.ini` to it if you want the proxy to use that one instead of the one in `C:\WINDOWS\SYSTEM`.

### Uninstallation

With the tool: *Install* tab, *Uninstall* (it asks before deleting `glideovl.ini` and `glideovl.log`, and never touches your benchmarks and screenshots). By hand: delete `glide2x.dll`, `glide3x.dll`, `glideovl.ini`, `glideovl.log` and the `voodoo-osd` folder from the game folder (and your own [output folders](#output-folders), if you set any). Nothing else is modified.

## Configuration tool

<p align="center">
  <img src="img/tool-overlay.png" alt="voodoo-osd.exe, Overlay tab: the options on the left and a live preview of the overlay on the right" width="49%">
  <img src="img/tool-capture.png" alt="voodoo-osd.exe, Capture tab: benchmark recording, screenshots with a gamma sample, and the folders" width="49%">
  <br>
  <i>The Overlay and Capture tabs (running under Wine; the window is about 600x430 pixels and has the classic Windows look).</i>
</p>

`voodoo-osd.exe` is a normal program: copy it next to the DLLs, open it, change things, close it. **Nothing stays running**, and the proxies still read only `glideovl.ini`. It needs no installer, no other files and no network; it is written for Windows 95, 98, ME, 2000 and XP (only the Win32 ANSI functions of Windows 95; **tested on Windows 98 SE, where it was used to set up the games in the [compatibility table](#compatibility), and it opens on Windows 11; the other versions are not tested**) and fits a 640x480 screen; everything can be done with the keyboard.

- **Profile** (top): one entry per game, as in dgVoodoo, plus the *Template* (the `glideovl.ini` next to the tool, used for new games). Each entry shows the game, which of our DLLs are installed in its folder, and the folder; choosing it loads **that game's own `glideovl.ini`**. A game joins the list when you install it with the tool, or with *Add game...* (pick its `glideovl.ini`, for games you installed by hand). The tool remembers the game you were editing; the list is kept in `voodoo-osd.ini` next to the tool, so you can keep it in one folder (for example `C:\Soft\voodoo-osd`) and manage all your games from there. Only a file named `glideovl.ini` can be edited.
- **Overlay:** enabled, start visible, renderer, size, corner, margin, colors, background, the show/hide and A/B keys and the lines to show, with a **live preview** drawn by the same code that draws the overlay in the game, with realistic sample numbers, at 640x480, 800x600, 1024x768...
- **Capture:** benchmark recording (key, buffer, files kept), statistics left out at the start, screenshots (key, format, gamma automatic or fixed with a slider and a strip showing the frame buffer before and after the gamma) and the folders where benchmarks and screenshots go. A folder is checked with the proxy's own rules (local drive; no network, CD-ROM, `..`, device names or Windows folders).
- **Install:** the game's `.exe` tells which DLL it uses; a table shows what *Install* will do to each file before you press it (copy, replace an older voodoo-osd DLL, keep, or blocked); *Uninstall*; the games it installed in; the 3dfx cards found in the system; advanced settings (`log`, `real_dll`, `real_dll3`) and buttons to open `glideovl.log` and the output folders.
- **About:** version, license, notices and the address of this project.

**Benchmarks and screenshots, one folder per game.** When the tool installs a game it writes the full paths `benchmarks_dir` and `screenshots_dir` into that game's `glideovl.ini`: `Benchmarks\<game>` and `Screenshots\<game>` under the tool's own folder (`<game>` is the name of the game's folder; for a folder called `System`, `Bin`... the one above it is added too, e.g. `Unreal_Gold_System`, so two games do not share a folder). Everything you record ends up in one place, organised by game, instead of in many `voodoo-osd` folders. If you move the tool, edit the paths on the *Capture* tab. Without the tool the files go to `voodoo-osd\` inside the game folder, as before.

**What it touches, and what it never does.** It writes the `glideovl.ini` you chose (only the keys you changed, with `WritePrivateProfileStringA`, so your comments and unknown keys stay; it makes a `glideovl.ini.bak` before the first write and checks that the file reads back as set), its own `voodoo-osd.ini` (the list of games) and, when you press *Install*, the DLLs and a new `glideovl.ini` in the game folder. A DLL is "ours" only if its version resource says so; it never overwrites or deletes any other file, never touches `C:\WINDOWS` or its `SYSTEM` folder and never overwrites an existing `glideovl.ini`. If a file that is not ours is in the way, it stops and nothing at all is changed. The rules are in [CLAUDE.md](CLAUDE.md) and [SECURITY.md](SECURITY.md); how it works, in [docs/TOOL.md](docs/TOOL.md).

## Using it

| Key | Action |
|-----|--------|
| **Alt + R** | Show / hide the overlay (any Alt key; configurable) |
| **Alt + F11** | Start / stop a [benchmark recording](#benchmark-recording) |
| **Alt + F1** | Save a [screenshot](#screenshots-and-gamma) |
| **Shift + 1** | A/B mode: switch between *overlay drawn* and *measure only* ([cost](#measuring-the-overlays-cost)) |

The games receive these keys too. A hidden overlay draws nothing except the short `REC` and `SHOT SAVED` indicators.

What is on screen by default, with the names in orange and the values in white:

```
FPS      78.0               frames per second, updated every half second
1% LOW   60.8               slowest 1% of the frames, since the session started
0.1%     44.2               slowest 0.1%
MEM 1.2/4 0.5/4MB FB 3.0/4MB   texture memory used / total of each TMU, frame buffer used / total (per board)
GLIDE 2.56.0.2105           version of the real Glide DLL
2X VOODOO2 12MB SLI         card, memory of ONE board, SLI on/off ("2X" = two boards in SLI)
```

Optional lines: `FRAME 11.06 MS` (average frame time), the resolution (`1024X768 60HZ`) and system `RAM`. Averages and extremes are not drawn: they are in the log and in benchmark summaries.

Notes:

- **SLI:** textures are duplicated on both boards, so the texture total is that of one board (8 MB on a 12 MB Voodoo2). The frame buffer is split between the boards, so each one holds half of it.
- **Texture "used"** is the memory the game has written to since the window opened, following each download and its address range, per TMU. Glide has no call to free texture memory, so the figure does not go down when a game reuses it. Textures loaded through Glide's `gu` utility functions are not seen. Palettes and NCC tables (`grTexDownloadTable`) do not take texture memory. On cards with unified memory only the total used is shown. **Frame buffer used is exact** (buffers × width × height × 2 bytes).
- The processor model and its approximate speed go to `glideovl.log` and to benchmark summaries.
- Times come from `QueryPerformanceCounter`, in microseconds. Without it, frame times fall back to millisecond-counted averages, and the lows, A/B mode and benchmark recording are not available.
- `1% LOW` and `0.1%` show `--` for the first `skip_seconds` (20) of the [session](#session-statistics).
- Session statistics are written to `glideovl.log` when the game closes ([details](#session-statistics)).

If something looks wrong, open `glideovl.log` (next to the DLL). A healthy start looks like this:

```
voodoo-osd proxy starting, version 0.3.0
api: glide2x
real glide2x: C:\WINDOWS\SYSTEM\glide2x.dll
missing export (stub returns 0): __grGetSipValues@12
exports forwarded: 163
exports missing: 1
overlay: renderer glide
overlay: hooks installed
overlay: window open, width 1024
overlay: window open, height 768
overlay: card 2X VOODOO2 12MB SLI
```

A "missing" export is one that your card's driver does not have and another family's does. The proxy provides a stub that returns 0 and the log names it; this is normal.

## Performance impact

**Drawing the overlay is not free, and the cost grows with the amount of text.** Counting and timing frames costs next to nothing; the price is drawing the characters, every frame.

**With the default screen, expect about 0.6 to 0.7 ms per frame (3 to 4%)** on a system like the one below:

| Game | Overlay on screen | Frame time, compared with not drawing |
|---|---|---|
| Unreal Gold, 1024x768 | default, 6 lines (about 800 triangles) | +0.63 ms (+4.0%) |
| Driver, 800x600 | default, 6 lines | +0.70 ms (+3.3%) |
| Unreal Gold, 1024x768 | 3 lines (earlier layout, about 440 triangles) | about +0.3 ms (+2%) |
| Unreal Gold, 1024x768 | 9 lines (earlier layout, about 1500 triangles) | about +1.4 ms (+10%) |
| any | nothing (measure only, or hidden with Alt + R) | reference |

These are estimates: within one session, stretches of play differ from each other by more than the cost being measured. Turn lines off in `glideovl.ini` to make the overlay cheaper, or hide it with **Alt + R** to measure a game without any drawing cost (recording and statistics keep working, and only the `REC` indicator is drawn while recording).

The cost also depends on the scene: in heavy ones the time spent drawing the overlay has been seen to rise to several milliseconds, probably because the card is behind. Check your own game with the A/B mode.

Test system (one machine, two games: take the figures as a guide, not a guarantee):

| | |
|---|---|
| Motherboard | Gigabyte GA-8IPE1000-G (rev. 4.x), BIOS F5 |
| CPU | Intel Pentium 4 3.0E (Prescott) |
| Memory | 2 x 512 MB Kingston DDR400, dual channel |
| 3D | 2 x Creative 3D Blaster Voodoo2 12 MB PCI in SLI, Glide 2.56.0.2105 |
| 2D | NVIDIA GeForce 6600 GT 128 MB AGP 8x |
| Sound | Sound Blaster Live! CT4830 |
| System | Windows 98 SE (4.10.2222 A) |
| Games | Unreal Gold and Driver, vsync off, development builds after 0.2.0 |

The runs were played by hand, not replayed from a demo, so the differences are approximate. A slower processor should pay more milliseconds; that has not been measured. To measure your own system, use the [A/B mode](#measuring-the-overlays-cost).

## Session statistics

Measured from `[stats] skip_seconds` (20 by default) after the first frame, to leave out logos and intros. `glideovl.log` gets, each time a window closes (the last block is the whole session):

- average FPS and frame time, worst frame;
- **1% low** and **0.1% low**: the average FPS of the slowest 1% (0.1%) of the frames. Other tools may define these as percentiles, so compare like with like;
- **best** and **worst second**: FPS over consecutive one-second stretches.

Frames of one second or more (level loads, Alt+Tab) are left out. Frame times are kept in a fixed-size histogram (steps of 0.02 ms below 20 ms, 0.1 ms below 100 ms, 2 ms above), which bounds the precision of the lows. A session shorter than `skip_seconds` writes no statistics. Menus and loading screens count like the rest: to measure one stretch of a game, a [benchmark recording](#benchmark-recording) is the tool.

`[stats] show` (on by default) puts `1% LOW` and `0.1%` on the overlay.

## Benchmark recording

Press **Alt + F11**: `REC IN 2` counts down (so the key press itself is not measured), then `REC 0:12` shows the elapsed time. Press it again to stop; closing the game also stops. A press during the countdown cancels. The indicator shows even with the overlay hidden.

Two files appear in the [benchmarks folder](#output-folders), then `BENCH SAVED` (or `BENCH NOT SAVED`; `glideovl.log` says why):

- `<game>_<date>_<time>_frametimes.csv`, in the format of Fraps: `Frame, Time (ms)`, with the time accumulated since the start;
- `<game>_<date>_<time>_summary.txt`: game, Glide, card, resolution, processor, Windows version, duration, frames, averages, 1% and 0.1% lows, best and worst second.

Frame times are kept in memory while recording and written at the end, so the disk does not disturb the run; the game pauses briefly while they are written. Frames of a second or more (loads) stay in the CSV but are left out of the averages and lows.

**Analysing the CSV:** the time of each frame is the difference between consecutive rows. In a spreadsheet, add a column `=B3-B2`, then plot it or average it. Programs that read Fraps frametimes files, such as FRAFS Bench Viewer, are expected to open it as it is (not yet verified).

## Screenshots and gamma

**Alt + F1** saves the next frame to the [screenshots folder](#output-folders) as `<game>_<date>_<time>.bmp` (or `.png`), then `SHOT SAVED` appears. That notice is never in the picture, and by default neither is the overlay (`include_overlay=1` keeps it). Print Screen is not used: Windows 9x does not report it reliably. The game receives the key too: if it clashes with one of yours, choose another with `[screenshot] key`.

The game only pauses while the frame buffer is read into memory; converting and writing happen in a second thread. One picture at a time: a key press while the previous one is being written is ignored.

**Why gamma matters.** A 3dfx card keeps colors in the frame buffer without gamma correction and applies it on the way to the monitor, so a raw copy looks darker than what you saw. The picture gets the same correction:

| `[screenshot] gamma` | Applied |
|---|---|
| `auto` (default) | What the game set last (`grGammaCorrectionValue`; Glide 3: `guGammaCorrectionRGB` or a loaded table). Otherwise the driver's setting (`SSTV2_GAMMA`, `SST_GAMMA`, `SSTH3_RGAMMA`/`GGAMMA`/`BGAMMA`, from the environment or the registry). Otherwise 1.3 |
| `1.0` | Nothing: the frame buffer as it is |
| `1.0` to `3.0` | That value |

On Voodoo2 the driver scales the game's value by your setting divided by 1.3, and on Voodoo Graphics your setting replaces it; `auto` does the same. `glideovl.log` says which value each picture got. Gamma or brightness set outside Glide (monitor, desktop) is not in the picture.

Limits: with 16 bit color, 5 and 6 bit channels are expanded to 8 bits; the extra filtering the Voodoo applies to its video output is not reproduced. 32 bpp (Voodoo4/5) is read with a frame buffer lock. Pictures have been taken on real hardware with a Voodoo2 SLI pair at 16 bit color (Unreal Gold and Driver), where reading the frame buffer causes a short, noticeable pause. Voodoo4/5, 32 bpp and antialiasing (FSAA) have not been tested on real cards. A game closed while a picture is being written without shutting Glide down may leave it incomplete.

## How the overlay is drawn

Up to v0.1.0 the text was written straight into the back buffer with `grLfbLock`. A lock waits until the card has finished its queue, **every frame**, so the overlay disturbed the very frame rate it was measuring; the LFB is also troublesome with 32 bpp and FSAA on VSA-100 boards (Voodoo4/5).

Now the default renderer (`renderer=glide`) draws the text as untextured triangles with iterated color:

- No texture memory is used and nothing is uploaded: the game's textures are not touched.
- The whole Glide state is saved with `grGlideGetState` and restored with `grGlideSetState` around the drawing. The overlay also sets its own coordinate origin, so it lands in the same corner whatever the game chose with `grSstOrigin`.
- Neighbouring font pixels are merged into rectangles, built only when the text changes (twice a second). At most 1536 text rectangles per frame, so **never more than 6144 triangles**: without background each rectangle is drawn twice (shadow and text), with background once, plus two triangles for the box. No memory is allocated.
- Glide wants the vertex coordinates as `float`; the proxy builds them with integer code, so it never touches the FPU control word or stack.

`renderer=lfb` keeps the old method. Compare them with the [A/B mode](#measuring-the-overlays-cost) below. If the real `glide2x.dll` lacks something the Glide renderer needs, the LFB one is used and `glideovl.log` says so; if neither can work, the proxy only forwards.

## Measuring the overlay's cost

**Shift + 1** switches between *overlay drawn* and *measure only*: frames are still counted and timed, but nothing is drawn (there is no on-screen indicator, because drawing one would cost what is being measured). Once you have used it, `glideovl.log` gets one line per stretch and, when the game closes, the comparison. An example of the format (illustrative numbers):

```
ab segment 1 (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab segment 2 (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab total (overlay): 30.0 s, 1650 frames, fps 55.0, frame ms avg 18.18 worst 41.2
ab total (measure only): 30.0 s, 1710 frames, fps 57.0, frame ms avg 17.54 worst 39.8
ab overlay cost: +0.64 ms/frame (+3.6% frame time)
```

The percentage is the extra frame time relative to *measure only*.

For numbers you can trust:

- **Turn vsync off** (for Glide: `SET FX_GLIDE_SWAPINTERVAL=0` in `C:\AUTOEXEC.BAT`, then reboot; also the game's own option). With vsync the frame time moves in refresh steps, so the cost looks like zero or like a whole step. The log adds a note when the game itself asks to wait.
- Use something **repeatable** (a timedemo or a replay). Run the same demo once drawn and once in measure-only mode, pressing Shift + 1 between runs, not in the middle of one.
- The log also times whatever happens between runs (menus, console), and those frames are much cheaper or dearer than the demo's. If the game reports its own timedemo FPS, **compare those two figures**; otherwise switch modes right before and after the part you repeat and compare the `ab segment` lines.
- Gaps of 1 second or more (level loads, Alt+Tab) are left out.
- It measures the cost of **drawing**. The proxy still counts and forwards in both modes; to compare with no proxy at all, remove the DLL and use the game's own timedemo figure.
- The comparison covers one Glide window: a game that reopens it (resolution change) starts a new one. Hiding the overlay with Alt + R also counts as *not drawn*.

## Configuration (`glideovl.ini`)

All keys are optional. The file is read once, when the game starts. The [configuration tool](#configuration-tool) edits it for you; this is the full list.

| Section / key | Default | Meaning |
|---------------|---------|---------|
| `[general] log` | `1` | Write `glideovl.log` (never larger than 32 KiB) |
| `[general] real_dll` | *(system dir)* | Absolute path to the real `glide2x.dll`. Validated: `X:\…\*.dll`, no `..` |
| `[general] real_dll3` | *(system dir)* | The same for the real `glide3x.dll` |
| `[output] benchmarks_dir` | `voodoo-osd\Benchmarks` | Where benchmarks are saved ([rules](#output-folders)) |
| `[output] screenshots_dir` | `voodoo-osd\Screenshots` | Where screenshots are saved |
| `[stats] skip_seconds` | `20` | Seconds ignored at the start by the [session statistics](#session-statistics), 0–600 |
| `[stats] show` | `1` | Overlay lines `1% LOW` and `0.1%` |
| `[benchmark] key` · `alt` | `F11` · `1` | [Recording](#benchmark-recording) hotkey, as `hotkey_key` and `hotkey_alt`; `none` disables it |
| `[benchmark] max_frames` | `100000` | Size of the recording buffer, 1000–500000 |
| `[benchmark] max_files` | `100` | Recordings kept in the folder before new ones are refused, 1–999 |
| `[screenshot] key` · `alt` | `F1` · `1` | [Screenshot](#screenshots-and-gamma) hotkey; `none` disables it |
| `[screenshot] format` | `bmp` | `bmp` or `png` |
| `[screenshot] gamma` | `auto` | `auto` or `1.0`–`3.0` |
| `[screenshot] include_overlay` | `0` | `1` = keep the overlay in the picture |
| `[overlay] enabled` | `1` | `0` = pure pass-through, nothing is hooked or drawn |
| `[overlay] renderer` | `auto` | `glide` (triangles), `lfb` (frame-buffer lock) or `auto` = `glide` ([details](#how-the-overlay-is-drawn)) |
| `[overlay] size` | `0` | Text size in percent of the 5×7 font, 100–400. `0` = automatic by screen height: 100 up to 719 lines, 200 from 720, 300 from 1080. Whole multiples (100, 200, 300, 400) are the crisp sizes |
| `[overlay] corner` | `tl` | `tl`, `tr`, `bl`, `br`: top/bottom, left/right |
| `[overlay] margin` | `2` | Pixels between the overlay and the two screen edges, 0–64 |
| `[overlay] color` | `white` | Color of the values: `white`, `green`, `yellow`, `cyan`, `orange`, `magenta` |
| `[overlay] label_color` | `3dfx` | Color of the names: `3dfx` (the orange of the logo) or one of the above |
| `[overlay] background` | `1` | Semi-transparent black box behind the text (`lfb` darkens every other pixel); `0` = text with a shadow instead |
| `[overlay] start_visible` | `1` | `0` = start hidden (use the hotkey to show it) |
| `[overlay] hotkey_key` | `R` | A letter, a digit, `F1`…`F12`, or `none` to disable the hotkey |
| `[overlay] hotkey_alt` | `1` | `1` = either Alt key, `2` = left Alt only (Windows 9x may not tell them apart), `0` = the key alone |
| `[overlay] ab_key` · `ab_shift` · `ab_alt` | `1` · `1` · `0` | A/B mode hotkey: key (as `hotkey_key`), require Shift, require Alt (as `hotkey_alt`). The game receives the keys too |
| `[overlay] fps` · `info` · `memory` | `1` | FPS; Glide version and card; texture and frame-buffer memory |
| `[overlay] frametime` · `resolution` · `ram` | `0` | Optional lines; each one [costs drawing time](#performance-impact) |

### Output folders

Benchmarks and screenshots are saved in two folders, by default inside `voodoo-osd\` next to the DLL. They are created when the game starts, unless `enabled=0`.

A folder of your own must be:

- a full path on a local drive, below its root (`C:\3dfx\Shots`, not `C:\`);
- not a network path (`\\server\share`) or a mapped network drive;
- plain ASCII, at most 179 characters, without `..`, device names (`CON`, `NUL`, `COM1`…) or names ending in a dot or a space;
- outside the Windows and system folders;
- existing or creatable, and writable.

Otherwise the default is used and `glideovl.log` says why. Apart from its log, the proxy writes nowhere else. File names are chosen by the program, an existing file is never overwritten, and nothing is written if the disk is nearly full.

## Verifying a download

Every release ships `SHA256SUMS` and a signed build-provenance attestation produced by GitHub Actions.

```sh
# 1. Checksums (run in the folder with the zip and SHA256SUMS)
sha256sum -c SHA256SUMS

# 2. Provenance: proves the zip was built from this repository by its release workflow
gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd
```

Releases are immutable: once published, their assets and tag cannot be changed. `gh release verify <tag> --repo j0rd4nc0d3s/voodoo-osd` checks that too.

### Antivirus false positives

A proxy DLL that is loaded by a game and forwards calls to another DLL is, by design, the same technique that some malware uses. Antivirus products may flag it heuristically. This project is open source, makes no network connections and writes only its log next to the DLL and its files in the [output folders](#output-folders). **Because of that ambiguity, only use files that you downloaded from this repository's Releases page and verified as above.** Do not trust copies from other sites.

## Compatibility

| Game | Card(s) | Windows | Works? | Notes |
|------|---------|---------|--------|-------|
| Driver | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Works | Tested at 800×600 and 1024×768, 75 Hz |
| Need for Speed II SE | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Works | Tested at 640×480, 60 Hz |
| Need for Speed III: Hot Pursuit | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Works | Tested at 800×600 and 1024×768, 60 Hz |
| Quake II (Glide renderer) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Works | Tested at 800×600 and 1024×768, 75 Hz |
| Unreal Gold (Glide renderer) | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Works | Tested at 800×600 and 1024×768, 75 Hz |
| Croc: Legend of the Gobbos | 2× Voodoo2 12 MB, SLI | Windows 98 | ✅ Works | Tested at 800×600, 60 Hz |

Report results with the *Game compatibility* issue form.

## Building

See [CONTRIBUTING.md](CONTRIBUTING.md): Open Watcom 2.0 on Linux/WSL, `make CPU=6r all dist` (i686) or `CPU=5r` (i586; the two proxies and `voodoo-osd.exe`), `make test` for the host-side unit tests; `tools/selftest.sh` runs the proxies and the tool under Wine. Releases are described in [docs/RELEASING.md](docs/RELEASING.md).

## Security

The DLL lives inside the process of a game, so it is written defensively (bounded strings, validated configuration, absolute DLL paths, no network). The configuration tool follows its own [rules](CLAUDE.md): it only touches the files named above, verifies a DLL by its version resource before replacing or deleting it, validates every path (also those it reads back from its own list), reads game executables with bounds checked and has no network code. CI runs CodeQL, `cppcheck`, an OpenSSF Scorecard analysis and linting of the workflows; every GitHub Action is pinned by commit SHA and kept up to date by Dependabot. To report a vulnerability, **do not open a public issue**: see [SECURITY.md](SECURITY.md).

## License

[MIT](LICENSE). Third-party notices: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

*3dfx, Voodoo and Glide are trademarks of their respective owners. This is an independent, unofficial project, not affiliated with or endorsed by them; the names are used only to say which hardware and API it works with.*

---

## Resumen en español

`voodoo-osd` son dos DLL proxy (`glide2x.dll` y `glide3x.dll`) para Windows 9x/ME que muestran un overlay con FPS, 1 % y 0,1 % low, memoria de texturas y de framebuffer, versión de Glide y tarjeta (de Voodoo a Voodoo5, memoria, SLI o número de chips), y opcionalmente tiempo de frame, resolución y RAM, en juegos con Glide 2.x o 3.x. Solo la Voodoo2 SLI con Glide 2.x está probada en hardware real. También graba benchmarks y guarda capturas. **Estado: 1.0; la última versión está en la [página de Releases](https://github.com/j0rd4nc0d3s/voodoo-osd/releases).**

- **Herramienta de configuración:** `voodoo-osd.exe` (en el mismo zip) se abre, se configura y se cierra; no queda nada residente. Tiene un desplegable de perfiles, uno por juego (como dgVoodoo), que muestra qué DLL tiene instalada cada uno y carga el `glideovl.ini` propio de ese juego; la lista se guarda en `voodoo-osd.ini` junto a la herramienta. Instala los proxies en la carpeta de un juego (lee el `.exe` para saber si usa `glide2x.dll` o `glide3x.dll`, y muestra qué hará con cada fichero antes de pulsar *Install*), edita `glideovl.ini` con una vista previa del overlay y guarda benchmarks y capturas en carpetas por juego dentro de su propia carpeta. Nunca sobrescribe ni borra un fichero que no sea suyo (comprueba el recurso de versión de las DLL) y nunca toca `C:\WINDOWS\SYSTEM`. Está escrita para Windows 95/98/ME/2000/XP (solo API Win32 ANSI de Windows 95; probada en Windows 98 SE, donde se usó para preparar los juegos de la tabla de compatibilidad, y abre en Windows 11; el resto de versiones no están probadas) y no usa red.
- **Instalación:** con la herramienta (pestaña *Install*: elige el `.exe` del juego y pulsa *Install*), o a mano: copia `glideovl.ini` y la DLL que use el juego (`glide2x.dll` o `glide3x.dll`; si no lo sabes, las dos) a la carpeta del juego, junto al `.exe`. **Nunca** sustituyas las DLL de `C:\WINDOWS\SYSTEM`. Si el juego ya trae su propia `glide2x.dll`, la herramienta se detiene y te lo dice: apártala a mano antes.
- **Uso:** **Alt + R** muestra u oculta el overlay, **Alt + F11** graba un benchmark, **Alt + F1** guarda una captura (con la corrección de gamma de la tarjeta) y **Shift + 1** compara con y sin dibujarlo (el coste queda en `glideovl.log`). Todo se configura con la herramienta o en `glideovl.ini` (qué líneas, tamaño, esquina, color y fondo del texto, el método de dibujado, la tecla, o `enabled=0` para desactivarlo).
- **Carpetas de salida:** `[output] benchmarks_dir` y `screenshots_dir` (por defecto, dentro de `voodoo-osd\` junto a la DLL; si instalas con la herramienta, `Benchmarks\<juego>` y `Screenshots\<juego>` junto a `voodoo-osd.exe`, así no hay carpetas sueltas por todos los juegos). Rutas completas en un disco local; si no son válidas se usan las de por defecto y `glideovl.log` dice por qué.
- **Desinstalación:** con la herramienta (pestaña *Install*, *Uninstall*; pregunta antes de borrar `glideovl.ini` y `glideovl.log`, y no toca tus benchmarks ni capturas) o a mano: borra esos ficheros (y `glideovl.log` y la carpeta `voodoo-osd`) de la carpeta del juego.
- **Rendimiento:** dibujar el overlay tiene un coste que crece con el texto. En el [equipo de prueba](#performance-impact) (Voodoo2 SLI; Unreal Gold y Driver), con la pantalla por defecto, unos 0,6 a 0,7 ms por frame (3 a 4 %). Activar más líneas cuesta más, y para no pagar nada puedes ocultarlo con **Alt + R**.
- **Verificación:** `sha256sum -c SHA256SUMS` y `gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd`. Descarga solo desde la página de Releases: una DLL proxy puede dar falsos positivos en el antivirus, y la verificación es la forma de comprobar que el fichero es el legítimo.
