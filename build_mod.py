"""Build the 'Empire Earth 2K' mod from an unpacked copy of the original game data.

Produces a folder that is copied over the game directory:
  Data/db/dbuiback.dat, dbuicontrols.dat, dbuiforms.dat, dbuifonts.dat   (loose files override data.ssa)
  Data/Textures/ee2k_*.sst                                             (16:9 2560x1440 menu backgrounds)
  Empire Earth.exe                                                     (menus at 2K + wider zoom)
"""
import argparse
import os
import shutil
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from eedb import DB  # noqa: E402
from sst import sst_to_image  # noqa: E402
from sstwrite import write_tiles  # noqa: E402

GAME = '/home/claude/game/Empire Earth'
UNPACKED = '/home/claude/game/unpacked/data.ssa.decompressed'

# --- layout constants -------------------------------------------------------
SCREEN_W, SCREEN_H = 2560, 1440
SQUEEZE = (4 / 3) / (SCREEN_W / SCREEN_H)       # 0.75 for 16:9: keeps 4:3-designed UI in proportion
FONT_SCALE = 1.65                                 # 1440/768 = 1.875 overflows some 800x600-era lists
EPOCH_HUD = False                                 # set by --theme epoch
INGAME_FORM = 11                                  # "Scott Main Game Form" (the in-game HUD)
WORLD_CONTROL_TYPES = {1003, 1007, 1008}         # error log / select units / command units: full-screen world areas
MINIMAP_DRAWN_W = 0.16                            # minimap draws 0.16 x screen width regardless of its control

# --- exe patch constants ----------------------------------------------------
MENU_MODE_OFFSETS = (0x138138, 0x13813D)          # push 768 / push 1024 before the menu SetVideoMode call
# every hard-coded menu video mode in the exe (file offset of the push imm32, original value).
# startup -> main menu, back to the menus after a game / post-game summary, and two 800x600 screens
MODE_SITES = [(0x138138, 768), (0x13813D, 1024),     # startup
              (0x25E8F9, 768), (0x25E904, 1024),     # leaving a game
              (0x25F0C9, 768), (0x25F0CE, 1024),     # game teardown -> menus
              (0x260958, 768), (0x26095D, 1024)]     # post-game summary -> menus
# NOT patched: the two 800x600 switches (0x25F7E6/0x25F364) that open the loading screen. Starting a
# match waits for a real mode change there; asking for the mode already active stalls the start.
CAMERA_PATTERN = bytes.fromhex('cdcccc3dcdcccc3e000020413 5fa8e3cdb0f493f'.replace(' ', ''))
AUDIO_PATTERN = bytes.fromhex('8fc2b53fcdccccbe0ad7a33b0ad7a3bb0000803f')
GAME_ZOOM, GAME_CLIP = -42.0, 58.0                # stock -20.5 / 35.0 (the scenario editor already uses -42 / 58)


def sq(x):
    return 0.5 + (x - 0.5) * SQUEEZE


CIV_FORM, CIV_SQUEEZE = 7, 0.88
BG_PREFIX = 'ee2k_'                               # 3.1: ultrawide backgrounds are 'ee2kuw_' (both sets installed)


def set_screen(w, h):
    """3.1: build for another screen size. Positions in the UI database are fractions of the screen, so a
    16:9 size only changes the text (fonts are in pixels); a wider screen also squeezes the 4:3 menus
    more, keeps the Civilization Builder as wide in pixels and needs its own backgrounds."""
    global SCREEN_W, SCREEN_H, SQUEEZE, FONT_SCALE, CIV_SQUEEZE, BG_PREFIX
    SCREEN_W, SCREEN_H = w, h
    SQUEEZE = (4 / 3) / (w / h)
    FONT_SCALE = 1.65 * h / 1440
    CIV_SQUEEZE = 0.88 * (16 / 9) / (w / h)
    if abs(w / h - 16 / 9) > 0.01:
        BG_PREFIX = 'ee2kuw_' if w / h > 16 / 9 else 'ee2k%dx%d_' % (w, h)


def sqw(x):
    return 0.5 + (x - 0.5) * CIV_SQUEEZE


def is_fullscreen_back(r):
    anchors = tuple(r[17:21])
    if anchors == (0, 3, 0, 3):
        return True
    return anchors == (4, 4, 4, 4) and r[2] <= 0.001 and r[3] >= 0.999 and r[4] <= 0.001 and r[5] >= 0.999


def load_atlas(name, cols, rows, max_x, max_y):
    from PIL import Image
    tiles = [[sst_to_image(f'{UNPACKED}/{name}_{rr}_{cc}.sst')[1] for cc in range(1, cols + 1)]
             for rr in range(1, rows + 1)]
    tw, th = tiles[0][0].size
    img = Image.new('RGB', (cols * tw, rows * th))
    for rr, row in enumerate(tiles):
        for cc, t in enumerate(row):
            img.paste(t.convert('RGB'), (cc * tw, rr * th))
    return img.crop((0, 0, max_x, max_y))


