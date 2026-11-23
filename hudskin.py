"""Epoch Timeline skins for Empire Earth's in-game HUD.

The game swaps between five HUD atlases as you advance through the epochs
(ingamebackground_01a/b ... 05a/b). Each new atlas keeps the original layout, at twice the
resolution (512x512), so every rectangle the game samples lands on the matching new element:
dark navy glass panels, glowing trim in the colour of that part of the timeline, timeline
rails instead of wooden poles, and the epochs' icons instead of cave paintings.
"""
import os
import sys
import cv2
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
from theme import era_color, icon, _fonts  # noqa: E402
from sst import sst_to_image  # noqa: E402

UNPACKED = '/home/claude/game/unpacked/data.ssa.decompressed'
S = 2                                      # atlas scale factor (256 -> 512)
UNIT_PANEL = '#0c1628'                     # flat colour of the unit info panel and the panel right of the minimap
TOP_TILE = (4, 164 * S, 28 * S)            # x, y, width of the top bar's tile in the 'a' atlas (v2.7.1)
RIGHT_BOOKEND = (36 * S, 164 * S)          # x, y of the right epoch bookend in the 'a' atlas (v2.7.1)

SKINS = {                                  # skin: (timeline position for the accent colour, epochs shown)
    # dbgraphics.dat: 01 'Epoch Paleo', 02 'Epoch Bronze', 03 'Epoch Ren', 04 'Epoch Atomic', 05 'Epoch Info'
    1: (1.0, [0, 1, 2]),          # Prehistoric, Stone, Copper
    2: (4.0, [3, 4, 5]),          # Bronze, Dark, Middle Ages
    3: (7.0, [6, 7, 8]),          # Renaissance, Imperial, Industrial
    4: (10.0, [9, 10, 11]),       # World War I, World War II, Modern
    5: (12.5, [12, 13]),          # Digital, Nano
}


def col(t):
    lo, hi = int(t), min(13, int(t) + 1)
    a = [int(era_color(lo)[i:i + 2], 16) for i in (1, 3, 5)]
    b = [int(era_color(hi)[i:i + 2], 16) for i in (1, 3, 5)]
    k = t - lo
    return '#%02x%02x%02x' % tuple(round(x + (y - x) * k) for x, y in zip(a, b))


def defs():
    return """
    <defs>
      <linearGradient id="pnl" x1="0" x2="0" y1="0" y2="1">
        <stop offset="0" stop-color="#13213a"/><stop offset="1" stop-color="#0a1222"/></linearGradient>
      <linearGradient id="pnlD" x1="0" x2="0" y1="0" y2="1">
        <stop offset="0" stop-color="#060b16"/><stop offset="1" stop-color="#0b1424"/></linearGradient>
      <filter id="g" x="-20%" y="-200%" width="140%" height="500%"><feGaussianBlur stdDeviation="3"/></filter>
    </defs>"""


def panel(x, y, w, h, dark=False):
    # plain glass: no scanline pattern (v2.4) - it turned into strong stripes on real monitors
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="url(#{"pnlD" if dark else "pnl"})"/>'


def trim_h(x, y, w, c, down=False):
    """horizontal glowing trim; light line on the side that faces the panel"""
    if down:   # bar at the top of the screen: trim along its bottom edge
        return (f'<rect x="{x}" y="{y - 10}" width="{w}" height="8" fill="{c}" opacity="0.18" filter="url(#g)"/>'
                f'<rect x="{x}" y="{y - 5}" width="{w}" height="3" fill="{c}"/>'
                f'<rect x="{x}" y="{y - 2}" width="{w}" height="2" fill="#03060c"/>')
    return (f'<rect x="{x}" y="{y}" width="{w}" height="3" fill="#03060c"/>'
            f'<rect x="{x}" y="{y + 3}" width="{w}" height="3" fill="{c}"/>'
            f'<rect x="{x}" y="{y + 6}" width="{w}" height="1" fill="#ffffff" opacity="0.35"/>'
            f'<rect x="{x}" y="{y + 7}" width="{w}" height="10" fill="{c}" opacity="0.16" filter="url(#g)"/>')


def flat(x, y, w, h):
    """the unit panel's own flat colour: the dividers' inner strip meets it without a step (v2.7.1)"""
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{UNIT_PANEL}"/>'


