# Changelog

All versions of Empire Earth Re-Vision (called "Empire Earth 2K" before 3.0).

## v4.0.0 - Empire Earth Re-Vision 4.0

The release. Everything from the release candidates below (3.99.0 to 3.99.3) and, since the last beta in short:

- New: the Briefing, Random Map, game menu, Save and Play Saved Game pages, the question card, and the loading page.
- Fixed: the game standing still when it changes screens; the game's memory running out after a few matches.
- Battle of the Ages and Time Rift show and lock what they set; the wiki's search; clearer names for the game variants.

## v3.99.3 - 4.0 release candidate 4: the question card's Yes and No

- The question card (Restart, Quit, Resign, Overwrite, Reset defaults): Yes and No did nothing and the game's old
  question came up; after Yes to Quit or Restart the picture stood still for 8 s and the match went on. They press
  the game's own buttons now, and the picture is only held once the press has gone through.
- Saved Games page: no line under the title.

## v3.99.2 - 4.0 release candidate 3: your list after 3.99.1, and the game's memory

- The game's questions ("Do you wish to restart this game?", quit, resign, overwrite a saved game) and its messages in
  a match show on Re-Vision's own card, with the game's words and buttons (Enter: the first button, Esc: the last).
  The old menu no longer shows behind them, and Save keeps the name you typed when you answer No to "Overwrite?".
- The match's game menu: Play Scenario is gone.
- The match's game menu open for more than 10 s: it stayed on the screen and its buttons seemed to do nothing (Quit's
  question came up behind it, once for each click). The pages now follow the game while the match is paused too.
- After a match, the next match could have the game's old menu, Save and Play Saved Game again until the game was
  restarted (a click on the match report reached the menu page behind it and turned the new pages off). Fixed; a page
  that cannot press its button now steps aside only for that once.
- The match report's CONTINUE: the game's old menu showed for a few seconds (it is still there under the statistics
  when you leave with Quit). The report stays until the next page is there. In the same way the question stays after
  Yes to Quit (until the report) and to Restart (until the loading page).
- The match report: after several matches in one session its picture could fail (no free piece of memory of its size
  left): it is drawn at its own size then, and the log says how full the game's memory is.
- Settings, Reset defaults: its question shows on Re-Vision's card too (the game's old settings page showed behind it).
  No leaves everything as it was (Re-Vision's quality preset went to its default before you answered), and the page
  keeps its tab.
- Game Variant: NeoEE's three extra rule sets carried the names of the game's inventors. On the Random Map page and in
  the online game room they are now "Medium" (Isaac Newton), "Deathmatch (fast)" (Leonardo da Vinci) and "Hyper (very
  fast)" (Einstein). Only the names on the screen change; the rules and what the other players get stay the same.
- Random Map, Battle of the Ages: the ages are the battle era's and are shown locked (the page showed the player's own
  ages, which the match did not use), and so are the resources; Tiny, Small and Medium are locked in the map sizes
  (Large, Huge or Gigantic: the size chosen on the page is the match's now). Time Rift: its ages are locked too. The
  loading page shows the same. Online, Battle of the Ages no longer takes a Medium map either.
- Wiki: the search finds what you mean: words from their beginning, the best match first ("s" showed Emissary and Priest
  first), and by kind, section and text too ("gold" and "hero" found nothing). With the game's memory full the wiki's
  picture could stand still while you typed; it keeps one picture now instead of a new one for each letter.
- Memory: the one game (NeoEE's EE-AOC.exe) could use only 2 GB, and after a few matches it was full (the match report
  had no picture). The launcher now lets it use up to 4 GB, as Empire Earth's own exe always could. If the game does
  not come up with it, the launcher takes it back ([Launcher] BigMemory=0). The log says how full the memory is.
- Campaigns: the button "Custom campaigns" is hidden for now.
- Wiki: the section "Re-Vision features" is gone (from the list and the search).
- Random Map: Engineer units moved from Map & Ages to the Re-Vision tab.
- Random Map: the tab "Options" (computer players, the mode's own settings) is called "Re-Vision".
- Random Map: after Back the game's old setup screen showed for a moment; the page now stays until the next one.
- Choose Civilization (a match with custom civilizations, online too): the Kingdom of Israel is no longer in the list.

## v3.99.1 - 4.0 release candidate 2: the freezes, and your list of 22 Dec

- The game stood still for good when it changed screens (the briefing, a campaign's start, in a match, back from
  another window; four times on 22 Dec). The log and the game's code: its main thread waits there until the drawing
  thread has stopped, and every 3 s Re-Vision asked the game's window for its name from the drawing thread - which
  waits for the main thread's answer. When the two met, both waited for ever. That question no longer waits, and all
  work on the window (its icon and name, its place and size, bringing it to the front) is done on its own thread.
- As a safety net, a message to the game's window that is left unanswered for half a second while the game waits for
  one of its threads is now let through, and the log says where the game was.
- The frame-rate limit's timer can no longer wait for ever.
- The freeze check in the log shows the game's own code too, every thread, and the drawing thread in full.
- Random Map, "Choose the map": it showed at most 12 map types (a 13th and later were left out) and with 12 the bottom
  row ran past the window's lower edge; now every type the game lists shows (4 columns past 12) and the tiles fit.
- Words with spaced letters on Re-Vision's pages ("CHANGE MAP", "START GAME", "START MISSION", the titles) sat a little to the right;
  they are centred by their real width now.
- Briefing page: the Map and Cinematic buttons are gone (not needed on any campaign scenario): Back and START MISSION.
- Random Map page: after START GAME the game's old setup screen showed for about 2 s before the loading page; the
  page now stays until the loading page.
- In a campaign match, the briefing button (the scroll over the minimap) is gone. Should the game's own briefing still
  come up in a match, its own Back closes it at once.
- In a match, the game menu (Esc), Save and Play Saved Game are Re-Vision pages now (they were the old ones): the
  game's own buttons, list and name box in the new look ([Renderer] MatchDialogs=0: the old look).
- The match report's CONTINUE: the loading page showed for a few seconds while the game unloaded the match; the report
  now stays until the game is past it.
- Campaigns page: no line under the title.
- The loading page: "COMPUTERS" (or "PLAYERS", "AGAINST") over the right column was cut to "COMPUT".

## v3.99.0 - the 4.0 release candidate

The last build before 4.0: no new features, everything tidied for the release.

- Setup and the launcher no longer say "beta"; Setup's title reads "3.99.0 - 4.0 Release Candidate". The one game's
  page in Setup no longer says The Art of Conquest lacks Re-Vision's tools (it has them all since 3.31).
- The launcher's message when the game does not start points to "Report a problem" at the top of the launcher.
- `ee2k_renderer.ini` lists the switches for Re-Vision's pages (MainMenuPage, SettingsPage, CivBuilderPage,
  LoadingPage, RandomMapPage, BriefingPage).
- The source: unused code removed, the installer scripts in `src/installer` are the ones Setup ships, the map picture
  tools in `src/tools/maps`, the development helpers in `tools/dev`, a `.gitignore` for the build outputs; the README,
  BUILDING notes, the GitHub page and the package's README.txt rewritten for 4.0.

## v3.42.56 (beta) - the new Briefing page, and the Random Map page fixed after your video

- Briefing: a new page for a scenario's briefing (concept A, Age of Empires IV's look). The campaign's painting on the
  right, the campaign, scenario and its name, the story (scrolls with the wheel or the arrow keys), Briefing / History
  / Hints as tabs, the objectives in their own card, Back, the map, the cinematic and START MISSION. The words and the
  buttons are the game's own (its map and cinematic show as before; the page comes back on the next click). If the
  briefing's buttons are not as expected the game's own briefing shows ([Renderer] BriefingPage=0: always).
- Random Map page: every value showed "-" (the setup screen's lists keep their text in the line chosen in the list
  inside): the values, the map's name and picture, the players' kind, team and citizens now show, and the empty
  places are "Add a computer player" / "Closed" again; the loading page lists the computer players again.
- Random Map page: CHOOSE in "Choose the map" did nothing (the page could take 128 click areas; now 320, and only the
  window's own while it is open). The page opens on Map & Ages.

## v3.42.55 (beta) - the new Random Map page, and fixes from your online match with a friend

- Random Map: the new game setup page (concept C, in Age of Empires IV's look). Players on the left (add a computer
  player, team, citizens), the map on the right painted from the game's own ground (no player marks on it), the
  Re-Vision mode, and the settings in three tabs (Map & Ages, Rules, Options). Change Map opens "Choose the map":
  every map type with its picture, the map size and the resources. No line at the bottom. Everything is the game's
  own setting, set as the game's own lists and ticks do ([Renderer] RandomMapPage=0: the game's old page).
- Launcher: Play and a new screen size (full screen / window) could leave no game at all on a friend's PC: the game
  is now checked after it is started; if it closes at once the launcher tries the other game file once, and
  otherwise says so (no more silent nothing). A restart waits until the old game has really closed (ended after 20 s).
  The launcher writes what it did into ee2k_renderer.log.
- Window mode: the game stopped for good 4 s after Esc on your friend's PC (Windows' own move/menu loop of the title
  bar: the game drew and sent nothing, the other player saw "Waiting for players..."). In a match or online the title
  bar no longer starts that loop. Online the game is full screen (the window comes back on the main menu).
- Online, joining a game with a password: Re-Vision asks for it on its own card and types it into NeoEE's question.
  Hosting "With a password" when NeoEE shows no box: the page says where to type it (F8).
- Online, the players table of a joining player: the right players panel is taken (two were "active"), so a joining
  player can pick his team on Re-Vision's page; his own row goes to the log for the next test.
- In a match, "Waiting for players...": after 5 s Re-Vision says how long it has waited.
- Windows' own guarded reads no longer count as the game's exceptions in the log (four of them after an online match
  hid later ones).

## v3.42.54 (beta) - Ultra HD for more of The Art of Conquest, and fixes from your tests

- Ultra HD textures: 77 more of The Art of Conquest's own textures AI-upscaled to twice their size (Mars and space
  ground tiles, cliff edges, farm fields, barrels, crates, sandbags, its own unit skins and planes) - 238 of its own
  now, with Empire Earth's 1,261. Effects, the game's own backgrounds and the textures that were already 256 px or
  more in The Art of Conquest are left as they are (the engine's textures stay at 256 px at most).
- Back from Multiplayer: the main menu was the old one for a while (NeoEE's lobby, left at its log-in page, still
  drew behind the game), and the lobby's last picture was held 20 s after Dissolve and Log out; now the lobby counts
  only while its window is in front, and the 20 s hold only right after the game room (a match starting).
- Match report: a match of a few seconds gets Re-Vision's report too (the game's old "Post Game Statistics" showed).
- Exit Game: a game still not ended 15 s after Exit Game, with its window not answering, is ended by Re-Vision (the
  original engine's shutdown stood still once after an online session).
- The freeze check lists every thread also when another window came in front during the stop.

## v3.42.53 (beta) - online through the game itself (stages 3 to 5), tested on your PC

- Online lobby, the list of games: each game's name, starting epoch, map type and players come from the game's own
  list (not the screen); Join picks the game in the game's own list first, so it cannot land on another row.
- Online, the lobby's chat and the room's chat: their lines come from the game's own chat panels.
- Online, less screen reading: where the page's lists are the game's, NeoEE's picture is read at most 4 times a
  second (it was about 11).
- The game room's players table works through the game (a wrong check of the game's code had kept it on the old
  way: NeoEE's list drawn muddled over the rows).
- A second visit to the online lobby (log in again): the first visit's panels, freed by the game, were still read
  (no games, a wrong players table); a panel the game destroys is now forgotten.
- No "freeze" lines every 45 s while the online lobby sits still.

## v3.42.52 (beta) - online through the game itself (stages 1 and 2)

- Online, the game room's players: each row (name, Open / Computer / Closed, team, citizens, observe) comes from the
  game itself, and a click opens the game's own list for that cell - the choice goes in as the game's own list makes
  it (the game checks it and sends it to the room). Nothing is read from or clicked in NeoEE's screen there.
- Online, the room's settings: their lists are the game's own too; the tick boxes turn the game's own check boxes
  (they did nothing: your test, 20 Dec) and show its state.
- A setting or slot the game has switched off shows locked; a saved game says so ("the players and settings come
  from the saved game" - the slots did nothing in your test because the game had locked them).
- The start-up splash is in the one game's EE-AOC.exe itself (the launcher writes only its picture; the original is
  kept in EE2K-backup): the old splash showed for a moment before Re-Vision's.
- The log names each of the game's lobby panels once (it repeated the line many times).

## v3.42.51 (beta) - online fixes, the splash, and what OpenEE64 taught us

- Online, the room's settings: read from the game itself. NeoEE's online menu is the game's own WON lobby; its options
  panel (found with the help of OpenEE64's notes on the original game, github.com/Empire-Unearthed/OpenEE64) holds the
  real values, so a field can no longer show an open list's number (Map Size "350", Resources "600" after a click).
  An open list's texts are also kept out of the page's fields.
- Online, the mouse: NeoEE's picture is read at most every 90 ms (each read was a copy and compare of the whole screen,
  once per mouse move), and when nothing changed only the cursor's place goes on the window.
- The crash on CONTINUE after leaving a campaign (your log, 23:16:34): the engine read a data archive whose view was
  already gone. Re-Vision now checks every archive read; a stale archive is opened again instead of crashing.
- Civilization Builder: a bonus the game listed twice, or one already chosen, shows once (a bug of the original game:
  EECBUIListBox::SetUpgradesExcept). In a match the page is only to look at - the game's own flag for it is read.
- New start-up splash in Re-Vision's look (concept B, chosen 19 Dec): a civilization's art, "EMPIRE EARTH",
  "RE-VISION" and a moving loading bar. EE-AOC.exe is not changed.
- The loading page's time in the log.

## v3.42.50 (beta) - fixes from your test of 16 Dec

- A campaign after random maps: the game still stood still (your PC: the main thread asleep in a loop, and no
  "left out" line - the engine's own calls did not go through Re-Vision's guard). The engine's TSThread::Post now goes
  to Re-Vision's in every case (a jump at its start), so no message can make the game wait for ever. The words of any
  message box the game shows are written to the log.
- In a match: the game's menu's Game Settings opens Re-Vision's Settings page, and the view of your civilization
  opens Re-Vision's Civilization Builder page - to look at only (no Load, Clear, Save, + or x). Both showed the old
  pages: in a match Re-Vision's pages were not looked after at all.
- The loading page's time in the log ("hidden after 0 ms").

## v3.42.49 (beta) - the loading page

- New: the loading page (concept B, "Prepare for battle", chosen 16 Dec) over the game's loading screen: a gold ring
  that fills with the game's own loading bar, the percentage in it and "Loading" under it.
  - Campaign: the scenario's name, the campaign, its number and the difficulty, the objectives from the briefing,
    the campaign's picture behind.
  - Random map: "Prepare for battle", the game type and map type, a row with map size, ages, resources and speed.
  - Online: each player's name with their own loading bar (from the game's loading screen).
  - Saved game: "Saved Game". A short quote at the bottom, a different one each time.
  - [Renderer] LoadingPage=0 brings back the game's own loading screen.
