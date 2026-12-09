# voodoo-osd.exe, the configuration tool

A normal Windows program: copy it next to the DLLs, open it, change things, close it. Nothing stays resident; the proxies still read only `glideovl.ini`. Win32 ANSI API only, classic look, no C runtime, fixed window that fits 640x480, usable with the keyboard alone. Rules: [CLAUDE.md](../CLAUDE.md), "Security rules for the configuration tool".

## What it shares with the proxies

The tool does not have its own idea of what an option is or what the overlay looks like:

| Shared source | Used for |
|---------------|----------|
| `src/options.c` (`vo_opts.h`) | the table of options: what exists, what is valid, the defaults, and the reading of the file, exactly as the proxy does it |
| `src/lines.c` | the text of the overlay lines |
| `src/scene.c`, `src/font.c` | the rectangles of the text, as the Glide renderer draws them |
| `src/gamma.c` | the gamma of the preview (and, later, of the gradient sample) |
| `src/output.c` (`vo_out_check`), `src/path.c` | validation of folders and paths |
| `src/pci.c` | card detection (Install tab, later) |

## The Capture tab

Benchmark recording (key, buffer frames, files kept), the seconds left out of the statistics, screenshots (key, format, gamma, overlay in the picture) and the two output folders.

- **Gamma:** "Auto" or a fixed value with a slider (1.0 to 3.0, steps of 0.1). The strip shows the 256 shades of the frame buffer above and the same shades after the card's gamma below, computed with `src/gamma.c`; with Auto it shows 1.3, what 3dfx drivers start with.
- **Folders:** read-only boxes with Browse (the Windows folder dialog) and Default (empty: `voodoo-osd\Benchmarks` and `voodoo-osd\Screenshots` next to the DLL). A folder is accepted only if `vo_out_check` accepts it, the same code the proxy uses: local drive, no network or CD-ROM drive, no UNC, no `..`, no device names, not inside the Windows folders.
- **Keys that clash:** if the A/B, recording or screenshot key is the same as another, the proxy switches one off; the page says so (`vo_opt_conflicts`, shared with the proxy).

## Writing `glideovl.ini`

- The file must be named `glideovl.ini`, in a plain local path outside the Windows and system folders.
- Only keys whose value changed are written, with `WritePrivateProfileStringA`: the same Windows engine that reads the file, which keeps comments and keys it does not know. Before the first write of a session a copy is made, `glideovl.ini.bak`.
- Each value is checked against the table first, and after writing the file is read back through the proxy's own code: if a key does not read back as set, the tool says so.
- At the end `WritePrivateProfileStringA(NULL, NULL, NULL, file)` flushes the cache of Windows 9x.
- What a window shows for a key is what the proxy would use now: an invalid value in the file shows as its default and is not rewritten unless it is changed.

## The preview

`pv_render` builds the lines with the sample numbers of a Voodoo2 SLI pair, the rectangles with `vo_scene_build`, and paints them in a sample screen like the Glide renderer (half transparent black box, or shadow one pixel down and right; names, then values), then applies the gamma the card applies (1.3): the orange of the names looks brighter on a monitor than its value says. "Whole" shows the screen scaled down; "Overlay" shows the overlay and a margin as large as fits.

## Tests

`voodoo-osd.exe /selftest <folder>` runs without a window. `tools/selftest.sh` runs it under Wine and also:

- compares the four preview pictures by checksum (`selftest/reference/tool-preview.sha256`; `--update-reference` after an intended change);
- runs the fake game with a `glideovl.ini` written by the tool and compares the picture with the reference of the same settings.

What cannot be tested in CI is how Windows 9x writes an INI (spaces around `=`, line endings, the 64 KB limit); it is in the checklist for a real machine.