def build_backgrounds(back, out, only=None, preview_dir=None, theme_pngs=None):
    from widescreen import widescreen
    from PIL import Image
    done = {}
    for r in back.records():
        atlas = DB.s(r[1])
        if not atlas or not is_fullscreen_back(r) or r[21] <= 0 or r[22] <= 0 or r[15] <= 0:
            continue                     # tiled border styles (EEGenericBack etc.) stay as they are
        key = atlas.lower()
        if only and key not in only:
            continue
        if 'demo outro' in key or not os.path.exists(f"{UNPACKED}/{key.replace(chr(92), '/')}_1_1.sst"):
            continue                     # demo-only screens are never shown in the full game
        if key not in done:
            src = key.replace('\\', '/')
            name = BG_PREFIX + os.path.basename(src).replace(' ', '_')
            img = load_atlas(src, r[21], r[22], r[15], r[14])
            if theme_pngs and key in theme_pngs:
                wide = Image.open(theme_pngs[key]).convert('RGB')     # brand-new Epoch Timeline art
            else:
                wide = widescreen(img)
            if preview_dir:
                wide.resize((1280, 720)).save(f'{preview_dir}/{name}.png')
            cols, rows = write_tiles(wide, f'{out}/Data/Textures', name)
            done[key] = ('textures\\' + name, cols, rows, wide.width, wide.height)
            print(f'  background {atlas} {img.size} -> {name} {cols}x{rows} tiles')
        newname, cols, rows, aw, ah = done[key]
        r[1] = DB.mk(newname)
        r[12], r[13], r[14], r[15] = 0, 0, ah, aw      # the art's own size (2560x1440 for every 16:9 screen)
        r[21], r[22] = cols, rows
        r[6], r[7] = 1.0, 1.0          # no extra texture scaling: the atlas is now exactly screen-sized
    return done


def squeeze_ui(back, ctrls, forms):
    n = 0
    for r in ctrls.records():
        if r[20] <= 0:
            continue
        if r[20] == INGAME_FORM and (r[22] in WORLD_CONTROL_TYPES or (r[14] <= 0.001 and r[15] >= 0.999)):
            continue                     # world selection/command areas must keep covering the whole screen
        if r[20] == CIV_FORM and EPOCH_HUD:
            r[14], r[15] = sqw(r[14]), sqw(r[15])     # wider Civilization Builder (matches theme art)
        else:
            r[14], r[15] = sq(r[14]), sq(r[15])
        n += 1
    for r in forms.records():
        if DB.s(r[0]) in ('Scenario Load Screen', 'Predefined Civ Form'):
            continue                     # v2.7.2: the scenario / saved-game list (load and save) keeps the whole
                                         # screen, else its own 16:9 background is drawn squeezed into 4:3. (The
                                         # briefing stays squeezed: it draws its map in the form's rectangle.)
        if r[6] or r[7]:
            r[6], r[7] = sq(r[6]), sq(r[7])
    for r in back.records():
        if DB.s(r[1]) and not is_fullscreen_back(r) and tuple(r[17:21]) == (4, 4, 4, 4):
            r[4], r[5] = sq(r[4]), sq(r[5])
    for r in ctrls.records():                      # video settings lists: entries like '2560 x 1440 x 32 Bit'
        if r[20] == 5 and r[21] == 1 and r[22] in (4, 9):  # are too long for the box at 1.65x text
            r[34] = 26                              # Tahoma 12 instead of Tahoma 16
    for r in ctrls.records():                      # drop-down boxes keep their original pixel height, so
        if r[22] == 4 and r[20] in (26, 30, 32, 33) and r[34] == 27:   # Tahoma 14 at 1.65x overflows them:
            r[34] = 26                              # game setup, multiplayer, lobby, campaign -> Tahoma 12
    print(f'  squeezed {n} controls to a centred 4:3 area')


