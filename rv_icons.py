"""Empire Earth Re-Vision: the last of the original painted buttons, redrawn as line icons in the
HUD's navy, gold and cyan (top bar, mission briefing, Civilization Builder, the buttons beside the
minimap, the frames around the command and unit buttons and the ring of the round action buttons).

Every icon is drawn in a 100 x 100 box; textures are made at twice the original size and the
database rectangles are doubled to match (build_mod.py, rv_buttons)."""
from theme import defs, HUD_LINE

GOLD = '#f0c16a'
GOLD_HI = '#fff1cf'
NAVY = '#0a1424'

# ---------------------------------------------------------------------------------------- icons
ICONS = {
    'crown': '<path d="M18 70 L13 30 L34 47 L50 20 L66 47 L87 30 L82 70 Z"/>'
             '<path d="M18 80 H82"/><circle cx="13" cy="28" r="3.5" class="f"/><circle cx="50" cy="18" r="3.5" class="f"/>'
             '<circle cx="87" cy="28" r="3.5" class="f"/><circle cx="50" cy="58" r="3" class="f"/>',
    'mail': '<rect x="12" y="24" width="76" height="54" rx="5"/><path d="M13 27 L50 56 L87 27"/>'
            '<path d="M13 76 L40 50 M87 76 L60 50"/>',
    'chat': '<path d="M14 18 H58 Q66 18 66 26 V48 Q66 56 58 56 H34 L22 68 V56 H14 Q6 56 6 48 V26 Q6 18 14 18 Z"/>'
            '<circle cx="22" cy="37" r="3.2" class="f"/><circle cx="36" cy="37" r="3.2" class="f"/><circle cx="50" cy="37" r="3.2" class="f"/>'
            '<path d="M72 34 H86 Q94 34 94 42 V62 Q94 70 86 70 H82 V82 L70 70 H54 Q46 70 46 62 V62"/>',
    'scroll': '<path d="M24 20 H76 V80 H24 Z"/><path d="M16 14 H84 Q90 14 90 20 Q90 26 84 26 H16 Q10 26 10 20 Q10 14 16 14 Z"/>'
              '<path d="M16 74 H84 Q90 74 90 80 Q90 86 84 86 H16 Q10 86 10 80 Q10 74 16 74 Z"/>'
              '<path d="M34 50 L45 61 L66 38" class="w"/>',
    'brief': '<path d="M18 22 H66 V80 H18 Z"/><path d="M12 16 H72 Q78 16 78 22 Q78 28 72 28 H12 Q6 28 6 22 Q6 16 12 16 Z"/>'
             '<path d="M12 74 H56"/><path d="M28 40 H54 M28 52 H56 M28 64 H46"/>'
             '<path d="M94 10 C80 22 68 40 60 70 C72 58 86 40 94 10 Z"/><path d="M60 70 L55 84"/>',
    'diplomacy': '<path d="M4 40 H18 V70 H4"/><path d="M96 40 H82 V70 H96"/>'
                 '<path d="M18 44 L34 36 L46 40 L58 34 L82 44"/>'
                 '<path d="M18 66 L28 70 L46 82 Q52 86 56 80 L62 74 Q68 76 70 70 L82 64"/>'
                 '<path d="M46 40 L36 52 Q34 58 40 58 L52 50 L66 62"/><path d="M58 70 L48 62 M64 64 L54 56"/>',
    'globe': '<circle cx="50" cy="42" r="28"/><ellipse cx="50" cy="42" rx="12" ry="28"/><path d="M22 42 H78"/>'
             '<path d="M26 28 Q50 34 74 28 M26 56 Q50 50 74 56"/>'
             '<path d="M18 50 A34 34 0 0 0 76 74"/><path d="M50 78 V88 M34 90 H66"/>',
    'book': '<path d="M50 26 C40 19 26 19 12 24 V78 C26 73 40 73 50 80 Z"/><path d="M50 26 C60 19 74 19 88 24 V78 C74 73 60 73 50 80 Z"/>'
            '<path d="M22 36 Q32 33 42 36 M22 48 Q32 45 42 48 M22 60 Q32 57 42 60 M58 36 Q68 33 78 36 M58 48 Q68 45 78 48 M58 60 Q68 57 78 60" class="t"/>',
    'hint': '<path d="M34 34 C34 22 42 16 51 16 C61 16 68 23 68 32 C68 44 54 46 52 58 V64"/><circle cx="52" cy="79" r="4.5" class="f"/>',
    'film': '<rect x="16" y="14" width="68" height="72" rx="5"/><path d="M30 14 V86 M70 14 V86"/>'
            '<path d="M20 24 H26 M20 38 H26 M20 52 H26 M20 66 H26 M20 78 H26 M74 24 H80 M74 38 H80 M74 52 H80 M74 66 H80 M74 78 H80" class="t"/>'
            '<path d="M42 36 L62 50 L42 64 Z" class="f"/>',
    'check': '<path d="M20 52 L41 73 L82 28" class="w"/>',
    'play': '<path d="M34 22 L78 50 L34 78 Z"/>',
    'exit': '<path d="M44 12 H86 V88 H44"/><path d="M44 12 L66 20 V84 L44 88 Z"/><circle cx="58" cy="52" r="2.6" class="f"/>'
            '<path d="M6 50 H34 M24 39 L35 50 L24 61"/>',
    'folder': '<path d="M10 28 V78 H84 V38 H46 L40 28 Z"/><path d="M10 78 L22 48 H94 L84 78"/>',
    'disk': '<path d="M16 16 H72 L84 28 V84 H16 Z"/><path d="M30 16 V38 H66 V16"/><path d="M54 21 V33"/>'
            '<rect x="28" y="54" width="44" height="30" rx="2"/><path d="M36 64 H64 M36 74 H58" class="t"/>',
    'citizen': '<circle cx="38" cy="30" r="11"/><path d="M18 86 V64 Q18 46 38 46 Q58 46 58 64 V86"/>'
               '<path d="M64 18 H80 L64 34 H80 M74 44 H86 L74 56 H86" class="t2"/>',
    'military': '<path d="M38 18 L62 26 V46 C62 62 52 72 38 80 C24 72 14 62 14 46 V26 Z"/><path d="M38 30 V66 M26 44 H50" class="t"/>'
                '<path d="M66 18 H82 L66 34 H82 M76 44 H88 L76 56 H88" class="t2"/>',
    'hidden': '<circle cx="50" cy="24" r="10"/><path d="M32 46 Q32 34 50 34 Q68 34 68 46"/>'
              '<rect x="10" y="46" width="80" height="40" rx="2"/><path d="M10 59 H90 M10 72 H90 M30 46 V59 M56 46 V59 M80 46 V59 M18 59 V72 M44 59 V72 M70 59 V72 M30 72 V86 M56 72 V86 M80 72 V86" class="t"/>',
    'flare': '<circle cx="66" cy="30" r="7" class="f"/><path d="M66 12 V20 M66 40 V48 M48 30 H56 M76 30 H84 M54 18 L59 23 M73 37 L78 42 M78 18 L73 23 M54 42 L59 37" class="t"/>'
             '<path d="M14 88 C20 64 34 46 56 38" stroke-dasharray="7 6"/>',
}


