# Cards, special cases and testing

## How the card is identified

| API | Source | What the line shows |
|-----|--------|---------------------|
| Glide 2.x, Voodoo Graphics / Rush / Voodoo2 | `grSstQueryHardware` (type, frame buffer and TMU memory, SLI, number of boards) | `VOODOO 4MB SLI OFF`, `VOODOO RUSH 6MB`, `2X VOODOO2 12MB SLI` |
| Glide 2.x, Voodoo2 | The PCI device ID (`121A:0002`), because its driver tells Glide 2.x games it is a first generation Voodoo; with a Voodoo also installed, the driver version decides | `VOODOO2 …`; `VOODOO …` if the registry has no Voodoo2 |
| Glide 2.x, Banshee and later (driver 2.6x) | The PCI device ID in the registry (read only), because this runtime presents itself as a first generation Voodoo with made-up memory sizes | `BANSHEE UMA`, `VOODOO3 UMA`, `VOODOO4/5 UMA`; `BANSHEE OR LATER UMA` if the registry names none or several |
| Glide 3.x | `grGetString(GR_HARDWARE)` and `grGet` once a window is open; everything is also written to `glideovl.log` | `VOODOO3 16MB UMA`, `VOODOO4/5 2 CHIPS 32MB/CHIP UMA` |

With two or more boards the line ends in `BOARD n/m`, and each board keeps its own statistics, so the overlay follows `grSstSelect` (Glide 3: `grSelectContext`). On unified memory cards the `MEM` and `FB` figures have no total.

## Special cases

- **`glide2x.dll` that wraps `glide3x.dll`** (reported for Voodoo4/5 drivers): if both proxies end up loaded, a counter shared by the process makes the inner one only forward. The overlay is drawn by the layer the game calls. Verified only with the fake wrapper; the drivers used to build the export lists did not contain such a wrapper.
- **32 bpp and FSAA (VSA-100):** use the default `glide` renderer. `renderer=lfb` only writes plain RGB565: it draws nothing in a 32 bpp window or when `FX_GLIDE_AA_SAMPLE` is above 1. FSAA forced only from the driver's control panel is not detected, so do not use `lfb` with it.
- **Voodoo Rush in a window:** the screen size is read again twice a second.
- **Resolution changes and Glide restarts** (`grSstWinClose`/`grSstWinOpen`, `grGlideShutdown`/`grGlideInit`) start the window statistics from zero. Drawing the overlay allocates no memory; the benchmark buffer is reserved when the game starts and the screenshot buffer when a window opens.
- **Windows 2000 / XP:** the proxy uses only Win32 calls that exist there, and takes the real DLL from `system32`. It needs a 3dfx driver that provides Glide, and write access to the game folder for the log. The registry fallback lists every 3dfx card ever installed, not only the present one. Not tested.

## OpenGL games that run on Glide

Windows looks for a DLL in the application's folder before the system folder, also when the one asking for it is a system DLL, unless that DLL is already loaded or the caller uses a different search order. So:

- A **MiniGL** (`opengl32.dll` or `3dfxgl.dll` in the game folder) that loads `glide2x.dll` or `glide3x.dll` by name should get the proxy placed next to the game.
- The **Voodoo3 / Voodoo4/5 OpenGL ICD** is built on Glide 3, so the `glide3x.dll` proxy in the game folder should be loaded too. Whether the overlay appears also depends on the ICD presenting frames with `grBufferSwap`.

**Neither has been verified.** Check `glideovl.log` in the game folder: if it appears, the proxy was loaded.

## Glide 1.x (`glide.dll`)

Not supported: no reference driver was available to take the export list from. The design leaves room for it as a third binary:

1. Put the driver in `ref/glide1/`, teach `tools/extract-exports.sh` the name `glide.dll` and generate `src/exports1.lst`.
2. Write `src/api1.c` with the Glide 1.x open/close/swap calls on top of `include/vo_core.h`, as `api2.c` and `api3.c` do.
3. Add the Glide 1.x vertex and state handling to `render_glide.c`, a fake `glide.dll` and its tests.

## Test matrix

"Fake" = `tools/selftest.sh` under Wine. It proves the proxy's logic, not how a real card or driver behaves.

| Case | Fake | Real hardware |
|------|------|---------------|
| Voodoo Graphics, Glide 2 (single, SLI) | yes | no |
| Voodoo Graphics, Glide 3 | yes | no |
| Voodoo Rush, Glide 2 | yes | no |
| Voodoo Rush in a window | no | no |
| Voodoo2 single, Glide 2 and 3 | yes | no |
| Voodoo2 SLI, Glide 2 | yes | yes |
| Voodoo2 SLI, Glide 3 | yes | no |
| Two Voodoo2 without SLI | yes | no |
| Banshee, Glide 2 and 3 | yes | no |
| Voodoo3, Glide 2 | yes | yes (3000 PCI, one game) |
| Voodoo3, Glide 3 | yes | no |
| Voodoo4/5 with 1, 2, 4 chips (Glide 3) | yes | no |
| Voodoo4/5 32 bpp | yes | no |
| Voodoo4/5 FSAA | no | no |
| `glide2x` wrapper over `glide3x` | yes | no |
| MiniGL game | no | no |
| Voodoo3 / 4 / 5 OpenGL ICD game | no | no |
| Windows 2000 / XP | no | no |

## Checklist for a Voodoo2 SLI pair

Keep `glideovl.log` from every run, and copy it before starting the game again if something goes wrong.

Glide 2 (for example Unreal Gold, Quake II):

- [ ] Copy `glide2x.dll` and `glideovl.ini` to the game folder; the game starts and plays as before.
- [ ] Log: `api: glide2x`, `exports forwarded: 163`, `exports missing: 1` (`__grGetSipValues@12`).
- [ ] Overlay: `GLIDE 2.x` and `2X VOODOO2 12MB SLI` (or your size) at the bottom.
- [ ] `MEM` (one figure per TMU) and `FB` values are plausible and `FB` is half of the buffers (SLI).
- [ ] Alt+R hides and shows; Shift+1 writes the A/B lines.
- [ ] Alt+F11 twice records a benchmark: a CSV and a summary appear.
- [ ] Alt+F1 saves a screenshot: complete, and about as bright as the monitor.
- [ ] Change resolution in the game, then quit: the overlay follows and nothing is left on screen.
- [ ] Alt+Tab and back.
- [ ] `renderer=lfb` also draws.

Glide 3 (a game that uses `glide3x.dll`, for example Unreal Tournament with an up to date Glide renderer):

- [ ] Copy `glide3x.dll` and `glideovl.ini`; the game starts.
- [ ] Log: `api: glide3x`, `exports forwarded: 125`, `exports missing: 2`, the `glide3:` lines (hardware `Voodoo2`, frame buffer chips 2, 2 TMUs).
- [ ] Overlay says `2X VOODOO2 12MB SLI`.
- [ ] No corrupted geometry, textures or colors with the overlay on, compared with it hidden.
- [ ] Resolution change, Alt+Tab, quit.

Optional, SLI cable removed and two boards: a game that can select the second board shows `BOARD 2/2`.