def fix_ingame_hud(back, ctrls):
    """The squeezed HUD leaves strips at the screen edges that the 3D view never draws (left of the
    unit panel, right of the minimap, both ends of the bottom bars).

    v2.3 covered them with new filler records. Those stay on screen in campaign cutscenes (the game
    hides only its own HUD records there) and look like separate blocks. Since v2.4 the HUD's own
    records are stretched to the screen edges instead, so the panels are continuous and hide with
    the rest of the HUD. Only the contents (buttons, portraits, counters) stay in the centred area."""
    by = {DB.s(r[0]): r for r in back.records()}

    def stretch(name, x0=None, x1=None, keep_texels=True):
        r = by[name]
        old = r[5] - r[4]
        if x0 is not None:
            r[4] = x0
        if x1 is not None:
            r[5] = x1
        if keep_texels and abs(r[6]) not in (0.0, float('inf')):
            r[6] *= (r[5] - r[4]) / old        # same texel scale: more repeats across the wider piece
        return r

    # The minimap always draws MINIMAP_DRAWN_W of the screen width from its left edge (measured in
    # game). v2.6.1: it sits at the right screen edge (the engine keeps the 3D view out of the
    # rightmost 442 px anyway), so the drawn map fills its whole frame instead of ending in a
    # plain panel; the frame's left book-end moves with it and the resource bar runs up to it.
    mm_right = 1.0
    mm_left = mm_right - MINIMAP_DRAWN_W
    old_left = by['SRM Minimap BG Left'][5]
    shift = mm_left - old_left
    for r in ctrls.records():
        if r[20] == INGAME_FORM and DB.s(r[0]) == 'SRMMiniMap*':
            r[14], r[15] = mm_left, mm_right
    top = stretch('SRM Top Bar Tileable', 0.0, 1.0, keep_texels=False)
    top[6] = 12.698 / SQUEEZE                          # keep the texels square across the wider bar
    if EPOCH_HUD:
        for n in ('SRM Unit Info Translucent BG', 'SRM No-Unit-Info Background'):
            by[n][6], by[n][7] = 1.0, 1.0             # flat glass panels: stretch instead of tiling
    # left: unit info panel, its top trim and the resource-row ledge run to the left screen edge
    stretch('SRM Unit Info Top Edge', 0.0)
    stretch('SRM Unit Info Translucent BG', 0.0, keep_texels=not EPOCH_HUD)
    stretch('SRM No-Unit-Info Background', 0.0, keep_texels=not EPOCH_HUD)
    # bottom bar: its left end cap moves to the screen edge and the plain middle piece runs from
    # there to the right screen edge (v2.7.1: under the saved groups as well, which had their own
    # copy of it - that copy now closes the gap in the resource row, see below)
    cap = by['SRM Unit Icons Left']
    cap_w = cap[5] - cap[4]
    cap[4], cap[5] = 0.0, cap_w
    stretch('SRM Unit Icons Middle', cap_w, 1.0)
    # right: the minimap frame moves to the screen edge with the map
    for n in ('SRM Minimap BG Left', 'SRM Minimap Top Book End Left Edge', 'SRM Minimap Bottom BookEnd Left Edge'):
        by[n][4] += shift
        by[n][5] += shift
    edge = by['SRM Minimap Top Book End Left Edge'][5]
    stretch('SRM Minimap Top Edge', edge, 1.0)
    for n in ('SRM Minimap BG Top', 'SRM Minimap BG Bottom'):
        by[n][4], by[n][5] = mm_left, mm_right
    # the short gap between the end of the resource bar and the minimap frame: a plain bottom-bar
    # piece with the trim on top (stretching the resource bar itself would repeat its counter boxes
    # and show an empty one). v2.7.1: this is the freed 'SRM Saved Groups End', one of the pieces the
    # engine re-skins for every epoch; v2.6.1 used the old frame line 'SRM Minimap BG Right', which
    # the engine never re-skins, so its trim stayed in the first epochs' gold.
    fill, bar = by['SRM Saved Groups End'], by['SRM Resource Bar']
    rows = (fill[14] - fill[12]) * (bar[3] - bar[2]) / (fill[3] - fill[2])     # same texel size, top rows only
    fill[14] = fill[12] + round(rows)
    texel_w = (fill[5] - fill[4]) / fill[6]
    fill[2], fill[3] = bar[2], bar[3]
    place_filler(by)
    fill[6] = (fill[5] - fill[4]) / texel_w
    side = by['SRM Minimap BG Right']                  # not needed any more: no size, never drawn
    side[4] = side[5] = 1.0
    print('  in-game HUD: panels stretched to the screen edges (no separate fillers), minimap at the right edge')


def place_filler(by):
    """the resource-row filler runs from the end of the resource bar a little under the minimap frame"""
    fill, bar = by['SRM Saved Groups End'], by['SRM Resource Bar']
    fill[4], fill[5] = bar[5], by['SRM Minimap Bottom BookEnd Left Edge'][4] + 0.001


DIVIDER_X0 = 2117 / 2560   # the engine keeps the 3D view out of x >= 2118 next to the minimap


def align_epoch_hud(back):
    """v2.7.1 clean-ups of the Epoch Timeline HUD (atlas coordinates are final, i.e. doubled):
    - the two halves of each vertical divider (unit panel, minimap) sample their rails at the same
      offset, so the rail is one straight line; no wrap-around sliver at the ends (scale 1.0)
    - the minimap divider is drawn from its opaque part only and starts where the engine stops
      drawing the 3D view, so no stale strip shows beside it
    - the top bar: a narrow tile (its old place holds the right epoch bookend, which no longer
      samples the left one mirrored), both bookends carry the bar's trim, so the line is unbroken,
      and the dark title plate runs from the top edge down to the trim"""
    by = {DB.s(r[0]): r for r in back.records()}
    by['SRM Unit Info Top BookEnd Right Edge'][12:16] = [0, 0, 322, 80]
    by['SRM Unit Info Top BookEnd Right Edge'][6] = 1.0
    by['SRM Unit Info Bottom BookEnd  Right Edge'][6] = 1.0
    # 3.1.1: the side edge's dark bezel ends at texel 45 (it was a plate up to texel 49)
    for name, tex in (('SRM Minimap Top Book End Left Edge', [0, 45, 322, -1]),
                      ('SRM Minimap Bottom BookEnd Left Edge', [0, 151, 224, 105])):
        r = by[name]
        r[12:16] = tex
        r[6] = -1.0
        r[4] = DIVIDER_X0
    fill = by['SRM Saved Groups End']
    texel_w = (fill[5] - fill[4]) / fill[6]
    place_filler(by)
    fill[6] = (fill[5] - fill[4]) / texel_w
    top = by['SRM Top Bar Tileable']
    old_w = top[15] - top[13]
    top[12:16] = [328, 4, 398, 60]
    top[6] *= old_w / (top[15] - top[13])
    right = by['SRM Epoch Top Right Bookend']
    right[12:16] = [328, 72, 398, 326]
    right[6] = abs(right[6])
    plate = by['SRM Epoch Translucent BG']
    plate[2], plate[3] = 0.0, 36 / 1440
    print('  HUD v2.7.1: straight dividers, minimap divider opaque, unbroken top-bar trim, right bookend unmirrored')