def icon(name, cx, cy, size, color, sw=6.0, fill_dots=True):
    """an icon from ICONS centred at cx, cy, size pixels; sw = line width in the 100-unit box"""
    k = size / 100.0
    body = ICONS[name]
    return (f'<g transform="translate({cx - size / 2:.2f} {cy - size / 2:.2f}) scale({k:.4f})" fill="none" stroke="{color}" '
            f'stroke-width="{sw}" stroke-linecap="round" stroke-linejoin="round">'
            f'<style>.f{{fill:{color};stroke:none}} .t{{stroke-width:{sw * 0.6:.2f}}} .t2{{stroke-width:{sw * 0.75:.2f}}} '
            f'.w{{stroke-width:{sw * 1.35:.2f}}}</style>{body}</g>')


def _svg(w, h, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">{defs()}'
            f'<defs><radialGradient id="disc" cx="50%" cy="35%" r="70%"><stop offset="0" stop-color="#1c3354"/>'
            f'<stop offset="1" stop-color="#08111f"/></radialGradient>'
            f'<radialGradient id="discA" cx="50%" cy="35%" r="70%"><stop offset="0" stop-color="#2a4f78"/>'
            f'<stop offset="1" stop-color="#0d1d33"/></radialGradient>'
            f'<linearGradient id="plate" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#16283f"/>'
            f'<stop offset="1" stop-color="#0a1322"/></linearGradient>'
            f'<linearGradient id="plateA" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#25466b"/>'
            f'<stop offset="1" stop-color="#11233b"/></linearGradient>'
            f'<filter id="ig" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="3"/></filter>'
            f'</defs>{body}</svg>')


