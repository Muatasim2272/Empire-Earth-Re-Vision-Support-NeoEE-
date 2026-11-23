EMPIRE EARTH RE-VISION  -  new menus and HUD, widescreen and modern graphics  (v3.10.0)
=============================================
(formerly "Empire Earth 2K")
For the GOG / Gold Edition of Empire Earth (2001), "Empire Earth.exe" 6,321,152 bytes.

NEW IN v3.10.0 - smarter computer players
  Always on in single player random maps (network games keep the game's own computer players, so every
  PC works them out the same way):
  - Stronger computer players: a new age every 20-30 game minutes (was 50-70), the first attack after
    12-20 minutes (was 20-40), then every 8-11 minutes (was 14-17), twice the army, research twice as
    often, the Capitol sooner, more revenge attacks, new resource sites sooner. Easy stays easier, Hard
    harder - the game's own difficulty factors still apply.
  - They know the Re-Vision modes: in Regicide they keep their king out of their attacks and more guards
    at home; in Nomad they turn a settlement into a Town Center sooner (they used to stay at 5 citizens).
  - Allied computer players: when you are attacked they send troops to defend you (the game's own answer
    to a flare, now also for attacks), they answer your flares in the chat, and they send resources you ask
    for in the chat: "send 300 wood", "need gold" (some of what they have, once in a while).
  - Chat: computer players speak in the game's chat - a new age, a lost Capitol, heavy losses, giving up.
  The [Computer] section of the settings file can turn each part off.