DIALOG_BUTTON_TYPES = (1,)           # plain text buttons; type 27 ('Start Game') must keep the engine look
THEME_TEXT = (236, 228, 210)        # light parchment text on the new dark panels
THEME_LABEL = (240, 196, 108)       # gold for headings that were dark blue on parchment
THEME_SELECT = (44, 74, 118)        # list selection bar
CIV_LIST_FONT = 25                  # 'Tahoma 10' (scaled to 17 px)


def rv_buttons(out, ctrls, theme_pngs):
    """Re-Vision: the last painted buttons as line icons (theme/rv_icons.py). Each control is pointed at
    a new texture drawn at twice the size, with its texel rectangles doubled; the original textures stay
    as they are for anything the engine draws from them by itself."""
    from PIL import Image
    from sstwrite import write_sst
    tex = f'{out}/Data/Textures'
    names = ('rv_topbar', 'rv_scenario_map', 'rv_scenario_history', 'rv_scenario_movie', 'rv_scenario_cancel',
             'rv_civbuttons_01', 'rv_civbuttons_02', 'rv_hud', 'rv_ring')
    for n in names:
        write_sst(f'{tex}/{n}.sst', Image.open(theme_pngs[n]).convert('RGBA'))

    def dbl(v):
        return v * 2 + (1 if v % 2 else 0)
    direct = {'textures\\topbuttons': 'rv_topbar', 'textures\\scenario_map': 'rv_scenario_map',
              'textures\\scenario_history': 'rv_scenario_history', 'textures\\scenario_movie': 'rv_scenario_movie',
              'textures\\scenario_cancel': 'rv_scenario_cancel', 'textures\\civ buttons_01': 'rv_civbuttons_01',
              'textures\\civ buttons_02': 'rv_civbuttons_02'}
    hud = {(0, 40, 0, 40, 40, 0, 40, 0): (0, 80, 0, 80, 80, 0, 80, 0),            # command / group button frame
           (0, 40, 0, 40, 0, 0, 0, 0): (0, 80, 0, 80, 0, 0, 0, 0),                # unit icon bar
           (95, 152, 0, 57, 153, 210, 0, 57): (96, 210, 0, 114, 212, 326, 0, 114),   # idle citizen
           (0, 57, 67, 124, 58, 115, 67, 124): (0, 114, 128, 242, 116, 230, 128, 242),   # hidden units
           (116, 173, 67, 124, 174, 231, 67, 124): (232, 346, 128, 242, 348, 462, 128, 242),   # minimap flare
           (0, 32, 158, 190, 32, 64, 158, 190): (0, 64, 256, 320, 64, 128, 256, 320),   # Civilization Builder alert
           (0, 32, 193, 222, 32, 64, 193, 222): (0, 64, 330, 388, 64, 128, 330, 388)}   # briefing alert
    n = 0
    for r in ctrls.records():
        if r[20] <= 0:
            continue
        t1, t2 = (DB.s(r[1]) or '').lower(), (DB.s(r[2]) or '').lower()
        rect = tuple(r[39:47])
        new = None
        if t1 in direct:
            new = direct[t1], tuple(dbl(v) for v in rect)
        elif t1 == 'textures\\mgbevels' and rect in hud:
            new = 'rv_hud', hud[rect]
        elif t1 == 'textures\\se buttons' and rect == (0, 32, 82, 114, 32, 64, 82, 114):      # idle military
            new = 'rv_hud', (140, 204, 256, 320, 204, 268, 256, 320)
        elif t1 == 'textures\\act_borderup' and t2 == 'textures\\act_borderdown':            # ring of the round buttons
            new = 'rv_ring', (0, 127, 0, 127, 128, 255, 0, 127)
        if not new:
            continue
        name, rr = new
        r[1] = DB.mk('textures\\' + name)
        if t2:
            r[2] = DB.mk('textures\\' + name)
        r[39:47] = list(rr)
        n += 1
    print(f'  Re-Vision: {n} buttons redrawn (top bar, briefing, Civilization Builder, command frames, minimap buttons)')


def navy_fills(back, ctrls):
    """v2.7.2: flat fills that still had the old olive / grey look: the in-game menu's button
    plates, the message log panel, the post-game graph, the chat buttons and the old online
    account forms. They become the HUD's navy."""
    n = 0
    for r in back.records():
        if tuple(r[24:27]) in ((75, 75, 35), (75, 75, 75)):
            r[24], r[25], r[26] = 12, 22, 40
            n += 1
    for r in ctrls.records():
        if r[20] <= 0 or r[22] != 1 and r[22] != 1016:
            continue
        col = tuple(r[29:32])
        if col == (20, 20, 0):                      # in-game menu button plates
            r[29], r[30], r[31] = 10, 20, 36
        elif col == (100, 100, 20):                 # post-game graph and its button
            r[29], r[30], r[31] = 16, 30, 52
        elif col == (200, 200, 0):                  # chat whisper / reply / ignore
            r[29], r[30], r[31] = 24, 48, 76
        else:
            continue
        n += 1
    print(f'  theme v2.7.2: {n} olive / grey fills made navy')