# ---------------------------------------------------------------------------------------- pieces
def medal(name, x, y, cell, active):
    """a round medallion (briefing and Civilization Builder buttons) filling a cell x, y, cell x cell"""
    c = cell / 2
    r = cell * 0.40
    cx, cy = x + c, y + c
    out = []
    if active:
        out.append(f'<circle cx="{cx}" cy="{cy}" r="{r + 6}" fill="none" stroke="{HUD_LINE}" stroke-width="10" opacity="0.55" filter="url(#ig)"/>')
    out.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="url(#{"discA" if active else "disc"})"/>')
    out.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="url(#ages)" stroke-width="{cell * 0.024:.1f}"/>')
    out.append(f'<circle cx="{cx}" cy="{cy}" r="{r - cell * 0.045:.1f}" fill="none" stroke="{HUD_LINE}" stroke-width="1.5" opacity="0.35"/>')
    col = GOLD_HI if active else GOLD
    if active:
        out.append(icon(name, cx, cy, cell * 0.46, GOLD, 9, True).replace('<g ', '<g filter="url(#ig)" opacity="0.6" ', 1))
    out.append(icon(name, cx, cy, cell * 0.46, col, 6.2))
    return ''.join(out)


def square_plate(name, x, y, cell, active, icon_k=0.62):
    """a rounded square button (the buttons beside the minimap, the alerts)"""
    m = cell * 0.05
    out = []
    if active:
        out.append(f'<rect x="{x + m}" y="{y + m}" width="{cell - 2 * m}" height="{cell - 2 * m}" rx="{cell * 0.14:.1f}" fill="none" '
                   f'stroke="{HUD_LINE}" stroke-width="7" opacity="0.5" filter="url(#ig)"/>')
    out.append(f'<rect x="{x + m}" y="{y + m}" width="{cell - 2 * m}" height="{cell - 2 * m}" rx="{cell * 0.14:.1f}" '
               f'fill="url(#{"plateA" if active else "plate"})" stroke="{HUD_LINE}" stroke-width="{max(2.0, cell * 0.025):.1f}" '
               f'opacity="0.97"/>')
    out.append(f'<path d="M{x + m + cell * 0.15} {y + m + cell * 0.045} H{x + cell - m - cell * 0.15}" stroke="#ffffff" '
               f'stroke-width="1.2" opacity="0.12"/>')
    out.append(icon(name, x + cell / 2, y + cell / 2, cell * icon_k, GOLD_HI if active else GOLD, 6.5))
    return ''.join(out)


def bar_icon(name, x0, y0, x1, y1, active):
    """a top-bar button: the icon alone on the bar (no plate)"""
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    s = (y1 - y0) * 0.92
    out = []
    if active:
        out.append(icon(name, cx, cy, s, HUD_LINE, 12).replace('<g ', '<g filter="url(#ig)" opacity="0.7" ', 1))
    out.append(icon(name, cx, cy, s, GOLD_HI if active else GOLD, 6.8 if active else 6.0))
    return ''.join(out)


# ---------------------------------------------------------------------------------------- textures
def topbar_svg():
    """'textures\\topbuttons' at 512 x 512 (rows of the original, doubled): menu, diplomacy, civilization,
    briefing, messages, chat; normal at x 28..152, pointed-at at x 206..330"""
    rows = [('scroll', 1, 35), ('diplomacy', 1 - 0, 35)]
    rows = {'diplomacy': (1, 35), 'crown': (36, 70), 'scroll': (71, 105), 'brief': (141, 175), 'chat': (176, 210), 'mail': (211, 245)}
    out = []
    for name, (y0, y1) in rows.items():
        for active, (x0, x1) in ((False, (14, 76)), (True, (103, 165))):
            out.append(bar_icon(name, x0 * 2, y0 * 2, x1 * 2 + 1, y1 * 2 + 1, active))
    return _svg(512, 512, ''.join(out))


def medals_svg(top, bottom):
    """a 512 x 512 texture of two medallions (top row, bottom row), normal left, pressed right"""
    out = []
    for row, name in enumerate((top, bottom)):
        if not name:
            continue
        for col in range(2):
            out.append(medal(name, col * 256, row * 256, 256, col == 1))
    return _svg(512, 512, ''.join(out))


