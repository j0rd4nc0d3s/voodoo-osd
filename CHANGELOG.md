# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- The README in Spanish (Spain), French, German, Italian and Dutch (`README.es.md`, `README.fr.md`, `README.de.md`, `README.it.md`, `README.nl.md`), made with the help of AI and waiting for native speakers; the English one prevails. Terms are fixed in `docs/translations/GLOSSARY.md`.
- `tools/check-translations.sh`, run in CI: the six READMEs exist, share the line of languages and have working internal and relative links; each translation records the hash of the `README.md` it comes from, and an out-of-date one is a warning in pull requests and stops a release. A *Translation fix* issue form for corrections.

### Changed

- Compatibility: Driver also works on a Voodoo3 3000 PCI; Need for Speed IV and Turok are listed as not working yet.
- The Spanish summary at the end of `README.md` is replaced by `README.es.md`; every README starts with the same line of languages.

## [1.0.0] - 2026-12-09

The first stable release: the proxies of 0.3.0 plus `voodoo-osd.exe`, a configuration tool that installs them in a game folder and edits `glideovl.ini`, with game profiles, a live preview and the same validation as the DLLs. Tested on real hardware only on Windows 98 SE with a Voodoo2 SLI pair and `glide2x.dll`, with Driver, Need for Speed II SE and III, Quake II, Unreal Gold and Croc; `glide3x.dll`, the other cards and the other Windows versions only against a fake Glide or not at all.

### Added

