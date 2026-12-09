# CLAUDE.md

Project rules for AI-assisted sessions. They apply equally to human contributors.

## Project

`voodoo-osd` is an on-screen stats overlay (FPS, 1% and 0.1% lows, memory, card; benchmark recording) for 3dfx Glide 2.x and 3.x games on Windows 9x/ME (all 3dfx families). It ships as drop-in `glide2x.dll` and `glide3x.dll` proxies plus `glideovl.ini`. Written in C, built with Open Watcom 2.0. Repo: `j0rd4nc0d3s/voodoo-osd`. Status: 1.0.

## Architecture

- The game loads our `glide2x.dll` / `glide3x.dll` instead of the real one. Both are built from the same sources; `VO_GLIDE3` selects the second.
- On load, the proxy loads the **real** DLL and forwards every export to it. `src/exports.lst` / `src/exports3.lst` are the union of the per-family lists in `exports/` (taken from the official drivers by `tools/extract-exports.sh`; CI checks them). A function the real DLL lacks is a stub that returns 0.
- Common overlay in `src/overlay.c`; hooks in `src/api2.c` / `src/api3.c`; card names in `src/card.c`; frame statistics in `src/stats.c`, benchmark recording in `src/bench.c`, output folders and files in `src/output.c`, screenshots in `src/shot.c` (with `gamma.c` and `image.c`); nesting of the two proxies in `src/layer.c`. See `docs/HARDWARE.md`.
- Every `glideovl.ini` option is described once, in the table in `src/options.c` (`include/vo_opts.h`): section, key, type, range, default and how a bad value is replaced. The proxy modules read their options through it, and so will the configuration tool. Adding or changing an option means changing the table, `glideovl.ini` and the README table together; `tools/check-ini.sh` (run by `make test`) fails if they disagree, and `tests/options_test.c` compares the reader with the 0.3.0 behaviour.
- Never commit or release a 3dfx DLL.
- Two renderers share one list of rectangles (`src/scene.c`): `render_glide.c` (default, untextured triangles between `grGlideGetState`/`grGlideSetState`, plus the vertex layout in Glide 3) and `render_lfb.c`.
- **No FPU instructions in the proxy** (they would run on the game's control word and stack, and need runtime symbols). Floats that Glide requires (`GrVertex`) are built as bit patterns with integer code; `tools/selftest.sh` fails if `wdis` finds an x87 instruction. The self-test's fake DLL follows the same rule.
- Configuration comes from `glideovl.ini` next to the DLL; diagnostics go to `glideovl.log` next to the DLL.

## Build

```sh
make CPU=6r all     # i686 (default release); CPU=5r for i586
make dist           # dist/ with the release files
make clean
```

Glide headers are not in the repo: `tools/fetch-glide-headers.sh` downloads them to `third_party/` (verified by SHA-256).

## Planned layout

```
src/            C sources and exports.lst / exports3.lst (generated trampolines come from them)
exports/        export names per card family
include/        project headers
selftest/       fake glide2x/glide3x DLLs + test game, run by tools/selftest.sh under Wine
tools/          scripts (fetch headers, export comparison, ...)
docs/           project docs (HARDWARE.md, RELEASING.md); docs/translations/GLOSSARY.md for the README translations (README.xx.md are in the root)
third_party/    downloaded headers (git-ignored)
ref/            reference files such as the real glide2x.dll and exports.txt (git-ignored)
dist/           build output (git-ignored)
.github/        workflows, composite actions, templates
```

## Git workflow

- `main` is protected by a ruleset: **never push to main**. Work on a branch and open a PR.
- PRs are squash-merged. Use Conventional Commits (`feat:`, `fix:`, `docs:`, `ci:`, `chore:`, ...).
- Keep commits small. Update `CHANGELOG.md` (`[Unreleased]`) for user-visible changes.
- **Translations:** `README.md` (English) is the reference. `README.es.md`, `README.fr.md`, `README.de.md`, `README.it.md` and `README.nl.md` translate it, with the terms of `docs/translations/GLOSSARY.md`. A PR that changes `README.md` updates the five translations too, or says in the PR description which ones are still pending.
- Releases: see `docs/RELEASING.md`. Tags are never reused (releases are immutable).
- GitHub Actions: pin by full commit SHA with a version comment; `permissions: {}` at top level and minimal per job; `persist-credentials: false`; no `pull_request_target`; never interpolate `${{ github.event.* }}` in `run:` (pass it through `env`). Run `actionlint` and `zizmor` before pushing workflow changes.

## Security rules (mandatory)

1. Load the real DLL **only by absolute path** (`GetSystemDirectoryA` + file name, or an INI path that has been validated). Never rely on PATH or the current directory search.
2. `strcpy`, `strcat`, `sprintf`, `gets` are **forbidden**. Use bounded versions with an explicit size and always terminate with `'\0'`.
3. Validate and bound every INI value (length, ranges, paths).
4. No network code. No writes outside the DLL's folder, except into the validated `benchmarks_dir` and `screenshots_dir` (all of it through `src/output.c`). The log stays next to the DLL and has a maximum size.
5. Check the return value of every Win32 and Glide call. If the real DLL fails to load, fail safe without crashing the game.
6. Compile with warnings as errors; `cppcheck` must be clean.
7. Only the Win32 **ANSI** API available on Windows 98 (no `*W` functions that need Unicode support, no APIs introduced after Win98).

## Security rules for the configuration tool (mandatory)

`voodoo-osd.exe` is a normal program the user opens, changes things in and closes; nothing stays resident, and the proxies only ever read `glideovl.ini`. Rules 2, 3, 5, 6 and 7 above apply to it as well. In addition:

1. **What it may write:** the `glideovl.ini` the user chose, its own `voodoo-osd.ini` next to the tool, the `.bak` of that INI, and our DLLs and `glideovl.ini` in a game folder the user chose. Nothing else.
2. **What it may delete:** only `glide2x.dll` / `glide3x.dll` that carry our version resource (`ProductName` `voodoo-osd`), plus `glideovl.ini` and `glideovl.log` when the user confirms. Never the `voodoo-osd\` output folders: they hold the user's benchmarks and screenshots.
3. **Never overwrite or delete a file that is not ours.** A DLL without our version resource makes the tool warn and stop; the user resolves it by hand. An existing `glideovl.ini` is never overwritten.
4. **Never touch the Windows or system folders**, nor a game folder inside them, whatever name (long, short 8.3, other case) the path comes by.
5. **No network code**, and no network, mapped-network, UNC or CD-ROM paths.
6. **Every path is validated** with the same code as the DLL (`vo_path_is_safe_absolute`, `vo_out_check`): `X:\` form, printable ASCII, no `..`, no device names (`CON`, `NUL`, `COM1`...), no trailing dot or space, bounded length. Paths typed, browsed or read from a file are all treated as untrusted.
7. **Paths read from `voodoo-osd.ini` are validated again on every load**, and again before each use. A stored path is a hint, never a permission.
8. **The settings file must be named `glideovl.ini`.** The tool refuses to open for writing any other name.
9. **INI values are validated against the option table before writing** (`src/options.c`), and only changed keys are written, with `WritePrivateProfileStringA`. The first write of a session makes a `.bak`.
10. **Parsing the game's `.exe`** (imports) is bounded: every offset and size is checked against the file size, and the amount read is capped.
11. **Output folders live under the tool's own folder** (`Benchmarks\<game>`, `Screenshots\<game>`), where `<game>` is the sanitised name of the game folder, never the `.exe` name. The tool writes the full paths into the game's INI; the DLL validates them again.
12. **Opening things** (`ShellExecuteA`) is limited to `glideovl.log` and the validated output folders.
