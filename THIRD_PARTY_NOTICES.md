# Third-party notices

voodoo-osd itself is MIT-licensed (see [LICENSE](LICENSE)). It uses the following third-party material.

## 3dfx Glide 2.x and 3.x SDK headers

- **Used for:** declarations of the Glide 2.x API (families `sst1`, `cvg`, `h3`) and the Glide 3.x API (families `cvg`, `h3`, `h5`): `glide.h`, `glidesys.h`, `glideutl.h`, `sst1vid.h`, `3dfx.h`, and `g3ext.h` for `h3`/`h5`.
- **License:** 3DFX GLIDE Source Code General Public License (the license of the 3dfx Glide source release).
- **Distribution:** the headers are **not stored in this repository and not redistributed in release artifacts**. They are downloaded at build time from a pinned commit of a public mirror and verified by SHA-256 (see `tools/fetch-glide-headers.sh`). They are copyright 3Dfx Interactive, Inc.

## Open Watcom

- **Used for:** the C compiler, linker and runtime headers/libraries used to build the DLL (Open Watcom 2.0).
- **License:** Sybase Open Watcom Public License v1.0.
- **Distribution:** used only as the build toolchain; it is not included in this repository. Release binaries may contain statically linked Open Watcom runtime library code, which is distributed under the Open Watcom license terms. See <https://github.com/open-watcom/open-watcom-v2>.

## Pictures in the configuration tool

- **Icon:** the 3dfx Interactive logo (`img/3dfx-interactive-logo.png`), chosen by the project owner as the icon of `voodoo-osd.exe`. It is a trademark of its owner and is used only to say which hardware and API the tool is for, not to suggest any affiliation.
- **Preview backdrop:** a frame of a 3dfx tech demo (`img/3dfx-techdemot.jpg`, shown at 400x300 inside `voodoo-osd.exe`), used only as a sample game screen for the overlay preview. Its rights belong to its owners.

`tools/make-assets.py` makes `app/res/voodoo-osd.ico` and `app/res/backdrop.bmp` from those two pictures.

## Trademarks

3dfx, Voodoo, Voodoo2 and Glide are trademarks of their respective owners. voodoo-osd is an independent project, not affiliated with or endorsed by them; the names (and the 3dfx logo in the README header image and in the icon of the configuration tool) are used only to identify the hardware and API it is compatible with.

## Export name lists

`exports/*.lst`, `src/exports.lst` and `src/exports3.lst` contain only the names of the functions exported by the official 3dfx drivers, needed to build a compatible proxy. No 3dfx binary is stored in this repository or included in releases.
