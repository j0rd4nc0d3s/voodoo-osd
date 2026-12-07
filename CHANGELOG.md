# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Pass-through `glide2x.dll` proxy: loads the real Glide 2.x runtime by absolute path and forwards all 163 exports (size-limited `glideovl.log`, optional `glideovl.ini`).
- On-screen overlay (top-left): FPS, real Glide version, board type with total memory per board and SLI (`2X VOODOO2 12MB SLI`), texture memory used (highest address written) / total and frame buffer size. Configurable or disabled in `glideovl.ini`.
- Overlay: show/hide hotkey (Alt+R by default), average frame time and worst frame, resolution and refresh rate, system RAM in use/total, and a session summary (average/min/max FPS, worst frame) written to `glideovl.log` when the game closes.
- `FB used/total` (exact: color + aux buffers at the opened resolution; per board, i.e. halved in SLI) and a finer text size (`size=` in percent, auto = 125 % at 640 px wide, 150 % from 800).
- Host-side unit tests of the overlay logic (`make test`).
- Repository scaffolding: community files, CI, CodeQL, workflow linting and a verifiable release workflow.
