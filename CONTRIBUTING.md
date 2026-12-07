# Contributing

Thanks for your interest! By participating you agree to the [Code of Conduct](CODE_OF_CONDUCT.md). Security problems go through [SECURITY.md](SECURITY.md), not public issues.

## Building

The DLL is built with **Open Watcom 2.0** from Linux or WSL (cross-compiling to Win32).

1. Install Open Watcom 2.0 and set `WATCOM` and `PATH` (`$WATCOM/binl64` on 64-bit Linux). You also need `make` and `awk`. CI uses the pinned installer in `.github/actions/setup-toolchain`, which you can mirror locally.
2. Fetch the Glide 2.x headers (not stored in the repo): `tools/fetch-glide-headers.sh`
3. Build:

   ```sh
   make CPU=6r all     # i686 build (default release)
   make CPU=5r all     # i586 build
   make dist           # create dist/ with the release files
   make test           # host-side unit tests of the overlay logic (needs a host C compiler)
   make clean
   ```

## Self-test with a fake Glide (no 3dfx hardware)

`tools/selftest.sh` runs the proxy end to end under Wine: `selftest/` holds a **fake** `glide2x.dll` of our own (all exports of `src/exports.lst`, an in-memory 640x480 or 1024x768 frame buffer, the render state and a rasterizer for the overlay's triangles, call counters, a simulated Voodoo2 12 MB with or without SLI) and a minimal test game. It checks that the log starts well, that every export is forwarded, that both renderers draw the same picture with either origin, that the Glide state is identical after every swap, that the text lands in the chosen corner at the chosen size (compared with the images in `selftest/reference/`) and that `enabled=0` is a pure pass-through.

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

## Reporting game compatibility

Use the **Game compatibility** issue form. Please include the game and version, Glide version, card(s) and whether SLI is used, CPU, Windows version, the voodoo-osd version, and attach `glideovl.log`.