def rail(x, y0, y1, c, node_top=None, node_bottom=None):
    out = (f'<rect x="{x}" y="{y0}" width="28" height="{y1 - y0}" rx="6" fill="#070d19"/>'
           f'<rect x="{x + 12}" y="{y0 + 4}" width="4" height="{y1 - y0 - 8}" rx="2" fill="{c}"/>'
           f'<rect x="{x + 8}" y="{y0 + 4}" width="12" height="{y1 - y0 - 8}" fill="{c}" opacity="0.18" filter="url(#g)"/>')
    for ny in (node_top, node_bottom):
        if ny is not None:
            out += (f'<path d="M{x + 14} {ny - 20} l18 20 l-18 20 l-18 -20 Z" fill="#0b1424" stroke="{c}" stroke-width="3"/>'
                    f'<path d="M{x + 14} {ny - 9} l9 9 l-9 9 l-9 -9 Z" fill="{c}"/>')
    return out


EDGE_X, EDGE_OUT = 36, 45                  # the side edge's line (centre) and the end of its dark bezel, in texels


def side_edge(x, c, y1, top=True, ledge=None):
    """3.1.1: the unit panel's and the minimap's side edge. It used to be a separate post (a dark
    plate with a rail and two diamonds) standing next to the panel; now it is the panel's own frame:
    the top trim line turns the corner and runs down the side as the same line, with the same dark
    bezel outside and the panel's colour inside. 'ledge': the texel row where the resource row's trim
    meets it (a short piece of that trim joins the two lines)."""
    X, R, Y = x + EDGE_X, 13, 9                      # line centre, corner radius, the top trim's centre row
    o = x + EDGE_OUT
    cid = f'se{x}{int(top)}'
    if top:
        bezel = f'M{x} 0 H{o - R - 9} A{R + 9} {R + 9} 0 0 1 {o} {R + 9} V{y1} H{x} Z'
        line = f'M{x} {Y} H{X - R} A{R} {R} 0 0 1 {X} {Y + R} V{y1}'
        inner = f'M{x} {Y + 2} H{X - R} A{R - 2} {R - 2} 0 0 1 {X - 2} {Y + R} V{y1} H{x} Z'
        hi = f'M{x} {Y + 2.5} H{X - R} A{R - 2.5} {R - 2.5} 0 0 1 {X - 2.5} {Y + R} V{y1}'
    else:
        bezel = f'M{x} -8 H{o} V{y1} H{x} Z'
        line = f'M{X} -8 V{y1}'
        inner = f'M{x} -8 H{X - 2} V{y1} H{x} Z'
        hi = f'M{X - 2.5} -8 V{y1}'
    out = (f'<clipPath id="{cid}"><path d="{inner}"/></clipPath>'
           f'<path d="{bezel}" fill="#070d19"/>'
           f'<path d="{inner}" fill="{UNIT_PANEL}"/>'
           f'<path d="{line}" fill="none" stroke="{c}" stroke-width="12" opacity="0.2" filter="url(#g)" clip-path="url(#{cid})"/>'
           f'<path d="{line}" fill="none" stroke="{c}" stroke-width="4"/>'
           f'<path d="{hi}" fill="none" stroke="#ffffff" stroke-width="1" opacity="0.35"/>')
    if ledge is not None:      # the resource row's trim, from the side line to the row itself
        out += (f'<rect x="{X + 2}" y="{ledge}" width="{80 - EDGE_X}" height="3" fill="#03060c"/>'
                f'<rect x="{X}" y="{ledge + 3}" width="{82 - EDGE_X}" height="3" fill="{c}"/>'
                f'<rect x="{X + 2}" y="{ledge + 6}" width="{80 - EDGE_X}" height="1" fill="#ffffff" opacity="0.35"/>'
                f'<rect x="{X + 2}" y="{ledge + 7}" width="{80 - EDGE_X}" height="{y1 - ledge - 7}" fill="#0f1b30"/>')
    return out


def inset(x, y, w, h, c):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="6" fill="#040811"/>'
            f'<rect x="{x + 1}" y="{y + 1}" width="{w - 2}" height="{h - 2}" rx="5" fill="none" stroke="{c}" '
            f'stroke-width="1.5" opacity="0.55"/>')


