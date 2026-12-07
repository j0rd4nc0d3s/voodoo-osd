# voodoo-osd

On-screen stats overlay (FPS, frame time, CPU load, fill rate) for 3dfx Glide 2.x games on Windows 98 — a drop-in `glide2x.dll` proxy, no driver changes.

> **Status: work in progress.** There is no release yet. The proxy and overlay build and are being tested on real hardware (Windows 98 + Voodoo).

*(Resumen en español al final.)*

## What it is

`voodoo-osd` is a proxy `glide2x.dll`. The game loads it instead of the real Glide runtime; it forwards every Glide call to the real `glide2x.dll` and, on `grBufferSwap`, draws a small statistics overlay in the top-left corner: FPS, the real Glide version, board type and whether SLI is on, and texture/frame-buffer memory. Texture memory *used* is an estimate (the highest texture address the game has written), because Glide 2.x does not report usage. Everything can be switched off in `glideovl.ini`.

## Requirements

- Windows 98 / 98 SE
- A 3dfx Voodoo or Voodoo2 card (single or SLI) with the original 3dfx Glide 2.x driver installed
- A game that uses Glide 2.x (`glide2x.dll`)

## Installation

1. Download the release zip and **verify it** (see below).
2. Copy `glide2x.dll` and `glideovl.ini` into the **game's own folder**, next to the game's `.exe`.
3. Edit `glideovl.ini` if you want to change the overlay.

> **Never replace the `glide2x.dll` in `C:\WINDOWS\SYSTEM`.** That is the real driver runtime, and the proxy needs it. Only ever place the proxy in the game folder.

## Using it

The overlay appears in the top-left corner when the game starts. **Alt+R** shows or hides it. It displays:

```
FPS 60.0
FRAME 16.7 MAX 33.4 MS      average frame time and worst frame of the last half second
GLIDE 2.56.0.459            version of the real glide2x.dll
2X VOODOO2 12MB SLI         board, memory of ONE board, SLI on/off
1024X768 60HZ
TEX 3.0/8MB FB 3.0/4MB      texture memory used (estimate) / total, frame buffer used / total, per board
RAM 45/128MB                system memory in use / total
```

Everything is configurable in `glideovl.ini` (hotkey, which lines to show, text size, or `enabled=0` for a pure pass-through). When the game closes, `glideovl.log` gets a short session summary (average/min/max FPS, worst frame).

Notes: with SLI, textures are duplicated on both boards, so the texture total is that of one board, while the frame buffer is split between them. Texture "used" is the highest texture address the game has written, because Glide 2.x does not report real usage.

## Uninstallation

Delete `glide2x.dll`, `glideovl.ini` and `glideovl.log` from the game folder. Nothing else is modified.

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

A proxy DLL that is loaded by a game and forwards calls to another DLL is, by design, the same technique that some malware uses. Antivirus products may flag it heuristically. This project is open source, makes no network connections and writes only next to the DLL. **Because of that ambiguity, only use files that you downloaded from this repository's Releases page and verified as above.** Do not trust copies from other sites.

## Compatibility

| Game | Card(s) | Windows | Works? | Notes |
|------|---------|---------|--------|-------|
| _to be filled in_ | | | | |

Report results with the *Game compatibility* issue form.

## Building

See [CONTRIBUTING.md](CONTRIBUTING.md). Releases are described in [docs/RELEASING.md](docs/RELEASING.md).

## Security

See [SECURITY.md](SECURITY.md).

## License

[MIT](LICENSE). Third-party notices: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

---

## Resumen en español

`voodoo-osd` es un `glide2x.dll` proxy para Windows 98 que muestra un overlay con FPS, tiempo de frame, carga de CPU y fill rate en juegos con Glide 2.x y tarjetas Voodoo/Voodoo2. **Estado: en desarrollo, todavía sin código ni releases.**

- **Instalación:** copia `glide2x.dll` y `glideovl.ini` a la carpeta del juego. **Nunca** sustituyas la `glide2x.dll` de `C:\WINDOWS\SYSTEM`.
- **Desinstalación:** borra esos ficheros (y `glideovl.log`) de la carpeta del juego.
- **Verificación:** `sha256sum -c SHA256SUMS` y `gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd`. Descarga solo desde la página de Releases: una DLL proxy puede dar falsos positivos en el antivirus, y la verificación es la forma de comprobar que el fichero es el legítimo.