def apply_theme(out, ctrls, theme_pngs):
    """Epoch Timeline theme: new button plates, recoloured frame borders, readable text colours."""
    from PIL import Image, ImageOps
    from sstwrite import write_sst
    tex = f'{out}/Data/Textures'
    os.makedirs(tex, exist_ok=True)
    btn = Image.open(theme_pngs['button']).convert('RGBA')
    silver = Image.open(theme_pngs['button_silver']).convert('RGBA')
    write_sst(f'{tex}/eegenericbutton_gold.sst', btn)
    write_sst(f'{tex}/eegenericbutton.sst', silver)
    write_sst(f'{tex}/eegenericbutton2.sst', silver)
    frame = Image.open(theme_pngs['frame']).convert('RGBA')
    write_sst(f'{tex}/eegenericback_gold.sst', frame)       # v2.7.1: menu and dialog frame
    write_sst(f'{tex}/eegenericback.sst', frame)            # v2.7.2: the settings / list panel frame too
    # v2.7.2: check boxes, radio buttons, scroll arrows and thumbs (drawn at twice the size and
    # reduced: the engine computes the cell coordinates from the texture's own size, so it stays
    # 128x128); the white blocks the engine samples for flat fills are kept from the original
    from theme import UIC_CELLS
    uic = sst_to_image(f'{UNPACKED}/textures/uicontrols.sst')[1].convert('RGBA')
    clear = Image.new('RGBA', (20, 20), (0, 0, 0, 0))
    for (c, r) in UIC_CELLS:
        uic.paste(clear, (c * 20, r * 20))
    uic.alpha_composite(Image.open(theme_pngs['uicontrols']).convert('RGBA').resize((128, 128), Image.LANCZOS))
    write_sst(f'{tex}/uicontrols.sst', uic)
    n = 0
    for r in ctrls.records():
        if r[20] <= 0 or r[20] in (INGAME_FORM, 22, 39):      # in-game HUD, debug & demo forms keep theirs
            continue
        if tuple(r[35:38]) == (120, 120, 120) and r[22] in (13, 15):   # grey screen titles -> gold
            r[35], r[36], r[37] = THEME_LABEL
            n += 1
            continue
        if DB.s(r[0]) in ('Predefined List Box', 'Predefined Civ Stats List Box'):
            r[29], r[30], r[31] = 14, 24, 42                 # v2.8: the civ chooser's lists: navy (were grey-green)
            n += 1
            continue
        if r[22] in (1011, 1012):                            # list boxes: c29 = row text, c35 = selection bar
            if 0.3 * r[29] + 0.59 * r[30] + 0.11 * r[31] < 130:
                r[29], r[30], r[31] = THEME_TEXT
            if 0.3 * r[35] + 0.59 * r[36] + 0.11 * r[37] < 110:
                r[35], r[36], r[37] = THEME_SELECT
            if tuple(r[56:59]) == (0, 0, 255):                # cost / value column
                r[56], r[57], r[58] = THEME_LABEL
            if r[20] == 7:
                r[34] = CIV_LIST_FONT                         # civ builder rows: avoid running into the cost column
            n += 1
            continue
        lum = 0.3 * r[35] + 0.59 * r[36] + 0.11 * r[37]
        if lum < 110 and r[22] in (13, 15, 17, 20):    # labels / numbers / list text drawn on the backdrop
            r[35], r[36], r[37] = THEME_LABEL if r[37] >= 90 and r[35] == 0 else THEME_TEXT
            n += 1
    write_sst(f'{tex}/ee2k_dlgbutton.sst', Image.open(theme_pngs['dlgbutton']).convert('RGBA'))
    nb = 0
    for r in ctrls.records():
        if r[20] <= 0 or r[20] in (INGAME_FORM, 22, 39) or r[22] not in DIALOG_BUTTON_TYPES:
            continue
        if DB.s(r[1]) or DB.s(r[2]) or not r[32]:
            continue                                         # icon buttons and unlabelled hot spots keep theirs
        if r[14] > 1.01 or (r[15] - r[14]) * 2560 < 60 or (r[16] - r[17]) * 1440 < 20:
            continue
        r[1] = r[2] = DB.mk('textures\\ee2k_dlgbutton')
        r[39], r[40], r[41], r[42] = 0, 256, 0, 64           # normal   x0 x1 y0 y1
        r[43], r[44], r[45], r[46] = 0, 256, 128, 192        # pressed
        r[24] = 0                                            # no flat engine border
        r[70] = r[71] = 1
        nb += 1
    print(f'  theme: new buttons + borders, {n} text colours brightened, {nb} dialog buttons restyled')
    # multiplayer lobby (WON) backgrounds: plain JPEGs in Data\WONLobby Resources\Images
    lob = f'{out}/Data/WONLobby Resources/Images'
    os.makedirs(lob, exist_ok=True)
    Image.open(theme_pngs['lobby_main']).convert('RGB').save(f'{lob}/main_menu_compilation.jpg', quality=92)
    Image.open(theme_pngs['lobby_panel']).convert('RGB').resize((1014, 600), Image.LANCZOS).save(
        f'{lob}/bkg_german.jpg', quality=92)
    Image.open(theme_pngs['lobby_tile']).convert('RGB').crop((0, 0, 100, 100)).save(
        f'{lob}/MainBackgroundTile.jpg', quality=92)
    Image.open(theme_pngs['lobby_logo']).convert('RGB').save(f'{lob}/Logo.jpg', quality=95)
    Image.open(theme_pngs['lobby_banner']).convert('RGB').save(f'{lob}/DefaultBanner.jpg', quality=95)
    # lobby colours: navy panels, gold titles (the WON skin's ColorScheme block)
    import re as _re
    skin = open(f'{GAME}/Data/WONLobby Resources/_LobbySkin.cfg', 'rb').read().decode('latin-1')
    for key, val in (('Scrollbar', '2C4A76'), ('Back', '0A1222'), ('Hilight', '2C4A76'), ('3DFace', '14223A'),
                     ('3DShadow', '3A5070'), ('3DHilight', 'C9B27A'), ('3DDarkShadow', '0A1222'),
                     ('GrayText', '7A8AA0'), ('ToolTipBack', '0A1222')):
        skin = _re.sub(r'(?m)^(\t' + _re.escape(key) + r':\s*)[0-9A-Fa-f]{6}', lambda m: m.group(1) + val, skin, count=1)
    skin = skin.replace('Define: LoginTitleColor FFFF55', 'Define: LoginTitleColor F0C46C')
    open(f'{out}/Data/WONLobby Resources/_LobbySkin.cfg', 'wb').write(skin.encode('latin-1'))


