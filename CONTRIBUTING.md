# Contributing

Thanks for your interest! By participating you agree to the [Code of Conduct](CODE_OF_CONDUCT.md). Security problems go through [SECURITY.md](SECURITY.md), not public issues.

## Building

The DLL is built with **Open Watcom 2.0** from Linux or WSL (cross-compiling to Win32).

1. Install Open Watcom 2.0 and set `WATCOM` and `PATH` (`$WATCOM/binl64` on 64-bit Linux). You also need `make` and `awk`; the tests use `python3` (standard library only). CI uses the pinned installer in `.github/actions/setup-toolchain`, which you can mirror locally.
2. Fetch the Glide headers (not stored in the repo): `tools/fetch-glide-headers.sh`
3. Build:

   ```sh
   make CPU=6r all     # i686 build (default release)
   make CPU=5r all     # i586 build
   make dist           # create dist/ with the release files
   make test           # host-side unit tests of the overlay logic (needs a host C compiler)
   make clean
   ```

## Self-test with a fake Glide (no 3dfx hardware)

`tools/selftest.sh` runs the proxies end to end under Wine: `selftest/` holds **fake** `glide2x.dll` and `glide3x.dll` of our own (an in-memory frame buffer, the render state and a rasterizer for the overlay's triangles, call counters) and a minimal test game. One fake is built per family export list, simulating that card; a wrapper variant drives the Glide 3 one. It checks the log, forwarding and stubs, that both renderers draw the same picture with either origin, that the Glide state (and vertex layout) is identical after every swap, the card line of each family, benchmark files, every pixel of screenshots, the text position and size (images in `selftest/reference/`) and that `enabled=0` is a pure pass-through.

On WSL (Ubuntu), install 32-bit Wine once:

```sh
sudo dpkg --add-architecture i386
sudo apt-get update
sudo apt-get install --no-install-recommends wine wine32:i386 xvfb xauth
```

Then, with `WATCOM` set and the headers fetched:

```sh
xvfb-run -a tools/selftest.sh
```

It uses a throwaway Wine prefix in a temporary directory, so your own `~/.wine` is not touched. If you change what the overlay draws **on purpose**, regenerate the references with `xvfb-run -a tools/selftest.sh --update-reference`, look at the BMP files and commit them. A mismatching image is left in `build/selftest/failed/`.

Passing the self-test does not replace a run on real hardware: the fake knows nothing about timing or quirks of a real Voodoo.

`third_party/` and `ref/` are git-ignored; never commit them. Never commit binaries (`*.dll`).

## Code style

- C, Open Watcom dialect, **only the Win32 ANSI API available on Windows 98**.
- Warnings are errors. `cppcheck` must be clean.
- No `strcpy`, `strcat`, `sprintf`, `gets`: use bounded versions and always terminate with `'\0'`.
- Validate and bound every value read from the INI file; check every API return value.
- Follow the rules in [CLAUDE.md](CLAUDE.md#security-rules-mandatory); they apply to human contributors too.

## Commits and pull requests

- [Conventional Commits](https://www.conventionalcommits.org/): `feat:`, `fix:`, `docs:`, `ci:`, `chore:`, `refactor:`, ...
- `main` is protected. Work on a branch and open a PR; PRs are **squash-merged**, so the PR title must be a valid Conventional Commit.
- Fill in the PR template. Update `CHANGELOG.md` under `[Unreleased]` for user-visible changes.
- CI (`build`, `selftest`, `lint`, `CodeQL`) must pass before merge.

## Translations

`README.md` (English) is the reference. It is translated into Spanish (Spain), French, German, Italian and Dutch: `README.es.md`, `README.fr.md`, `README.de.md`, `README.it.md`, `README.nl.md`, in the root. The translations were made with the help of AI and are waiting for native speakers; corrections are welcome.

- Use the terms of [docs/translations/GLOSSARY.md](docs/translations/GLOSSARY.md), which also lists what is **not** translated (code, option names, file names, keys, card and game names, log lines, and the buttons and tabs of `voodoo-osd.exe`, whose interface is in English).
- **A PR that changes `README.md` updates the five translations too, or says in the PR description which ones are still pending.** A change that does not touch the meaning (a broken link, a typo that exists only in English) still needs the same fix in the translations that have it.
- Internal links (`#anchors`) follow the translated headings; links to `docs/` and the other documents point to the English originals; the images are the same.
- The first line of each translation is `<!-- translated-from: README.md sha256:<hash> -->`, the SHA-256 of the `README.md` it was translated from (`sha256sum README.md`). Change it **only** after the translation has been brought up to date with that `README.md`.
- `tools/check-translations.sh` (CI job `translations`) checks that the six files exist, that the language line at the top is identical in all of them and that every internal and relative link works. A hash that is not the current one is a **warning** in PRs (`tools/check-translations.sh --strict`, used by the release workflow, makes it an error).
- Corrections from native speakers are welcome through the **Translation fix** issue form.

## Reporting game compatibility

Use the **Game compatibility** issue form. Please include the game and version, Glide version, card(s) and whether SLI is used, CPU, Windows version, the voodoo-osd version, and attach `glideovl.log`.

## Export lists

`exports/*.lst` come from the official drivers, which are **never** committed. To regenerate them, put the DLLs in `ref/<family>/` (`glide2x.dll`, `glide3x.dll`, or `glide2x_<variant>.dll`) and run `tools/extract-exports.sh`; `--check` only compares. `tools/check-lists.sh` (run in CI) verifies that `src/exports.lst` and `src/exports3.lst` are their union.

## Pull request titles

PRs are squash-merged and the title becomes the commit on `main`, so it must be a [Conventional Commit](https://www.conventionalcommits.org/) (`feat: …`, `fix: …`, `docs: …`). The `PR title` workflow checks it.