# rv_hud layout (512 x 512): see build_mod.rv_buttons
HUD_CELLS = {
    'frame': (0, 0, 80),
    'citizen': (96, 0, 114), 'citizen_a': (212, 0, 114),
    'hidden': (0, 128, 114), 'hidden_a': (116, 128, 114),
    'flare': (232, 128, 114), 'flare_a': (348, 128, 114),
    'crown': (0, 256, 64), 'crown_a': (64, 256, 64),
    'brief': (0, 330, 64), 'brief_a': (64, 330, 64),
    'military': (140, 256, 64), 'military_a': (204, 256, 64),
}


def frame_cell(x, y, s):
    """the square frame laid over command, unit and group buttons: transparent inside, light on the top
    and left, dark on the bottom and right (the engine draws it turned round when pressed)"""
    t = s * 0.075
    lt, dk = '#7fe3ea', '#2b6c78'
    c = s * 0.10
    o = []
    o.append(f'<path d="M{x + c} {y} H{x + s - c} L{x + s} {y + c} V{y + s - c} L{x + s - c} {y + s} H{x + c} L{x} {y + s - c} V{y + c} Z '
             f'M{x + t + c * 0.6} {y + t} L{x + t} {y + t + c * 0.6} V{y + s - t - c * 0.6} L{x + t + c * 0.6} {y + s - t} '
             f'H{x + s - t - c * 0.6} L{x + s - t} {y + s - t - c * 0.6} V{y + t + c * 0.6} L{x + s - t - c * 0.6} {y + t} Z" '
             f'fill="#08111f" fill-rule="evenodd" opacity="0.95"/>')
    h = t * 0.55
    o.append(f'<path d="M{x + h} {y + s - c} V{y + c} L{x + c} {y + h} H{x + s - c}" fill="none" stroke="{lt}" stroke-width="{h:.2f}" stroke-linejoin="round"/>')
    o.append(f'<path d="M{x + s - c} {y + h} L{x + s - h} {y + c} V{y + s - c} L{x + s - c} {y + s - h} H{x + c} L{x + h} {y + s - c}" '
             f'fill="none" stroke="{dk}" stroke-width="{h:.2f}" stroke-linejoin="round"/>')
    return ''.join(o)


def hud_svg():
    out = [frame_cell(*HUD_CELLS['frame'][:2], HUD_CELLS['frame'][2])]
    for key, (x, y, s) in HUD_CELLS.items():
        if key == 'frame':
            continue
        name = key.split('_')[0]
        out.append(square_plate(name, x, y, s, key.endswith('_a'), 0.62 if s > 100 else 0.66))
    return _svg(512, 512, ''.join(out))


def ring_svg():
    """'act_borderup' / 'act_borderdown' (the ring of the round action buttons): up at x 0..127, down at
    128..255 of a 256 x 128 texture"""
    out = []
    for i, active in enumerate((False, True)):
        cx, cy, r = i * 128 + 64, 64, 60
        out.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="#08111f" stroke-width="7"/>')
        if active:
            out.append(f'<circle cx="{cx}" cy="{cy}" r="{r - 1}" fill="none" stroke="{HUD_LINE}" stroke-width="7" opacity="0.6" filter="url(#ig)"/>')
        out.append(f'<circle cx="{cx}" cy="{cy}" r="{r - 1}" fill="none" stroke="{"#bff4f8" if active else HUD_LINE}" stroke-width="3.2"/>')
        out.append(f'<circle cx="{cx}" cy="{cy}" r="{r - 4.5}" fill="none" stroke="#000000" stroke-width="1.6" opacity="0.45"/>')
    return _svg(256, 128, ''.join(out))


def all_svgs():
    return {
        'rv_topbar': (topbar_svg(), 512, 512),
        'rv_scenario_map': (medals_svg('globe', 'brief'), 512, 512),
        'rv_scenario_history': (medals_svg('book', 'hint'), 512, 512),
        'rv_scenario_movie': (medals_svg('film', 'play'), 512, 512),
        'rv_scenario_cancel': (medals_svg('exit', None), 512, 512),
        'rv_civbuttons_01': (medals_svg('folder', 'disk'), 512, 512),
        'rv_civbuttons_02': (medals_svg('check', 'exit'), 512, 512),
        'rv_hud': (hud_svg(), 512, 512),
        'rv_ring': (ring_svg(), 256, 128),
    }