HUD_NUMBER_FONT = 59                 # 'Tahoma 14 - Bold' (was Tahoma 10) for resource / population counters
HUD_NUMBER_COLOR = (255, 244, 222)
HUD_TITLE_COLOR = (242, 208, 140)


def apply_hud(out, back, ctrls):
    """Epoch Timeline skins for the five in-game HUD atlases (512px) + clearer HUD numbers."""
    from hudskin import render, double_coords
    from PIL import Image
    from sstwrite import write_sst
    tex = f'{out}/Data/Textures'
    os.makedirs(tex, exist_ok=True)
    pngs = render(os.path.join(out, '_hud_png'))
    write_sst(f'{tex}/ee2k_hudfill.sst', Image.open(pngs.pop('hudfill')).convert('RGB'))
    for (skin, kind), path in pngs.items():
        img = Image.open(path)
        write_sst(f'{tex}/ingamebackground_0{skin}{kind}.sst', img.convert('RGBA' if kind == 'a' else 'RGB'))
    n = double_coords(back, ctrls)
    m = 0
    for r in ctrls.records():
        if r[20] != INGAME_FORM:
            continue
        name = DB.s(r[0])
        if name.startswith('SRMResource ') or name.startswith('SRMPopulation'):
            r[34] = HUD_NUMBER_FONT
            r[35], r[36], r[37] = HUD_NUMBER_COLOR
            m += 1
        elif name == 'SRMTitle*':
            r[34] = HUD_NUMBER_FONT
            r[35], r[36], r[37] = HUD_TITLE_COLOR
            m += 1
    import shutil as _sh
    _sh.rmtree(os.path.join(out, '_hud_png'), ignore_errors=True)
    print(f'  HUD: 5 epoch skins at 512px, {n} texel rectangles doubled, {m} counters/titles enlarged')


QUEUE_FONT_SCALE = 1.4


def queue_font(fonts, ctrls):
    """3.9: clearer production queues. The number on a Train/Research button (how many are queued) is
    drawn in the buttons' small shadowed font; those buttons get their own copy of it, 1.4 times larger
    (bold, with the shadow), so the queue reads at a glance. Runs after scale_fonts (sizes in pixels).
    Also used on finished interface sets by tools/queue_font.py."""
    recs = fonts.groups[0]
    btn = [r for r in ctrls.records() if r[20] == INGAME_FORM and DB.s(r[0]).startswith('SRMTrain/Research Button')]
    if not btn:
        return 0
    by_id = {r[2]: r for r in recs if r[2] >= 0}
    if any(DB.s(r[0]).startswith('Queue ') for r in recs):
        return 0                                       # done already
    src = by_id[btn[0][34]]
    size = len(recs[0][0])
    new = list(src)
    new[0] = DB.mk(('Queue ' + DB.s(src[0]))[:size - 1], size)
    new[1], new[2] = max(r[1] for r in recs) + 1, max(by_id) + 1
    new[4] = max(1, round(src[4] * QUEUE_FONT_SCALE))
    new[6], new[9] = 1, 1                              # bold, shadow
    recs.append(new)
    for r in btn:
        r[34] = new[2]
    print(f'  production queues: {len(btn)} Train/Research buttons use a {new[4]} px queue font (was {src[4]} px)')
    return len(btn)


