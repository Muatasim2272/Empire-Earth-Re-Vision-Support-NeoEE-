<p align="center"><img src="docs/images/hero.jpg" alt="Empire Earth Re-Vision" width="100%"></p>

<h1 align="center">Empire Earth Re-Vision 4.0</h1>

<p align="center"><b>A fan-made remaster of Empire Earth (2001) and The Art of Conquest</b><br>
A new DirectX 11 renderer, a redrawn interface for widescreen and 4K, both games in one, and online play with friends.</p>

<p align="center">
  <a href="../../releases/latest"><b>⬇ Download Re-Vision Setup</b></a> &nbsp;·&nbsp;
  <a href="CHANGELOG.md">What's new</a> &nbsp;·&nbsp;
  <a href="../../issues">Report a problem</a>
</p>

---

## What it is

Re-Vision keeps the original games and their rules. It changes how they look and feel on a modern PC: a new renderer, new menus and pages, in-match tools, and Empire Earth and The Art of Conquest together in one game, with all eight campaigns on one page.

| | |
|---|---|
| <img src="docs/images/renderer.jpg" width="440"> | **A new renderer.** DirectX 11 instead of DirectDraw, no wrapper needed. Sun shadows, ambient occlusion, per-pixel lighting, moving water with reflections, snow and rain that change the ground, wind in the trees, cloud shadows, fire light, anti-aliasing and Ultra HD textures for both games. |
| <img src="docs/images/match.jpg" width="440"> | **Widescreen and 4K.** Every menu, panel and button redrawn in the navy and gold Re-Vision style for 1920×1080 up to 3840×2160 and 3440×1440, HUD sizes 100 / 115 / 130 % and sharp text. Window or full screen. |
| <img src="docs/images/choose-map.jpg" width="440"> | **New pages for the whole game.** Main menu, Single Player, Campaigns (all 8 on one page), Random Map with painted map previews, the scenario Briefing, Saved Games, Game Tools, Settings, the Civilization Builder and a loading page. Everything on them is the game's own setting. |
| <img src="docs/images/loading.jpg" width="440"> | **One game.** Setup copies your Empire Earth and The Art of Conquest into one new folder and makes them one game. Your old installs are only copied from. |
| <img src="docs/images/match-info.png" width="440"> | **In a match.** The match time and what the next age still needs on the top bar, statistics, idle citizens, an army overview, attack alerts (Home to look), selection rings, a tech tree on F11, a game wiki, army commands (Attack Move, Guard, Follow, Hold Fire) and F12 for graphics settings without leaving the match. |
| <img src="docs/images/match-report.jpg" width="440"> | **The match report.** Every player's score, age and result when a match ends, with graphs of score, ages, military and economy over the whole match. |
| <img src="docs/images/online.jpg" width="440"> | **Online play.** Log in, find and host games through [NeoEE](https://www.neoee.net/)'s servers, in Re-Vision's own online pages. When you host, Re-Vision asks your router to open the game's ports. Players with any screen or HUD size can play together. |
| <img src="docs/images/launcher.png" width="440"> | **The launcher.** Screen and HUD size, quality presets, frame-rate limit and a hotkey editor before you play. It checks this page for a newer Re-Vision and can make a problem report for you. |

**Game modes** for random maps: Standard, Fast Start, Nomad, Regicide, Battle of the Ages and Time Rift, with smarter computer players, the German campaign's **Engineer** (optional) and "Age" instead of "Epoch" throughout.

## Install

1. Have **Empire Earth Gold Edition** from GOG installed (Empire Earth and The Art of Conquest). Re-Vision does not include any of the game's files.
2. Download **`Re-Vision Setup.exe`** from the [latest release](../../releases/latest) and run it. It finds your games, picks your screen size and builds the one game. NeoEE does not need to be installed: Setup makes the files for online play from your own game.
3. Start **Empire Earth Re-Vision** from the desktop. The launcher opens first: pick your settings and press Play.

Everything Setup changes is backed up in the `EE2K-backup` folder. To remove Re-Vision: *Windows Settings › Apps › Empire Earth Re-Vision › Uninstall*.

## Online play

- **Log in and play:** *Multiplayer* opens Re-Vision's online pages on NeoEE's servers: log in (or create an account), pick a room, host or join a game. Games made by Re-Vision players are marked, and the host's Re-Vision mode applies to everyone.
- **Hosting:** Re-Vision asks your router (UPnP) to forward the game's ports. If the router refuses, forward **TCP and UDP 33334–33336** to your PC.
- **Who can play together:** any screen or HUD size. Everyone in a game needs the same Re-Vision version (shown in the main menu). With the Engineer off, players without Re-Vision can join too.
- **Joining a game with a password:** Re-Vision asks for it on its own card when you press Join.

## Problems?

**Report a problem** (top right of the launcher, or in the game's Settings page) makes a report with what we need (names on your PC are replaced). Open an [issue](../../issues) and attach it, or `ee2k_renderer.log` from the game folder. Each Re-Vision page can be turned off in `ee2k_renderer.ini` (for example `RandomMapPage=0` shows the game's own screen).

## Building from source

The source is in [`src/`](src): the renderer and launcher (C, MinGW-w64), Setup (NSIS and PowerShell) and the Python tools that build the interface data from your own copy of the game. See [BUILDING.md](BUILDING.md).

## Credits

- [NeoEE](https://www.neoee.net/) and the Empire Earth Reborn team for keeping online play alive; NeoEE's online files are included with thanks
- EE-modders: *Empire Earth DB Editor* (MarcoForlini, zocker_160) and *Empire Earth Studio II* (file formats)
- j-frei: *EmpireEarthZoomChanger* (camera constants)
- akacross: *empire-earth-d3d9* (MIT) and the Empire-Unearthed *OpenEE64* notes, which helped map the game's internals
- Dege: *dgVoodoo2* (optional fallback renderer, downloaded from its official release, not bundled)
- Fonts: Cinzel (Natanael Gama) and Josefin Sans (Santiago Orozco), SIL Open Font License

## Disclaimer

Empire Earth Re-Vision is a free fan project. It is not affiliated with or endorsed by Sierra, Activision, Stainless Steel Studios, Rhino or GOG. *Empire Earth* is a trademark of its owners. You need your own copy of the game; no game files are distributed here.

The Re-Vision source code is released under the [MIT License](LICENSE).