- Online Start Game: the lobby's picture is held until the loading page is up.

## v3.42.48 (beta) - your test round of 16 Dec

- Game Tools: new tiles after Age of Empires IV (concept of 16 Dec): a gold medallion for each tool (a crowned shield,
  a map with a quill, a war banner), a gold frame with corner brackets; the tile under the mouse lights up.
- Civilization Builder: "Back" (was "Game Tools"); it also shows at once when opened from the online game room (Use
  Custom Civs) - the game's own page showed until a few clicks.
- Online: the lists (Team, Resources, Map Size, ...) no longer show "... NeoEE's list" for a moment before the values.
- Online: Start Game - the lobby's picture stays until the loading screen (the main menu showed for a moment).
- Online: when a list gives nothing (Game Type and Map Size with Saved Game) or the age's / resources' tips do not
  show, the log says why (for the next fix).
- Settings - Help: "Online play by NeoEE (neoee.net)."

## v3.42.47 (beta) - the in-match Settings page and the Civilization Builder

- In a match, the game's menu - Game Settings opens Re-Vision's Settings page (it opened the game's old page). Screen
  size, HUD size and the renderer still apply at the next start.
- New: the Civilization Builder page (concept 1, approved 15 Dec). Your civilization's name, a ring with the points
  left, the chosen bonuses (each with x to take it back), and the available bonuses in tabs (Economy, Military,
  Buildings, Special Powers) with their ages or effect and cost, + to add, a search box (type; Esc clears), Load,
  Clear and Save civilization, and back to Game Tools. The game's Civilization Name, Save As and Load dialogs show in
  the same look. Everything is done by the game's own builder underneath (its lists, points and files).
  [Renderer] CivBuilderPage=0 brings back the game's own page.
- Battle of the Ages: units are no longer placed on a tree (or another unit); they go to the nearest free tile.
- The log names each of the game's screens once (for the pages still to come).

## v3.42.46 (beta) - your test round of 15 Dec

- Fixed (3.42.45's fix went too far): a campaign started after a random map crashed. 3.42.45 left out the engine's
  message to a thread that was still starting (it had no message queue yet), so that thread never got it. Now only a
  thread that has really ended is given up at once; any other refusal is retried for 10 s.
- The wiki's book in the top bar is drawn with the clock in every frame: it was missing for a whole match when the
  game drew its top bar before the match counted as begun (your third match, 15 Dec).
- Back to menu from the online pages: the lobby's last picture stays until Re-Vision's main menu is up (the game's
  own menu showed for a second: the hold waited for a change of screen that never came and ran out after 1 s).
- Online log-in page: NeoEE's little arrow (its user name list) no longer shows on the LOG IN button.
- Online, Host Game: after a click on "Who can join" (or any NeoEE control Re-Vision presses for you) the cursor stays
  where the mouse is - it jumped down to NeoEE's own button until the mouse moved.
- Online, Host Game and chat: what you type shows at once in Game name, Password and the chat line (it lagged until
  NeoEE drew its own copy).
- The "Hosting: no router answered" notice shows once per start of the game, for 6 s (it stayed 16 s and came again
  when the match began).
- Online: Create account, Forgot password and Forgot username open as Re-Vision cards beside the log-in card (they
  showed NeoEE's own view). The fields, the tick and the buttons are NeoEE's own underneath.
- Report a problem (launcher and Settings) also opens a new issue on Re-Vision's GitHub page, filled in with the
  version, the game, the screen and how the last game ended; the report file is dragged into it.
- Match notices ("You can advance to ...", attack alerts) and the army overview show only with the match on screen
  (they stayed over the Civilization Builder).
- The sea no longer flickers while the mouse moves over it: the game's own picture (without Re-Vision's water and
  light) was put on the screen between Re-Vision's pictures to show the cursor sooner; not in a match any more.
- Battle of the Ages: the base is made once per match (an online match got it four times when the game stood still
  for a while), and no building or unit is placed in the sea (the map's tile height is read; the towers are a little
  closer to the Capitol).
- The freeze check no longer writes the game's threads into the log while NeoEE's lobby is up (no game frames there).

## v3.42.45 (beta) - the issues from the two-PC test

From your report (13-14 Dec):
- Fixed: the game froze (or crashed) when a campaign started after a single-player random map. The game's engine sends
  a message to one of its own threads that has already ended, and then tries again for ever. Re-Vision now leaves
  such a message out (it is logged) and the game goes on. Found on your PC, 14-15 Dec.
- Online: Multiplayer opens on Re-Vision's log-in page at once. NeoEE's own view of the last visit (after Create account
  or the top bar) stayed on and showed NeoEE's log-in page until F8.
- No more flash of the game's own screens when a Re-Vision page leaves: CONTINUE on the match report keeps the report
  on the screen until the next page is up (it showed the game's statistics for a moment), and so does the way back
  from the online lobby.
- The mouse no longer lags in the menus: the main menu's background is made once (it was made anew, 150-250 ms, each
  time the mouse went over a row), the pages keep one picture, and a row's highlight is drawn at most every 40 ms.
  On the online pages only the cursor's place goes on the window when the mouse moves (it was the whole page).
- Battle of the Ages: a compact base, as your picture - the buildings in rows around the Capitol, the towers on the
  corners, the army in front, facing the middle of the map; a building whose place is taken goes to the nearest free
  place close by (they were thrown far away, into the trees or the water).
- Online: READY for the joined player presses NeoEE's Ready button (the click went to the word "Ready" in the player
  list, so READY did nothing on your friend's PC).
- Back from minimized, the clock, the wiki's book and the match info show again (3.42.44).
- A freeze that lasts is looked at again after 15 s and 40 s in the log.

## v3.42.44 (beta) - back from minimized: the HUD's extras

- Your PC, 14 Dec, an online match: after the game was minimized for a few minutes (Edge, Discord, the Snipping Tool),
  the clock, the wiki's book, the age and resource tips and the match info were gone. With no frames while minimized,
  the match time stood still and Re-Vision took the match for over; back in front it counted a new match and waited
  for the game to draw its top bar again. The time without frames no longer counts.

## v3.42.43 (beta) - before the next two-PC test

From the first two-PC match (13 Dec, your log):
- The log-in fields show only NeoEE's text, on Re-Vision's own field: your friend's PC showed NeoEE's black boxes
  (and the cursor) in Username and Password.
- A game saved in an online match is a "Random map · Online" saved game (it was "Saved game").
- With 3.42.42: START GAME is no longer blocked, the game comes back from the taskbar, the log-in page's links work.

## v3.42.42 (beta) - START GAME, and back from the taskbar

- The START GAME fix meant for 3.42.41 is in this build (the file it is in was not rebuilt for 3.42.41; the build now
  rebuilds when it changes).
- Your PC, 13 Dec, an online match: minimized a second time, the game did not come back from its taskbar button. The
  button is the game's other window ("Empire Earth Expansion"), which came to the front while the picture's window
  stayed minimized. Any window of the game in front now brings the picture back.

## v3.42.41 (beta) - Create account, Forgot password, Forgot username

- Your report (13 Dec): after Create account, Forgot password? or Forgot username? on the log-in page, LOG IN and Back to
  menu did nothing. Each opens one of NeoEE's own forms, which Re-Vision has no page for, and Re-Vision's log-in page
  stayed over it and took the clicks. They now open in NeoEE's own view (its form shows and works); the bar at the top
  (or F8) brings Re-Vision's log-in page back.
- (This part came only in 3.42.42: the 3.42.41 build missed it.) The first two-PC game (13 Dec): the host's START GAME stayed off ("Waiting for skyline977's Re-Vision") although
  skyline977's game had said "[Re-Vision 3.42.40] ready" twice in the room's chat. Who has Re-Vision is now also read
  from the whole chat row (NeoEE writes the name and the words apart), and the log says it ("game room: ... has
  Re-Vision"). If a player's Re-Vision still is not read after 15 s, START GAME works anyway (the page says so).

## v3.42.40 (beta) - a new PC: the HUD size could not be set

- Your second PC (13 Dec): the launcher said "Could not change the HUD size: the files in Data\db could not be
  replaced". A GOG game fresh from GOG has no Data\db folder (its files are inside data.ssa); Setup copied the screen
  files onto the missing folder, which PowerShell makes into a FILE named "db". Setup now makes the folder first, and
  the launcher turns such a file back into the folder (no new install needed on that PC once the launcher is new).

## v3.42.39 (beta) - only the GOG game needed

- Tested on your PC (13 Dec): Setup renamed "... NEOPACK" built the one game from the GOG game alone (NeoEE's files made
  by the NeoEE pack); the game started, LOG IN went to the lobby, Log out and Back to menu returned to the main menu.
- NeoEE's files are included with NeoEE's permission (your word, 12 Dec). Thanks to NeoEE in the README, on Setup's
  last page and in Settings > Renderer & updates.

## v3.42.38 (beta) - online log-in: the real cause

- Tested on your PC with 3.42.37: the log-in page still took no click. Found in the log: while NeoEE's lobby is up the
  game draws no frames of its own, so the new main menu page (3.42.32) still counted as shown and took every click and
  key for itself - LOG IN, and NeoEE's own buttons behind F8, never got them. Re-Vision's menu pages now step aside
  while the lobby's picture is newer than the game's last frame.

## v3.42.37 (beta) - online log-in froze

- Your PC (12 Dec): on the online log-in page the game stopped (no picture, no mouse) - with NeoEE's own files and with
  Re-Vision's NeoEE pack alike, so not the pack. Found: since 3.42.31 the taskbar icon and name were put on every
  window of the game every 3 s, also on NeoEE's lobby windows, which belong to NeoEE's own thread; each message to
  them waited for that thread while it waited for the game. Now only the game's own windows get them, and no message
  waits on a busy window. NeoEE's windows keep their own titles again (the online pages know NeoEE's popups by them).

## v3.42.36 (beta) - an easier NeoEE pack test

- Setup also acts as on a PC without NeoEE when its file is renamed to end in "NEOPACK" (for example
  "Re-Vision Setup NEOPACK.exe"), so the test needs no command line.

## v3.42.35 (beta) - NeoEE no longer needed

- Your choice (12 Dec): only the GOG game is needed. On a PC without NeoEE, Setup makes NeoEE's files for online play
  itself: NeoEE's own files (neoee.dll, NeoEE.cfg, its game rules and lobby files) and patches that turn your own GOG
  EE-AOC.exe, TCP Protocol.dll and WONLobby.cfg into NeoEE's (a patch holds only NeoEE's changes and checks that the
  GOG file is GOG's own first). NeoEE's game settings start from the GOG game's. With NeoEE on the PC, its own files
  are used as before. "Re-Vision Setup.exe /NEOPACK" acts as on a PC without NeoEE (a test).
- Setup no longer asks for NeoEE.

## v3.42.34 (beta) - Setup checks for your own game

Tested on your PC with 3.42.33 (12 Dec): the new main menu, the Game Tools page (all three tools open and come back),
the campaign page's saved game (Ancient Rome 1 - Soldiers for Rome) and Settings opened twice.

- Setup (#35): Re-Vision carries no game files; the one game is built from your own Empire Earth Gold Edition. When
  Setup finds no Empire Earth and The Art of Conquest on the PC, it says so and offers GOG's page for the game (or
  lets you choose the folder yourself). When NeoEE is missing, it says what NeoEE gives (the game's program and
  online play) and offers neoee.net.

## v3.42.33 (beta) - Game Tools

- A new Game Tools page (the concept approved on 12 Dec), in the main menu's look: its picture, the title "GAME
  TOOLS" and three tiles with a line icon each - Civilization Builder, Scenario Editor and Campaign Editor - then
  Main Menu. Each does what the game's own button does; arrows, Enter and Esc work too. [Renderer] GameToolsPage=0
  keeps the game's own page.
- The main menu and Game Tools share their "Playing as", eras line, version and copyright line.

## v3.42.32 (beta) - the main menu page, for real

Tested on your PC with 3.42.31 (12 Dec):

- Working there: Settings (all tabs; OK, Cancel, a game option and a slider kept or put back), Single Player,
  Saved Games (Load, Delete with its question), the campaign page's Load saved game, the wiki's book in a match,
  the match report and the Re-Vision icon on the game's taskbar button.
- The main menu page still did not come: the menu's five buttons are the game's own kind of button, whose words
  can't be read, so "the form with Single Player and Exit Game" was never found. The menu is now also known by its
  other marks: the version at its top, its hidden Test button and the copyright line.
- Settings opened a second time (your own test) found none of the game's controls: they are now looked for again
  each frame until they are there (3 seconds at most).
- Settings and Saved Games shared the tab they remember: Saved Games opened on "Random maps" and Settings on another
  tab after the other page was used. Each has its own now.
- Saved games of a campaign without Re-Vision's note (saved before 3.42.29, or before the note was written) showed as
  "Saved game": the save names its campaign and scenario itself, so it is now a Campaign save with its scenario
  ("Ancient Rome 1 - Soldiers for Rome"), on the campaign page as its saved game, and its sides are listed once.
- The campaign page's Load saved game opens Saved Games on Campaigns (when there are any).
- Settings: Max number of sounds and Autosaves to keep show the number, not a share.

## v3.42.31 (beta) - the main menu and Settings work

Your reports with 3.42.30 (12 Dec):

- The new main menu now shows: 3.42.30 looked for the game's menu by the event its Single Player button holds, and
  the game's buttons hold none (they did not show in the controls written to the log either). The menu is now known
  by its buttons "Single Player" and "Exit Game", and each row does what the game's button does (Game Tools too).
- Settings: OK, Cancel, Reset defaults and Esc did nothing (the same reason). They now do the game's own OK, Cancel
  and Restore Defaults. The game's options are its controls by their numbers (your log: Audio's and Interface's sit
  on the same places, so finding them by place mixed them up), each checked against its words; a change does what
  the game's control does then (music volume and sound volume at once, Custom for the graphics detail).
- The taskbar showed The Art of Conquest's old icon while the game ran: the icon and the name are now on every
  window the game opens (the taskbar's button is the game's other window).
- Single Player: the line under the title is gone.

## v3.42.30 (beta) - the main menu, Settings and the taskbar icon

The concepts approved on 12 Dec:

- The main menu (new page over the game's): the eras from the past to the future behind the title, the menu
  (Single Player, Multiplayer, Game Tools, Game Settings, Exit Game) and the wiki's card (search and its sections).
  Each row presses the game's own button.
- Settings (new page over the game's Game Settings): Display & video, Graphics, Living world, Audio, Interface,
  Hotkeys and Renderer & updates. The game's own options are its own controls, found by their words and set as a
  click does; OK, Cancel and Reset defaults are the game's. Re-Vision's are the F12 panel's (the same live change).
  Screen size, HUD size and the renderer are done by the launcher at the next Play. Check now asks GitHub for the
  newest version. Hotkeys: not yet in the one game (Re-Vision can't read The Art of Conquest's button list yet).
- The game's window has the Re-Vision icon (its 16, 24 and 32 pixel sizes drawn for their size) and the name
  "Empire Earth Re-Vision" in the taskbar, the title bar and Alt+Tab. The launcher and Setup use the same icon.
- The launcher no longer says "The last game stopped drawing" after the game was only behind another window: the
  freeze check gives the game its time again when it comes back to the front, and stops when it closes.
- The first time the main menu and Game Settings are up, their controls are written to the log ("game ui:").

## v3.42.29 (beta) - Single Player, Saved Games, the briefing button

Your reports and approved concepts (12 Dec). Campaign voices: confirmed working on your PC with 3.42.26.

- Single Player (new page, the concept you approved): Random Map, Campaigns and Scenarios as three picture cards;
  Continue with your newest saved game; your 7 newest saved games with Load, Delete and All saved games; your player
  name, changed right there. Learning Scenarios is gone from this page (the Tutorial is the first card of the
  campaign page). Every button is the game's own.
- Saved Games (new page over Play Saved Game): All / Campaigns / Random maps / Scenarios, type to find, sort by
  saved, name, kind or game time; the chosen saved game with its picture and what is known about it; Load, Delete
  (asks first), Rename; double-click, Enter, the Delete key and F2 work too.
- The campaign page: Load saved game, and "Your saved game in this campaign" with Continue.
- Re-Vision notes which campaign and scenario, difficulty, game mode and match time a saved game is when the game
  saves it in a match (EE2K\saves.ini; a saved game's own header does not say). Older saved games: a random map
  when its first player is your name, else "saved game".
- The briefing button above the minimap: a new, sharp picture of a scroll and quill, without the box.
- The wiki's book on the top bar opens the wiki again (it took a click only right after the game redrew its top
  bar, which can be minutes apart; F1 always worked).
- Host a game: the password box is looked for anywhere in NeoEE's dialog (none showed for "With a password").

## v3.42.28 (beta) - back in the lobby after a game room

Tested on your PC with 3.42.27 (11 Dec): NeoEE's windows show as one centred card (Logging in, the port Warning,
Dissolve) and the port Warning comes up without moving the mouse; each "who can join" box takes its mark on the first
click; the game was named "rv test [RV]" (one tag); the room's rows are close together; every button answered the
first click; invitations in the lobby chat are not taken for windows. Found and fixed:

- After Dissolve (or Leave) the lobby showed "... NeoEE's list of games" and an empty chat until F8 twice: NeoEE names
  the lobby, the room and the lobby again within a second, and the lobby's texts, drawn once, were dropped. The
  page of a moment ago keeps its texts.
- LOG IN pressed while NeoEE was asking its servers was sent the moment NeoEE was ready, and NeoEE let it pass: now
  1.5 s later, and once more if no "Logging in" window comes.

## v3.42.27 (beta) - the online pages, from your reports

Reproduced on your PC with 3.42.26 (11 Dec, logged in, hosted a game, a real NeoEE player asked to join, dissolved):

- NeoEE's popups (Connecting to server, the port Warning, Dissolve, Joining Group) are drawn as one centred card with
  their own title, message and buttons; no more frame around a corner of the page with login pieces in it.
- A popup that NeoEE opens without moving the mouse is drawn at once (the Host Game port Warning stayed hidden until
  the mouse moved, so its OK seemed not to respond).
- A click counts when the button is released on the same button it was pressed on, even if the page was redrawn in
  between (clicks needed many tries).
- LOG IN while NeoEE is still "Querying servers": the click is kept and sent as soon as NeoEE is ready.
- Host a game: the chosen "who can join" box shows its mark; the name box shows your name without the [RV ...] tag,
  and an old tag is replaced, not added to, when you press Create.
- The room: a player's "asks to join ... Accept or Reject" in the chat is no longer taken for a popup (it hid the
  Dissolve question); the host gets Accept and Reject buttons for it. Empty rows of NeoEE's list are left out.

## v3.42.26 (beta) - the campaigns' spoken lines

Tested on your PC with 3.42.25: a normal Exit Game leaves no "running" mark, and the launcher's notice about the last
game stays until it is reported. Found on the way: Future Asian 1 (11 Dec) gives Miles each spoken line (sounds\
een1ve1s_asian1_1.mp3 ... _17), starts it at full volume (master 47 of 127) and stops it after its length, and you
still hear nothing. The lines are mono MP3; the briefings' narrations are stereo. Changed:

- Campaign voices (every campaign's sounds\een1ve1s_*.mp3) are decoded by Re-Vision (minimp3, public domain) and
  given to Miles as plain PCM WAV, so the game's old MP3 plug-in (redist\win32\Mp3dec.asi) plays no part in them.
  [Sound] VoicesAsWav=0 in ee2k_renderer.ini: as before.
- The log says what Miles makes of each line: its length, rate and pan at the start, and how far it got when the
  game stopped it ("voices:" and "sound:" lines).
- A quieter log: the online pages' texts (which hold the account name) only with [Lobby] Probe=1; the lobby's web
  connections once a minute per server; the random map scripts only when a mode uses its own.

## v3.42.25 (beta) - a normal Exit Game counts as normal

Tested on your PC with 3.42.24: at 3440x1440 the frame of Single Player Options, Game Setup and Game Tools is centred
behind the buttons. GOG's own game ([OneGame] UseGog=1, a test switch, taken out again) ran on 8 Dec with Re-Vision
3.42.24 (main menu at 2560x1440, Game Setup with your own ages, the campaign page with all eight campaigns; its
Multiplayer shows "Init Failed": GOG's game has no working online lobby, online play is NeoEE's game). On 10 Dec it
closed during its splash, before Re-Vision is loaded (no line in ee2k_renderer.log): not found yet. Found and fixed:

- After every normal Exit Game the "game is running" mark (EE2K-backup\session.txt) stayed, so the launcher took the
  last game for one that did not close normally ("Report a problem" in gold). The mark now goes when the game's
  message loop ends (WM_QUIT); Re-Vision also stays loaded until the game's process ends, so the end of the game is
  always seen. A crash after that still writes "crashed".
- The launcher's notice about the last game was replaced at once by "Re-Vision ... is up to date": it stays now
  (an update that is available still comes first).

## v3.42.24 (beta) - 3440x1440: the one game's menus' frame

Tested on your PC with 3.42.23: at 3440x1440 with HUD 130% the setup screen's boxes keep to the game's fields (Difficulty
Level, # of Wonders, Reveal Map and Use Custom Civs all show), the army overview sits in the picture under the top
bar, the setup screen showed one Engineer box, and Quit this Game opened the report again (1:53). Found and fixed:

- The frame of Single Player and the other menus was still left of the buttons: The Art of Conquest has its own menu
  backgrounds (bkg_collage, bkg_caesar_battle, bkg_boats_planes, bkg_cyber_ninja), whose 3440x1440 art had the same
  fault. Made again for 3440x1440 (3.42.23 had made Empire Earth's own again).

## v3.42.23 (beta) - 3440x1440 on a 16:9 screen, the Engineer box

Tested on your PC with 3.42.22: Quit this Game at 3840x2160 (1:55) and at 3440x1440 with HUD 130% (3:07) opens the
match report, no longer closes the game; the report's length is the paused clock's (1:55, 3:07); Continue, the main
menu and Exit Game work. 3440x1440 with HUD 130% starts (scaled into the screen, bars above and below). Found and fixed:

- 3440x1440: the menus' frame (two thin rails and a darker panel) stood left of the buttons (Single Player, Game
  Setup, Multiplayer, Game Tools and others): their wide art had been made for a 2560-wide screen. Made again for
  3440x1440.
- 3440x1440: the Mode, Battle Era and Map Size boxes and the locked boxes on the setup screen were a third too wide
  and covered Difficulty Level, # of Wonders, Reveal Map and Use Custom Civs. They take the game's own field width.
- 3440x1440: the army overview (and the attack alert under it) stood in the black bar above the picture. Both sit in
  the game's picture now.
- The setup screen sometimes showed a second, grey Engineer box between Lock Speed and Cheat Codes (the first time
  it opened after the game started). Lock Speed no longer places the box on the setup screen.

## v3.42.22 (beta) - quitting a match no longer closes the game

Tested on your PC with 3.42.21: 3840x2160 on the 2560x1440 screen starts, the menus, the setup screen and a Battle of
the Ages match show scaled down (log "display modes: 3840x2160 (chosen in the launcher) is larger than this screen
(2560x1440) - offered, scaled down"); a placed click lands on the right place (1276,695 -> the game's 1914,1042);
"Re-Vision one game.txt" says 3.42.21 beta. Found and fixed:

- Quit this Game -> Yes closed the game (1:34 into a match at 3840x2160; once before in 3.42.13). While a match is
  torn down, the engine asks each texture of the TnL plugin for its size. Some of them are already gone and their
  list of attached surfaces lies in memory Windows has taken back ("exception c0000005 at ee2k_tnl_base.dll+fadb").
  The size is read with care now: what is gone counts 0, and two places of the engine that read a gone texture step
  over it. The log says "textures: ... is gone - counted as 0 (the game goes on)" when it happens.

## v3.42.21 (beta) - screen sizes, the match length, the one game's version

Tested on your PC with 3.42.20: the Scenario Editor try changed nothing (log "3 of 3 places", the editor still at
1024x768; the briefing unchanged): taken out again, the editor stays a known limitation for now (your choice).
1920x1080 in a window with HUD 115% works (menus, setup screen, a match, the match report). Found and fixed:

- 3840x2160 (and 3440x1440) on a 2560x1440 screen: the game closed at once without a word. Re-Vision offered the
  game only the screen sizes that fit the screen, so the game found no mode of that size. The size chosen in the
  launcher is offered too now; its picture is scaled down into the window.
- The match report's length after Quit this Game: the game runs on while it opens its statistics (1:38 on the report
  after 1:28 on the clock at Fast speed). The time on the clock while the game showed "Game Paused" is taken now.
- "Re-Vision one game.txt" in the one game's folder said "3.18 beta": Setup now writes its own version there.

## v3.42.20 (beta) - the Scenario Editor at the game's own size (a try)

Tested on your PC with 3.42.19: Greek 1 says "You 2,796, Prehistoric Age, You lost the match, 1:22", Germany 1 "You
2,351, Industrial Age" with all four finals exact; the game's entry of 2,147,483,647 is left out (log).

- The Scenario Editor drew its map (1024x606) and tool panel for 1024x768 in the top-left corner. Its full picture
  ("textures\Scenfull", 4 x 3 tiles) and two of its forms are made in the game's code with a fixed 1024 x 768; they get
  the game's own size now (as the menus since 3.1). [Screens] EditorFit=0 in ee2k_renderer.ini leaves them as before.

## v3.42.19 (beta) - the match report in the Empire Earth campaigns

Full test pass on your PC with 3.42.18 (8 Dec): scenario 1 of all eight campaigns (Tutorial, Greek, English, Germany,
Russian, Ancient Rome, WWII Pacific, Future Asian) starts, skips its opening scene, shows the HUD and the running clock
and quits to the match report and back to the campaign page; Standard and Nomad random maps; Save Game and Play Saved
Game (the report from the moment it was loaded); the Civilization Builder and the Campaign Editor. Found and fixed:

- Greek, English and Germany: the report showed a score of 2,147,483,647 for one player, its graph went to 2,000
  million, and that player's own numbers went to the next player. The game's statistics there have an entry that is
  no player (that score, no parts, no name); an entry whose score is not the sum of its parts is left out now, and the
  exact matches are given out first.
- A scenario without player names: the report said "Player 1 lost the match"; your line now says "You".
- Greek and Germany: the report gave your age one too high (Stone for Prehistoric, World War I for Industrial).
- The match length on the report was the last 10-second sample (0:50 after 0:56); it is the match's own end now.

Still open: the Scenario Editor draws its map and tool panel for 1024x768 in the top-left corner of the screen (its
dialogs are centred on the whole screen); it works, but is not fitted to the screen yet.

## v3.42.18 (beta) - the match clock after a campaign's opening scene

Tested on your PC with 3.42.17: no clock over Game Settings (it came back with the top bar when the page closed, 2:53),
none on the main menu after the match, and in a Battle of the Ages random map the clock runs (0:54, 1:24). Found and
fixed on the way:

- In the campaign scenario the clock did not show after the opening scene: the game draws its top bar once there,
  before its panels, and the clock was forgotten in that same frame because the HUD had been away. It is no longer
  forgotten that way (it belongs to its match and shows only while the HUD is there).
- A small picture the game draws at the edge of the clock's place (761,0-796,41, part of the top bar) hid the clock
  until the next top bar. Only a picture over much of the clock's place hides it now.

## v3.42.17 (beta) - the match clock only on the top bar

Tested on your PC with 3.42.16 (Ancient Rome 1): the clock keeps running after the opening scene (0:34, 1:00, 1:21;
the report said 1:30), and with the game menu open the match panel keeps one row of speed buttons (the log: "the unit
panel's picture at ...1302 - the panel stays at ...1356"). Found and fixed on the way:

- The clock, now drawn over the finished picture, also showed over the game's own full-screen pages (Game Settings
  from the game menu) and as 00:00 on the main menu after the match. It shows only while the game's top bar is there:
  a picture the game draws over its place hides it until the game draws its top bar again, and it belongs to its own
  match (never in the menus or on the match report).

## v3.42.16 (beta) - the match clock in campaign scenarios; the match panel stays put

Tested on your PC with 3.42.15 (Ancient Rome 1): the report's scores are in thousands with age 0 as in the game, each
"Computer" has its own score, the eight names stay beside the graphs, Continue and Back take the first click, and the
single-player speed panel shows 1.5x only. Found and fixed on the way:

- The top bar's clock stopped in the campaign scenario (0:28 while the match ran to 3:10): it went into the game's top
  bar only when the game drew that again, which it stopped doing there. It is drawn over the finished picture in every
  frame now, while the game shows its HUD.
- With the game menu open the match panel went a little higher and its old row of speed buttons stayed under it. The
  panel keeps one place in a match now.

## v3.42.15 (beta) - match report in scenarios; clicks on Re-Vision's pages

Tested on your PC with 3.42.14: Time Rift's setup screen leaves Game Speed free (Fast kept), the match's GAME SPEED
panel names no mode, the mode ends with its match ("the match is over - no mode until the next Start") and the
campaign scenario played next had no rift timer. Found and fixed on the way:

- Match report after a campaign scenario: the score graph went up to 2,000 million and down to the real score at the
  end. A scenario starts its players in later ages, all at the first moment, and each of those ages was counted as an
  advance made in the first millisecond. The ages a player has at the start are its start now.
- With several players of one name ("Computer"), a final score could go to another player of that name (Computer 1 got
  Computer 7's numbers). The nearest recorded numbers decide now.
- With eight players the names at the end of the lines ran out of their card (under Continue). They stay beside
  their chart now, closer together where needed.
- After a match, the first click on the match report's Continue and on the campaign page's Back did nothing with a
  pointer placed by another program (remote control, touch helpers, Claude's tests): the game holds the mouse and
  Windows puts its pointer back in the middle, where the click then went. Re-Vision's pages take such a click at its
  own place now.
- Single player: the GAME SPEED panel said "locked by the host" when Lock Speed was ticked; it shows the speed only.

## v3.42.14 (beta) - game speed kept simple; a mode ends with its match

- The match's GAME SPEED panel said "Normal · set by Time Rift" (your screenshot): Time Rift no longer holds the speed
  at Normal and is not named there or in a notice any more. The speed is the player's, as in every match.
- That note came outside Time Rift too: the last random map's mode stayed after its match, so a campaign, a scenario or
  a saved game started next still counted as it (and a Battle of the Ages base could have been made there). The mode
  now ends when the game's statistics open after a match and when a campaign or scenario is started.

## v3.42.13 (beta) - your own ages also after a restart

Tested on your PC with 3.42.12: after Battle of the Ages both age lists show your own ages again ("its age lists show
the player's own again (Starting 5, Ending 13)"); the Mode box steps aside when the Ending Age list opens over it and
the click goes to the game's list; online Log out goes back to the log-in page. Found and fixed:

- After Battle of the Ages and a new start of the game, the setup screen showed the mode's ages again (Digital Age):
  the game saves the last match's options when it closes. At the Start of Battle of the Ages or Time Rift your own
  values now go to ee2k_renderer.ini ([Modes] OwnAges, OwnPending); at the next start of the game they go back to the
  game's saved options and into the setup screen's lists. A match of another mode clears it.
- Known, not fixed yet: the game closed once while quitting a Battle of the Ages match (an access violation inside
  Windows' heap, called from Direct3D 11; the same quit worked right after). The log keeps the details.

## v3.42.12 (beta) - the Ending Age after Battle of the Ages; the Mode box steps aside; Log out works

Tested on your PC with 3.42.11: after Battle of the Ages the Starting Age list showed your own (Middle Ages) again;
Change Room opens in NeoEE's own view and Cancel brings Re-Vision's page back; the game room shows PLAYERS 1 and
Reveal Map as NeoEE has it; typing shows in the Host a game field. Found and fixed:

- The Ending Age list showed Renaissance instead of your own Nano Age: the game's own events from its rebuilt list came
  after Re-Vision's choice. The lists are now looked at again every 0.4 s and set once more where the game moved them;
  the log gives what they hold at the end.
- A game list opened over the Mode box (Ending Age: Digital and Nano) stayed under the box, and a click there went to
  the Mode box: the box steps aside once the game's list is there (counted each frame, the game is asked to draw its
  still page again; the area reaches two rows under the box).
- A pick in Re-Vision's Mode list also picked the game's list line under it (the second report of the same click went
  to the game): the second report of a click Re-Vision took stays Re-Vision's.
- Online: Log out did nothing (NeoEE draws its Logout button as a picture, so Re-Vision never saw it). Log out now
  presses NeoEE's button in the bottom right corner.

## v3.42.11 (beta) - your own ages in the setup screen's lists after Battle of the Ages

Tested on your PC with 3.42.10: the Mode list shows at once after one of the game's own lists was used; Battle of the
Ages (Future War) made 48 units and buildings; the match report's Continue takes a click. Found and fixed:

- After Battle of the Ages, 3.42.9 put the player's own ages back in the game's values ("the player's own ages again
  (5, 13; it held 12, 13)" in the log), but the setup screen's lists still showed Digital Age - Nano Age, and the
  game reads the lists at Start. The setup screen keeps its lists between visits; now Re-Vision also selects the
  player's own Starting Age in its list (the game's UIComboBox::SetCurrentSelection) and lets the game's own refresh
  (0x5db6ec) rebuild the Ending Age list and select the player's own Ending Age. The log says when it is done.

## v3.42.10 (beta) - the Mode list on a still setup screen

Tested on your PC with 3.42.9: the match report's Continue takes a click; "GAME PAUSED" is no longer covered by the
army overview; a match starts in your own Starting Age (Middle Ages); after an update the one game's settings file is
kept (the 3.42.8 Setup fix). Found and fixed:

- Game setup: after one of the game's own lists had been used (Starting Age), Re-Vision's Mode list opened but could
  not be seen, and a later click could pick from the unseen list: Re-Vision's boxes are drawn with the game's own
  page, and the game draws its page again only when something of its own changes. After each click on Re-Vision's
  boxes the game is now asked to draw its page again (its own UIManager::RedrawAll), on its own thread.

## v3.42.9 (beta) - after-match fixes from the tests on your PC

Tested on your PC with 3.42.8 (single player, Highlands, one computer player): Battle of the Ages World War (46 units
and buildings made, both armies 10 in the match report), Battle of the Ages Future War (48 made: Cyber Factory,
Cyber Lab, Sentinels, Minotaurs, Hyperion, Pandora, Gladiator, Thor, Skywatcher), Fast Start (8 made: three houses
and a Barracks each), Regicide (both kings found). Online: the lobby lists the games again ("10 games without
Re-Vision not listed"), NeoEE's windows no longer show in the chats, typing shows in the fields. Found and fixed:

- After Battle of the Ages the next match kept its ages: after Future War the setup screen showed Digital - Nano and
  a Fast Start began in the Digital Age (the game puts the last match's values back after a match). The player's own
  ages now go back again when the setup screen opens, and in the game's saved options.
- The match report took no click from a placed pointer (Continue); Re-Vision's own pages follow it too now.
- Charts with small numbers showed their scale as 1, 1, 1, 0, 0: whole numbers only.
- NeoEE's Change Room window (its room tree) still showed cut off inside the page: it opens in NeoEE's own view,
  with the bar that brings Re-Vision's page back after it. The log lists the game's windows when a NeoEE window opens.
- The army overview covered the game's "Game Paused": it makes room while the game is paused.
- "match start" in the log is now written at 6 s (at 3 s the last player's made units were not all there yet).

## v3.42.8 (beta) - fixes from the tests on your PC (online lobby, game room, typing)

Tested on your PC with 3.42.7: log-in, the lobby, Host a game (Battle of the Ages, World War), the game room and an
online match as host with a computer player - "modes: Battle of the Ages - 46 units and buildings made for 2 players
(the host's game)": each player got the Capitol, citizens, Barracks, Tank and Siege Factory, Fortress, houses, AA gun,
guard towers and the army. Found and fixed:

- Lobby: no game was ever listed (it always said "... NeoEE's list of games"): NeoEE's columns (Starting Epoch, Map
  Type, Players, Ping) were looked for only left of its Users list, which is lower down on the page. Re-Vision games
  are listed again, and the count of the others under them.
- Lobby and room chats: the buttons and text of a NeoEE window (Change Room, the hosting warning) showed as chat lines.
  A chat line now has to start at the chat's left edge, as NeoEE writes them.
- NeoEE's windows inside the page: the Change Room window showed cut off. Re-Vision's page now goes on the window
  whole each time (it followed the part NeoEE had put there), and the log says how NeoEE draws its windows.
- Game room: "Reveal Map" showed ticked when it was not (an empty box's white edge was counted as a tick): only the
  green tick counts now. The players' count said 0 while you were there.
- Host a game, the chats: what you type showed only when it came from a keyboard key (typing from an input method,
  an on-screen keyboard or a remote tool has no key code); now everything but Re-Vision's own characters shows.
- The game's cursor and a placed click: a press came with the middle of the screen as its place while the game held
  the mouse (Windows keeps its pointer there), so the click went to the middle (it opened Multiplayer instead of
  Single Player). A press now uses the place of the last move.
- Setup: each update copied the old installs' files over the one game's own again (robocopy copies a file that
  differs, older or not): the one game's settings went back to the old copy's (seen on your PC: the settings file was
  the one from 29 Nov after the update), and so could the players' files in Users (campaign progress, profiles). A file
  that is newer in the one game is now kept.

## v3.42.7 (beta) - the placed pointer in every menu; mouse and keyboard after a start behind another program

- 3.42.6 on your PC: the game's cursor followed the placed pointer until the game took the mouse for itself; then
  DirectInput's own hook kept the moves from Re-Vision's (the newest hook is asked first). Re-Vision's hook is put in
  again every second, so it stays first. The first placed clicks go to the log.
- Started behind another program, the game read no mouse and no key even after Re-Vision brought it to the front
  (the menus took nothing until its taskbar button was clicked). When the game is in front for 3 s in its first
  minute and has read neither, Re-Vision minimizes it and brings it back once, the same way.

## v3.42.6 (beta) - the game's cursor follows a placed pointer

- The Art of Conquest moves its cursor only by the mouse's relative counts, and a pointer placed by another program
  (remote control, touch or pen helpers, test tools - the tests on your PC, 5 Dec) gave it nonsense counts: the cursor
  went elsewhere and clicks landed in the wrong place. Re-Vision now puts the game's cursor where such a pointer is
  (a low-level mouse hook sees the placed moves; the game's own counts are dropped for 400 ms after one). Your own
  mouse is not changed. [Input] FollowPointer=0 turns it off.
- Game setup: the Mode and Battle Era boxes took no click when the screen had been still for 4 s (the game does not draw
  a still page again, and Re-Vision took that as "the setup screen is gone"). Now it asks the game whether the setup
  screen is still its page.
- Checked on your PC (3.42.5): a single-player random map no longer goes online ("NeoEE's port check skipped
  (single player)" in the log).

## v3.42.5 (beta) - steady game room; Battle of the Ages online

- Online Battle of the Ages started as Standard (your videos, 5 Dec): an open list drawn over the Game Type field (Game
  Unit Limit's 850) was read as "not a random map". Only Game Type's own values count now (Random Map, or a
  scenario / saved game); the log says when the room decides.
- Game room: a NeoEE text covered by an open list or a window is kept (unseen) and comes back when its pixels do
  (3.42.4 forgot it: the settings went away and the rest moved up, values showed as stray ticks). The settings are
  kept as first seen, each value updated where NeoEE writes it, in three columns (the last ones were cut off); a value
  is only the text exactly where NeoEE puts values (the "Tips" line became a field); ticks only from NeoEE's tick
  column; the player rows stay as last seen while covered.
- NeoEE's windows inside the page: the frame no longer grows with the page behind it (a large NeoEE box over the room)
  and goes as soon as the window does.

## v3.42.4 (beta) - the modes' base and army made by Re-Vision; online buttons stay put

- Battle of the Ages, Fast Start, Regicide (The Art of Conquest): 3.42.3's log showed the ring placement went the same
  way - The Art of Conquest's map generator gives each player the Capitol, the citizens and only ONE other unit (the
  last one listed). So Re-Vision now makes the mode's buildings and units itself 1.5 s into the match, next to each
  player's Capitol, with the game's own "new unit" message (EEMHackANewUnit, as a cheat code does: through the
  message server, so online every PC gets the same; the host's game sends, a joined game does not). The scripts keep
  the game's own list. The log says how many were made.
- Online: Re-Vision's buttons no longer come and go with NeoEE's (NeoEE redraws its controls now and then): each is
  where NeoEE's was last seen on the page (20 s). The top bar keeps the same layout (Log out is always there).
- Host a game, the chats: what you type is shown in Re-Vision's field (NeoEE draws its typing with GDI+, which
  Re-Vision does not see; 3.42.3 showed NeoEE's own box there).

## v3.42.3 (beta) - Battle of the Ages' base again; steadier online pages

- Battle of the Ages, Fast Start, Regicide (The Art of Conquest): the 3.42.2 log showed every player starting with the
  Capitol, one 57mm AT Gun and 5 citizens. The Art of Conquest's map generator places only the Capitol and as many of
  the PlaceUnit lines as the Citizens setting allows (5), from the end of the list. The modes' buildings and units are
  now placed with PlaceUnitInRing (the generator's own per-player ring placement) after the game's own list: the base
  and the army at 3-11 tiles from the start, the citizens as the setting gives (ee2k_modes.ps1, made at install).
- Online lobby: the games and players lists stay as last seen whole while NeoEE refreshes them (they blinked away);
  Refresh says "Refreshing..." while NeoEE's button is Stop Refresh (it greyed out and back); you are always in the
  players list.
- Host a game: the chosen "who can join" is shown (NeoEE's brightest round button of the four).
- After log-in: "Opening the lobby..." on Re-Vision's page instead of NeoEE's Quick Play page for a moment.

## v3.42.2 (beta) - Re-Vision Online: NeoEE's small windows inside the page, the chats; Battle of the Ages log

- NeoEE's small windows (Logging in... / Cancel, the Warning with OK, Creating game...) show inside Re-Vision's page,
  where NeoEE puts them, in a frame, and take their own clicks; the page no longer turns into NeoEE's old pages for
  them. A big unknown NeoEE window still shows NeoEE's own view.
- Lobby and room chat: NeoEE writes a line in pieces (a name, then the words) - they are one line again; the lobby's
  chat is read from under Change Room, the room's from the top left. Who has Re-Vision is read the same way (the
  players list and the room's Re-Vision column).
- Lobby: NeoEE's columns right of the game's name only (Starting Epoch, Map Type, Players).
- Host a game: the name typed is kept; the Re-Vision tag goes after it (End, then " [RV ...]").
- In the first seconds of each match the log lists what every player has, by unit type ("match start: player 1 has
  ..."), to find where Battle of the Ages' base and army go (the mode, its start file and its ages are all used, yet
  one army unit and no buildings arrive).

## v3.42.1 (beta) - Re-Vision Online: no flicker, less lag

- The pages no longer flick between Re-Vision's page and NeoEE's: a text of NeoEE's is forgotten only when its own
  pixels changed and NeoEE did not write it again (3.42.0 forgot it when anything near it changed: the blinking caret
  next to "Game Name:" made the Host Game dialog look like an unknown NeoEE window, many times a second).
- An unknown NeoEE window takes over only after 0.4 s, and Re-Vision's page comes back 0.8 s after it is gone; the log
  says which word (OK, Cancel...) and where.
- Less lag: Re-Vision's page is drawn again only when NeoEE changed something or the player did (hover, a click, a
  list); a mouse move only moves the cursor.
- After log-in NeoEE opens Quick Play (and News / Help pages): Re-Vision goes on to the lobby by itself.
- NeoEE's view (F8) is for the page it was chosen on: the next log-in, lobby or game room is Re-Vision's again.
- Each online page's texts go to the log once, 3 s after it opens (to fit Re-Vision's pages to NeoEE's: the lobby
  chat).
- Single player after a visit to the online lobby: NeoEE's port check (its "connecting" window, 10 s) no longer runs
  on the setup screen. In The Art of Conquest a game is a network game only while NeoEE's online lobby is up.
- Launcher: one way in. The three "How to play" choices are gone: PLAY opens the main menu, where the campaigns,
  random maps, Multiplayer (Re-Vision Online) and the Scenario Editor are.

## v3.42.0 (beta) - Re-Vision Online (concept C14)

- Online is for Re-Vision players, through NeoEE's servers. NeoEE stays underneath (the account, the servers, the games,
  starting the match); its pages are no longer shown. Re-Vision draws its own pages over the whole window
  (online_c14.inc): Log in, Lobby (Re-Vision games only), Host a game, Game room. NeoEE-only parts (Quick Play, the
  options, the web pages, the ladder) are not on them.
- How: every text NeoEE draws is kept in a table with its place (a text is gone when NeoEE changes the picture there
  and does not draw it again: neoee_skin.c says which 32-pixel tiles changed). Re-Vision's buttons press NeoEE's own
  (found by their labels) with clicks of its own, one after the other, each held a moment (NeoEE's button and cursor
  reads say "down, here" meanwhile); the player's clicks never reach NeoEE. Typing goes to NeoEE's field (clicked
  first) and shows in Re-Vision's; a field NeoEE does not write as text shows NeoEE's own pixels of it.
- NeoEE's lists (the room's settings, a player's civilization, team, colour, the slots) open unseen; their values are
  read as NeoEE draws them and shown in a Re-Vision list; the one chosen is clicked in NeoEE's.
- Lobby: the games with "[RV" in their name, with their mode and NeoEE's own columns, Join, Refresh, Host a game,
  Change room; the players who said they have Re-Vision (each game says "[Re-Vision x] online" in the lobby's chat once,
  and again at most every 2 minutes when someone new comes); the lobby chat without Re-Vision's own lines.
- Host a game: the name, who can join (in plain words), the mode, era or rift, Engineer and computer players; Create
  Game adds the name's Re-Vision tag first.
- Game room: the players with their Re-Vision, the game's settings (Re-Vision's, then NeoEE's found by their shape;
  what the mode sets is locked), the room chat, Start / Leave / Dissolve. Start Game waits until every player has said
  the same Re-Vision and the mode's lists are set.
- A NeoEE window Re-Vision has no page for (a message with OK, Yes / No, Cancel) is shown as NeoEE draws it, with a bar
  saying Re-Vision's page comes back after it. F8 (or "NeoEE view") switches to NeoEE's own pages and back.
- ee2k_renderer.ini [Lobby]: Pages=0 for the 3.41 look; Probe=1 writes each page's texts to the log.
- Cleanup: the Engineer and age probes ([Debug] EngProbe, AgeProbe) are gone.

## v3.41.2 (beta) - fixes: campaign page, Host Game, WIKI button, Germany

- Campaign page: after a Start, once the briefing (or any screen other than the campaign screens) was up, the campaign
  screen coming back shows the Re-Vision page at once (Back on a briefing within 3 s left the old page up).
- Host Game dialog: the round buttons of Open to Public, Invite Only, Password Protect and Ask To Join are shown as
  NeoEE draws them (skin_raw: not recoloured; the online look turned them into the panel's navy).
- WIKI button: its line fits on one line before the F1 key (smaller, or "Units, buildings, ages, civs").
- Campaign page: the German campaign's card reads "Germany".

## v3.41.1 (beta) - the online log-in page's own layout (concept C13)

- Log-in page: NeoEE's dialog (its boxes stay where NeoEE puts them and take the typing) is a card with a cyan frame and
  "LOG IN TO NEOEE"; the Login button keeps its gold frame. "EMPIRE EARTH / RE-VISION · ONLINE" stands on the left (the
  old name above the dialog is gone). On the right: "News from NeoEE" (its message of the day, _wonsysmotd.txt, as text,
  read again every 30 s) and "Before you play" (the lobby, the router port - net_port_state -, the Re-Vision version,
  the players online from the message of the day). The side parts are left out where a smaller screen has no room.

## v3.41.0 (beta) - Ultra HD in the one game, online like NeoEE, HUD and campaign fixes

- Ultra HD textures in the one game: Empire Earth's AI-upscaled set (1,261 of its 1,279: the 18 that The Art of
  Conquest has its own versions of are left out) and The Art of Conquest's own (hdtex_aoc.py: EDSR icons, FSRCNN world
  textures, seamless terrain, written with the archive's own .tga or .sst). Setup's Ultra HD box decides (-NoHD).
- Multiplayer data check in The Art of Conquest (0x5434c1 -> [0x9319e4], version text 0x929a08, "v1.00."): the
  number is made as a NeoEE player's game makes it. Setup copies NeoEE's Data\db into EE2K-backup\neo\db, and its
  game rules (game variants, starting resources, world) into the one game's Data\db, so online games play by the same
  rules as NeoEE players'.
- Hosting in The Art of Conquest: its setup screen's events tell the network code single player / host / join; single
  player is never hosting (the "Hosting: no router answered" notice came in single player).
- Setup screen: a game list is open over the Mode box only when the last whole frame drew 3 or more of its texts there,
  never while a Re-Vision list is open (3.40.0 took stray texts for a list: Mode and Engineer could not be clicked);
  the texts go to the log.
- HUD protection: an area keeps to its panel's picture (texture size): a window at the bottom right (the Alliances
  screen) is no longer taken for the minimap panel; the minimap side at most 1.2 times the game's rectangle; areas are
  kept (ee2k_renderer.ini [HUD]) instead of learned again each match (a box of map on the unit panel for 5-15 s at a
  scenario's start); navy under the whole panel before its picture (a box of map through empty parts of the panel).
- Campaign page: Back (also a briefing's) ends the wait after a Start, so the Re-Vision page shows at once.
- Voices: the log tells each campaign voice's start, its volume and the master volume, and when the game stops it.

## v3.40.0 (beta) - The Art of Conquest's screens, the HUD, the online pages

- Main menu: The Art of Conquest's main menu has Empire Earth's Re-Vision menu picture (the logo above the buttons;
  the loading screen keeps the centred logo), the WIKI button, and "Re-Vision 3.40.0" where its version was (drawn
  only: the game's own version string, which NeoEE matches players with, is not changed).
- Custom Campaign window: the Re-Vision panel instead of the parchment (textures\camped); Empire Earth's four campaigns
  (cards on the campaign page) and stray copies ("x.ssa.ssa") are left out of its list (FindFirstFileA / FindNextFileA
  while it is open); Setup moves stray copies to EE2K-backup\campaigns.
- Campaign page: back from an Empire Earth campaign (the game's campaign page without its open event) shows the
  Re-Vision page; on the way back from The Art of Conquest's Play Campaign screen the page's picture covers it and
  its Back is pressed at once (the old page showed for about a second).
- Setup screen: while one of the game's lists (Game Unit Limit...) is open over the Mode and Battle Era boxes, they
  step aside and its clicks are the game's.
- Selection rings are depth-tested at z 0: never drawn on the unit panel or the minimap (a moving unit left a trail of
  rings there, seen with the German campaign's aircraft).
- Population counter: one font step smaller and 10 % wider on each side (125/460, up to 9999/9999), every screen
  and HUD size, both games.
- HUD protection: learned again in each match (forgotten after 30 frames without the HUD's clears); the parts of a
  grown area that no panel covers get the panel's navy once (a piece of the menu's art showed next to the minimap
  after three matches). The unit panel's navy is drawn just before the panel's picture.
- Start: the launcher lets the game take the front; in its first 20 s the game's window is brought to the front if
  another program has it (not over the Re-Vision launcher), and a window in front with no size is fitted to the screen
  again (the game waited behind other programs, and only a minimize and restore brought its picture back).
- Online pages: the new art (FSRCNN x2, 2560 x 1440); the bottom bar is one solid navy bar between the NeoEE logo and
  Logout (no parchment speckles, no ad box); the log-in page has no bar (its dark box is gone); the cursor is not
  part of the page any more: Re-Vision puts it on top of each picture and puts back what was under it, also between
  the 16 ms pictures (it lagged and left a trail).

## v3.31.0 (beta) - The Art of Conquest: modes, Engineer, the Re-Vision screens

- Game modes: in The Art of Conquest the "back on the setup screen" check (3.28.1) ran in the frames right after
  Start and set the mode to Standard before the map was made, so Battle of the Ages (and Fast Start, Nomad, Regicide)
  started without their buildings and units. The check now waits 30 s after Start and never runs in a match.
- Engineer: The Art of Conquest's tech node has one more field: its "only in scenario" is node +0x22 (Empire Earth
  +0x1e), seen with the engprobe log (the Machine Gun 0, the Engineer, Barbed Wire and the Pillbox 1). The Engineer,
  Barbed Wire and the Pillbox can now be trained and built there; Time Rift's age lock uses the same field.
- The Re-Vision screens in The Art of Conquest: its backgrounds (title, splash, caesar_battle, collage, boats_planes,
  cyber_ninja; 2560 x 1440 and ultrawide) are the Re-Vision art: the loading screen, the main and single player menus,
  saved games and the setup screens no longer show the widened parchment pictures.
- Unit panel: the navy under the part of the panel outside the game's own rectangle is drawn just before the panel's
  picture (when the game draws it), not at each clear (3.30.5 hid the stats the game draws after the picture).
- Campaign page: when the game's own Play Campaign screen comes back (Back on a scenario's briefing, the end of a
  scenario), its Back (EEUIECSSEBack) takes the player to the Re-Vision campaign page. Not for custom campaigns.
- Voices: the sound mixer's AIL_set_named_sample_file and AIL_set_redist_directory are watched; the voice names and
  any refusal by Miles go to the log ("sound:").

## v3.30.5 (beta) - The Art of Conquest: wide menus, loading screen, unit panel, cinematics

- Menus at the screen's size in The Art of Conquest too (single player menu, saved games, briefing...): its six
  menu video-mode pushes (0x543c90, 0x6768e3, 0x6770bd, 0x6789a2, 0x677358, 0x6777da; the same in NeoEE's exe) get the
  game's resolution, as Empire Earth's four. [Screens] AocWideMenus=0: 4:3 as before.
- Loading screen: The Art of Conquest's "splash" (1024 x 768) is the Re-Vision one (files-aoc\Data\Textures).
- Unit panel: the part of the Re-Vision panel outside the game's own rectangle gets the panel's colour at each HUD
  clear; with few stats (campaign units) it showed a frozen piece of the map.
- Cinematics: Esc goes to the game when no HUD was drawn in the last half second (g_hud_seen_t), so the campaigns'
  scenes can be skipped (Esc opened the game menu).
- Army commands: in The Art of Conquest the four buttons and their tip go above the unit panel (they covered the
  game's command buttons).
- Engineer (The Art of Conquest): its tech entries and a normal unit's go to the log once (engprobe), to find what
  keeps its button from the Barracks. Voices: the sound files the game opens are logged.

## v3.30.4 (beta) - the online pages: speed, the bars, the new art; Time Rift online

- Speed: a new Re-Vision picture at most every 16 ms (between them the last one; a timer shows the latest); only the
  rows NeoEE changed and the rows Re-Vision drew on are copied fresh (skin_mark); the probe off by default. 3.30.3's
  log-in page waited about a minute: its quick redraws left the game no time for the mouse.
- NeoEE's 1014 x 600 / 1024 x 768 picture is filled with the page's own colour (the quick play page had a navy box).
- The top and bottom bands are solid navy bars; the ad's place (and its frame) is part of the bar.
- The art: the new Empire Earth I Re-Vision picture (1376 x 768, FSRCNN x2, fitted to 2560 x 1440).
- Time Rift: the game speed is kept Normal in single player only; online the room's Game Speed / Lock Speed decide
  (the notice came back every second, fighting the online game's own speed).
- Engineer: the log says how many tech entries were set in the match, or which were not as expected.

## v3.30.3 (beta) - the host's game sets the mode's lists

- 3.30.2's log: Start Game waited (right), but the lists stayed as they were. The host's game now sets them itself
  (auto_tick on a 150 ms window timer: a click on the list's arrow, the values read as NeoEE draws them, a click on the
  one the mode needs; twice per list per choice of mode; logged). The lock labels are short (WW1, WW2, Medium+).
- Players' Re-Vision: computer players and the host's own row show as Re-Vision's (no "no answer yet").

## v3.30.2 (beta) - fixes: cursor lag, Battle of the Ages online, Start / Create Game, the ad

- neoee_skin.c: only rows that changed since the last picture are made again (s_prev / s_base); Re-Vision's parts go
  on a fresh copy; the cursor's place is put back from the base over them (3.30.1 made the whole screen every mouse
  move: the cursor lagged and repeated).
- The room's mode was Standard at the match ("this match: Standard"): the Game Type's value was read again from Map
  Size's label under it (no longer: only its own field). Battle of the Ages and the other modes apply again online.
- Start Game while a locked list is not set, a locked list, and Create Game without the "[RV ...]" tag are kept from
  NeoEE at every input path: the message hook, the window's own procedure (subclassed) and the game's
  GetAsyncKeyState / GetKeyState of the left button. Logged ("Start Game waits", "the game's name ... gets").
- The 468x60 ad banner in the bottom band is left out.

## v3.30.1 (beta) - C12 steps 1-3: log in, lobby, game room

- Log in: "EMPIRE EARTH / RE-VISION · ONLINE" over NeoEE's dialog, NeoEE's lobby state (its "ONLINE"), the Login panel
  and button framed in gold.
- Lobby: a Re-Vision column (the mode) and RV badges in the games list for games whose name has "[RV <code>]" (FS, NM,
  RG, BA, TR; "[RV]" Standard): Re-Vision adds the tag to the name when the host presses Create Game (it clicks at the
  end of the name, types it, presses Create Game). RV badges on the users known to have this Re-Vision.
- Game room: the options in three framed groups (Map & rules, Ages & game, Options); LOCKS (one line per rule: mode,
  era, the game's list, the values it needs): Battle of the Ages - its era's ages, Deathmatch, Medium or larger map;
  Time Rift - Prehistoric to Space. A list as the mode needs is locked (clicks kept from it); one that is not says
  "Set: ..." in red, and Start Game waits until it is (and while another Re-Vision is in the room).

## v3.30.0 (beta) - C12 step 1: NeoEE's online pages in the Re-Vision look

- neoee_skin.c: the lobby's back buffer, as it goes on the window, through a 64^3 colour table (NeoEE's flat colours ->
  navy, cyan, gold; panels navy over the art EE2K\online\bg.jpg; the parchment bands -> the art; colours far from
  NeoEE's - pictures - left alone) into Re-Vision's own buffer; NeoEE's buffer is not changed (its partial repaints and
  clicks work as before). NeoEE's 1024x768 / 1014x600 pictures are left out (the art shows). [Lobby] Skin=0: off.
- lobbyroom.c: pages (log-in, lobby, game room, quick play, news / help) from their own labels; the RE-VISION box only
  on the game room (gone after Dissolve); "EMPIRE EARTH / RE-VISION · ONLINE" in the top bar; the cursor's masked blits
  drawn again over Re-Vision's parts (it went under the box); the latest back buffer is followed (NeoEE makes new ones).
- The options stay one table (RVOPT): a new Re-Vision game setting is one line there; the chat line carries every
  option as key=value and older games skip keys they do not know.

## v3.29.7 (beta) - the game room: clicks, players

- The lobby repaints only what changed, so the room's labels are not drawn before every present: 3.29.6 closed the
  room at the next present ("open (host)" / "closed" at once) and ignored the box's clicks. The room now stays open
  until the lobby draws something where the box is, or a match runs. Host, Game Type and players are kept between
  repaints; players are read from the name fields' rows only (3.29.6 listed other lists' values such as "2/10").

## v3.29.6 (beta) - fix: the game stopped at start (3.29.5)

- lobbyroom.c iat_swap read the exe's import names through OriginalFirstThunk; NeoEE's exe has none (its slots hold
  addresses), so it read garbage (msvcrt strcmp, c0000005) while the display started. Now slots are matched by the
  function's address; when text.c already has TextOutW's slot, its hook passes the texts on (lobby_note_textw).

## v3.29.5 (beta) - C11: Re-Vision in NeoEE's game room (first pass)

- lobbyroom.c: NeoEE's lobby draws with GDI (no frames reach the D3D11 backend), so the room is read and drawn through
  the exe's TextOutW / DrawTextA / BitBlt (iat_swap, chained): labels place things; the RE-VISION box is drawn into the
  lobby's back buffer before it goes on the window; the room's picture (~1024x600 BitBlt) is stretched over the chat
  panel and darkened (AlphaBlend); RV badges beside players whose game answered with the same version.
- Options are a table (RVOPT: key, label, list / tick, column, values, getter, setter, host's value, when shown):
  mode, era, rift, engineer, ai. The chat line is "key=value; ..." built from it; unknown keys are ignored (newer
  versions can add options). gamemodes.c: rvopt_* getters / setters, rvopt_room (the map's mode on this PC while in
  the room) and rvopt_room_match_begins (computer players, Time Rift, the mode's note at the match's start).
- The host's game types its line into the room's chat (a click in the chat box, the characters, Send) when the options
  change and when a new player answers, never within 2 s of the player typing; joined games type "ready". Clicks in
  the box: panel.c's message hook (lobby_msg). [Lobby] Enabled=0 off; [Lobby] Probe=1 (on in this build) logs each
  different text and picture the lobby draws once.

## v3.29.4 (beta) - one game: NeoEE's game is EE-AOC.exe

- 3.29.3's log: the fill works (1670 functions, 0 not found) and NeoEE's game runs with Re-Vision when started by
  hand; from the launcher GOG's EE-AOC.exe ran instead. Now the one game's EE-AOC.exe is NeoEE's and GOG's is kept
  as "EE-AOC GOG.exe" (ee2k_onegame.ps1 7b), so the launcher, GOG's shortcut and Galaxy all start the same game.
  [OneGame] UseGog=1: GOG's for single player and the editor. Launcher: GOG_EXE, wrong_game() relaunches when
  the game that opened it is not the one to play.

## v3.29.3 (beta) - trace for NeoEE's game

- The renderer's first log line is written when it loads ("---- Re-Vision x loaded in <exe>"), before game_detect;
  the import table fill logs its range and each DLL. (3.29.2 left no log at all with NeoEE's game.)

## v3.29.2 (beta) - one game: NeoEE's game for everything

- NeoEE's game stopped at the main menu (EE2KDisplay.dll+6e98a: call [0x837b44] = 0, GetCurrentForm): aoc_fill_iat
  gave VirtualProtect a negative size (aoc_iat.h is in DLL order, not address order), so no slot was filled. Now
  the lowest to the highest slot; NeoEE's exe is known by its ".neoee" section; a failure is logged.
- Launcher: the one game starts NeoEE's game ("EE-AOC NeoEE.exe") for Single player, Online and the Scenario
  editor: one game, its Multiplayer goes to NeoEE's lobby. [OneGame] UseGog=1 in ee2k_renderer.ini: GOG's game
  for single player and the editor (a fallback).

## v3.29.1 (beta) - fix: online files per game

- The one game's GOG game crashed in NeoEE's TCP Protocol.dll (+0x900d, reading NeoEE's import table at 0xb532e8)
  and its login failed with WS_GetCert_InvalidPubKeyBlock (NeoEE's lobby needs NeoEE's exe). TCP Protocol.dll,
  WONLobby.cfg and zzWONVersion.cfg are now per game: EE2K-backup\gog and EE2K-backup\neo; the launcher
  (online_files) and the renderer at start (gamemodes.c online_files) put the right ones in place.

## v3.29.0 (beta) - Phase 5: online with NeoEE (concept C10)

- NeoEE's EE-AOC.exe: its import table is elsewhere (0xb53000); aoc_iat.h has GOG's 1670 imports (slot, DLL,
  ordinal / name) and aoc_fill_iat() fills GOG's slots with GetProcAddress, so every Re-Vision feature that calls the
  game's DLLs works there (g_aoc_neo = 1). The DLL "Low-Level Engine.dll" (pefile's "*invalid*") named right.
- Setup / ee2k_onegame.ps1 -NeoAocDir: NeoEE's The Art of Conquest found: "EE-AOC NeoEE.exe", neoee.dll, NeoEE.cfg,
  WONLobby.cfg, zzWONVersion.cfg, TCP Protocol.dll and Data\WONLobby Resources into the one game (GOG's own kept in
  EE2K-backup\gog). HKCU\Software\Neo\Art of Conquest: Re-Vision Renderer and the screen size (old values in
  EE2K-backup\neo_registry.txt); Neo\Empire Earth "Installed From" = the one game's Empire Earth (old value in
  Re-Vision\OneGame Saved2 / SavedVolume2, Key2). ee2k_aoc.ps1 -UseKey. C5: "NeoEE - found" line.
- Launcher: Online (NeoEE) on when "EE-AOC NeoEE.exe" is there: PLAY ONLINE starts it; the card shows the lobby check
  (TCP to titan.neoee.net / neoee.4dq.com:15106), the account and the same-version note. The one game is K_AOC even
  with neoee.dll; settings go to both keys; Installed From for both; [OneGame] Mode remembers online.
- Renderer: exe_is_aoc() ("EE-AOC*.exe"); ee_regkey() takes NeoEE's key from g_aoc_neo.
- Game modes online: the host's list works; its game sends "[Re-Vision 3.29.0] Mode: ..., Era: ..., Rift: ...,
  AI: on" (rv_chat, the game's chat message) when it changes and when a player answers; joined Re-Vision games send
  "[Re-Vision 3.29.0] ready", read the host's line as the game draws it (text.c) or receives it, show "(the host's
  choice)" and make the map with it; another version on either side = Standard for everyone. Computer players and
  the Time Rift follow the host's line at the match's start on joined PCs (sync_match_begins).

## v3.28.2 (beta) - the launcher on one page

- Launcher (one game): the first page and the settings page are one page. OPOS (launcher.c): each setting's place
  and width (half-width rows for two-choice settings), sections DISPLAY / GRAPHICS / MORE / LIVING WORLD, the help
  line under them; the card (home.inc) 430 wide without the description; the four panels and "< Back" are gone;
  Hotkeys in the header for the one game too.

## v3.28.1 (beta) - fixes

- Game modes: the setup screen's form is kept from its open event (my_sp / my_srv / my_cli); when the game shows it
  again without that event (back from a match), "Game Unit Limit" being drawn while it is the current form
  (GetCurrentForm) opens the Mode list again.
- Scenario editor: the request waited for wiki_menu_up() (Empire Earth's main menu text, not in AoC): now the first
  screen the game shows, up for 60 frames.
- Setup C5: screen size labels 38-40u; launcher Game modes panel text shortened.

## v3.28.0 (beta) - Phase 4: C5 Setup, C6 launcher, C9 briefing buttons

- Setup (C5): $Simple when GOG / Gold's Empire Earth and The Art of Conquest are found: the welcome, one-game and
  options pages are skipped for one page (C5Show / C5Leave: found, folder, screen, HUD, Desktop shortcut, the C8
  picture; Next says Install). Only the one game is built (UseGog / UseNeo / UseAoc 0). ee2k_onegame.ps1
  -NoShortcut. wizard.bmp from the C8 art.
- Launcher (C6, home.inc): the one game's first page (card with IDR_CARD, how to play, four panels, PLAY); the
  settings page gets "< Back to the game"; the copies picker is gone in the one game. Scenario editor:
  [OneGame] StartIn=editor, read once by the renderer, which at the main menu runs the game's own Scenario Editor
  button (EEUIEEEEScenarioEditor, vtable 0x84b5d0, Execute 0x5d6826 with a form whose +0x104 is the UIManager).
- Briefing (C9): rv_scenario_map / history / movie / cancel are the game's own scenario_* textures, EDSR x4 and
  sharpened to 512x512 (theme/art/rv_scenario_*.png; build_mod uses them).

## v3.27.0 (beta) - Phase 4 begins: C8 background, campaign page fixes

- C8: bkg_cyber_ninja (AoC's settings / main menu art) EDSR x4, cleaned and sharpened, then the Re-Vision wide
  layout (sharp centre, blurred sides) for 2560x1440 (ee2k_, 10x6 tiles) and 3440x1440 (ee2kuw_, 14x6) in files-aoc.
- Campaign page: the names Tutorial, Greek, English, German, Russian; the information from the campaign archive's
  own tag CampaignDescription (the game's reader 0x5e2780 gave its name there, not the text); the page's last
  picture stays over the Play Campaign screen from Start until the briefing (4 s at most); no hint line.

## v3.26.0 (beta) - Phase 3: the campaign page, complete (concept C4b)

- Each campaign's own picture (its archive's BackgroundImage, e.g. scenarios\background_greek.jpg; FSRCNN x2 for the
  1024x768 ones, cleaned, 1600x1200) in EE2K\campaigns\<name>.jpg, and bg_<name>.jpg (blurred) behind the page.
- The chosen campaign: information, scenarios (names from campaigns\*_scenariolist.txt), completed ones marked,
  the ones not reached locked; difficulty Easy / Medium / Hard; Start.
- Start: the campaign's Play Campaign screen (form 0x21) opened as the game does, then its scenario list (control
  +8, UIListBox::ChangeSelectionIndex, its event 0x8461e4 -> 0x5d24cc), its difficulty (control +0x18,
  UIComboBox::SetCurrentSelection, +0xd0, its event 0x8461d0 -> 0x5d26ef) and its Start (0x8461bc -> 0x5d274a).
  If that screen is not ready within 5 s it stays the game's own.
- Progress: Users\<player>\<campaign file><ext> ([0x930b8c]), an archive whose tag NumScenariosCompleted (tags after
  the directory: count, then length-prefixed key / value) the game writes (0x68ffed) and reads (0x68fb05).
- Fix: 3.25.1 took the scenario list's event (0x8461e4) for Start; the Play Campaign screen's Start is 0x8461bc.

## v3.25.1 (beta) - campaign page fix

- After Start on the Play Campaign screen (its event 0x8461e4 -> 0x5d24cc) the game shows form 8 again while it
  loads the scenario: the page came back over it (the log: "opened" 2 to 6 s after each "play"). The page now
  shows only while UIManager::GetCurrentForm (0x837b44) is form 8, and not from that Start until the match (or
  until another screen comes up). The page's buttons no longer close it: the current form decides.

## v3.25.0 (beta) - Phase 3: all 8 campaigns on one page (concept C4)

- campaigns.c: over AoC's campaign page (form 8; its open event 0x846aa4 -> 0x5e264f) Re-Vision draws its own:
  8 cards (EE2K\campaigns\*.jpg, EDSR x4 and cleaned, concept C4), the chosen one with its description from its
  file, Play / Back / Custom campaigns. Input as the wiki's (the game gets none while it is up).
- AoC's three and the Learning Campaign: the page's own button events (0x84b624, 0x84b638, 0x84b64c, 0x84b688);
  Empire Earth's four: the campaign info reader 0x5e2780 and the start 0x5e2482 (file, name, description,
  learning flag) with their file names (EETheGreeks, EETheBritish, EETheGermans, EETheFuture). Back 0x84b610,
  Custom 0x84b674. UWideString through AoC's imports (0x8372c0 / 0x8371a0 / 0x837194 / 0x837564).
- ee2k_onegame.ps1 copies EE2K\campaigns into The Art of Conquest. [Renderer] CampaignPage=0: the game's page.

## v3.24.1 (beta) - fixes in the one game

- ee2k_onegame.ps1 copies EE2K\wiki and EE2K\fonts into The Art of Conquest (the log said "wiki: pictures missing,
  icon missing": no wiki button in the top bar).
- ee2k_modes.ps1: the modes' units (Fast Start, Regicide, Battle of the Ages) right after the Capitol, before the
  citizens. AoC's map generator gave the player only the last unit after the citizens (World War: one AT gun);
  the redirect itself worked (Tourney Common Initial Units.rmv -> EE2K\modes\BattleWorldWar).

## v3.24.0 (beta) - Phase 2, step 6: match report and wiki in the one game

- Match report in AoC (graphs.c): the statistics form's events (slots 0x84b034 / 0x84b020 / 0x84b6d8: 0x5e3d6f,
  0x5e5711, 0x5e3a88), the final data 0x930e1c (elements 0x378, vtable 0x842080), world / players / this player by
  GA; the statistics object and the score (0x53a845) are as in EE; 15 ages (the Space Age in violet).
- Wiki in AoC: `wiki_aoc.h` and EE2K\wiki\portraits_aoc.png from tools/gen_wiki_aoc.py (gen_wiki.py on AoC's own
  data: 471 pages, 368 pictures, .sst and .tga), 15 ages, a page for each of AoC's 23 civilization powers
  (dbcivpowers.dat: points, ages). wiki.c picks the pages and pictures by game.

## v3.23.0 (beta) - Phase 2, step 5: tech tree, next-age reminder and Esc menu in the one game

- Tech tree (F11) in AoC: `techtree_aoc.h` (tools/gen_techtree_aoc.py, 345 items, 20 buildings) from AoC's
  dbtechtree.dat (one more field before "Epoch number", `techtree.use_aoc()`), dbobjects.dat and Language.dll;
  15 ages (Space Age), the age bar in 15 parts; age names in English in AoC (its Language.dll has other IDs).
- Next-age reminder in AoC: the tech finder 0x4018a4, the cost check 0x56542e (resources +0xafc, player vtable
  +0x6c), the player's tree +0x9cc, epoch node vtable 0x84612c, the tree's Ending Age +0x540; the Space Age costs
  3000 food, 1500 gold, 1500 iron.
- Space Age in the age note (post.c, the Nano Age's look) and in Discord.
- Esc menu (Esc opens F10's game menu) in AoC.

## v3.22.0 (beta) - Phase 2, step 4: game modes and computer players in the one game

- Game modes in both games (`modes_frame`): the setup screen's events (AoC slots 0x846ab8, 0x838c1c, 0x838c30,
  0x8466fc, 0x846710), the setup values (Map Size 0x931638, Starting / Ending Age 0x93163c / 0x931640: AoC has
  15 ages, 0..14, 15 Random), the terrain lookup guard (0x644a3c, map width +0x195618).
- Time Rift: AoC's age message EEMIncrementEpic vtable 0x83da30 (handler 0x4c0150 calls the player's 0x565808,
  which jumps to the tree's AdvanceEpoch 0x5ccb34); the tree's age / Ending Age +0x538 / +0x540, the player's tree
  +0x9cc, epoch node vtable 0x84612c; the rift runs to the Space Age.
- Regicide: AoC's resign call (0x5e0e7f, EEMResign ctor 0x5e0eb5) and the resign steps for a computer player
  (0x4c4512: 0x5391f2, 0x56af5c).
- `ee2k_modes.ps1` (new): the modes' starting-units scripts made at install from the game's own
  Data\Random Map Scripts\Common (as modes/make_modes.py did for Empire Earth); `ee2k_onegame.ps1` runs it.
- Computer players (`computer.c`) in both games: the behaviour table 0x8e6118, the computer player's fields
  +0x38 further on (0xd90 ... 0xe58), resources +0xafc, allies +0x894; the chat panel's add 0x6794c6 (UI 0x9318f8,
  game 0x92fca8), the chat handler 0x4bfdd2 (vtable 0x83e0bc), the flare handler 0x4c63e8 (vtable 0x83d314) and
  the flare ctor 0x67048e.

## v3.21.0 (beta) - Phase 2, step 3: army commands, the Engineer, selection rings in the one game

- `commands.c` with `GA`: message server 0x9319c8 (vtables 0x83d054 / 0x83e384, send at slot 6), EEMSelectTheseUnits
  ctor 0x65adcd, the unit entry 0x54804f (game 0x930d40), the message base ctor 0x4032a6, operator new 0x69d178;
  order vtables found through their handlers at vtable +40 (`map_vtable`, docs/phase2/match_aoc_more.py):
  EEMPathTo 0x838d5c, EEMAttackUnit 0x838f18, EEMStopActiveGroup 0x83d210, 0x83e18c, and the other orders;
  behaviour table 0x8e8744 (stance vtable 0x83f808); right-click handler 0x403350 (its frame 0xb8: the stub's
  `sub esp` and way back are variables now). Player: selection +0x9b0, alliance vector +0x894; message fields and
  unit offsets as in Empire Earth.
- `army_aoc.h`: army groups for AoC's IDs 0..847 (Empire Earth's IDs keep theirs; AoC's new units take the group of
  their family); `army_of(id)` in match info, commands and Regicide.
- The Engineer in The Art of Conquest: tech node finder 0x4018a4 (15 ages), the template tree 0x92fd98, the
  player's tree +0x9cc, tech node vtable 0x846150; trainable to the Space Age (15); its own last age is kept for
  "off"; the Pillbox price only where the record holds the known prices. The host's chat line: EEMInGameChat
  0x5d3196, its vtable 0x83e0bc (import at slot 8, 0x4c0054), UWideString 0x8372c0 / 0x837194 / 0x837564.
  The Engineer starts with every match in both games (game modes stay Empire Earth only for now).
- Selection rings on in the one game again: a ring that is not a small ring on the 3D view is left out (AoC's first
  try drew a long line) and the first three are logged.

## v3.20.0 (beta) - Phase 2, step 2: the Re-Vision look in the one game (concept C7)

- `build_mod.py` builds The Art of Conquest's screens: `RV_UNPACKED` = Empire Earth's data with AoC's on top (AoC's
  own 40 forms / 3401 controls / 167 backgrounds), `RV_GAME` = the AoC folder. AoC names textures `textures\x.sst`
  (Empire Earth `textures\x`): made plain for the build and back after (`tex_names_plain` / `tex_names_sst`); AoC's
  menu art is .tga tiles (`bkg_title`, `bkg_caesar_battle`, `bkg_collage`, `bkg_boats_planes`, `bkg_cyber_ninja`,
  `bkg_splash`): read as tiles and made wide like Empire Earth's; textures AoC has as .tga (the in-game HUD skins)
  are also written as .tga (`tga_twins`). `--bg-names-only`: the size variants point at the full build's backgrounds.
  No exe patch for AoC.
- Package: `files-aoc` (Data\Textures, EE2K\screen\<4 sizes>\<100/115/130>); `ee2k_onegame.ps1 -Screen -HudSize`
  copies it into the one game, the chosen screen files into Data\db, and sets AoC's game resolution.
- Renderer (`aoc_patches`, with EE2K\screen present): AoC's menus at the game's resolution (push 768 / 1024 at
  0x543c8f, 0x6768e2, 0x6770bc, 0x6789a1), the wider camera (-42 / 58 at 0x841ea0) and the sound fall-off
  (0x849b98), as Empire Earth's exe patch does.
- Launcher: the one game shows the screen size and HUD size rows (the same EE2K\screen switch as Empire Earth).
- C7 as approved: no age dots in the top bar (the chat, diplomacy and wiki buttons stay there); the panel has no
  timer (the time is in the top bar).
- 3.19 fixes: match info's image-size check (AoC 0x67b000); selection rings off in AoC for now (a stray line).

## v3.19.0 (beta) - Phase 2, step 1: match info in The Art of Conquest

- `g_game` / `GA(ee, aoc)` (`d3d11_backend.h`, `game_detect` in `ee2k_renderer.c`, from DllMain): one renderer for
  both games. The Art of Conquest (GOG and NeoEE, the same code) is recognised by the speed hotkey's
  `cmp byte [0x931252], 0` at 0x6608fa and the speed message's vtable 0x83db00 at 0x660a0b; another AoC build is
  g_game 2 (nothing reads the game).
- The AoC addresses come from matching both programs' functions (`docs/phase2/match_aoc.py`: masked byte patterns,
  then instruction alignment with difflib, then votes over every use of a global or a struct offset).
  Match info: world 0x9318f0 (+0x94 game ms), speed 0x930e00, players 0x930db4, this player 0x9318c4, speed lock
  0x931252, message server 0x9319c8, operator new 0x69d178, EEMGameSpeed ctor 0x6609e5, speed hotkey 0x6608f4,
  idle-unit handler 0x5e964a / vtable 0x842b28, camera 0x931710 (0x5299dc, 0x529844), UI 0x964888 (0x51fc62),
  gather goal vtable 0x8475a8. Offsets: unit type family / ID +0x1b8 / +0x1bc (EE +0x4b4 / +0x4b8), the player's
  selection +0x9b0 (EE +0x9c0); player statistics +0x4a8, unit list +0x450, behaviour +0x1e8, goal +0x1ec, positions
  +0x13c/+0x14c/+0x15c are the same.
- In The Art of Conquest now: the match time and game speed (buttons and the top bar), the player's statistics, idle
  citizens / idle army, selection rings, the army overview and attack alerts (Home jumps there).
- Still Empire Earth only (later steps of phase 2): the tech tree (F11), the Esc menu, game modes / Engineer / Time
  Rift, computer players, army commands, the match report, the next-age reminder, the wiki.

## v3.18.4 (beta) - The one game starts

- The Art of Conquest finds Empire Earth's data from two values in HKCU `Software\(SSSI|Neo)\Empire Earth`, as Empire
  Earth's own setup writes them: "Installed From Volume" ("C:") and "Installed From Directory" (the folder without the
  drive, "\Games\Empire Earth Re-Vision\Empire Earth\"); EE-AOC.exe joins volume + directory + "data\" (0x53ffad,
  0x54007c) and + "Data\Music\" (0x5436c4). 3.18.0-3.18.3 wrote the whole path into the directory, so it looked in
  "C:C:\...": no Empire Earth data, no music, and it stopped at start (Empire Earth.cpp line 1956, "theResult ==
  keseOK"). `ee2k_onegame.ps1` and the launcher write both values; "Saved" / "SavedVolume" put the old ones back.
- `gamemodes.c` `aoc_patches` (EE-AOC.exe only, checked bytes): a music folder that cannot be opened no longer stops the
  game (the folder goes to the log); `[Game] SkipIntro=1` (default) skips the Sierra / Mad Doc / Empire Earth films
  (the "no films" branch at 0x543aa3).
- The crash log writes the engine's "Verification failure" text (the argument of Low-Level Engine.dll+1a8f).

## v3.18.3 (beta) - see 3.18.4

## v3.18.2 (beta) - The Art of Conquest's start crash

- The game's own "Direct3D Hardware" display (DX7HRDisplay.dll of The Art of Conquest, 98,419 bytes; it uses the real
  DirectDraw) makes a 2x2 test surface in the pixel format of its 800x600 16-bit mode (+0xdfc5..0xdffe looks it up).
  Without that mode in its list it took the entry after the last one, and +0xd8c4 read far outside its format table
  with that "format": "exception c0000005 at DX7HRDisplay.dll+d8c4", then the game stopped at "Low-Level Engine.dll+1a8f"
  (it happened now and then in phase 0, and at every start of the one game). `dx7_mode_guard` (`dd_main.c`, from
  DllMain and before the renderer loads) patches +0xe000 to a stub that takes the first mode instead; only when the
  bytes at +0xdffc are the expected ones.

## v3.18.1 (beta) - One game from GOG / Gold's copies

- Setup builds the one game from GOG / Gold's copies by default: NeoEE's The Art of Conquest stops before the main
  menu with the Re-Vision Renderer (also in its own folder), and without it when a campaign map opens. The NeoEE
  choice stays, marked "not working yet", until phase 5.
- `ee2k_onegame.ps1`: a one game built from other copies (its note names them) is removed first, so two builds never
  mix; when the registry key changes kind (Neo / SSSI), the old key's saved "Installed From Directory" goes back.

## v3.18.0 (beta) - One game, phase 1: one folder

- Setup: a "One game (beta)" page before the options page (concept C1): it lists the four copies it found, builds
  from NeoEE's copies (else GOG / Gold's) into a new folder, `C:\Games\Empire Earth Re-Vision` by default (not
  inside Program Files or a game folder). It runs after the usual install, so the Desktop shortcut ends up on the
  one game. Its own entry in Windows' Apps list ("Empire Earth Re-Vision - one game (beta)"); its uninstaller removes
  the whole folder after asking, puts the registry value back and removes the shortcuts that point into it.
- `ee2k_onegame.ps1` (new): robocopy of Empire Earth into `<new>\Empire Earth` and of The Art of Conquest into
  `<new>\The Art of Conquest` (without `EE2K-backup`, `Empire-Earth-Re-Vision`, `EE2K`; only new or changed files,
  so running Setup again continues). Every file in Re-Vision's `EE2K-backup\manifest.txt` is put back from
  `EE2K-backup\files` or left out, and `Empire Earth.exe` from its backup. Loose files under Empire Earth's `Data`
  that The Art of Conquest has in its own `Data\data.ssa` (read from the archive's directory: size at +12, entries
  from +16: name length, name, start, end, size) move to `Data-EE-only` - those made it stop at start
  ("theResult == keseOK", phase 0). EETheGreeks, EETheBritish, EETheGermans and EETheFuture `.ssa` go into The Art
  of Conquest's `Data\Campaigns`; Empire Earth's scenarios and civilizations that it has not got are copied. Then
  `ee2k_aoc.ps1` (renderer and launcher; the old The Art of Conquest stays in the launcher's list of copies), a note
  `Re-Vision one game.txt`, and the shortcut on the desktop and in the Start menu.
- The Art of Conquest reads Empire Earth's data from HKCU `Software\Neo\Empire Earth` (NeoEE) or
  `Software\SSSI\Empire Earth` (GOG) "Installed From Directory". Setup sets it to `<new>\Empire Earth` and keeps
  the old value in HKCU `Software\Re-Vision\OneGame` ("Saved", with "Dir" and "Key").
- Launcher: the one game is The Art of Conquest with the note one folder up and `Empire Earth\Empire Earth.exe`
  beside it (`g_one`). Play sets "Installed From Directory" to its Empire Earth folder first; Play in any other copy
  puts back the saved value when the registry still points into the one game. Its card in the picker reads
  "One game (beta) - 8 campaigns"; it writes its folder to `Copies\OneGame`, not `AoC`.
- Not yet in the one game: Re-Vision's in-game tools (phase 2). Graphics (the Re-Vision Renderer) work.

## v3.17.1 - fixes

- Army command buttons (`matchinfo.c`): moved right of the unit panel (its box from the HUD frame: x = right + 16,
  y = top + 124 at 100% HUD), between the game's two rows of command buttons; 42 px circles; no "RE-VISION" label.
- Time Rift (`gamemodes.c`): Starting Age and Ending Age locked on the setup screen like Battle of the Ages
  (Prehistoric Age, Nano Age); at Start the setup values are set to 0 and 13 (`force_ages(0, 13, 0)`: ages only, no
  resources or map size) and put back after the match.
- Speed (`matchinfo.c`): `read_state` once per frame (it ran three times: panel, top bar, net frame); the idle
  citizens / idle army walks four times a second; `readable` keeps the last eight readable regions for 50 ms on one
  thread instead of calling VirtualQuery for every check (four per unit, every walk). The user's log showed about
  100-120 frames/s in matches with 3.13 and 20-40 with 3.15-3.17.
- `perf:` line in `ee2k_renderer.log` every 30 s (`diag.c`, `PERF_BEGIN`/`PERF_END`): frames/s and the milliseconds
  per frame of present, match info, top bar, selection rings, text, net, match report, input poll, speed, modes and
  commands.

## v3.17.0 - Army commands: Attack Move, Guard, Follow, Hold Fire

- `commands.c` (new). Orders are the game's own messages, sent by the owner's PC, so they go through the network turn:
  EEMSelectTheseUnits (0x96, 0x20 bytes, made by 0x644ba5 from a vector of unit IDs; the order's "selected group" at
  player +0x9bc), EEMPathTo (0x4d, vtable 0x824d84: +0x14/+0x18 the place, +0x1c 1), EEMAttackUnit (0x4c, 0x824ed4:
  +0x10 the target's ID), EEMStopActiveGroup (0x8a, 0x8294d8). An order to some units is select - order - select the
  screen's selection (player +0x9c0) again, so what the player sees selected never changes. Unit IDs at entry +0x24
  (top byte the player), 0x53b889 finds the entry; places at unit +0x13c/+0x14c (tiles).
- Attack Move: the group goes to the place; within 9 tiles of its middle the nearest enemy (units before buildings,
  type 0 skipped - walls) is attacked by the units not already fighting (behaviour state +0x24 0x7e5/0x7d1/0x7dc/0x7e9),
  then the march goes on; done within 2.5 tiles. Guard: the same around a unit or a place (7 tiles), back beside it
  when more than 3.5 tiles away. Follow: a move to the unit whenever it is more than 3 tiles away.
  Tested in Battle of the Ages (single player): the army marched, fought the enemy army on the way and went on;
  followers kept 4-5 tiles behind; guards walked to their place and attacked what came near.
- Hold Fire (single player): the units' behaviour (unit +0x208; the eight of dbunitbehavior.dat at 0x8d2044) is set
  to a Re-Vision copy of Stand Ground with every switch off; their own comes back when it ends. Tested: held units
  walked into the enemy base and never fought. (Stopping fighting units with Stop does not work: they fight back.)
- Choosing the target: the message server's send (vtable +0x18 of 0x8283c4 and 0x829718) is wrapped; an armed command
  takes the place or unit from the next order and keeps the order back. A right click that makes no order (one's own
  Capitol or unit) is still seen: the right-click handler 0x403cf1 (+8 x, +0xc y) is entered through a stub that notes
  the place. `panel.c` turns the next left click on the map into a right click while a command is armed (DirectInput
  state and events, window messages), takes Ctrl+A/G/F/H and Esc (cancel). Any other order the player gives those
  units ends their command; an attack order ends Hold Fire.
- `matchinfo.c`: the four round buttons above the unit panel's right edge with tooltips; the armed command is gold.
- Wiki: an "Army commands" page and the keys.

## v3.16.0 - Time Rift, cleaner menus, update window

- Time Rift (`gamemodes.c`, mode 5): a Rift Timer list (8/10/12 minutes, `[Modes] Rift`) in the Battle Era list's
  place, and the Game Speed box locked to Normal on the setup screen. In the match every epoch node (vtable 0x830838,
  found with 0x4019a1) is set only-in-scenario (+0x1e) so nobody researches an age by hand; it is set again every
  5 s. At each rift, single player calls AdvanceEpoch (0x5bc15d, this = the player's tree at player +0x9d4) for
  players 1..count-1 (count at 0x9183cc). Online every PC sends EEMIncrementEpic (type 0x6c, vtable 0x828d00,
  Execute 0x4b7c49) for its own player through the message server; computer players online keep the game's own
  ages, since the message names a player by +0x464 and all computer players share 0xff. Checked in single player:
  one age per rift for both players, no age button at the Capitol.
- Top bar (`matchinfo.c`): "RIFT IN m:ss" beside the age (red and pulsing in the last 30 s), a 1.4 s full-screen
  flash and a synthesized sound (its own thread, PlaySound from memory) at each rift. The speed buttons are off and
  the speed is held at 1.0 in this mode; the "You can advance" notice is off.
- Menus (`theme/theme.py`): the age plate (round logo, "AGE xx / 14", vertical age name) is gone from the right
  of the menu backgrounds; the divider line stays. All menu backgrounds re-rendered (2560 and 3440 wide).
- Launcher (`launcher.c`, `update.inc`): new update states - checking (5), up to date (6), GitHub not reached (7);
  the status line always shows the result in its colour. "Check for updates" link (button 30) asks again. A click
  on an available update opens the update window: version, Setup's size (the asset's "size"), the release date
  ("published_at") and its notes ("body", JSON unescaped, markdown made plain), "See it on GitHub" ("html_url"),
  "Update now" with a progress bar, "Later". `[Debug] UpdateTest=1/2/3` fakes the states for screenshots.

## v3.15.0 - Engineer on the setup screen, Idle army

- Engineer (`gamemodes.c`): the launcher's switch (it swapped `Data\db\dbtechtree.dat`) is gone (`row_hidden`).
  The rules are now set in memory for each match. The game's tech tree - the template at 0x917de8 and each player's
  copy at player +0x9d4, nodes found with 0x4019a1, vtable 0x83085c - keeps per tech: node +0x14 first age, +0x18 last
  age, +0x1d researchable in editor, +0x1e only in scenario; node +8 its record with the price at +0x1c + 4 * resource
  (2 food .. 6 iron). On: 10016 Engineer, 10011 Barbed Wire, 10019 Pillbox not scenario-only, the Engineer to age 14,
  the Pillbox 100 stone + 30 iron; off: the game's values. Set at Start (template) and when a match view begins
  (every player's tree). Checked: the Barracks shows "Engineer: Food 40 Iron 40 (J)" with it on, nothing with it off.
- Setup screen: an "Engineer" tick box under Cheat Codes with a tooltip; `[Rules] Engineer` (default on, off on NeoEE).
- Online: the staging room is drawn by the game's older UI (no GDI text: no anchor for a box). The host's Re-Vision
  sends "[Re-Vision] Engineer: ON/OFF" 2 s into the match as in-game chat (EEMInGameChat: new 0x24, 0x5c2a2f(text),
  message server [0x91984c] vtable +0x18, to 0xff); a joined Re-Vision reads it where the message is imported
  (vtable 0x82936c slot 8, wrapped) and applies it to every tree. Until then a joined player uses the game's rules.
  Sending checked in single player (no crash, the chat note appears); the import side is untested (needs two PCs).
- Idle army (`matchinfo.c`): the idle box is split - Idle citizens | Idle army (army.h groups 1-8 standing idle);
  a click runs the game's own unit-selection hotkey event (0x5d8bf0) with "military" set. Checked: selects one.

## v3.14.0 - Esc opens the game menu

- `panel.c`: in a match, Esc becomes F10 (the game's menu) when it has nothing else to do - nothing selected
  (`mi_selected_object`), the game menu not drawn in the last 0.5 s ("Return to Game", "Pause Game"... seen by
  `text.c`), the chat line closed (Enter opens it, Enter or Esc closes it; its "Allies"/"Enemies" texts confirm) and
  no Re-Vision panel open. The key is changed where the game reads it - DirectInput state and events and window
  messages, down and up alike - one decision per press. `[Renderer] EscMenu=0` turns it off. Esc in the open menu
  stays the game's own. Tested: chat open -> Esc closes it; Esc again -> the menu.
- Future War: the starting Ares (an air unit: "Is air unit" 1, flight altitude 1.9, the helicopter class) is now a
  Pandora. Flying units placed by the map script are the likely trigger of the start crash still seen on Windows.
- `[Debug] TextLog=1` logs each new text the game draws (once).

## v3.13.1 - fix

- Crash at the start of a Future War match (NeoEE, Windows): `Empire Earth.exe+22ed49`, a read of [0x9183bc]+0x1816fc
  with no map yet, while the map was being made. 0x62ecd1 is the game's terrain lookup (height and slope at a place;
  called by EEUnitClass vtable slot 11, helicopters, air animals, rain, disease and calamities). `gamemodes.c`
  `guard_terrain_lookup` sends a null map to the function's own out-of-map path (0x62ed6b); the code is the same in
  the GOG and NeoEE exe and is left alone if it differs. Not reproduced under Wine (GOG or NeoEE, 4 starts).
- Crash reports (`ee2k_renderer.c`): the stack list also names return addresses in the game's exe (a call before
  them). NeoEE's exe marks its code sections non-executable, so they were skipped.

## v3.13.0 - Future War

- Battle of the Ages, second Battle Era **Future War** (`[Modes] Era=1`, `gamemodes.c` NERA 2): ages 12 Digital Age to
  13 Nano Age (0-based, as the setup lists count them). `modes/make_modes.py` writes
  `EE2K\modes\BattleFutureWar\(Tourney) Common Initial Units.rmv`: World War's places with bCyberFactory (the Siege
  Factory's place), bCyberLaboratory (east, 5.5/0.5), bAA13MissileTower, four bGuardTower-Digital, and an army of 10:
  3 Inf13-Sentinel, 2 MechMinotaur, MechHyperion, MechAres, Tank13Gladiator, GunAT13ThorATGun, 13AATankSkywatcher.
  Checked in a match: everything placed, ARMY 10.
- Setup screen: each era has its own tooltip (ERA_RULE) while the cursor is on its name - the Battle Era box, or a
  line of its open list - drawn like the modes' rule. The mode's rule names both eras.
- Wiki: the Battle of the Ages page lists both eras and their armies.

## v3.12.1 - fixes

- Next-age tooltip (`matchinfo.c`): it now reads the game's own second condition for an age. The next age's node is
  the game's `EETechTreeEpoch` (vtable 0x830838): +0x40 the buildings it asks for (dbtechtree "Buildings to advance
  epoch", 2 in every age), +0x48 the buildings finished since the age began (0x5bd9b8 counts each one while +0x50 is
  set; buildings placed by the map - a mode's base, a scenario's town - do not count), +6 set when enough. The
  tooltip gets a Buildings bar, READY (and the age reminder) only when both conditions hold, and "Build N more
  buildings in this age first" otherwise. In the game's last age ([+8] +0x4c > [+0xc] +0x4ec, the Ending Age) it
  shows LAST AGE instead of a next one. `[Debug] AgeProbe=1` logs the node every 15 s.
- Battle of the Ages (`gamemodes.c`): its own Map Size list over the game's (`[Modes] BattleMapSize`, 3 Large by
  default, up to 5 Gigantic); Tiny, Small and Medium are shown locked and cannot be picked. At Start 0x918bf8 is set
  to it (3.12.0 only raised it to Medium). The mode's rule tooltip drops the small print under it.
- Water (`post.c`): the waves, sky, reflections and glints fade out where the game's own water colour is black
  (unexplored water, the dark sea around campaign maps). There they showed the sky and mirrored buildings and the
  selected units' path lines - a striped patch near the minimap in the Russian campaign and others.
- Wiki: the age pages and "Advance in age" mention the buildings condition; Battle of the Ages says Large or bigger.

## v3.12.0 - Battle of the Ages

- New game mode **Battle of the Ages** (mode 4 in `gamemodes.c`, `[Modes] Choice=4`): `modes/make_modes.py` writes
  `EE2K\modes\BattleWorldWar\(Tourney) Common Initial Units.rmv` - the game's Capitol and citizens plus Barracks,
  Tank Factory, Siege Factory, Hospital, Fortress, three houses, an 88mm AA gun, four WW1 guard towers and an army
  of 10 (4 Doughboys, 2 Machine Guns, Trench Mortar, Artillery, MkV Tank, 57mm AT Gun). Everything stays within
  about 6 of the start (farther, the map generator gives that player nothing); the Airport is left out (placed by
  a script it crashes the game: no runway).
- The Battle Era (`[Modes] Era`, first era World War) sets the game's setup values at Start (EEUIELEStart): 0x918bfc
  Starting Age = 9 (World War I), 0x918c00 Ending Age = 10 (World War II), 0x918c08 Starting Resources =
  `[Modes] BattleResources` (4 Deathmatch), 0x918bf8 Map Size at least 2 (Medium: on smaller maps the bases start
  in range of each other's towers). The player's own values go back into the game's registry options
  (HKCU\<game key>\Game Options, written by the game at Start) as soon as the match runs, and into the setup
  values when it is over. 0x918c04 is the map type (left alone).
- Setup screen: a "Battle Era" list under Mode (only with this mode), and the game's Starting Age, Ending Age and
  Resources covered by locked fields ("SET BY THE MODE"; clicks on them are taken). A lock is left off while a
  game list is open over it (more than its two texts drawn there). The mode's rule now shows as a tooltip while
  the cursor is on the mode's name (the Mode box, or a line of the open list) instead of a fixed box.
- Computer players in this mode: first attack after 3-5 minutes, then every 3-5, 40% of the population cap as
  army, a new age every 8-12 minutes, 70% revenge attacks.
- Wiki: a Battle of the Ages page under Game modes.

## v3.11.0 - the game wiki

- New `renderer/wiki.c`: the game wiki. Full page (main menu: WIKI button at the bottom left under "The Past",
  or F1): search (typed keys), the age filter (14 ages, a click sets an age, a second one a range), 12 categories
  (Units with 9 groups, Buildings, Technologies with 5 groups, Ages, Civilization powers, Heroes, Wonders,
  Economy & resources, Game modes, Keys, Re-Vision features, First steps), the list (pictures, mouse wheel,
  arrows, Page Up / Down) and the page (picture, price, ages, stats, description, strong / weak against,
  made at, upgrades to / from, links with Back). In a match: the Codex icon in the top bar - right of the chat
  button with a gap of half its size, or left of the briefing / messages buttons when the HUD (130%) leaves
  no room - or F1 opens a 600 px panel on the right (between the top bar and the minimap) on the selected
  unit or building (`mi_selected_object`: the player's selection at +0x9c0, units before buildings), with
  search and "Open the full page". GDI into a texture (re-drawn only when something changes), its own
  cursor and input like the tech tree; the game keeps running. `[Renderer] Wiki=0` turns it off; off in The
  Art of Conquest.
- `tools/gen_wiki.py` makes `renderer/wiki.h` (402 pages) from the mod's rules/dbtechtree.dat, dbobjects.dat,
  dbfamily.dat (strong / weak against: the damage table's bonus of 140% or more between units that meet in
  the unit's first ages, not its own kind), dbbuttons.dat, dbcivilization.dat and Language.dll, and
  `EE2K\wiki\portraits.png` (the game's button pictures, EDSR 4x, 128 px; not in the repository).
  `tools/gen_wiki_icons.py` renders the Codex icon (`design/wiki/icons.py`) to `EE2K\wiki\codex*.png`.
- Main menu detection: `text.c` notes the version text drawn ("v2.00.") and draws the WIKI button after the
  menu's text (`wiki_menu_draw`). `panel.c`: F1, the mouse wheel (DirectInput Z and WM_MOUSEWHEEL) and the
  wiki's clicks; the click that opens the wiki is not taken as a click inside it.
- Version 3.11.0 (`src/version.h`).

## v3.10.2 - a clearer resource tooltip, one version number, every copy updated

- Resource tooltip (concept v2): the name and "+N / min" (the last 3 minutes), the citizens on that resource and
  what each brings; food also splits farming, hunting / foraging and fishing boats. No subtitle, bars or bar text.
  `matchinfo.c` `count_workers` walks the player's unit list (player +0x450) once a second while the tooltip is
  shown: a unit whose current goal (unit +0x1ec) is EEUGGather (vtable 0x831b80, goal type 6) is counted for its
  target (handle +0x38 -> unit +0xc -> type +0x2c -> object ID +0x4b8), mapped by `resource.h` (generated from
  dbobjects.dat: 1 farm, 2 forage, 3 hunt, 4 fish, 5 wood, 6 stone, 7 gold, 8 iron). A citizen walking back
  with a load keeps the goal and counts too.
- The rate: `gather_sample` reads the gathered statistic's current value (player +0x4a8, record +0x28); the
  game keeps no history for these counters, so 3.10.1 read 0 and showed "+ 0 / min".
- One version number: `src/version.h` (RV_VERSION_A / RV_VERSION_W and the numbers). The launcher (its title,
  update check, problem report and VERSIONINFO - it was still 3.2), Setup (`!searchparse` from version.h: name,
  branding, VIProductVersion), the renderer (log line, F12 panel header, a new VERSIONINFO in `renderer.rc`) and
  the main menu: `text.c` draws " · Re-Vision 3.10.2" after the game's "v2.00.xxxx" text. Drawn only: the
  game's version string, sent with every join request, is not changed.
- Setup also finds every copy Re-Vision is already on: `HKCU\Software\Re-Vision\Copies` (EE, NeoEE - written by
  each launcher) and the InstallLocation of Re-Vision's own Apps entries, so an update started from NeoEE's
  launcher reaches the GOG / Gold copy wherever it is.
- The launcher's repair copy of the renderer (EE2K\repair) is the current build again.
- `[Debug] ResTipPlayer=n` shows another player's numbers in the tooltip (testing with computer players).

## v3.10.1 - the original button art, a steadier resource rate, chat lines fixed

- Top bar and minimap buttons: the game's own painted pictures again, sharpened, instead of the 3.x line icons.
  `theme/orig_art.py` takes topbuttons, mgbevels and se buttons from data.ssa, upscales them 4x with EDSR (colour)
  and Lanczos (alpha), sizes them and adds a light unsharp mask; `rv_icons.py` (`ORIGINAL_ART = True`) puts the
  whole topbuttons texture at twice its size into rv_topbar and draws the idle citizen, hidden units, flare,
  idle military and the two alerts in the Re-Vision frames of rv_hud (`art_plate`). `theme/render_rv.py` renders
  only these textures and writes the .sst files.
- Resource tooltip: the rate is the gathered amount over the last 3 minutes of game time (at least 30 s), each of
  the five bars the rate over the 2 minutes before its minute (`rate_over`); 10 minutes of samples are kept. A
  1-minute window jumped between 0 and a lot, because citizens bring their loads back in batches.
- Chat and game message lines: the game draws the player's name at the line's start and then the text at the
  name's width from x 0, not from the line's start - with the Re-Vision HUD the message area is not at the left
  edge, so the text started far to the left, cut off by the line's clip and over the name. text.c recognises the
  pair (the name at the clip's left edge, then a text on the same line and clip whose x + the clip's left lands
  just after it) and moves the text by the clip's left.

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