def scale_fonts(fonts, ctrls, hud=1.0):
    """All fonts x FONT_SCALE. With a larger HUD (v2.7) the in-game HUD gets its own copies of the
    fonts it uses, sized with the HUD, while menu text grows only half as much: the menus' boxes
    and lists were laid out for the normal size."""
    menu = 1 + (hud - 1) * 0.5
    recs = fonts.groups[0]
    orig = {id(r): r[4] for r in recs}
    for r in recs:
        if r[4] > 0:
            r[4] = max(1, round(r[4] * FONT_SCALE * menu))
    if abs(hud - 1) < 1e-6:
        return
    by_id = {r[2]: r for r in recs if r[2] >= 0}
    used = sorted({r[34] for r in ctrls.records() if r[20] == INGAME_FORM and r[34] > 0})
    next_id = max(by_id) + 1
    next_seq = max(r[1] for r in recs) + 1
    size = len(recs[0][0])
    remap = {}
    for fid in used:
        src = by_id[fid]
        new = list(src)
        new[0] = DB.mk(('HUD ' + DB.s(src[0]))[:size - 1], size)
        new[1], new[2] = next_seq, next_id
        new[4] = max(1, round(orig[id(src)] * FONT_SCALE * hud))
        recs.append(new)
        remap[fid] = next_id
        next_id += 1
        next_seq += 1
    n = 0
    for r in ctrls.records():
        if r[20] == INGAME_FORM and r[34] in remap:
            r[34] = remap[r[34]]
            n += 1
    print(f'  fonts: menus x{menu:.3f}, in-game HUD x{hud:.2f} ({len(remap)} HUD fonts, {n} controls)')


def scale_hud(back, ctrls, k):
    """HUD size option (v2.7): the in-game HUD grows or shrinks by k. The bottom panels scale from
    the bottom screen edge and the top bar from the top edge, both around the screen centre, so
    panels, icons, counters and buttons keep their proportions; pieces that run to a screen edge
    keep that edge. The minimap is drawn by the engine at a fixed size: it keeps its size and only
    moves to sit on the scaled bottom bar. Overlays (chat lines, clocks, messages) follow the top bar."""
    if abs(k - 1) < 1e-6:
        return
    by = {DB.s(r[0]): r for r in back.records()}
    sx = lambda x: 0.5 + (x - 0.5) * k
    bot = lambda y: 1 - (1 - y) * k
    top = lambda y: y * k
    mm_old_bottom = by['SRM Minimap BG Left'][3]
    dy = bot(mm_old_bottom) - mm_old_bottom
    minimap = {n for n in by if 'Minimap' in n and n != 'SRM Minimap BG Right'}
    filler = ('SRM Saved Groups End', 'SRM Minimap BG Right')      # placed after the rest / unused

    def scale_x(r, i0, i1, rep=None):
        x0, x1 = r[i0], r[i1]
        old = x1 - x0
        if x0 <= 0.001 and x1 >= 0.999:
            pass
        elif x0 <= 0.001:
            r[i1] = sx(x1)
        elif x1 >= 0.999:
            r[i0] = sx(x0)
        else:
            r[i0], r[i1] = sx(x0), sx(x1)
        if rep is not None and old > 0 and abs(r[rep]) not in (0.0, float('inf')):
            r[rep] *= (r[i1] - r[i0]) / old / k     # same texel scale as the rest of the HUD

    n = 0
    for name, r in by.items():
        if not name.startswith('SRM') or name in filler:
            continue
        if name in minimap:
            r[2] += dy; r[3] += dy
        else:
            if r[2] >= 0.55:
                r[2], r[3] = bot(r[2]), bot(r[3])
            elif r[3] <= 0.12:
                r[2], r[3] = top(r[2]), top(r[3])
            scale_x(r, 4, 5, 6)
        n += 1
    # the filler between the resource bar and the minimap frame follows both (texels k times larger)
    fill, bar = by['SRM Saved Groups End'], by['SRM Resource Bar']
    texel_w = (fill[5] - fill[4]) / fill[6] * k
    fill[2], fill[3] = bar[2], bar[3]
    place_filler(by)
    fill[6] = (fill[5] - fill[4]) / texel_w
    for r in ctrls.records():
        if r[20] != INGAME_FORM:
            continue
        name = DB.s(r[0])
        y0, y1 = r[17], r[16]                         # top, bottom
        if name in ('SRMMiniMap*', 'SRM Large Civ Builder Alert*'):
            r[17], r[16] = y0 + dy, y1 + dy
            continue
        if r[22] in WORLD_CONTROL_TYPES or (y0 <= 0.05 and y1 >= 0.6):
            r[17], r[16] = top(y0), bot(y1) if y1 >= 0.85 else top(y1)
            continue
        if y0 >= 0.55:
            r[17], r[16] = bot(y0), bot(y1)
        elif y1 <= 0.5:
            r[17], r[16] = top(y0), top(y1)
        scale_x(r, 14, 15)
        n += 1
    print(f'  HUD size {k * 100:.0f}%: {n} HUD pieces and controls scaled')


def write_lobby_cfg(src, dst):
    """The Sierra (WON) lobby servers were shut down in 2008. Trying them can hang the Multiplayer
    screen for a long time, so point the lobby at this PC: it fails at once and offers
    'Other Multiplayer' (LAN / Direct Connect), which still works."""
    import re
    t = open(src, 'rb').read().decode('latin-1')
    t = re.sub(r'(?m)^DirServer:.*$', 'DirServer: 127.0.0.1:15101\t// EE2K: Sierra servers are offline', t)
    t = re.sub(r'(?m)^CheckForInternet:.*$', 'CheckForInternet: false\t// EE2K', t)
    open(dst, 'wb').write(t.encode('latin-1'))