def atlas_a(skin):
    t, eras = SKINS[skin]
    c = col(t)
    s = S
    parts = [defs()]
    # tall bookend (x 2..43, y 0..161): inner panel strip, timeline rail, node instead of the spear point
    # v2.7.1: both bookends run their rail flat off the edge where they meet, so the upper and
    # lower halves join into one unbroken line (they used to end in rounded caps)
    parts += [side_edge(0, c, 161 * s + 6, top=True)]
    # short bookend (x 52..93, y 0..112)
    parts += [f'<svg x="106" y="0" width="84" height="{112 * s + 6}" viewBox="0 0 84 {112 * s + 6}">'
              + side_edge(0, c, 112 * s + 6, top=False, ledge=133) + '</svg>']
    # no-unit-info background (x 96..256, y 84..128)
    parts += [panel(96 * s, 84 * s, 160 * s, 44 * s), trim_h(96 * s, 84 * s, 160 * s, c)]
    # epoch bookends: mini timeline of this skin's epochs. v2.7.1: the same trim along the bottom as
    # the top bar (the line now runs unbroken across the whole bar), and the right one has its own
    # copy with the epochs in mirror order (sampling the left one mirrored turned the icons around)
    def bookend(x0, y0, order):
        w, h = 127 * s, 35 * s
        out = [panel(x0, y0, w, h)]
        if PLAIN_BOOKENDS:                 # 3.9.6: no era icons beside the age name; the renderer draws the
            out.append(trim_h(x0, y0 + h, w, c, down=True))   # match time on the left one instead
            return out
        n = len(order)
        cy = y0 + (h - 6) / 2
        out.append(f'<line x1="{x0 + 12}" y1="{cy}" x2="{x0 + w - 12}" y2="{cy}" stroke="{c}" stroke-width="3"/>')
        for k, e in enumerate(order):
            ex = x0 + 34 + k * (w - 68) / max(1, n - 1) if n > 1 else x0 + w / 2
            ec = era_color(e)
            out.append(f'<circle cx="{ex:.0f}" cy="{cy}" r="25" fill="#0b1424" stroke="{ec}" stroke-width="3"/>')
            out.append(icon(e, ex, cy, 32, ec, 3.0))
        out.append(trim_h(x0, y0 + h, w, c, down=True))
        return out
    parts += bookend(59 * s, 129 * s, eras)                    # left:  x 118..372, y 258..328
    parts += bookend(RIGHT_BOOKEND[0], RIGHT_BOOKEND[1], eras[::-1])   # right: x 72..326, y 328..398
    # saved groups (x 186..255, y 129..199): trim + recessed panel
    parts += [panel(186 * s, 129 * s, 70 * s, 70 * s), trim_h(186 * s, 129 * s, 70 * s, c),
              inset(186 * s + 8, 129 * s + 22, 70 * s - 16, 70 * s - 30, c)]
    # top bar tileable: panel with the trim along its lower edge. v2.7.1: a narrow tile at x 0..64,
    # y 328..398 (it only repeats sideways), so the old wide one's place holds the right bookend
    tx, ty, tw = TOP_TILE                 # drawn 4 texels wider on each side than the part the HUD samples,
    parts += [panel(tx - 4, ty, tw + 8, 35 * s), trim_h(tx - 4, ty + 35 * s, tw + 8, c, down=True)]   # so tile seams stay invisible
    # unit-info / minimap top edge (x 0..256, y 199..209)
    parts += [f'<rect x="0" y="{199 * s}" width="{256 * s}" height="{10 * s}" fill="#070d19"/>',
              f'<rect x="0" y="{199 * s + 7}" width="{256 * s}" height="4" fill="{c}"/>',
              f'<rect x="0" y="{199 * s + 11}" width="{256 * s}" height="1" fill="#ffffff" opacity="0.35"/>']
    # filler tile for the widescreen side panels (an area unused by the original atlas)
    parts += [panel(0, 212 * s, 86 * s, 44 * s), trim_h(0, 212 * s, 86 * s, c)]
    # resource bar (x 87..256, y 211..256): trim, panel and the number slot
    parts += [panel(87 * s, 211 * s, 169 * s, 45 * s), trim_h(87 * s, 211 * s, 169 * s, c),
              inset(158 * s, 222 * s, 92 * s, 28 * s, c)]
    return c, ''.join(parts)


PLAIN_BOOKENDS = True


def atlas_b(skin):
    t, eras = SKINS[skin]
    c = col(t)
    s = S
    mark = {1: 0, 2: 3, 3: 5, 4: 8, 5: 13}[skin]
    parts = [defs(), f'<rect width="{256 * s}" height="{256 * s}" fill="#070d19"/>']
    # bottom-bar body (x 0..200, y 0..70)
    parts += [panel(0, 0, 200 * s, 70 * s), trim_h(0, 0, 200 * s, c)]
    # bottom-bar left end (x 0..200, y 70..140): vertical trim on the left, faint epoch watermark
    parts += [panel(0, 70 * s, 200 * s, 70 * s), trim_h(0, 70 * s, 200 * s, c),
              f'<rect x="0" y="{70 * s}" width="6" height="{70 * s}" fill="{c}"/>',
              f'<rect x="6" y="{70 * s}" width="10" height="{70 * s}" fill="{c}" opacity="0.15" filter="url(#g)"/>',
              icon(mark, 150, 70 * s + 76, 110, era_color(mark), 4.0, 0.22)]
    # spare slabs (x 0..168, y 140..206)
    parts += [panel(0, 140 * s, 168 * s, 33 * s), panel(0, 173 * s, 168 * s, 33 * s, dark=True)]
    # unit-info background tile (x 168..256, y 140..256), repeated in both directions: keep it flat
    parts += [f'<rect x="{168 * s}" y="{140 * s}" width="{88 * s}" height="{116 * s}" fill="{UNIT_PANEL}"/>']
    return c, ''.join(parts)