NEW IN v3.9.9 - one launcher for every copy, clearer tooltips
  - One launcher: the cards at the top pick the game - Empire Earth (GOG / Gold), The Art of Conquest,
    NeoEE's Empire Earth (online) or NeoEE's The Art of Conquest. Each copy keeps its own settings; Play
    starts the copy picked. There is one desktop shortcut, "Empire Earth Re-Vision": it opens the copy you
    picked last. The Art of Conquest shows the graphics settings only (it gets the Re-Vision Renderer).
  - Next age (point at the age name in the top bar): the price is now the one the game itself asks for
    every resource (it can be higher than the game's tables say). While the next age is
    researched it shows how far it is (%) and about how long is left at this game speed.
  - Resources (point at a number in the resource bar): how much of it you gathered per minute, with a bar
    for each of the last five minutes.
  - Game modes: the Mode list also follows the Windows pointer now, for NeoEE's copy where it could not be
    changed.
  - Notices are smaller with round corners, and a mode's rule is shown once, when the match starts.
  - Match report: the "VICTORY" / "DEFEAT" title is no longer cut in half.

NEW IN v3.9.8 - game modes
  - The game setup screen (Single Player > Play Random Map) has a new "Mode" list under Game Unit Limit.
    Pick the mode; a box beside it explains the rule, and the rule is shown again when the match starts:
      Standard     the game's own rules
      Fast Start   your town is already built: three houses and a barracks next to your Capitol
      Nomad        no Capitol, no Town Center: your citizens start spread out - settle where you like
      Regicide     every player starts with a king (a hero); if your king falls, you are out
    Modes work with any map, age, resources and other options on the screen. Computer players don't know
    the special rules (they don't guard their king).
  - For now in single player only: in a network game every PC makes the map itself, so all players need
    the same mode - Re-Vision will pass the host's choice to the others in a next version.

NEW IN v3.9.7 - clearer minimap, Discord status
  - Minimap: your units and buildings and the other players' are drawn as sharp dots in their player
    colour with a dark edge, so they stand out from the land (they were soft and blended in).
    [Renderer] MinimapDots=0 makes them soft again.
  - Discord: your Discord status can show "Playing Empire Earth Re-Vision" with your age, single player
    or multiplayer and the number of players, and how long the match has run. Only on the GOG copy (NeoEE
    shows its own status). It needs the Discord application's id in ee2k_renderer.ini, [Discord] ClientId.

NEW IN v3.9.6 - a cleaner top bar
  - The match time is in the top bar now, left of the age name, where the age icons were. The icons
    beside the age name are gone on both sides.
  - Point at the age name to see what the next age needs: food, gold and iron, what you have of each
    with a bar, and what is still missing - or READY when you can research it at your Town Center or
    Capitol. The match block in the bottom-left no longer repeats the time and the next-age line; the
    idle citizens button takes the whole row there.
  - [Renderer] TopBar=0 puts the time and the next-age line back in the match block.

NEW IN v3.9.5 - no more freeze when a NeoEE game starts, Setup finds GOG's Gold Edition
  - NeoEE: starting a single-player game froze the game for 10-20 seconds. NeoEE checks with its
    server whether your PC can be reached from the internet each time the game opens its port - also
    for single player - and waits for that on the game's main thread. In single player Re-Vision now
    skips that check; in online games it runs as before. ([Network] NeoEESinglePlayerCheck=1 brings it back.)
  - In single player the game speed buttons always work (they said "Only the host can change the game
    speed" when the game's Lock Speed option was on).
  - Setup: "Find the game..." opens the normal Windows file window: choose "Empire Earth.exe" (or
    EE-AOC.exe). Setup also looks in "C:\GOG Games\Empire Earth Gold Edition" by itself.

NEW IN v3.9.4 - single player is single player again
  - A single-player game (Random Map, a saved game, a scenario) was taken for hosting an online game:
    "you are the host" next to the game speed, the "Hosting" notice and the router port, and the game
    speed was put back after your own change. Re-Vision now counts a game as hosted only when it was
    made in the LAN / Direct Connect room or the online lobby.

NEW IN v3.9.3 - hotkeys for the unit commands
  - Launcher > Hotkeys (top right): the letters of the unit commands - Stop, Attack Ground, Patrol,
    Unload, Garrison, the rally points, Explore, Convert, Heal and the others. Click a key, press the new
    letter; Backspace gives the game's own key back, "Game's keys" all of them. The game uses them from
    its next start. Online play is not affected: the game's version number stays the same.

NEW IN v3.9.2 - softer distance haze and ground mist
  - The far land fades smoothly into the air of the age (it loses colour and contrast first), and the
    air is lighter towards the horizon.
  - Thin patches of mist lie on the land and drift slowly - more in the early ages, the industrial
    ages, rain and snow. Units and buildings stand out of it. [World] Mist=0 turns it off, 2 doubles it
    (Haze=0, or the World look switch in F12, turns both off).

NEW IN v3.9.1 - updates from the launcher, sharper buttons
  - The launcher looks for a newer Re-Vision on GitHub when it starts. If there is one, a gold line
    says so: one click downloads the new Setup and starts it (your settings stay). Set the
    repository in ee2k_renderer.ini, [Update] Repo=owner/name; Check=0 turns the check off.
  - Sharper buttons: the buildings' portraits (Town Center, Dock, Temple ...) and the formation and
    stance buttons are drawn from 4x pictures - the HD pack could not enlarge these
    ([Renderer] SharpButtons=0 turns it off).

NEW IN v3.9 - attack alerts, selection rings, the tech tree, The Art of Conquest
  - Attack alerts: when your buildings, citizens or army are hit, a notice says so and a red plate
    under the army overview offers to look - click it or press Home and the camera goes there
    (one alert per place every 20 seconds; [Renderer] AttackAlerts=0 turns them off).
  - Selection rings: a ring on the ground under every selected unit, gold for heroes
    ([Renderer] SelectionRings=0 turns them off).
  - Tech tree: F11 in a match shows what each age brings, building by building - new units,
    research, buildings and wonders with their price. Left / Right go through the ages, Esc closes.
    The names come from your game's own language. ([Renderer] TechTreeKey=F9 / F10 picks another key.)
  - A sharper minimap (smoothed and slightly brighter) and larger, bold numbers on the production
    queues.
  - The Art of Conquest: Setup finds it next to Empire Earth (GOG Gold and NeoEE) and can give it the
    Re-Vision Renderer - the new graphics and the F12 settings. The menus, HUD and match tools stay
    Empire Earth only. It has its own entry in Windows Settings > Apps to remove it.

NEW IN v3.8 - army overview, smoother frames
  - A small plate under the top bar shows your army by group during a match
    ([Renderer] ArmyOverview=0 hides it).
  - Smoother frames on 144-240 Hz monitors: with vertical sync off frames are shown at once, less
    input lag, and a more precise frame rate limit.

NEW IN v3.7 - next-age reminder and repair
  - The match block shows what the next age still needs, and "NEXT AGE: READY" when you can afford it;
    a notice says so too ([Renderer] AgeReminder=0 turns the notices off).
  - The launcher checks the install at every start (NeoEE's updater can put its own files back). If
    something is off, a gold line above the buttons says so: click it to repair.

NEW IN v3.6 - idle citizens, playing in a window, and a problem report
  - Idle citizens: the match block in the unit panel shows how many of your citizens stand idle.
    Click it to select the next one (as the game's Idle Citizen button / Tab does).
  - Window: launcher > Display > Window plays the game in a window with a title bar (the desktop
    stays visible, Alt+Tab is instant). [Renderer] WindowSize in ee2k_renderer.ini sets its size.
  - Report a problem (launcher, top right): saves a text file on your Desktop with your PC, the
    settings and the end of the logs (names from your PC taken out) to send when something goes
    wrong. After a crash the launcher points to it.

NEW IN v3.5 - the match report, NeoEE, the Engineer, and multiplayer with every HUD size
- NeoEE (online play): NeoEE's Setup installs its own copy of Empire Earth (usually in
  C:\Program Files (x86)\Neo Empire Earth\Empire Earth), and only that copy plays online with other
  NeoEE players. Re-Vision now installs on it too, in the same go: Re-Vision Setup finds every copy
  of the game on the PC (the GOG game and NeoEE's) and installs into all of them with one click.
  Each copy gets its own shortcut and its own entry in Windows Settings > Apps. On NeoEE's copy:
    - everything works: the menus and HUD, the renderer, the match information and game speed,
      the match report, "Age" instead of "Epoch", the router port;
    - the version in the main menu is NeoEE's own (v2.00.3750 with NeoEE 2.0.0.5 and dreXmod 3.4),
      so you can join NeoEE players who don't have Re-Vision, and they can join you;
    - NeoEE's own rules for the diplomacy window (no tributes, no custom chat targets) stay;
    - the Engineer starts switched off (NeoEE players without Re-Vision don't have it);
    - Empire Earth.exe is NeoEE's own: Re-Vision only lets it use up to 4 GB of memory (it needs
      more than 2 GB together with NeoEE's dreXmod). The camera zoom is NeoEE's dreXmod's
      (dreXmod.config, <Camera>).
- The match report: when a match ends (or you quit and view the statistics), a report opens over
  the game's Post Game Statistics. It shows every player with their score, age and result
  (VICTORY / DEFEAT), and four graphs over the whole match:
    SCORE     the game's own score (the one on its Summary page) at every moment of the match
    AGES      when each player reached each age
    MILITARY  army size, units killed, units lost
    ECONOMY   all resources gathered, or food, wood, stone, gold, iron; or the population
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

NEW IN v3.4 - online play
- Finding each other online: the game's own Sierra lobby is gone. NeoEE (https://www.neoee.net/), a
  community project, brings it back: install NeoEE, then Multiplayer > Internet opens its lobby with
  the list of open games and chat. The launcher shows "Online play: NeoEE" when it is
  installed, otherwise a link to its website. LAN and Direct Connect (Multiplayer > Other
  Multiplayer) work as before. (Since 3.5 Re-Vision installs on NeoEE's own copy of the game: see
  NEW IN v3.5.)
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

NEW IN v3.3 - a living world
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

NEW IN v3.2 - match information in the unit panel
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

NEW IN v3.1 - settings in the game, more screen sizes, a one-file installer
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

NEW IN v3.0 - Empire Earth Re-Vision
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

NEW IN v2.8.1 - the Re-Vision launcher and a frame-rate limit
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

NEW IN v2.8 - the look of the 3D world (Re-Vision Renderer stage 6)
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

NEW IN v2.7.4 - a frozen piece of the map next to the minimap
- v2.7.3 could freeze a rectangle of the map to the left of the minimap: that part stopped
  updating and showed an old picture of the map (doubled trees, old selection boxes) while the
  rest of the view moved on. The v2.7.3 fix protected any large picture drawn over the minimap
  area; now it protects only the HUD's own unit panel and minimap panel (opaque, drawn after the
  3D view, against the screen edge, seen in three frames in a row). The black box over the unit
  panel stays fixed.
- If the frozen piece or the black box ever comes back, send ee2k_renderer.log: the lines that
  start with "HUD protection" name the exact area and picture involved.

NEW IN v2.7.3 - the black box over the unit panel
- Selecting a unit or building no longer leaves a black box over the right half of the unit panel
  (over the hit points and other stats). The game keeps its 3D view off the HUD by protecting a
  fixed area sized for the original, narrower unit panel, and it does not redraw the panel in every
  frame. At high frame rates the map was drawn over the rest of the wider HUD panel between
  redraws; where the map is unexplored (black), that showed as a black box. The Re-Vision Renderer now
  protects the whole panel, at every HUD size. ee2k_renderer.ini, [Renderer] HudProtect=1
  (0 = the old behaviour).

NEW IN v2.7.2 - the new look on every screen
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

NEW IN v2.7.1 - fixes from the second test on a real PC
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

NEW IN v2.7 - anti-aliasing and HUD size (Re-Vision Renderer stage 5, the last stage)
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

NEW IN v2.6.1 - fixes from the first test on a real PC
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

NEW IN v2.6 - real shadows (Re-Vision Renderer stage 3)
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

NEW IN v2.5 - sharp text (Re-Vision Renderer stage 4)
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

NEW IN v2.4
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

INSTALL
Easiest: run "Re-Vision Setup.exe" and follow it. Or by hand:
1. Put this Empire-Earth-Re-Vision folder inside your Empire Earth folder (next to "Empire Earth.exe").
   Upgrading (also from Empire Earth 2K): put this folder next to the old one (you can delete the old
   EE2K-Mod folder) and run the installer. No need to uninstall first; your settings are kept.
2. Double-click "Install Re-Vision.bat". It asks for the HUD and text size (press 1, 2 or 3) and
   sets the screen size to your monitor's (one of the four; otherwise 2560x1440). Change both
   later in the launcher.
   - It backs up everything it changes into the EE2K-backup folder.
   - It downloads dgVoodoo2 from its official GitHub page. The Re-Vision Renderer does not need it; it is
     the fallback that lets the game's original renderers run on modern Windows.
   - It sets the game to 2560x1440, 32-bit, Re-Vision Renderer.
3. Start the game with the "Empire Earth Re-Vision" shortcut, or as usual (GOG Galaxy works too):
   the launcher opens first, choose your settings and press Play.

   - "Install Re-Vision (no HD textures).bat" installs everything except the Ultra HD textures
     (use it on low-memory PCs). To remove HD textures later: uninstall, then install this way.

UNINSTALL
Windows Settings > Apps > "Empire Earth Re-Vision" > Uninstall (when installed with Setup), or
double-click "Uninstall Re-Vision.bat". It restores the original exe, files and video settings.
Every file the mod writes is listed in EE2K-backup\manifest.txt; files that existed before
(for example from another mod) are backed up and put back.

IF SOMETHING GOES WRONG
1. Look at ee2k_renderer.log next to Empire Earth.exe. The first lines say whether the
   Direct3D 11 renderer started ("Direct3D 11 backend ready: <your graphics card>").
2. Black screen or crash with the Re-Vision Renderer: run "Re-Vision Renderer - classic mode (dgVoodoo).bat".
   Low frame rate or odd dark patches in a match: set [Shadows] Enabled=0 and [Lighting]
   AmbientOcclusion=0 in ee2k_renderer.ini and report what you saw. Lower AntiAliasing to 2 or 0
   on a slow graphics card.
3. Crash when a map starts on the classic path: check DDraw.dll and D3DImm.dll (dgVoodoo2) are next
   to Empire Earth.exe, or run "Safe Renderer (fixes crash on map start).bat" (plain "Direct3D").
4. Still crashing? Open Event Viewer > Windows Logs > Application, find the "Application Error" for
   Empire Earth.exe and send the "Faulting module name" and "Fault offset" lines, plus
   ee2k_renderer.log (set TraceCalls=1 in ee2k_renderer.ini first for more detail).

GOOD TO KNOW
- Multiplayer: since 3.5, players with any HUD or screen size can play together, and with the
  Engineer switched off also with players who don't have Re-Vision (GOG / Gold game). Online with
  NeoEE: install Re-Vision on NeoEE's copy of the game; the GOG game and NeoEE can't join each other.
- Screen sizes: made for 1920x1080, 2560x1440, 3440x1440 and 3840x2160 (choose in the launcher).
  Other sizes chosen in the game's own video settings work too, with the 2560x1440 text sizes.
- If the picture is cropped or blurry, right-click "Empire Earth.exe" > Properties > Compatibility >
  "Change high DPI settings" > tick "Override high DPI scaling" (Application). The installer already sets this.
- Monitor picture modes that brighten dark areas (often called "Shadow Boost" or "Black
  Equalizer") make the dark navy HUD look bright blue. Turn them off for the intended look.
- Your own mods: loose files in Data\db and Data\Textures override data.ssa, so you can edit
  the .dat files with the EE-modders DB Editor.

CREDITS
- UI database format: EE-modders "Empire Earth DB Editor" (MarcoForlini / zocker_160)
- SSA / SST formats: EE-modders Empire Earth Studio II
- Camera constants: j-frei "EmpireEarthZoomChanger"
- dgVoodoo2 by Dege (downloaded from the official release, not bundled)
- Match report fonts (EE2K\fonts): made from Cinzel (The Cinzel Project Authors) and Josefin Sans
  (The Josefin Sans Project Authors), SIL Open Font License 1.1 - renamed "RV Report Title" and
  "RV Report Label" as the licence asks for changed versions; the licence is inside each file.
