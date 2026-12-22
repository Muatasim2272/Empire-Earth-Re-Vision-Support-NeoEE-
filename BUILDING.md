# Building Empire Earth Re-Vision

Most people only need the ready-made download from the [releases](../../releases). This page is for building it yourself.

The build was made on Linux, with the Windows programs cross-compiled and tested in Wine. The scripts still contain the paths of that machine (`/home/claude/...`): change them to yours where noted below.

## What is where

| Folder | What it is |
|---|---|
| `src/renderer/` | **EE2KDisplay.dll**, the Re-Vision Renderer: a rasterizer plugin for the game that implements DirectDraw 7 / Direct3D 7 on Direct3D 11, plus the in-game parts (F12 panel, match information, match report, multiplayer helpers, "Age" texts). C. |
| `src/launcher/` | **Re-Vision Launcher.exe**: settings before the game, NeoEE status, "Age" texts and Engineer rules on disk. C, plain GDI. |
| `src/setup/` | **Re-Vision Setup.exe**: NSIS script; it runs the PowerShell installer. |
| `src/installer/` | The PowerShell install / uninstall / HUD-size scripts and their `.bat` starters. |
| `src/theme/` | The "Age Timeline" interface art (SVG drawn in Python, rendered with Playwright / Chromium). |
| `src/build_mod.py` and friends | Build the interface database and textures from your own copy of the game. |
| `src/rules/` | The Engineer rules (`dbtechtree.dat`), made from the game's own file. |
| `src/tools/` | Generators for the tech tree, the wiki, the HD icons and (`maps/`) the Random Map page's painted map pictures. |
| `tools/dev/` | Development helpers: a small disassembler, a NeoEE probe, a fake UPnP router (`fake_igd.py`) and the AoC texture matcher. |
| `src/version.h` | The one place the version lives (launcher, renderer and Setup read it). `RV_LABEL_A` names a release candidate; delete it for a final release. |

## Tools

- **MinGW-w64** for 32-bit Windows (`i686-w64-mingw32-gcc`, `windres`)
- **NSIS** (`makensis`) for the Setup
- **Python 3** with Pillow, NumPy, OpenCV (`cv2`, with the `dnn_superres` models for the HD textures) and Playwright (Chromium)
- The format descriptions from the EE-modders [DB Editor](https://github.com/EE-modders) (`EEEditorData/Vanilla`), used by `eedb.py`

## Game files

The interface data is built from the game's own files, which are not in this repository:

1. Install the GOG / Gold Edition of Empire Earth.
2. Unpack `Data\data.ssa` (for example with the EE-modders *Empire Earth Studio II*).
3. Set the paths at the top of `build_mod.py`, `hdtex.py`, `theme/hudskin.py` (`GAME`, `UNPACKED`), `eedb.py` (`DATS`) and `assemble31.sh`.

## Build

```sh
# the renderer and the launcher
make -C src/renderer
make -C src/launcher

# the interface for one screen and HUD size (repeat for the sizes you want)
python3 src/build_mod.py out/m3 --theme epoch --hd <hd-texture-folder>
python3 src/build_mod.py out/s_3440x1440_1.0 --theme epoch --screen 3440x1440

# the match report's fonts (fixed-weight copies of the theme's Cinzel and Josefin Sans)
python3 src/theme/report_fonts.py src/renderer/fonts

# the Engineer rules
python3 src/rules/rules_mod.py <unpacked>/db/dbtechtree.dat src/rules/dbtechtree.dat

# put the package together, then the Setup
sh src/assemble31.sh
makensis -DPKG=<package folder> src/setup/setup.nsi
```

## Testing in Wine

The renderer writes everything it does to `ee2k_renderer.log` next to the game. `tools/dev/fake_igd.py` is a small UPnP router for testing the automatic port opening without a real router.
