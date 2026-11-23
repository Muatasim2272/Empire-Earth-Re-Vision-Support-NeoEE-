# Changelog

All versions of Empire Earth Re-Vision (called "Empire Earth 2K" before 3.0).

## v3.10.0 - smarter computer players

- New `computer.c`. The game's computer player takes about 125 settings from dbcpbehavior.dat, loaded once into a
  table at 0x8cfa80 (0x38-byte records at their ID: +0x10 first value, +0x1c second, +0x30 a float); each computer
  player copies them in its constructor (around 0x431740) when a match starts. Their names and help are the scenario
  editor's "Set AI Variable" strings (Language.dll 28000 + ID, 28500 + ID); checked in the code for Epoch Frequency
  (28, read by EECPCivilizationManager::SetNextEpochAdvanceTime) and Research Frequency (15, read by
  EECPResearchManager::SetNextRandomResearchTime). When Start is pressed on a single player random map, Re-Vision
  writes its values into the table and puts the game's own back once the match runs; network games are never
  changed (every PC works out the computer players' moves itself).
  - All matches: Epoch Frequency 20-30 min (50-70), Initial Attack Delay 12-20 (20-40), Attack Frequency 8-11
    (14-17), Military Units to Train 20 % (10 %), Research Frequency 50 s (100), Capitol Upgrade 30 min (60),
    Attack for Revenge 40 % (10), Attack to Claim Resource 30 % (20), Expansion Timer 300/200 s (600/400),
    Resource Drop-off Distance 25 (36).
  - Nomad: Town Center Upgrade Timer 1 min, Capitol Upgrade Timer 8 min (a computer player in Nomad built only
    settlements and stayed at 5 citizens). Regicide: Hero Usage 0 (no king in attack groups), Town Guard 70 %.
- Allies: EEMSendFlare's handler (0x4bd6db) calls player vtable +0x98 for each of the sender's allies (the vector at
  player +0x884); EEComputerPlayer's (0x43d724) hands the place to its EECPCombatManager, which sends a share of its
  army. Re-Vision builds the same flare (0x659ca2, tiles x/y) and runs the handler when this player is attacked
  (matchinfo.c's attack alerts, one every 40 s), and hooks the flare and in-game chat handlers (vtable slots
  0x828674, 0x829394): an ally answers a flare in the chat, and a chat line asking for a resource ("send 300 wood")
  moves up to a third of an ally's stock (player +0xaf8) to this player, once per resource every 90 s.
- Chat: a line in the game's chat from a computer player through the chat panel's add (0x661e91: colour +0x438,
  name +0x24, text) - on a new age (statistic 12), a lost Capitol, heavy losses, buildings razed, giving up.
- `[Computer] Enabled / Chat / Allies` (all 1). Tests: `[Debug] CpWatch=1` logs every player's units, buildings,
  age and stock each game minute; `CpChatTest=1` makes computer players speak every 30 s.

## v3.9.9 - one launcher for every copy, the game's own age price, resource rates

- Launcher: a game picker under the header (four cards: Empire Earth GOG / Gold, The Art of Conquest, NeoEE's Empire
  Earth, NeoEE's The Art of Conquest). Each copy keeps its own launcher next to its game and its own settings; each
  launcher writes its folder to `HKCU\Software\Re-Vision\Copies` (EE, AoC, NeoEE, NeoAoC). The picker reads those,
  the copies Setup registered in Windows' Apps list, NeoEE's usual folders and the folders next to each copy (The Art
  of Conquest sits beside Empire Earth). Picking another copy saves these settings and opens that copy's launcher in
  the same place (`--here --at x y`). `HKCU\Software\Re-Vision\Last` is the copy picked or played last; a launcher
  started without `--here` (the shortcut) opens that copy's launcher instead. One shortcut, "Empire Earth Re-Vision"
  (the "(NeoEE)" one is removed); the uninstaller points it at another copy that still has Re-Vision.
- The Art of Conquest: ee2k_aoc.ps1 copies the launcher next to EE-AOC.exe. There it shows the renderer's settings
  only (no screen size, HUD size or Engineer: no Re-Vision menus there), uses `Software\SSSI|Neo\Art of Conquest`
  and Play starts EE-AOC.exe. The window is made smaller when the screen is too short for it.
- Next-age tooltip: the price is the game's own (the tech's node in the player's tree, 0x4019a1, its cost for each
  resource through the node's vtable[3] and the player's modifier at vtable+0x6c) - it can differ from
  dbtechtree.dat. While the age is researched: the percentage and the time left (the Town Center's / Capitol's time
  left at +0x27c over the tech's build time), "about m:ss left at this game speed".
- Resource tooltip: point at a number in the resource bar: gathered per minute of game time (the game's own
  gathered statistics, sampled every 5 s of game time) and a bar for each of the last five minutes.
- Game modes: the Mode list also uses the Windows pointer (GetCursorPos mapped to the game's picture) when the game's
  own cursor does not move (NeoEE's copy); the first clicks on the setup screen are logged.
- Notices: sized to their text, anti-aliased round corners; a mode's rule notice once, when the match begins.
- Match report: the spaced-out title ("VICTORY", "DEFEAT") is measured with its letter spacing, so it is centred
  and no longer clipped.

## v3.9.8 - game modes: Fast Start, Nomad, Regicide

- A "Mode" list on the game setup screen, drawn by the renderer under the game's own "Game Unit Limit" (found by its
  label as the game draws it; the rows' spacing from "Ending Age"), after the text of that DC session. Click, pick,
  a rule box in the right-hand column. The choice is kept in `[Modes] Choice` and used when Start is pressed on a
  Random Map setup (EEUIELEStart; the screen's opening events tell single player, host and client apart).
- How a mode reaches the map: every random map includes "Common\Common Initial Units" or "Common\Tourney Common
  Initial Units", which place each player's starting units. The map generator plugin (Default.dll, loaded by the
  engine with LoadLibraryExA for each use) reads them with fopen; with a mode, Re-Vision hands it the mode's own copy
  from EE2K\modes\<mode> (made by modes/make_modes.py from the game's two files).
  - Fast Start: the game's start plus three houses and a barracks (PlaceUnit at fixed spots; a granary there crashed
    the game, and PlaceUnitInRing is not used by the game's own maps and also crashed it).
  - Nomad: no Capitol; each citizen at its own spot 3 to 7 tiles from the start (farther spots are dropped).
  - Regicide: a king (the hero "Alexander the Great", h1-4) next to the Capitol.
- Regicide's rule (modes_frame, on the game's thread): each player's king is the hero found in his units in the
  first seconds; when that unit is gone from his units (killed or converted), his player is out: this PC's own
  player through the game's own Resign (an EEMResign message to everyone, as the in-game menu sends it), a computer
  player in single player through the resign's own steps for that player (0x52e2b7, then 0x55bcea(2)). A notice
  tells everyone.
- Single player only in this version: in a network game each PC generates the map, so all need the same mode
  before Re-Vision can send the host's choice; the list says so there and Standard is used.

## v3.9.7 - clearer minimap, Discord status

- Minimap: the players' dots live in the game's 64 x 64 layer over the map (black for unexplored land, clear for
  explored, a player's colour for units and buildings, softer colours for forest and food). Those dots are now
  taken out before the layer is smoothed and drawn back as sharp squares, one texel larger, with a dark edge in a
  darkened version of their colour; forest and food stay soft. `[Renderer] MinimapDots=0` turns it off.
  `[Debug] MinimapDump=1` writes the game's two minimap pictures every 10 s (ee2k_minimap_128.raw / _64.raw, BGRA).
- Production queues: checked in a match; the queued count shows in the larger queue font of 3.9.
- Discord status (discord.c): over Discord's local pipe (discord-ipc-0..9) a handshake with `[Discord] ClientId`,
  then SET_ACTIVITY when the text changes: the age ("Bronze Age"), "Single player / Multiplayer · N players" and
  the match's start (game time over game speed, so a loaded game shows its real length), or "In the menus". Tried
  again every 30 s while Discord is not running. Only "Empire Earth.exe" without neoee.dll (NeoEE has its own
  status) unless `OnNeoEE=1`; `Status=0` turns it off; no ClientId, no status.

## v3.9.6 - a cleaner top bar

- The match time moved from the match block to the top bar: a clock and the time on the left epoch bookend,
  drawn by the renderer right after the text of the DC session that drew the age name (so over the bar and under
  the cursor). Its place follows the HUD size (dbuiback "SRM Epoch Top Left Bookend", scaled like scale_hud).
- The era icon chains beside the age name are gone: both epoch bookends in the five HUD atlases are now a plain
  panel with the bar's trim (theme/hudskin.py `PLAIN_BOOKENDS`).
- Pointing at the age name (the title plate) shows a tooltip under the bar: the next age's name (from
  Language.dll where it has one), food / gold / iron have and need with progress bars, then "Still needed: ..."
  or "READY: research it at your Town Center or Capitol" ("Researching it now" while it is researched). The age
  name is underlined in gold meanwhile.
- The match block: the time and the "age needs ..." line are gone; the idle citizens button spans the row.
- `[Renderer] TopBar=0` restores the 3.9.5 layout. `[Debug] TopBarTipTest=1` keeps the tooltip open.

## v3.9.5 - no NeoEE freeze in single player, Setup finds GOG's Gold Edition

- NeoEE: its TCP Protocol.dll hands the binding of the game's socket to neoee.dll's `punch_hole`, which first
  asks NeoEE's server whether the port is reachable and waits for its time-outs, tries UPnP and punches holes - on
  the game's main thread, also for the little server of a single-player game (10-20 s of a frozen picture,
  "freeze:" lines in the log with the main thread in mswsock). In single player Re-Vision now binds the socket to
  the port the game asked for itself (read from the plugin's frame after checking its code) and skips the call;
  network games call it as before. The plugin finds `punch_hole` with the game's GetProcAddress, which is watched
  for that name. `[Network] NeoEESinglePlayerCheck=1` turns this off.
- The game speed buttons are no longer locked in single player by the game's Lock Speed option.
- Setup: the browse button opens a file window for "Empire Earth.exe" / EE-AOC.exe instead of the folder tree;
  a typed path to the .exe works too; "Empire Earth Gold Edition" (GOG's folder name) is among the places it
  looks by itself.

## v3.9.4 - single player is single player again

- Fix: single-player games were taken for hosted network games (match block "you are the host", the
  "Hosting" notice, the router port, the game speed put back). A single-player game listens on the game's
  TCP port too, and the game's "single player" event, which 3.7 relied on, is not fired on every way into a
  game (loading a save, for one) and comes only after the port is open. Now a game counts as a network game
  only when the game's lobby code (the LAN / Direct Connect room, the online lobby) made a connection; that
  lasts until the game has had no connection for 30 seconds.

## v3.9.3 - hotkeys for the unit commands

- Launcher > Hotkeys: the 21 unit commands (the buttons in the command row, position 46 in dbButtons.dat) with
  their letters (dbuihotkey.dat: 1 = A ... 26 = Z). A change writes `Data\db\dbButtons.dat`, the game's own file
  (`EE2K\hotkeys\dbbuttons.original.dat`, or the file another mod had put there, kept as `dbbuttons.base.dat`) with
  only those keys changed, and `EE2K\hotkeys\active.txt`. All keys back to the game's own: the file goes again.
- The data check: the renderer compares the file with its base byte by byte (only the last 4 bytes of each
  224-byte record may differ) and then takes it out of the number, so the main menu's version and online play
  stay as they were. Uninstall removes the file (or puts the other mod's back).

## v3.9.2 - softer distance haze and ground mist

- Distance haze: an exponential curve over the view's depth instead of a squared ramp, so it gathers
  smoothly; the far land is desaturated before it fades; the air colour (per age) is a little lighter
  towards the horizon. Unexplored (black) land still stays dark.
- Ground mist: world-fixed value-noise patches drifting slowly over the land, denser with distance and
  weaker on units, trees and buildings. Amount per age (most in the early and the industrial ages), more
  in rain and snow. `[World] Mist` scales it (0 = off); it follows `Haze` and the World look switch.

## v3.9.1 - updates from the launcher, sharper buttons

- Auto-update: at every start the launcher asks GitHub for the latest release of the repository in
  `[Update] Repo=owner/name` (empty: no check; `Check=0` turns it off). A newer version (the release's tag,
  `v4.0` or `4.0`) shows as a gold line; a click downloads the release's Setup (the asset with "setup" in its
  name, ending in .exe) to the temporary folder, checks that it is a Windows program, starts it and closes the
  launcher. When GitHub's hourly API limit is reached the release page and its file list are used instead.
- Sharp buttons: the renderer swaps 35 small textures for 4x pictures (EDSR x4, tools/gen_hdicons.py) - the
  buildings' portraits and buttons and the formation and stance buttons, which the HD pack leaves out because
  the interface addresses them by texel. The game keeps its own texture size; only the Direct3D 11 texture
  behind it is bigger (with mipmaps). The pictures are found by a hash of the game's texture (`EE2K\hd\<hash>.rvt`).
  `[Renderer] SharpButtons=0` turns it off.

## v3.9 - attack alerts, selection rings, the tech tree, The Art of Conquest

- Attack alerts: the hit points of your own units are watched four times a second (the same walk over the
  game's unit list as the army overview). When they drop, a notice says what is under attack (buildings
  first, then citizens, then the army) and a red plate under the army overview offers to look: a click on
  it, or Home, moves the camera there the way the game's own Idle Citizen button does. One alert per place
  every 20 seconds. `[Renderer] AttackAlerts=0` turns them off.
- Selection rings: a ring on the ground under each selected unit of yours (gold for heroes), drawn with
  the game's own camera at the moment it switches from the 3D view to the HUD, so the HUD still covers them.
  Buildings keep the game's own outline. `[Renderer] SelectionRings=0` turns them off.
- Tech tree: F11 in a match opens a page with what each age brings, card by card for each building: new
  units, research (with what it does), buildings and wonders, with their price. It opens on your age;
  Left / Right or the buttons go through the ages; Esc or F11 close it. Made from Re-Vision's rules; the
  names come from the game's own Language.dll. `[Renderer] TechTree=0`, `TechTreeKey=F9|F10|F11`.
- Minimap: the map picture and the explored-area mask are smoothed (Catmull-Rom, 4x) and a little
  brighter and more saturated.
- Production queues: the numbers on the train and research buttons use a 1.4x bold font with a shadow.
- The Art of Conquest: Setup finds it next to Empire Earth (GOG Gold: "Empire Earth - The Art of
  Conquest", NeoEE's copy too) or when you browse to it, and can install the Re-Vision Renderer there
  (EE2KDisplay.dll, ee2k_renderer.ini, the game's renderer setting; ee2k_aoc.ps1). The renderer finds the
  Art of Conquest's own registry key; everything that reads Empire Earth's memory stays off there.

## v3.8 - army overview, smoother frames

- Army overview: a small plate under the top bar shows your army during a match - the total, then
  infantry, archers, cavalry, siege, tanks, mechs, aircraft, ships and heroes (only the groups you have),
  counted four times a second from the game's own unit list. `[Renderer] ArmyOverview=0` hides it.
- Smoother frames at 144-240 Hz: with vertical sync off, frames are shown the moment they are ready
  (Windows' compositor no longer holds them to its own refresh), at most one frame waits in the queue (less
  input lag), and the frame rate limit waits with a high-resolution timer (Windows 10 1803 and later), so
  limits like 144 or 165 hold to a fraction of a millisecond with less CPU spinning.
- Single player is no longer taken for hosting (no router port, no "Hosting" notice, no "you are the
  host" next to the game speed).

## v3.7 - next-age reminder and repair

- Next age: the match block in the unit panel shows what the next age still needs ("age needs 300 gold,
  120 iron"), "NEXT AGE: READY" in gold once you can afford it, and "researching" while it is on its way.
  When it becomes affordable a notice says so - once, and once more two minutes later if you haven't
  started it (`[Renderer] AgeReminder=0` turns the notices off). The stock is read from the game's own
  resource counters and the prices are the game's (the same for every civilization).
- Repair: the launcher checks the install at every start - Empire Earth.exe (its memory flag and, on the
  GOG / Gold game, Re-Vision's patches), the renderer (EE2KDisplay.dll and the game's renderer setting),
  the menus and HUD files, the settings file and the files Setup installed. NeoEE's updater, for one, puts
  its own files back. If something is off, a gold line above the buttons says what; one click repairs it
  (Windows asks for permission once for the files in Program Files). Missing files: run Setup again.

## v3.6 - idle citizens, playing in a window, and a problem report

- Idle citizens: the match block in the unit panel shows how many of your citizens stand idle (gold when
  any do). Click it to select the next one - it runs the game's own Idle Citizen button, so it works the
  same way (and counts as a hotkey in the statistics).
- Window mode: launcher > Display > Window plays the game in a normal window with a title bar, in the
  screen's shape (`[Renderer] Window=1`, `WindowSize=85` = percent of the screen's height). The desktop
  stays visible and Alt+Tab is instant; the game's own attempts to cover the screen are turned back.
- Report a problem (launcher, top right): one click saves a text file on your Desktop - Windows version,
  monitor, the game copy, how the last game ended, the settings and the end of ee2k_renderer.log (and
  dreXmod's log on NeoEE), with your Windows user name and PC name taken out. Nothing is sent by itself.
  When the last game crashed or was ended in Task Manager, the launcher says so and the link is gold.

 - Setup fixes, a calmer main menu, and a freeze check

- Setup: the welcome page and the side banner say what you get (new menus and HUD, sharp at 1440p and 4K;
  modern Direct3D 11 graphics; a launcher, in-game settings and a report after every match).
- Setup: choosing your game folder with Browse now works for the GOG / Gold game: Setup checks the folder
  at once and ticks the GOG / Gold line (or the NeoEE line). GOG's Gold edition (the game one folder down,
  in "Empire Earth Gold\Empire Earth") is found by itself, and The Art of Conquest's folder gets a clear message.
- Setup: "Open the Re-Vision launcher now" starts the launcher from the folder Setup installed into
  (it opened a File Explorer window on some PCs).
- The age timeline strip (Prehistoric to Nano) is gone from the main menu, the splash screen and the
  other menu pages.
- Renderer: when Windows does not show the game's pictures (another window over the game; seen with NeoEE),
  the renderer switches to Windows' older way of showing them. `[Renderer] FlipModel=0` uses it from the start.
- Renderer: a freeze check writes to ee2k_renderer.log for the first ten minutes: new pictures, mouse and
  keyboard reads, the window in front, and where the game is when no picture comes for 4 seconds.
  `[Debug] FreezeCheck=0` turns it off.

## v3.5 - the match report, NeoEE, the Engineer, and multiplayer with every HUD size

- NeoEE (online play): NeoEE's Setup installs its own copy of Empire Earth (usually in
  C:\Program Files (x86)\Neo Empire Earth\Empire Earth), and only that copy plays online with other
  NeoEE players. Re-Vision now installs on it too, in the same go: Re-Vision Setup finds every copy
  of the game on the PC (the GOG game and NeoEE's) and installs into all of them with one click.
  Each copy gets its own shortcut and its own entry in Windows Settings > Apps. On NeoEE's copy:
  - everything works: the menus and HUD, the renderer, the match information and game speed, the match report, "Age" instead of "Epoch", the router port;
  - the version in the main menu is NeoEE's own (v2.00.3750 with NeoEE 2.0.0.5 and dreXmod 3.4), so you can join NeoEE players who don't have Re-Vision, and they can join you;
  - NeoEE's own rules for the diplomacy window (no tributes, no custom chat targets) stay;
  - the Engineer starts switched off (NeoEE players without Re-Vision don't have it);
  - Empire Earth.exe is NeoEE's own: Re-Vision only lets it use up to 4 GB of memory (it needs more than 2 GB together with NeoEE's dreXmod). The camera zoom is NeoEE's dreXmod's (`dreXmod.config`, `<Camera>`).
- The match report: when a match ends (or you quit and view the statistics), a report opens over
  the game's Post Game Statistics. It shows every player with their score, age and result
  (VICTORY / DEFEAT), and four graphs over the whole match:
  - **Score**: the game's own score (the one on its Summary page) at every moment of the match
  - **Ages**: when each player reached each age
  - **Military**: army size, units killed, units lost
  - **Economy**: all resources gathered, or food, wood, stone, gold, iron; or the population

  Move the mouse over a graph to read every player's value at that moment; click a player's card to
  hide or show their line. "Game statistics" (or Esc) shows the game's own pages, the MATCH REPORT
  button in their top-right corner brings the report back, and CONTINUE leaves the statistics like
  the game's "Exit Game Summary". The game keeps a history of only a few numbers, so Re-Vision
  records the rest while you play, every 10 seconds, for every player. A saved game: the army,
  citizens and ages before it come from the game's own history, the score and the resources from
  the moment it was loaded. Turn it off with MatchReport=0 in ee2k_renderer.ini.
- The Engineer from the German campaign can now be trained in random maps and multiplayer: at the
  Barracks, from the World War I Age to the Nano Age (40 food, 40 iron). It is a builder: it
  builds fast and is the only unit that builds Barbed Wire (5 wood) and Pillboxes (a machine-gun
  bunker: 100 stone, 30 iron). The launcher's "Engineer unit" switch turns it on (the default) or
  off. It changes the game's rules, so in a multiplayer game every player needs the same setting;
  the game itself refuses a player with different rules ("To join this game you need version").
  Play with it off to play with people who don't have Re-Vision.
- Multiplayer between different HUD and screen sizes: the game checks that all players have the
  same files before they join, and Re-Vision's menu and HUD files (different for every HUD size
  and screen size) made players fail that check - even two Re-Vision players with different HUD
  sizes could not play together. Re-Vision now leaves its own menu and HUD files out of that check.
  With the Engineer switched off, a Re-Vision player passes the same check as a player with the
  original GOG game: the version in the main menu's top-left corner is then the same as without
  Re-Vision (v2.00.3466 with the GOG game). Players can compare it to see whether they can join.

## v3.4 - online play

- Finding each other online: the game's own Sierra lobby is gone. NeoEE (https://www.neoee.net/), a
  community project, brings it back: install NeoEE, then Multiplayer > Internet opens its lobby with
  the list of open games and chat. The launcher shows "Online play: NeoEE found" when it is
  installed, otherwise a link to its website. LAN and Direct Connect (Multiplayer > Other
  Multiplayer) work as before. Note: the match information block and the speed buttons below need
  the GOG "Empire Earth.exe"; with NeoEE's own exe they stay off until a later update.
- The router port opens by itself: when you host a game, Re-Vision asks your router (UPnP) to
  forward the game's ports to your PC and closes them again when you stop hosting. A notice at the
  top of the screen says whether it worked and shows your internet address, which other players
  can type into Direct Connect. If your router is itself behind another router or your provider's
  network (CGNAT), the notice says so: then players on the internet cannot reach you directly and
  someone else should host. Settings file: [Network] AutoOpenPort=0 turns this off.
  If the router refuses (UPnP switched off in the router), forward these ports to your PC by hand
  in the router's settings: TCP and UDP 33334, 33335 and 33336. Windows asks once whether Empire
  Earth may use the network: allow it on private networks.
- Game speed in multiplayer: only the host sets it. The host's Normal / 2x / 3x buttons in the unit
  panel always work (also when "Lock Speed" was ticked in the game setup). The other players see
  "set by the host" with the buttons greyed out, and the game's own speed keys do nothing for
  them. A player without Re-Vision can still press the game's speed keys: the host's Re-Vision then
  puts the host's speed back at once. 3x also works for players without Re-Vision.
- "Age" instead of "Epoch" everywhere in the game: "Starting Age", "Ending Age" and "Random Age" in
  the game setup, "Bronze Age" instead of "Epoch Bronze", the statistics, the scenario editor and
  the menus ("AGE 03 / 14"). The original texts are kept in EE2K-backup and come back with the
  uninstaller or [Text] AgeNotEpoch=0 in the settings file.
- The main menu and the loading screen no longer show "From the Stone Age to the Nano Age".

## v3.3 - a living world

- Fire light: burning buildings, torches, fire arrows and cannon fire light up the ground and the
  units around them in warm, flickering light (up to 12 fires at once).
- Soft smoke and fire: smoke, dust and flames fade out where they meet the ground and walls, so the
  hard cut lines are gone. The air above fires shimmers with heat.
- Wind: trees sway, each a little differently, and more strongly while it rains.
- Cloud shadows drift slowly across the map (lighter in the rain and in snow).
- Weather that changes the ground: while it snows, snow settles on roofs, rocks, trees and the
  ground, and melts away after the snow stops. After rain the ground is darker, with shiny
  puddles that reflect the sky, and it dries over about a minute. Ripples show in the puddles while
  it still rains.
- Terrain detail: depth and bumps on grass, dirt, rock and cliffs, lit by the sun. They are
  strongest when you zoom in.
- Each one has its own switch: in the launcher under "Living world", in the F12 panel (the row
  at the bottom; arrow keys and Space work too), and in ee2k_renderer.ini, [World]: FireLight,
  HeatShimmer, SoftSmoke, Wind, CloudShadows, GroundWeather, TerrainDetail (0 = off, 1 = normal).
  The Low quality preset turns them all off.
- Distance haze no longer lights up the black, unexplored part of the map.

## v3.2 - match information in the unit panel

- In a match, the empty left part of the unit panel shows:
    the match time (the game's own clock, as F11 shows it);
    four statistics of your empire: units killed, units lost, buildings razed and buildings lost
    (the game's own counters, the ones the post-game statistics use);
    game speed buttons: Normal, 2x and 3x. They send the game's own speed change (the same as
    Numpad + / -), so multiplayer handles it like the game's own hotkeys (not tested in multiplayer
    yet); when the host locked the speed the buttons are greyed out. 3x is faster than the game's own top speed (2.5x).
  It shows when the panel has room for it: HUD size 100% on 16:9 screens, every HUD size on an
  ultrawide screen. ee2k_renderer.ini, [Renderer] MatchInfo=0 turns it off.
- The edges of the unit panel and the minimap are now the panels' own frame: the gold line along
  the top turns the corner and runs down the side (they were separate posts with diamonds).

## v3.1 - settings in the game, more screen sizes, a one-file installer

- Settings inside the game: press F12 during a match (or in the menus). A panel opens over the
  game with the frame rate limit and counter, vertical sync, quality preset, anti-aliasing,
  shadows, ambient occlusion, world look, water and weather. Every change shows at once; Done, F12
  or Esc closes the panel and saves the settings (the same ones the launcher shows). The arrow
  keys work too. While the panel is open the game gets no clicks or keys, but it keeps running
  (pause first with F3 in single player if you like).
- Screen sizes: 1920x1080, 2560x1440, 3440x1440 (ultrawide) and 3840x2160 (4K). Pick it in the
  launcher ("Screen size", your monitor's own size has a gold mark) or in Setup. The menus, the
  HUD and their text are made for each size: on 1080p the text is in proportion, on 4K it is
  large enough, and on an ultrawide monitor the menus and the HUD fill the whole width (the menu
  art is drawn for 21:9). HUD sizes 100 / 115 / 130% work with all four. When the launcher opened with the game
  and you change the screen size, the game closes and starts again by itself (it reads its
  resolution before the launcher opens).
- "Re-Vision Setup.exe": one file that finds your Empire Earth folder (GOG and the usual places),
  asks for the screen size, HUD size and HD textures, and installs with a progress bar. Windows
  Settings > Apps then lists "Empire Earth Re-Vision" with an Uninstall button. It does exactly
  what "Install Re-Vision.bat" does (same backups, same uninstall), so you can use either.
- Weather in the launcher now has Off / Auto / Snow / Rain (Snow and Rain: on every map).

## v3.0 - Empire Earth Re-Vision

- New name: the mod is now "Empire Earth Re-Vision". The renderer is the "Re-Vision Renderer"
  (Game Settings > Video > 3D Acceleration), the launcher is "Re-Vision Launcher.exe" and the
  shortcuts are "Empire Earth Re-Vision" on the desktop and in the Start menu. The main menu says
  RE-VISION under the title. Upgrading from 2K: just run "Install Re-Vision.bat"; it removes the
  old "EE2K Launcher.exe" and the old shortcuts, and switches the game to the renamed renderer
  (also done by the renderer itself the first time the game starts). Your settings in
  ee2k_renderer.ini are kept. Some files keep their old names on purpose (ee2k_renderer.ini,
  EE2KDisplay.dll, the EE2K and EE2K-backup folders), so upgrades and uninstalls keep working.
- The last of the old painted buttons are redrawn in the Epoch Timeline style (139 buttons):
    the top-bar icons (objectives, chat, diplomacy, menu, ...);
    the briefing screen (map, history, hints, film, play and exit);
    the Civilization Builder (open, save, OK and exit);
    the frames around the command buttons, now thin navy-and-cyan instead of grey metal;
    the ring around the round action buttons (gold-to-cyan, like the timeline);
    the buttons next to the minimap (idle citizen, idle military, hidden units, flare) and the
    civilization and briefing alerts.
- The launcher now opens whenever the game starts, also from GOG Galaxy or the game's own
  shortcut. Choose your settings and press Play; the game goes on with them in the same run.
  Closing the launcher (X or Esc) then quits the game. Don't want it? In the launcher set "Open
  the launcher when the game starts" to Off (ee2k_renderer.ini, [Launcher] OpenWithGame=0); the
  Re-Vision shortcut still opens it.
- "Restore defaults" button in the launcher: every setting back to the mod's defaults (100% HUD,
  no frame rate limit, High preset); the comments in ee2k_renderer.ini are restored too.
- The launcher remembers the quality preset you picked: after you change one graphics setting it
  shows "High, changed" (it used to say just "custom"). The help text no longer runs out of its box.

## v2.8.1 - the Re-Vision launcher and a frame-rate limit

- A launcher opens before the game: "Empire Earth Re-Vision" on the desktop and in the Start menu (the
  installer makes both), or "Re-Vision Launcher.exe" in the game folder. Choose, then press Play:
    Display & performance: HUD size (100 / 115 / 130%), frame rate limit (60 / 120 / 144 / 165 /
      240 / no limit - your monitor's rate is marked in gold), vertical sync, a frame rate
      counter, and the renderer (DirectX 11, or dgVoodoo for PCs where DirectX 11 gives trouble).
    Graphics: a quality preset (Low / Medium / High / Ultra) or each part on its own:
      anti-aliasing, shadows, ambient occlusion, world look (epoch colour, glow, haze, lighting),
      water and weather.
  Pointing at a setting explains it. Everything is saved in ee2k_renderer.ini (only the values
  change, the comments stay) and the HUD size files, so the game starts with it. Esc closes the
  launcher without starting the game. Starting "Empire Earth.exe" directly still works and uses
  the last settings.
- Frame rate limit: the Re-Vision Renderer can hold the game at a chosen frame rate (it waits before
  each frame is shown). ee2k_renderer.ini, [Renderer] FrameRateLimit=0 (no limit) or a number.
- Frame rate counter: the frames per second in the top-left corner. [Renderer] FrameRateCounter=1.
- "Change HUD size.bat" still works; the launcher is simply the easier way.

## v2.8 - the look of the 3D world (Re-Vision Renderer stage 6)

All of this changes only the 3D view: the HUD, text and cursor stay exactly as they were.
Every part can be turned down or off in ee2k_renderer.ini, section [World] (Enabled=0 = the 2.7
look).
- Colour per epoch: each epoch has its own light, matching the Epoch Timeline theme - warm amber
  in the Prehistoric and Stone Ages, golden in the Copper and Bronze Ages, grey in the Dark Age,
  smoggy in the Industrial Age, washed-out in the World Wars, cool blue in the Modern, Digital
  and Nano Ages. It follows the epoch name in the top bar and fades over a few seconds when you
  advance. EpochColour=0..1.5.
- Bloom: a soft glow around the brightest parts of the picture (fire, explosions, sun glints on
  water). Bloom=0.35 (0 = off). Weaker on snow maps.
- Haze: the far part of the view fades a little into the epoch's air colour. Haze=1.0.
- Water: moving waves, the sky and nearby ships, docks, buildings and trees reflected in the
  water, sun glints, lighter shallows and foam along the shore. Water=1, Waves, Reflections,
  ShoreFoam.
- Lighting: units and buildings are lit per pixel, with light from the sky above, a soft rim on
  their edges and highlights from the sun, so they look less flat. PixelLighting=1,
  Highlights=0.6.
- Weather: snow falls on winter maps (found from the colour of the ground), and on grass maps a
  rain shower passes now and then (the first about 5 minutes into a game). Weather=auto / snow /
  rain / off, WeatherAmount=1.0.
- Choose Civilization screen: it fills the whole screen (its background was squeezed into the
  middle and showed a second copy of the timeline), and its two lists are navy with light text
  (they were grey-green with black text).

## v2.7.4 - a frozen piece of the map next to the minimap

- v2.7.3 could freeze a rectangle of the map to the left of the minimap: that part stopped
  updating and showed an old picture of the map (doubled trees, old selection boxes) while the
  rest of the view moved on. The v2.7.3 fix protected any large picture drawn over the minimap
  area; now it protects only the HUD's own unit panel and minimap panel (opaque, drawn after the
  3D view, against the screen edge, seen in three frames in a row). The black box over the unit
  panel stays fixed.
- If the frozen piece or the black box ever comes back, send ee2k_renderer.log: the lines that
  start with "HUD protection" name the exact area and picture involved.

## v2.7.3 - the black box over the unit panel

- Selecting a unit or building no longer leaves a black box over the right half of the unit panel
  (over the hit points and other stats). The game keeps its 3D view off the HUD by protecting a
  fixed area sized for the original, narrower unit panel, and it does not redraw the panel in every
  frame. At high frame rates the map was drawn over the rest of the wider HUD panel between
  redraws; where the map is unexplored (black), that showed as a black box. The Re-Vision Renderer now
  protects the whole panel, at every HUD size. ee2k_renderer.ini, [Renderer] HudProtect=1
  (0 = the old behaviour).

## v2.7.2 - the new look on every screen

- Frames: the settings panels, the scenario / saved-game lists, the campaign description box and
  the other menu panels use the same navy rail with the cyan line as the in-game menu (they had a
  teal metal frame).
- Check boxes, radio buttons, scroll arrows, the slider handle and the drop-down button are
  redrawn in navy with cyan marks (they were grey metal). Diplomacy, game setup, settings and the
  post-game screens all use them.
- Lists, text fields and drop-down boxes are navy with a thin cyan edge instead of black with a
  grey 3D bevel, and the selected row is a muted blue instead of bright pure blue.
- Civilization Builder: the two bonus lists are dark like the rest of the screen, with light text
  (they were light parchment with black text). The hovered row is blue instead of white.
- Button hints have a cyan outline.
- The message log (Previous Messages), the in-game menu's buttons, the post-game graph and the
  chat buttons are navy (they were olive / yellow-grey).
- Play Scenario: its background was squeezed into the middle of the screen and showed a second,
  narrower copy of the timeline and epoch panels. It now fills the screen like the other menus.
- The light text is a new renderer feature: wherever the game writes black or dark text onto a
  dark panel, the Re-Vision Renderer draws it light. ee2k_renderer.ini, [Text] LightOnDark=1 (0 turns
  it off); [Renderer] DialogStyle=0 still brings back the old parchment / grey look.
- With another renderer ("Direct3D", "Direct3D Hardware TnL" or the classic dgVoodoo mode) the
  game writes the Civilization Builder lists in black again, so switching renderer with the
  included .bat files also switches those two lists back to the light parchment (and
  "Use Re-Vision Renderer.bat" back to dark). If you pick a renderer inside the game's own settings
  instead, run the matching .bat once.

## v2.7.1 - fixes from the second test on a real PC

- Question boxes ("Do you wish to quit this game ...?", resign, restart and the like) and the
  button hints now have the HUD's look: a navy panel in the new cyan frame, navy buttons with a
  cyan outline and light text. Before they were beige parchment with grey buttons and black text.
  ee2k_renderer.ini, [Renderer] DialogStyle=0 brings back the parchment.
- The in-game menu (F10) has a new frame: a navy rail with the HUD's cyan line and small diamond
  corners instead of the gold curls. Its buttons are navy with one cyan outline (they were half
  gold, half teal); the same buttons are used in all the game's dialogs.
- Minimap frame: the divider beside the minimap is one straight line (its two halves were about
  4 px apart with a gap between them). It now starts exactly where the 3D view ends, so no strip
  of old picture shows next to it, and the resource bar's trim runs right up to it in the colour
  of the current epoch (it stayed gold in the later epochs).
- The divider on the right of the unit panel is straight as well.
- Top bar: the trim line runs unbroken across the whole bar (the two groups of epoch icons used to
  cut it, and they hung a little lower than the bar), the dark plate behind the epoch name is
  lined up with the bar, and the right-hand group of icons is no longer a mirror image (its
  symbols were flipped).
- Black areas: when the camera reaches the edge of the map, everything beyond the edge is black -
  the original game does the same; the camera stops with the map's edge in the middle of the
  screen, so half the view can be black there. If you see a black box anywhere else (for example
  over part of the unit panel), press Ctrl+Shift+F12 while it is on screen and send
  ee2k_renderer.log and the two dump_tb_*.bmp pictures from the game folder: they record exactly
  what was drawn in those frames.

## v2.7 - anti-aliasing and HUD size (Re-Vision Renderer stage 5, the last stage)

- Anti-aliasing: the 3D world is drawn with 4x multisampling, so the edges of units, buildings,
  walls, hills and trees are smooth instead of stair-stepped. Tree leaves (cut-out textures)
  get smooth edges too ("alpha to coverage"). The HUD, all text and the cursor are drawn after
  that on the normal picture, so they stay pixel-sharp.
  ee2k_renderer.ini, [Renderer]: AntiAliasing=0 / 2 / 4 / 8 (default 4), AlphaToCoverage=1.
- HUD and text size: the installer asks for 100% (normal), 115% (large) or 130% (extra large).
  The in-game HUD grows by that much - panels, icons, buttons, counters and their text - and
  menu text grows half as much (the menus' lists were laid out for the normal size).
  "Change HUD size.bat" switches it later without reinstalling. Upgrades keep your choice.
  Smaller than 100% is not offered: the game fixes the area of its 3D view, so a smaller HUD
  would not show more of the map, only leave empty strips around the HUD.
- The minimap keeps its size at every HUD size (the game draws it at a fixed size).

## v2.6.1 - fixes from the first test on a real PC

- Mouse cursor trail: the cursor no longer leaves copies of itself on menus and the HUD.
  Empire Earth draws its cursor from two threads and expects real page flipping (two screen
  buffers that swap every frame). The Re-Vision Renderer now flips two buffers exactly like the
  original hardware did, and draws the cursor thread's updates on the visible buffer.
- Crash or PC freeze soon after a map starts: the same two threads used the graphics card at the
  same time. On real graphics drivers that can crash the game or hang the driver. All graphics
  work now runs one call at a time.
- The same problem could cover parts of the unit panel (name, hit points, stats) with a black box
  after selecting units; it should be gone too.
- Minimap: it now sits at the right screen edge, so the map fills its whole frame (before, the
  frame ended in a plain panel and the map looked cut off).
- If the game ever crashes, ee2k_renderer.log now records where (module and offset).

## v2.6 - real shadows (Re-Vision Renderer stage 3)

- Units, buildings and trees now cast real shadows from the sun: a building's shadow has the shape
  of its roof and towers, trees throw long shadows across the ground, and units and buildings
  shade each other (a citizen walking behind a building gets darker). The sun direction comes
  from the game's own lighting, so the shadows match how the models are lit.
- The game's round dark blobs under every object are kept only faintly, as contact shading.
- Soft contact shading on the ground around units, buildings and trees (ambient occlusion), so
  objects stand on the ground instead of floating above it.
- Icons, effects, selection marks and the HUD are never darkened by shadows.
- Settings in ee2k_renderer.ini: [Shadows] Enabled, Strength, MapSize (1024/2048/4096), Soft,
  BlobShadows, SunDirection, MinSunHeight, and [Lighting] AmbientOcclusion. On a slow graphics
  card set [Shadows] Enabled=0 and [Lighting] AmbientOcclusion=0: the game then looks and runs
  exactly like v2.5.
- Needs a Direct3D 10.1 graphics card or newer (every card since about 2009). On older cards the
  shadows switch themselves off.
- Upgrading replaces ee2k_renderer.ini with the new one (with the new settings), so changes you
  made to it need to be made again.

## v2.5 - sharp text (Re-Vision Renderer stage 4)

- All menu and HUD text is now drawn by the Re-Vision Renderer itself: each word is smoothed by Windows'
  high-quality font rendering and then blended with whatever is behind it. Before, the original
  renderer's text was painted onto black and pasted on top, which gave hard, dark, jagged edges -
  most visible on light panels (Civilization Builder lists, the parchment dialogs).
- Text is also cheaper to draw: repeated words are kept in a texture and drawn by the graphics card,
  instead of copying the text area of the screen every frame.
- Choose the style in ee2k_renderer.ini, [Text] section: Mode=smooth (default), cleartype (uses the
  screen's colour sub-pixels - sharpest on most LCD screens) or original; Contrast= makes letters bolder
  or lighter; FontReplace= can swap the game's fonts (optional).
- Drop-down boxes (game setup, multiplayer, lobby, campaign) use a slightly smaller font so the text
  fits inside the box instead of running over its edges.

## v2.4

- In-game HUD: the separate blocks at the bottom corners are gone. The HUD's own panels now run to
  the screen edges (unit info panel to the left edge, bottom bar across the whole width, a panel
  right of the minimap), so the HUD reads as one piece. Because these are the game's own HUD pieces,
  they now disappear in campaign cutscenes like the rest of the HUD (v2.3 left blue boxes there).
- The HUD panels no longer have a scanline pattern (it showed as strong stripes on real monitors).
- Minimap: its clickable area now matches the area it draws on.
- Re-Vision Renderer stage 2: the renderer now draws the whole game with Direct3D 11 itself:
  * no DirectDraw / dgVoodoo2 needed for it any more
  * no real display-mode changes: the game runs in a borderless full-screen window and is scaled to
    your screen, so Alt+Tab is instant
  * 32-bit textures only (no colour banding), 16x anisotropic + trilinear filtering
  * the original renderer's lighting, fog, texture blending and alpha effects are rebuilt as
    Direct3D 11 shaders
  * if Direct3D 11 cannot start, it falls back to the old path by itself (see ee2k_renderer.log)

WHAT IT CHANGES
- Menus run natively at 2560x1440. They used to be locked at 1024x768 and stretched by the monitor.
- Brand-new "Epoch Timeline" menu UI: night-sky backdrop over a planet horizon whose glow runs
  from amber (the past) to cyan (the future), with a timeline of all 14 epochs. Every screen
  highlights its own epoch (Single Player = Stone Age, Game Settings = Industrial Age, ...).
- New button plates, re-coloured dialog frames, gold screen titles and brighter text everywhere.
- Civilization Builder redrawn: wider layout and light "parchment" list panels, so the engine's
  built-in dark bonus text is readable and long bonus names fit before the cost column.
- Buttons, lists and dialogs keep their original proportions, centred on screen instead of stretched sideways.
- Fonts are 1.65x larger so text stays readable at 1440p.
- In-game HUD redrawn in the Epoch Timeline style: dark navy glass panels and glowing trim instead
  of stone and wood, at twice the original texture resolution. There are 5 skins that follow the
  game's epoch groups: Prehistoric-Copper, Bronze-Middle Ages, Renaissance-Industrial,
  World War I-Modern, Digital-Nano, each with that era's icons in the top bar.
- HUD readability: bigger, bolder resource and population counters, gold epoch title.
- The HUD contents stay centred and unstretched; the panels behind them run to the screen edges.
  Unit selection and commands still work across the whole screen.
- Sharper HUD icons: 623 unit, building, technology and command icons AI-upscaled 2x (EDSR).
- Ultra HD world: 656 unit, building, tree, rock, cliff, water and terrain textures AI-upscaled 2x
  (terrain tiles stay seamless). To install without these, use "Install Re-Vision (no HD textures).bat".
- Menus stay 16:9 after a match (post-game statistics included); new dialog buttons everywhere.
- Multiplayer: the Sierra lobby servers were shut down in 2008, so the lobby fails at once and you
  click "Other Multiplayer" for LAN and Direct Connect (internet play by IP).
- Memory: the exe is marked large-address-aware (can use 4 GB instead of 2 GB).
- Camera: zooms out much further (zoom -20.5 -> -42, view distance 35 -> 58). These are the
  same values the scenario editor uses. Sound distance is extended to match.

RE-VISION RENDERER
- A renderer plugin, "Re-Vision Renderer", listed in Game Settings > Video > 3D Acceleration next to the
  two original ones, and selected by the installer.
- It uses a private copy of the original "Direct3D Hardware TnL" renderer (EE2K folder) for the
  game-side work and draws everything with Direct3D 11 (stage 2), with real sun shadows and contact
  shading (stage 3) and smooth GPU text (stage 4). Stage 1 features stay: anisotropic and trilinear
  filtering, LOD bias, sun / ambient strength, optional specular highlights.
- Settings: ee2k_renderer.ini next to Empire Earth.exe (all values explained inside), for example
  Scaling=aspect/stretch/integer, VSync=game/on/off, Backend=d3d11/classic, AntiAliasing=0/2/4/8,
  [Text] Mode=smooth/cleartype, [Shadows] Enabled, [Lighting] AmbientOcclusion.
- "Re-Vision Renderer - classic mode (dgVoodoo).bat" switches it back to the old DirectDraw path,
  "Use Re-Vision Renderer.bat" switches it to Direct3D 11 again.