def patch_exe(src, dst):
    b = bytearray(open(src, 'rb').read())
    for off, old in MODE_SITES:
        assert b[off - 1] == 0x68 and struct.unpack_from('<I', b, off)[0] == old, f'unexpected exe build at {off:#x}'
        struct.pack_into('<I', b, off, SCREEN_H if old in (600, 768) else SCREEN_W)
    b[0x96] |= 0x20                                  # large-address-aware (PE characteristics)
    i = b.find(CAMERA_PATTERN)
    assert i > 0 and b.count(CAMERA_PATTERN) == 1
    fb = i + len(CAMERA_PATTERN)
    assert struct.unpack_from('<ff', b, fb + 0x1c) == (-20.5, 35.0)
    struct.pack_into('<ff', b, fb + 0x1c, GAME_ZOOM, GAME_CLIP)
    j = b.find(AUDIO_PATTERN)
    assert j > 0
    ab = j + len(AUDIO_PATTERN)
    start = GAME_CLIP * 27.0 / 35.0
    struct.pack_into('<fff', b, ab, start, GAME_CLIP, 1.0 / (GAME_CLIP - start))
    open(dst, 'wb').write(b)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('out')
    ap.add_argument('--only', nargs='*', help='only these background atlases (lowercase, e.g. textures\\mainmenuback)')
    ap.add_argument('--preview')
    ap.add_argument('--no-backgrounds', action='store_true')
    ap.add_argument('--theme', choices=['remaster', 'epoch'], default='remaster')
    ap.add_argument('--hd', help='folder with AI-upscaled textures (hdtex.py output) to include')
    ap.add_argument('--hud', type=float, default=1.0, help='HUD and text size, e.g. 0.9 or 1.15')
    ap.add_argument('--screen', default='2560x1440', help='3.1: screen size, e.g. 1920x1080, 3440x1440, 3840x2160')
    a = ap.parse_args()
    sw, sh = (int(v) for v in a.screen.lower().split('x'))
    set_screen(sw, sh)
    print(f'  screen {sw}x{sh}: menus squeezed to {SQUEEZE:.3f}, fonts x{FONT_SCALE:.3f}')
    out = a.out
    os.makedirs(f'{out}/Data/db', exist_ok=True)
    back = DB(f'{UNPACKED}/db/dbuiback.dat')
    ctrls = DB(f'{UNPACKED}/db/dbuicontrols.dat')
    forms = DB(f'{UNPACKED}/db/dbuiforms.dat')
    fonts = DB(f'{UNPACKED}/db/dbuifonts.dat')
    theme_pngs = None
    global EPOCH_HUD
    EPOCH_HUD = a.theme == 'epoch'
    if a.theme == 'epoch':
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'theme'))
        import theme as _th
        import widescreen as _ws
        _th.W, _th.H, _th.CIV_SQUEEZE = SCREEN_W if BG_PREFIX == 'ee2kuw_' else 2560, 1440, CIV_SQUEEZE
        _ws.W, _ws.H = _th.W, 1440
        _th.L, _th.R = (_th.W - 1920) // 2, _th.W - (_th.W - 1920) // 2     # the 4:3 area of the menus
        from theme import render_all
        theme_pngs = render_all(os.path.join(out, '_theme_png'))
    if not a.no_backgrounds:
        build_backgrounds(back, out, set(a.only) if a.only else None, a.preview, theme_pngs)
    if theme_pngs:
        apply_theme(out, ctrls, theme_pngs)
        navy_fills(back, ctrls)
        rv_buttons(out, ctrls, theme_pngs)
    squeeze_ui(back, ctrls, forms)
    fix_ingame_hud(back, ctrls)
    if theme_pngs:
        apply_hud(out, back, ctrls)
        align_epoch_hud(back)
    scale_hud(back, ctrls, a.hud)
    scale_fonts(fonts, ctrls, a.hud)
    queue_font(fonts, ctrls)                            # 3.9
    if a.hd:
        import shutil as _sh
        src = os.path.join(a.hd, 'Data', 'Textures')
        k = 0
        for f in os.listdir(src):
            if not os.path.exists(os.path.join(out, 'Data', 'Textures', f)):
                _sh.copy2(os.path.join(src, f), os.path.join(out, 'Data', 'Textures', f))
                k += 1
        print(f'  Ultra HD: {k} AI-upscaled icons and world textures added')
    for d, n in ((back, 'dbuiback'), (ctrls, 'dbuicontrols'), (forms, 'dbuiforms'), (fonts, 'dbuifonts')):
        d.save(f'{out}/Data/db/{n}.dat')
    patch_exe(f'{GAME}/Empire Earth.exe', f'{out}/Empire Earth.exe')
    write_lobby_cfg(f'{GAME}/WONLobby.cfg', f'{out}/WONLobby.cfg')
    if theme_pngs:
        import shutil as _sh
        _sh.rmtree(os.path.join(out, '_theme_png'), ignore_errors=True)
    print('built', out)


if __name__ == '__main__':
    main()