def upscale_icons(skin):
    """resource icons (stone, gold, wood / food, iron, population) from the original atlas, EDSR 2x"""
    src = sst_to_image(f'{UNPACKED}/textures/ingamebackground_0{skin}a.sst')[1].convert('RGBA')
    box = (95, 0, 251, 70)
    crop = src.crop(box)
    m = cv2.dnn_superres.DnnSuperResImpl_create()
    m.readModel('/home/claude/tools/sr/EDSR_x2.pb')
    m.setModel('edsr', 2)
    rgb = np.pad(np.array(crop.convert('RGB')), ((4, 4), (4, 4), (0, 0)), mode='edge')
    up = m.upsample(cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR))
    up = cv2.cvtColor(up, cv2.COLOR_BGR2RGB)[8:-8, 8:-8]
    out = Image.fromarray(up).convert('RGBA')
    out.putalpha(crop.getchannel('A').resize(out.size, Image.LANCZOS))
    return out, (box[0] * S, box[1] * S)


def hudfill_svg():
    """Texture for the panel right of the minimap (a re-used HUD record). It has its own file name
    so the engine's per-epoch atlas swap never touches it. 256x256:
      plain panel   x 0..128, y 0..128   (same flat colour as the unit info panel in every skin)
      ledge panel   x 128..256, y 0..64  (panel with a top trim)"""
    c = '#c9b27a'
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256">' + defs() +
            f'<rect width="256" height="256" fill="{UNIT_PANEL}"/>' +
            panel(128, 0, 128, 64) + trim_h(128, 0, 128, c) + '</svg>')


def render(out_dir):
    from playwright.sync_api import sync_playwright
    os.makedirs(out_dir, exist_ok=True)
    W = 256 * S
    paths = {}
    with sync_playwright() as p:
        b = p.chromium.launch()
        pg = b.new_page(viewport={'width': W, 'height': W})
        for skin in SKINS:
            for kind, fn in (('a', atlas_a), ('b', atlas_b)):
                _, body = fn(skin)
                html = (f'<html><head><style>{_fonts()} html,body{{margin:0;background:transparent}}</style></head>'
                        f'<body><svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{W}">{body}</svg></body></html>')
                pg.set_content(html)
                pg.wait_for_timeout(80)
                path = os.path.join(out_dir, f'ingamebackground_0{skin}{kind}.png')
                pg.screenshot(path=path, omit_background=True, clip={'x': 0, 'y': 0, 'width': W, 'height': W})
                img = Image.open(path).convert('RGBA')
                if kind == 'a':
                    icons, pos = upscale_icons(skin)
                    img.alpha_composite(icons, pos)
                else:
                    img = img.convert('RGB')     # the 'b' atlases are opaque in the original too
                img.save(path)
                paths[(skin, kind)] = path
        pg.set_content('<html><body style="margin:0">' + hudfill_svg() + '</body></html>')
        pg.wait_for_timeout(80)
        path = os.path.join(out_dir, 'ee2k_hudfill.png')
        pg.screenshot(path=path, clip={'x': 0, 'y': 0, 'width': 256, 'height': 256})
        paths['hudfill'] = path
        b.close()
    return paths


def double_coords(back, ctrls):
    """scale every texel rectangle that points into the HUD atlases by S (mirrored rects included)"""
    def sx(a, b_):
        if a <= b_:
            return a * S, b_ * S
        return a * S + 1, b_ * S + 1            # mirrored: start at the last texel, end one before the first
    n = 0
    for r in back.records():
        name = r[1].split(b'\0', 1)[0].decode('latin-1').lower()
        if 'ingamebackground' in name:
            y0, x0, y1, x1 = r[12:16]
            r[13], r[15] = sx(x0, x1)
            r[12], r[14] = sx(y0, y1)
            n += 1
    for r in ctrls.records():
        name = r[1].split(b'\0', 1)[0].decode('latin-1').lower()
        if 'ingamebackground' in name and any(r[39:43]):
            r[39], r[40] = sx(r[39], r[40])
            r[41], r[42] = sx(r[41], r[42])
            n += 1
    return n


if __name__ == '__main__':
    print(render(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'hud_out')))
