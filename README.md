<p align="center"><img src="docs/images/hero.jpg" alt="Empire Earth Re-Vision" width="100%"></p>

<h1 align="center">Empire Earth Re-Vision</h1>

<p align="center"><b>A fan-made remaster of Empire Earth (2001)</b><br>
A new DirectX 11 renderer, a redrawn interface for widescreen and 4K, real shadows, water and weather, and online play with friends.</p>

<p align="center">
  <a href="../../releases/latest"><b>⬇ Download the latest release</b></a> &nbsp;·&nbsp;
  <a href="CHANGELOG.md">What's new</a> &nbsp;·&nbsp;
  <a href="../../issues">Report a problem</a>
</p>

---

## What it does

Re-Vision keeps the original game and its rules. It replaces how the game is drawn and presented, and adds the comforts of a modern PC game.

| | |
|---|---|
| <img src="docs/images/renderer.jpg" width="440"> | **A new renderer.** DirectX 11 instead of DirectDraw, no wrapper needed. Real sun shadows, ambient occlusion, per-pixel lighting, moving water with reflections, snow and rain that change the ground, wind in the trees, cloud shadows, fire light and anti-aliasing. |
| <img src="docs/images/hud-before-after.jpg" width="440"> | **A redrawn interface.** Every menu, panel and button in the navy and gold "Age Timeline" style, made for 1920×1080, 2560×1440, 3440×1440 and 3840×2160, with HUD sizes 100 / 115 / 130 % and sharp text. |
| <img src="docs/images/match-info.png" width="440"> | **Match information.** The match time in the top bar, and what the next age still needs when you point at the age name. Your statistics, idle citizens and one-click game speed (Normal, 2x, 3x) in the unit panel. In multiplayer only the host sets the speed. |
| <img src="docs/images/match-report.jpg" width="440"> | **The match report.** When a match ends, every player's score, age and result, and graphs of the score, ages, military and economy over the whole match. Point at a graph to read the values. |
| <img src="docs/images/launcher.png" width="440"> | **Launcher and in-game settings.** Screen and HUD size, frame-rate limit and quality presets before you play; press **F12** in a match to change graphics without leaving the game. |
| <img src="docs/images/online.jpg" width="440"> | **Online play.** Find games with [NeoEE](https://www.neoee.net/) (Re-Vision installs on NeoEE's copy of the game too) or connect directly. When you host, Re-Vision opens your router's ports by itself. Players with any screen or HUD size can play together. |

Also in a match: a **tech tree** on F11 (what each age brings), **attack alerts** (press Home to look), **selection rings** under your units, an army overview and sharp building portraits and buttons. The launcher has a **hotkey editor** for the unit commands and checks this page for a newer version by itself.

Also: the German campaign's **Engineer** in random maps and multiplayer (optional), and **"Age"** instead of "Epoch" throughout the game.

## Install

1. Have **Empire Earth** installed: the GOG / Gold Edition (`Empire Earth.exe`, version 2.00). Re-Vision does not include any of the game's files.
2. Download **`Re-Vision Setup.exe`** from the [latest release](../../releases/latest) and run it. It finds every copy of the game on your PC (GOG and NeoEE), picks your screen size and installs into all of them with one click.
3. Start **Empire Earth Re-Vision** from the desktop. The launcher opens first: pick your settings and press Play.

Everything Setup changes is backed up in the `EE2K-backup` folder. To remove Re-Vision: *Windows Settings › Apps › Empire Earth Re-Vision › Uninstall*. The release also has a zip (`Empire-Earth-Re-Vision.zip`) for installing by hand with `Install Re-Vision.bat`.

## Online play

- **Find games:** install [NeoEE](https://www.neoee.net/), the community's replacement for the closed Sierra lobby, then use *Multiplayer › Internet*. NeoEE installs its own copy of the game; Re-Vision Setup finds it and installs there too (install NeoEE first). Re-Vision players on NeoEE can join NeoEE players without Re-Vision (keep the Engineer off) and the other way round.
- **Connect directly:** *Multiplayer › Other Multiplayer › Direct Connect* with the host's address.
- **Hosting:** Re-Vision asks your router (UPnP) to forward the game's ports and shows the address to give your friends. If the router refuses, forward **TCP and UDP 33334–33336** to your PC.
- **Who can play together:** any screen or HUD size. With the Engineer switched off (launcher), also players without Re-Vision. The version in the main menu's top-left corner must match. The GOG game and NeoEE can't join each other.

## Problems?

Open an [issue](../../issues) and attach `ee2k_renderer.log` from your Empire Earth folder. In a match, **Ctrl+Shift+F12** writes extra details for a bug report. Black screen or crash at start: run *Re-Vision Renderer - classic mode (dgVoodoo).bat* in the game folder.

## Building from source

The source is in [`src/`](src): the renderer and launcher (C, MinGW-w64), the installer (NSIS and PowerShell) and the Python tools that build the interface data from your own copy of the game. See [BUILDING.md](BUILDING.md).

## Credits

- EE-modders: *Empire Earth DB Editor* (MarcoForlini, zocker_160) and *Empire Earth Studio II* (file formats)
- j-frei: *EmpireEarthZoomChanger* (camera constants)
- Dege: *dgVoodoo2* (optional fallback renderer, downloaded from its official release, not bundled)
- The NeoEE / Empire Earth Reborn team for keeping online play alive
- Fonts: Cinzel (Natanael Gama) and Josefin Sans (Santiago Orozco), SIL Open Font License

## Disclaimer

Empire Earth Re-Vision is a free fan project. It is not affiliated with or endorsed by Sierra, Activision, Stainless Steel Studios, Rhino or GOG. *Empire Earth* is a trademark of its owners. You need your own copy of the game; no game files are distributed here.

The Re-Vision source code is released under the [MIT License](LICENSE).