- **`voodoo-osd.exe`, a configuration tool** (in the release zip). A classic Win32 window, no installer, nothing stays running; used on Windows 98 SE with the six games of the compatibility table and opened on Windows 11; written for Windows 95 to XP but those are not tested; fits 640x480; usable with the keyboard.
  - *Overlay* tab: every overlay option, the lines to show and the two hotkeys, with a live preview drawn by the same code as the game (same lines, same rectangles, the card's gamma).
  - *Capture* tab: benchmark recording, statistics, screenshots (gamma automatic or fixed, with a before/after sample) and the output folders, checked with the proxy's own rules; it warns when two keys clash.
  - *Install* tab: reads the game's `.exe` to see which Glide DLL it uses; shows what Install will do to each file before you press it; installs and uninstalls; keeps a list of the games installed in; shows the 3dfx cards of the system; advanced settings and buttons to open the log and output folders. It never overwrites or deletes a DLL that is not voodoo-osd (checked by the version resource), never touches the Windows folders and never overwrites a `glideovl.ini`.
  - Saving writes only the changed keys with `WritePrivateProfileStringA` (comments and unknown keys stay), makes a `.bak` first and checks that the file reads back as set. Installing a game writes `benchmarks_dir` / `screenshots_dir` pointing to `Benchmarks\<game>` and `Screenshots\<game>` under the tool's folder.
- Game profiles in the tool: a list at the top with one entry per game (which of our DLLs it has, and its folder) plus the template; choosing one edits that game's own `glideovl.ini`. *Add game...* adds a game installed by hand. The game edited last is remembered in `voodoo-osd.ini`.
- The tool's icon is the 3dfx logo, and the overlay preview is painted over a sample game picture and shows the overlay at a readable size by default (`tools/make-assets.py` makes both from `img/`).
- Croc: Legend of the Gobbos tested at 800x600, 60 Hz (Windows 98, Voodoo2 SLI), and real screenshots of Unreal Gold, Quake II and Croc in the README.
- `tools/check-ini.sh`: `glideovl.ini` and the README option table are checked against the option table of the code in CI.
- A version resource in `glide2x.dll` and `glide3x.dll` (product `voodoo-osd`, the release version and a description): it shows in the Windows file properties and lets the configuration tool tell our DLLs from the real ones before it replaces or deletes anything.

### Fixed

- Defaults did nothing when no `glideovl.ini` was open (for example the tool in a folder without one); it now always resets the controls, and with no file open the controls start at the defaults. For a game folder called `System`, `Bin`... the output folders are named after the folder above it too (`Unreal_Gold_System`), so two games do not share `Benchmarks\System`.

### Changed

- Every `glideovl.ini` option is described once, in a table (`src/options.c`) that the proxies and the tool share. No change in behaviour: a test keeps the 0.3.0 reading code and compares it option by option.
- A `benchmarks_dir` or `screenshots_dir` on a CD-ROM drive is refused when the folder is chosen (it was refused later, as not writable): the default folder is used and `glideovl.log` says why.

## [0.3.0] - 2026-12-09

Benchmark recording, screenshots, 1% and 0.1% lows and a new default screen. Tested on real hardware only on Windows 98 SE with a Voodoo2 SLI pair and `glide2x.dll`; `glide3x.dll`, the other cards, 32 bpp and FSAA only against a fake Glide or not at all.

### Fixed

- Voodoo2 boards were named `VOODOO` under Glide 2.x: their driver reports itself as a first generation Voodoo, so the model is now checked on the PCI bus.

### Added

- Screenshots (Alt+F1, `[screenshot]` in `glideovl.ini`): BMP or PNG with the card's gamma applied, 16 and 32 bpp, written by a second thread, without the overlay unless `include_overlay=1`.
- Processor model and approximate speed in `glideovl.log` and in benchmark summaries.
- Benchmark recording (Alt+F11, `[benchmark]` in `glideovl.ini`): a Fraps style frame time CSV and a text summary, with an on-screen countdown and `REC` indicator.
- Session statistics in `glideovl.log`: average FPS and frame time, 1% and 0.1% lows, best and worst second. `[stats] skip_seconds` leaves out intros and `show` puts the lows on screen.
- Frame times and FPS now come from `QueryPerformanceCounter` in microseconds.
- `[output] benchmarks_dir` and `screenshots_dir` in `glideovl.ini`: where benchmarks and screenshots are saved (default: `voodoo-osd\Benchmarks` and `voodoo-osd\Screenshots` next to the DLL). The folders are validated and created when the game starts.

### Changed

- Texture memory in use is now measured from the address ranges the game downloads to (including partial downloads), per TMU (`MEM 1.2/4 0.5/4MB`), instead of the highest address written.
- New default overlay: Glide version, card, `FPS`, `1% LOW`, `0.1%` and texture / frame buffer memory (`MEM`, formerly `TEX`), with the names in orange (`label_color`) and the values in white; the Glide version and card go at the bottom. Frame time is now optional.
- The session summary now starts after `skip_seconds`, replaces the 500 ms minimum and maximum with the best and worst second, and is rewritten if the game reopens its window.

## [0.2.0] - 2026-12-08

Adds `glide3x.dll` and support for every 3dfx card family. Tested on real hardware only with a Voodoo2 SLI pair and `glide2x.dll`; the other cards and `glide3x.dll` only against a fake Glide.

### Added

- `glide3x.dll`: a second proxy for Glide 3.x games, with the same overlay, `glideovl.ini` and log. It saves and restores the vertex layout too, and supports 32 bpp windows opened with `grSstWinOpenExt`. `[general] real_dll3` is its `real_dll`.
- When both proxies are loaded because one Glide runtime calls the other, only the layer the game uses counts and draws.
- Card identification for every 3dfx family under Glide 2.x: Voodoo, Voodoo Rush, Voodoo2, Banshee, Voodoo3 and Voodoo4/5, with the board in use when there are several. For Banshee and later the model comes from the PCI bus and no memory size is shown (their Glide 2.x runtime reports made-up figures).
- Export lists per card family (`exports/`), generated from the official drivers; `glide2x.dll` now exports their union. A function the installed driver lacks is a stub that returns 0, and `glideovl.log` names each one.
- Overlay options in `glideovl.ini`: `corner`, `margin`, `color` and a semi-transparent `background` (on by default).
- `[overlay] renderer = auto | glide | lfb`, with fallback to `lfb` if the Glide renderer cannot start.
- A/B mode (Shift+1, `ab_key`/`ab_shift`/`ab_alt` in `glideovl.ini`): switch between drawing the overlay and only measuring; `glideovl.log` records each stretch and the cost of the overlay in ms/frame and %.
- Self-test harness (`tools/selftest.sh`, run in CI): the proxy runs under Wine against a fake Glide of our own, checking forwarding, the drawn overlay and the `enabled=0` pass-through.

### Changed

- Each board keeps its own window and statistics, so the overlay follows `grSstSelect`; closing, reopening or restarting Glide starts clean.
- Automatic text size (`size=0`) now follows the resolution in whole multiples of the font: 200% from 720 lines.
- The overlay is now drawn with Glide's own untextured triangles instead of locking the frame buffer every frame; the previous method remains as `renderer=lfb`. The Glide state is saved and restored around the drawing, and no texture memory is used.
- `glideovl.log` now starts over when less than 8 KiB of its 32 KiB limit is free, so the results of a session are not cut off.

## [0.1.0] - 2026-12-07

First release: a Glide 2.x proxy with an on-screen overlay for Voodoo / Voodoo2 on Windows 98. Tested on Windows 98 with a pair of Voodoo2 12 MB cards in SLI: Unreal Gold and Quake II (800x600 and 1024x768 at 75 Hz) and Need for Speed III: Hot Pursuit (800x600 and 1024x768 at 60 Hz).

### Added

- Pass-through `glide2x.dll` proxy: loads the real Glide 2.x runtime by absolute path and forwards all 163 exports (size-limited `glideovl.log`, optional `glideovl.ini`).
- On-screen overlay (top-left): FPS, real Glide version, board type with total memory per board and SLI (`2X VOODOO2 12MB SLI`), texture memory used (highest address written) / total and frame buffer size. Configurable or disabled in `glideovl.ini`.
- Overlay: show/hide hotkey (Alt+R by default), average frame time and worst frame, resolution and refresh rate, system RAM in use/total, and a session summary (average/min/max FPS, worst frame) written to `glideovl.log` when the game closes.
- `FB used/total` (exact: color + aux buffers at the opened resolution; per board, i.e. halved in SLI) and a finer text size (`size=` in percent, 100 by default; 100 and 200 are the crisp sizes).
- Host-side unit tests of the overlay logic (`make test`).
- Repository scaffolding: community files, CI, CodeQL, OpenSSF Scorecard, workflow linting and a verifiable release workflow.

[Unreleased]: https://github.com/j0rd4nc0d3s/voodoo-osd/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/j0rd4nc0d3s/voodoo-osd/compare/v0.3.0...v1.0.0
[0.3.0]: https://github.com/j0rd4nc0d3s/voodoo-osd/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/j0rd4nc0d3s/voodoo-osd/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/j0rd4nc0d3s/voodoo-osd/releases/tag/v0.1.0
