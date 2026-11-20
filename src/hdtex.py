"""AI 2x upscaling of Empire Earth textures (HUD icons + world textures) for the 2K mod.

- HUD icons (unit/building/command buttons): EDSR x2 (best quality, ~1 s per 64px icon)
- world textures (terrain, units, ambient objects, ships, aircraft): FSRCNN x2 (fast)
  terrain tiles are wrap-padded before upscaling so they stay seamless.
Alpha channels (team-colour masks, cut-outs) are scaled separately with Lanczos.
Textures referenced with explicit texel rectangles in the UI database are left alone, because
doubling their size would break those rectangles.
"""
import os
import re
import struct
import sys
import cv2
import numpy as np
from PIL import Image, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from eedb import DB  # noqa: E402
from sst import sst_to_image  # noqa: E402
from sstwrite import write_sst  # noqa: E402

UNPACKED = '/home/claude/game/unpacked/data.ssa.decompressed'
TEX = f'{UNPACKED}/textures'
SR = '/home/claude/tools/sr'

ICON_RE = re.compile(r'^(but_|act_|button_|mp_|genbut_)')
WORLD_RE = re.compile(r'^(men_|amb_|gun_|air_|nav_|bld_|u_|res_|gen_|flag_|zut_)')
# Only whitelisted families are upscaled: small UI sprite sheets (uicontrols, mgicons, ub_border,
# dragbar, unitselection ...) are read by pixel coordinates inside the engine and break at 2x.
SKIP_RE = re.compile(r'^(sha_|fx_|sfx_|f_|demo outro|ingamebackground|eegeneric|border_|statusbar|'
                     r'mainmenuback|singleplayer|multiplayer|gametools|gamesettings|formback|civbuilder|'
                     r'camped|scenfull|splash|post game|eebackground|mainscreen|white_|dither|'
                     r'colorpalette|waterpalette|cloud|raindrop|snowflake|sparkle|dottedline)')

TERRAIN_BASES = ['asphalt_1', 'bcrackedmud_1', 'basegrass_1', 'bricks_1', 'cliff_11', 'cliff_12', 'cliff_1', 'cliff_2',
                 'cliffwinter_1', 'cliffwinter_2', 'cobblestones_1', 'driedleaves_1', 'finesand_1', 'grasstufts_1',
                 'grass_6', 'ice_1', 'longgrass_1', 'marbletiles_1', 'marsh_1', 'paleostones_1', 'pavement_1',
                 'pebbles_1', 'plaza_1', 'rock_1', 'rock_2', 'rockysand_1', 'sandybeach_1', 'smoothstones_1',
                 'snowtufts_1', 'snow_1', 'snowdirt_1', 'snowgrass_1', 'sparsegrass_1', 'stoneroad_2', 'stones_1',
                 'tcrackedmud_1', 'techplates_1', 'underwater_1', 'water_ocean', 'gwildgrass_1', 'dwildgrass_1',
                 'grasspatch_1', 'overgrowngrass_1', 'desert', 'marsh', 'rock', 'brick', 'side_']

_models = {}


def model(kind):
    if kind not in _models:
        m = cv2.dnn_superres.DnnSuperResImpl_create()
        m.readModel(f'{SR}/{kind.upper()}_x2.pb')
        m.setModel(kind, 2)
        _models[kind] = m
    return _models[kind]


def is_terrain(name):
    n = name.lower()
    return any(n.startswith(b) for b in TERRAIN_BASES)


def upscale(img: Image.Image, kind='fsrcnn', wrap=False):
    has_a = img.mode == 'RGBA'
    rgb = img.convert('RGB')
    w, h = rgb.size
    pad = 8 if wrap else 0
    arr = np.array(rgb)
    if wrap:
        arr = np.pad(arr, ((pad, pad), (pad, pad), (0, 0)), mode='wrap')
    else:
        arr = np.pad(arr, ((4, 4), (4, 4), (0, 0)), mode='edge')
        pad = 4
    up = model(kind).upsample(cv2.cvtColor(arr, cv2.COLOR_RGB2BGR))
    up = cv2.cvtColor(up, cv2.COLOR_BGR2RGB)[pad * 2:pad * 2 + h * 2, pad * 2:pad * 2 + w * 2]
    out = Image.fromarray(up)
    if kind == 'fsrcnn':
        out = out.filter(ImageFilter.UnsharpMask(radius=1.0, percent=45, threshold=2))
    if has_a:
        a = img.getchannel('A').resize((w * 2, h * 2), Image.LANCZOS)
        out = out.convert('RGBA')
        out.putalpha(a)
    return out


def coord_referenced():
    """textures the UI database addresses with explicit texel rectangles"""
    refs = set()
    c = DB(f'{UNPACKED}/db/dbuicontrols.dat')
    for r in c.records():
        if any(r[39:47]):
            for k in (1, 2, 3, 4, 5):
                s = DB.s(r[k]).lower()
                if s.startswith('textures'):
                    refs.add(s.split('\\')[-1])
    b = DB(f'{UNPACKED}/db/dbuiback.dat')
    for r in b.records():
        s = DB.s(r[1]).lower()
        if s.startswith('textures'):
            refs.add(s.split('\\')[-1])
    return refs


def plan():
    refs = coord_referenced()
    icons, world = [], []
    for f in sorted(os.listdir(TEX)):
        if not f.endswith('.sst'):
            continue
        name = f[:-4].lower()
        if SKIP_RE.match(name) or name in refs:
            continue
        hdr = open(os.path.join(TEX, f), 'rb').read(15)
        rev, nres, ntiles = hdr[0], hdr[1], hdr[2]
        w, h = struct.unpack('<II', hdr[6:14])
        if rev != 0 or hdr[14] != 0 or nres != 1 or ntiles != 1:
            continue                      # mip-mapped, multi-tile, DDS or JPEG textures stay as they are
        if ICON_RE.match(name):
            if max(w, h) <= 128:
                icons.append(f)
        elif max(w, h) <= 128 and (WORLD_RE.match(name) or is_terrain(name)):
            world.append(f)
    return icons, world


def run(out_tex, which=('icons', 'world'), log_every=50):
    os.makedirs(out_tex, exist_ok=True)
    icons, world = plan()
    jobs = []
    if 'icons' in which:
        jobs += [(f, 'edsr', False) for f in icons]
    if 'world' in which:
        jobs += [(f, 'fsrcnn', is_terrain(f)) for f in world]
    for i, (f, kind, wrap) in enumerate(jobs):
        img = sst_to_image(os.path.join(TEX, f))[1]
        write_sst(os.path.join(out_tex, f), upscale(img, kind, wrap))
        if i % log_every == 0:
            print(f'  [{i + 1}/{len(jobs)}] {f} {img.size} -> 2x ({kind}{", seamless" if wrap else ""})', flush=True)
    return icons, world


if __name__ == '__main__':
    out = sys.argv[1]
    which = sys.argv[2].split(',') if len(sys.argv) > 2 else ('icons', 'world')
    i, w = run(out, which)
    print('done', len(i), 'icons,', len(w), 'world textures')
