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

## Profiles

The top of the window is a list: the *Template* (the `glideovl.ini` next to the tool) and one entry per game of the list in `voodoo-osd.ini` (`known.c`), shown as `Game [glide2x glide3x] - folder`; the DLLs shown are the ones that pass the version-resource check (`app_dll_kind`), a folder that is gone says so. Choosing an entry asks before discarding unsaved changes, checks the folder again (`inst_folder_ok`: a stored path is a hint, not a permission) and loads that game's `glideovl.ini`; if the game has none, the list goes back and the status says to use Install. *Add game...* picks a `glideovl.ini` (validated like any other) and adds its folder. The profile edited last is saved as `[tool] last` and opened at the next start; with no file to open the controls show the defaults.

## The Capture tab

Benchmark recording (key, buffer frames, files kept), the seconds left out of the statistics, screenshots (key, format, gamma, overlay in the picture) and the two output folders.

- **Gamma:** "Auto" or a fixed value with a slider (1.0 to 3.0, steps of 0.1). The strip shows the 256 shades of the frame buffer above and the same shades after the card's gamma below, computed with `src/gamma.c`; with Auto it shows 1.3, what 3dfx drivers start with.
- **Folders:** read-only boxes with Browse (the Windows folder dialog) and Default (empty: `voodoo-osd\Benchmarks` and `voodoo-osd\Screenshots` next to the DLL). A folder is accepted only if `vo_out_check` accepts it, the same code the proxy uses: local drive, no network or CD-ROM drive, no UNC, no `..`, no device names, not inside the Windows folders.
- **Keys that clash:** if the A/B, recording or screenshot key is the same as another, the proxy switches one off; the page says so (`vo_opt_conflicts`, shared with the proxy).

## The Install tab

Choose the game's `.exe`: the tool reads its imports (and tells when a game loads Glide by name or does not mention Glide) and ticks `glide2x.dll`, `glide3x.dll` or both. A table shows what Install will do to each file *before* pressing it: Copy, Replace (older), Keep, BLOCKED (a DLL that is not voodoo-osd is in the way) or Cannot (the file next to the tool is missing). After Install the game's `glideovl.ini` becomes the file being edited. Uninstall asks before deleting `glideovl.ini` and `glideovl.log`. "Installed in" lists the folders it installed in (Select checks the folder again before using it). Advanced: write `glideovl.log`, `real_dll` and `real_dll3` with Browse. Buttons open `glideovl.log` and the benchmarks and screenshots folders (only the files and folders the proxy itself would use). The 3dfx hardware found in the system is read from the registry (`src/pci.c`), without Glide.

## Installing (engine)

- **What Install does** (`app/install.c`): `inst_plan_make` says, before anything is touched, what will happen to each file of a game folder: copy, update, keep, or blocked. `inst_apply` does it only if nothing is blocked; one problem means nothing at all is done.
- **Our DLLs only:** a DLL is ours if its version resource says so (`ProductName` voodoo-osd and `InternalName` equal to its own file name). A DLL that is not ours, a text file with that name, or our `glide3x.dll` renamed to `glide2x.dll` blocks the plan; the user resolves it by hand.
- **How a DLL is copied:** to `glide2x.dll.vo-new`, checked (ours, same version), then the old one is deleted only if it is still ours at that moment, then moved into place. Nothing is overwritten that was not checked.
- **`glideovl.ini`:** an existing one is never overwritten. A new one is the template with `benchmarks_dir` and `screenshots_dir` pointing to `Benchmarks\<game>` and `Screenshots\<game>` under the tool's folder, `<game>` being the name of the game folder, made safe (never the `.exe` name).
- **Folders:** the game folder must exist, be a plain local path and not be the Windows or system folder or inside them (`vo_out_check`); the tool's own folder is refused.
- **Uninstall:** deletes our DLLs; `glideovl.ini` and `glideovl.log` only when asked; never the `voodoo-osd\` output folders.
- **The list of installed folders** (`app/known.c`, `voodoo-osd.ini` next to the tool): every path is validated when loaded and again before use; folders that no longer exist are marked.
- **Which Glide does a game use** (`app/pe.c`): reads the import tables of the `.exe` (and the delay-load tables) through a callback, with every offset checked against the file size; `tests/pe_test.c` runs it on damaged and randomly corrupted files under AddressSanitizer. It also looks for the text `glide2x` / `glide3x` in the file, to warn when a game loads Glide by name and has no import.

## Writing `glideovl.ini`

- The file must be named `glideovl.ini`, in a plain local path outside the Windows and system folders.
- Only keys whose value changed are written, with `WritePrivateProfileStringA`: the same Windows engine that reads the file, which keeps comments and keys it does not know. Before the first write of a session a copy is made, `glideovl.ini.bak`.
- Each value is checked against the table first, and after writing the file is read back through the proxy's own code: if a key does not read back as set, the tool says so.
- At the end `WritePrivateProfileStringA(NULL, NULL, NULL, file)` flushes the cache of Windows 9x.
- What a window shows for a key is what the proxy would use now: an invalid value in the file shows as its default and is not rewritten unless it is changed.

## The preview

`pv_render` builds the lines with the sample numbers of a Voodoo2 SLI pair, the rectangles with `vo_scene_build`, and paints them over a sample game picture (`app/res/backdrop.bmp`, stretched to the chosen resolution) like the Glide renderer (half transparent black box, or shadow one pixel down and right; names, then values), then applies the gamma the card applies (1.3): the orange of the names looks brighter on a monitor than its value says. "Overlay" (the default) shows the screen corner the overlay is in at the largest whole-number zoom that fits it, so the text is legible; "Whole" shows the screen scaled down.

## Tests

`voodoo-osd.exe /selftest <folder>` runs without a window. `tools/selftest.sh` runs it under Wine and also:

- compares the four preview pictures by checksum (`selftest/reference/tool-preview.sha256`; `--update-reference` after an intended change);
- runs the fake game with a `glideovl.ini` written by the tool and compares the picture with the reference of the same settings.

What cannot be tested in CI is how Windows 9x writes an INI (spaces around `=`, line endings, the 64 KB limit); it is in the checklist for a real machine.
