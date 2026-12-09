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
