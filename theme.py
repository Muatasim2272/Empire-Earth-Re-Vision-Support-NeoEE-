"""'Epoch Timeline' UI theme for Empire Earth 2K.

Renders 2560x1440 menu backgrounds and button textures as SVG in headless Chromium.
Every screen shares a deep-night backdrop, a planet horizon whose atmosphere runs from
amber (the past) to cyan (the future), and a timeline of the 14 epochs; each screen
highlights its own epoch.
"""
import os
from playwright.sync_api import sync_playwright

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 2560, 1440
L, R = 320, 2240            # the 4:3 area where the game's own controls live


def X0():
    """3.1: shift for art drawn around the centre of a 2560-wide screen (0 at 16:9, 440 at 3440x1440)"""
    return (W - 2560) / 2

ERAS = ['Prehistoric', 'Stone Age', 'Copper Age', 'Bronze Age', 'Dark Age', 'Middle Ages',
        'Renaissance', 'Imperial Age', 'Industrial Age', 'Atomic – World War I',
        'Atomic – World War II', 'Atomic – Modern', 'Digital Age', 'Nano Age']

# line icons in a 64x64 box (stroke drawn by the caller)
SHORT = ['PREHISTORIC', 'STONE', 'COPPER', 'BRONZE', 'DARK', 'MIDDLE', 'RENAISSANCE', 'IMPERIAL',
         'INDUSTRIAL', 'WORLD WAR I', 'WORLD WAR II', 'MODERN', 'DIGITAL', 'NANO']
PLATE = ['PREHISTORIC', 'STONE AGE', 'COPPER AGE', 'BRONZE AGE', 'DARK AGE', 'MIDDLE AGES', 'RENAISSANCE',
         'IMPERIAL AGE', 'INDUSTRIAL AGE', 'WORLD WAR I', 'WORLD WAR II', 'MODERN AGE', 'DIGITAL AGE', 'NANO AGE']

ICONS = [
    'M32 6 L44 30 L36 40 L36 58 L28 58 L28 40 L20 30 Z',                                    # spear point
    'M12 22 H52 M12 14 H52 V22 H12 Z M16 22 V56 H26 V22 M38 22 V56 H48 V22',                # standing stones
    'M32 12 A20 20 0 1 0 32.01 12 M32 26 A6 6 0 1 0 32.01 26 M32 12 V26 M32 38 V52 M14.7 22 L26.8 29 '
    'M37.2 35 L49.3 42 M14.7 42 L26.8 35 M37.2 29 L49.3 22',                                 # wheel
    'M32 10 A22 22 0 1 0 32.01 10 M32 26 A6 6 0 1 0 32.01 26 M32 10 V54 M10 32 H54',          # bronze shield
    'M30 8 V58 M30 14 C46 12 52 22 50 32 C44 28 38 28 30 30',                               # battle axe
    'M16 58 V20 H22 V14 H28 V20 H36 V14 H42 V20 H48 V58 Z M27 58 V44 A5 5 0 0 1 37 44 V58',   # castle tower
    'M10 44 H54 L48 54 H16 Z M32 44 V8 M32 12 L48 30 H32 M32 16 L18 34 H32',                 # sailing ship
    'M20 48 A8 8 0 1 0 20.01 48 M24 42 L54 22 L57 27 L28 47',                                # cannon
    'M32 18 A14 14 0 1 0 32.01 18 M32 26 A6 6 0 1 0 32.01 26 M32 8 V16 M32 48 V56 M8 32 H16 M48 32 H56 '
    'M15 15 L21 21 M43 43 L49 49 M15 49 L21 43 M43 21 L49 15',                               # gear
    'M8 24 H56 M8 36 H56 M18 24 V36 M46 24 V36 M28 30 H58 M58 22 V38 M28 30 L12 30 L8 34',   # biplane
    'M8 46 H56 L50 54 H14 Z M18 46 V38 H44 V46 M30 38 V32 H40 V38 M40 35 H58',              # tank
    'M32 6 L36 28 L58 44 L58 48 L36 42 L34 54 L40 58 H24 L30 54 L28 42 L6 48 L6 44 L28 28 Z', # jet
    'M26 26 H38 V38 H26 Z M8 24 H22 V40 H8 Z M42 24 H56 V40 H42 Z M22 32 H26 M38 32 H42 M32 38 V50 '
    'M26 54 A6 6 0 0 1 38 54',                                                               # satellite
    'M32 32 m-4 0 a4 4 0 1 0 8 0 a4 4 0 1 0 -8 0 M8 32 a24 9 0 1 0 48 0 a24 9 0 1 0 -48 0 '
    'M20 11 a24 9 60 1 0 24 42 a24 9 60 1 0 -24 -42 M44 11 a24 9 -60 1 0 -24 42 a24 9 -60 1 0 24 -42',  # atom
]


def era_color(i):
    """amber (past) -> gold -> teal -> cyan-blue (future)"""
    stops = [(0, (232, 160, 72)), (0.35, (226, 196, 112)), (0.7, (88, 212, 196)), (1, (110, 160, 255))]
    t = i / (len(ERAS) - 1)
    for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
        if t <= t1:
            k = (t - t0) / (t1 - t0)
            return '#%02x%02x%02x' % tuple(round(a + (b - a) * k) for a, b in zip(c0, c1))
    return '#%02x%02x%02x' % stops[-1][1]


def _fonts():
    import base64
    f = os.path.join(HERE, 'fonts')
    def b64(n):
        return base64.b64encode(open(os.path.join(f, n), 'rb').read()).decode()
    return (f"@font-face {{ font-family: Cinzel; src: url(data:font/ttf;base64,{b64('Cinzel.ttf')}); font-weight: 400 900; }}"
            f"@font-face {{ font-family: Josefin; src: url(data:font/ttf;base64,{b64('JosefinSans.ttf')}); font-weight: 100 700; }}")


def icon(i, x, y, size, color, sw=3.0, opacity=1.0):
    s = size / 64
    return (f'<path d="{ICONS[i]}" transform="translate({x - size / 2:.1f},{y - size / 2:.1f}) scale({s:.4f})" '
            f'fill="none" stroke="{color}" stroke-width="{sw / s:.2f}" stroke-linecap="round" '
            f'stroke-linejoin="round" opacity="{opacity}"/>')


def defs(tint=None):
    stops = ''.join(f'<stop offset="{i / 13:.3f}" stop-color="{era_color(i)}"/>' for i in range(14))
    vign = tint or '#0d1a2c'
    return f"""
    <defs>
      <radialGradient id="sky" cx="50%" cy="38%" r="75%">
        <stop offset="0" stop-color="{vign}"/><stop offset="0.55" stop-color="#0a1220"/>
        <stop offset="1" stop-color="#04070d"/></radialGradient>
      <linearGradient id="ages" x1="0" x2="1" y1="0" y2="0">{stops}</linearGradient>
      <linearGradient id="agesV" x1="0" x2="0" y1="1" y2="0">{stops}</linearGradient>
      <linearGradient id="agesUH" gradientUnits="userSpaceOnUse" x1="{330 + X0()}" x2="{2230 + X0()}" y1="0" y2="0">{stops}</linearGradient>
      <linearGradient id="agesUV" gradientUnits="userSpaceOnUse" x1="0" x2="0" y1="1290" y2="150">{stops}</linearGradient>
      <linearGradient id="gold" x1="0" x2="0" y1="0" y2="1">
        <stop offset="0" stop-color="#fff4d6"/><stop offset="0.45" stop-color="#f0c16a"/>
        <stop offset="1" stop-color="#9a6526"/></linearGradient>
      <radialGradient id="planet" cx="50%" cy="0%" r="60%">
        <stop offset="0" stop-color="#16263d"/><stop offset="1" stop-color="#03060b"/></radialGradient>
      <filter id="glow" x="-50%" y="-50%" width="200%" height="200%">
        <feGaussianBlur stdDeviation="6" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
      <filter id="bigglow" x="-50%" y="-50%" width="200%" height="200%">
        <feGaussianBlur stdDeviation="22"/></filter>
      <filter id="grain"><feTurbulence type="fractalNoise" baseFrequency="0.9" numOctaves="2" seed="7"/>
        <feColorMatrix values="0 0 0 0 1  0 0 0 0 1  0 0 0 0 1  0 0 0 0.05 0"/></filter>
      <filter id="clouds"><feTurbulence type="fractalNoise" baseFrequency="0.0016 0.004" numOctaves="4" seed="11"/>
        <feColorMatrix values="0 0 0 0 0.45  0 0 0 0 0.6  0 0 0 0 0.85  0 0 0 0.35 -0.08"/></filter>
    </defs>"""


def stars(n=260, seed=3, top=1200):
    import random
    rnd = random.Random(seed)
    out = []
    for _ in range(n):
        x, y = rnd.uniform(0, W), rnd.uniform(0, top) ** 1.08
        r = rnd.choice([0.7, 0.9, 1.1, 1.4, 1.8])
        out.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="{r}" fill="#dfe8ff" opacity="{rnd.uniform(0.15, 0.7):.2f}"/>')
    return ''.join(out)


def globe_lines(cx, cy, r, opacity=0.06):
    out = [f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="#9fc4ff" stroke-width="1.5" opacity="{opacity}"/>']
    for k in range(1, 6):
        rx = r * abs(__import__('math').cos(k * 3.14159 / 12))
        out.append(f'<ellipse cx="{cx}" cy="{cy}" rx="{rx:.0f}" ry="{r}" fill="none" stroke="#9fc4ff" '
                   f'stroke-width="1.2" opacity="{opacity}"/>')
        ry = r * abs(__import__('math').cos(k * 3.14159 / 12))
        out.append(f'<ellipse cx="{cx}" cy="{cy}" rx="{r}" ry="{ry:.0f}" fill="none" stroke="#9fc4ff" '
                   f'stroke-width="1.2" opacity="{opacity * 0.8}"/>')
    return ''.join(out)


def horizon(top_y, glow=1.0):
    r = 4200
    cy = top_y + r
    return f"""
      <circle cx="{W / 2}" cy="{cy}" r="{r + 40}" fill="none" stroke="url(#ages)" stroke-width="70"
              opacity="{0.35 * glow}" filter="url(#bigglow)"/>
      <circle cx="{W / 2}" cy="{cy}" r="{r}" fill="url(#planet)"/>
      <circle cx="{W / 2}" cy="{cy}" r="{r}" fill="none" stroke="url(#ages)" stroke-width="3" opacity="{0.9 * glow}"/>"""


def backdrop(tint=None, horizon_y=1300, glow=1.0):
    return (f'<rect width="{W}" height="{H}" fill="url(#sky)"/>' + stars() +
            f'<rect width="{W}" height="{H}" filter="url(#clouds)" opacity="0.55"/>' +
            globe_lines(W / 2, 640, 620) + horizon(horizon_y, glow))


def side_frame():
    """thin glowing rails that frame the 4:3 control area"""
    return (f'<rect x="{L - 2}" y="60" width="2" height="{H - 120}" fill="url(#agesV)" opacity="0.55"/>'
            f'<rect x="{R}" y="60" width="2" height="{H - 120}" fill="url(#agesV)" opacity="0.55"/>'
            f'<rect x="{L}" y="0" width="{R - L}" height="{H}" fill="#050912" opacity="0.38"/>')


def vertical_timeline(cur, x=160, y0=150, y1=1290):
    step = (y1 - y0) / 13
    out = [f'<line x1="{x}" y1="{y0}" x2="{x}" y2="{y1}" stroke="url(#agesUV)" stroke-width="3" opacity="0.85"/>']
    for i in range(14):
        y = y1 - i * step                      # past at the bottom, future at the top
        c = era_color(i)
        if i == cur:
            out.append(f'<circle cx="{x}" cy="{y:.0f}" r="44" fill="{c}" opacity="0.35" filter="url(#bigglow)"/>')
            out.append(f'<circle cx="{x}" cy="{y:.0f}" r="34" fill="#0b1424" stroke="{c}" stroke-width="3.5"/>')
            out.append(icon(i, x, y, 40, c, 3.2))
        else:
            out.append(f'<circle cx="{x}" cy="{y:.0f}" r="22" fill="#0b1424" stroke="{c}" stroke-width="2" opacity="0.9"/>')
            out.append(icon(i, x, y, 26, c, 2.4, 0.75))
        out.append(f'<text x="{x + 44}" y="{y + 6:.0f}" font-family="Josefin" font-size="17" font-weight="600" '
                   f'letter-spacing="2" fill="{c}" opacity="{1 if i == cur else 0.45}">{i + 1:02d}</text>')
    return ''.join(out)


def era_plate(cur, cx=None):
    cx = W - 160 if cx is None else cx
    c = era_color(cur)
    name = PLATE[cur]
    return f"""
      <circle cx="{cx}" cy="300" r="120" fill="{c}" opacity="0.18" filter="url(#bigglow)"/>
      <circle cx="{cx}" cy="300" r="92" fill="#0b1424" stroke="{c}" stroke-width="3"/>
      <circle cx="{cx}" cy="300" r="80" fill="none" stroke="{c}" stroke-width="1" opacity="0.5"/>
      {icon(cur, cx, 300, 104, c, 3.6)}
      <text x="{cx}" y="455" text-anchor="middle" font-family="Josefin" font-size="20" font-weight="600"
            letter-spacing="6" fill="#9fb0c8">AGE {cur + 1:02d} / 14</text>
      <text transform="translate({cx + 18},{520}) rotate(90)" font-family="Cinzel" font-weight="700"
            font-size="64" letter-spacing="10" fill="{c}" filter="url(#glow)">{name}</text>"""


def medallion(era, x, y, label):
    c = era_color(era)
    return (f'<circle cx="{x}" cy="{y}" r="210" fill="{c}" opacity="0.10" filter="url(#bigglow)"/>'
            f'<circle cx="{x}" cy="{y}" r="170" fill="#08101d" opacity="0.6" stroke="{c}" stroke-width="2.5"/>'
            f'<circle cx="{x}" cy="{y}" r="150" fill="none" stroke="{c}" stroke-width="1" opacity="0.45" '
            f'stroke-dasharray="4 10"/>' + icon(era, x, y - 10, 170, c, 4.5, 0.85) +
            f'<text x="{x}" y="{y + 250}" text-anchor="middle" font-family="Josefin" font-weight="600" '
            f'font-size="24" letter-spacing="12" fill="{c}" opacity="0.8">{label}</text>')


def title(y=150, size=150, sub=True):
    out = (f'<text x="{W / 2}" y="{y}" text-anchor="middle" font-family="Cinzel" font-weight="800" '
           f'font-size="{size}" letter-spacing="{size * 0.12:.0f}" fill="#f0c16a" opacity="0.35" '
           f'filter="url(#bigglow)">EMPIRE EARTH</text>'
           f'<text x="{W / 2}" y="{y}" text-anchor="middle" font-family="Cinzel" font-weight="800" '
           f'font-size="{size}" letter-spacing="{size * 0.12:.0f}" fill="url(#gold)" stroke="#3a2408" '
           f'stroke-width="1.5">EMPIRE EARTH</text>')
    if sub:
        # Empire Earth Re-Vision: the name in the colours of the age timeline
        rs, ty = size * 0.235, y + size * 0.42
        out += (f'<text x="{W / 2}" y="{ty:.0f}" text-anchor="middle" font-family="Josefin" font-weight="700" '
                f'font-size="{rs:.0f}" letter-spacing="{rs * 0.62:.0f}" fill="url(#ages)" opacity="0.35" filter="url(#glow)">RE-VISION</text>'
                f'<text x="{W / 2}" y="{ty:.0f}" text-anchor="middle" font-family="Josefin" font-weight="700" '
                f'font-size="{rs:.0f}" letter-spacing="{rs * 0.62:.0f}" fill="url(#ages)">RE-VISION</text>')   # 3.4: no tagline
    return out


def horizontal_timeline(y=322, x0=330, x1=2230, labels=True):
    x0, x1 = x0 + X0(), x1 + X0()
    step = (x1 - x0) / 13
    out = [f'<line x1="{x0}" y1="{y}" x2="{x1}" y2="{y}" stroke="url(#agesUH)" stroke-width="3"/>',
           f'<line x1="{x0}" y1="{y}" x2="{x1}" y2="{y}" stroke="url(#agesUH)" stroke-width="12" opacity="0.18"/>']
    for i in range(14):
        x = x0 + i * step
        c = era_color(i)
        out.append(f'<circle cx="{x:.0f}" cy="{y}" r="25" fill="#0b1424" stroke="{c}" stroke-width="2.5"/>')
        out.append(icon(i, x, y, 30, c, 2.6))
        if labels:
            out.append(f'<text x="{x:.0f}" y="{y + 52}" text-anchor="middle" font-family="Josefin" font-size="15" '
                       f'font-weight="600" letter-spacing="1.5" fill="{c}" opacity="0.8">'
                       f'{SHORT[i]}</text>')
    return ''.join(out)


def panel(x, y, w, h, fill='#0a1322', op=0.82, stroke='url(#ages)', r=10):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" opacity="{op}"/>'
            f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="none" stroke="{stroke}" '
            f'stroke-width="2" opacity="0.8"/>')


def cx(v):
    return L + v * (R - L)


def cy(v):
    return v * H


CIV_SQUEEZE = 0.88          # the Civilization Builder uses more of the 16:9 width (see build_mod.py)


def cxw(v):
    return (0.5 + (v - 0.5) * CIV_SQUEEZE) * W


def civbuilder_panels():
    """Panels where the Civilization Builder draws its controls (positions from dbuicontrols).
    The bonus lists are drawn by the engine with fixed black text and blue costs, so the list
    areas are light 'parchment glass' to keep that text readable."""
    def rect(x0, y0, x1, y1, fill, op=1.0, rx=0, stroke=None):
        s = (f'<rect x="{cxw(x0):.0f}" y="{cy(y0):.0f}" width="{cxw(x1) - cxw(x0):.0f}" height="{cy(y1) - cy(y0):.0f}" '
             f'rx="{rx}" fill="{fill}" opacity="{op}"/>')
        if stroke:
            s += (f'<rect x="{cxw(x0):.0f}" y="{cy(y0):.0f}" width="{cxw(x1) - cxw(x0):.0f}" '
                  f'height="{cy(y1) - cy(y0):.0f}" rx="{rx}" fill="none" stroke="{stroke}" stroke-width="2"/>')
        return s
    out = [rect(0.27, 0.105, 0.75, 0.172, '#0a1322', 0.85, 14, 'url(#ages)'),           # title bar + new-civ button
           rect(0.14, 0.188, 0.495, 0.865, '#0a1322', 0.85, 10, 'url(#ages)'),          # purchased frame
           rect(0.495, 0.188, 0.855, 0.865, '#0a1322', 0.85, 10, 'url(#ages)'),         # available frame
           rect(0.29, 0.872, 0.72, 0.988, '#0a1322', 0.85, 16, 'url(#ages)')]           # button tray
    for x0, x1, c0 in ((0.162, 0.492, 0.384), (0.498, 0.85, 0.738)):
        if os.environ.get('EE2K_CIV_LIGHT') == '1':           # for renderers without the light text
            out.append(rect(x0, 0.238, x1, 0.787, '#ece5d3'))                           # light list area
            out.append(rect(c0, 0.238, x1, 0.787, '#d9cfb6'))                           # cost column
            out.append(rect(x0, 0.238, x1, 0.243, '#b89a5a'))                           # top hairline
            out.append(rect(x0, 0.782, x1, 0.787, '#b89a5a'))
            continue
        # v2.7.2: dark list areas like the rest of the HUD look (they were light parchment because
        # the engine writes the rows in black; the EE2K Renderer now lightens dark text on dark panels)
        out.append(rect(x0, 0.238, x1, 0.787, '#0b1628', 0.92))                         # list area
        out.append(rect(c0, 0.238, x1, 0.787, '#10203a', 0.92))                         # cost column
        out.append(rect(x0, 0.238, x1, 0.2405, HUD_LINE, 0.8))                          # top hairline
        out.append(rect(x0, 0.7845, x1, 0.787, HUD_LINE, 0.8))
        out.append(rect(c0, 0.2405, c0 + 0.0008, 0.7845, HUD_LINE, 0.35))               # column divider
    return ''.join(out)


SCREENS = {
    # atlas key                    kind         epoch
    'textures\\mainmenuback':      ('main', None),
    'textures\\splash':            ('splash', None),
    'textures\\singleplayer':      ('screen', 1),
    'textures\\civbuilder_back':   ('civ', 3),
    'textures\\formback':          ('screen', 5),
    'textures\\gametools':         ('screen', 6),
    'textures\\multiplayer':       ('screen', 7),
    'textures\\gamesettings':      ('screen', 8),
    'textures\\eebackground':      ('dialog', None),
    'textures\\camped':            ('screen', 12),
    'textures\\post game victory': ('victory', 13),
    'textures\\post game defeat':  ('defeat', 10),
}


def svg_for(key):
    kind, era = SCREENS[key]
    if kind == 'main':
        body = (backdrop(horizon_y=1335) + title() +   # 3.5.1: no age timeline strip
                medallion(0, 560 + X0(), 860, 'THE PAST') + medallion(13, 2000 + X0(), 860, 'THE FUTURE'))
    elif kind == 'dialog':
        # in-game options dialog: the whole 2560x1440 art is shrunk into the dialog box, so keep it
        # calm: night-blue glass, faint globe lines and a soft timeline-coloured horizon glow
        body = (f'<rect width="{W}" height="{H}" fill="url(#sky)"/>' + stars(140, seed=9) +
                globe_lines(W / 2, H / 2, 560, 0.08) +
                f'<rect x="0" y="{H - 220}" width="{W}" height="220" fill="url(#ages)" opacity="0.10" filter="url(#bigglow)"/>' +
                f'<rect x="0" y="{H - 8}" width="{W}" height="8" fill="url(#ages)" opacity="0.7"/>' +
                f'<rect x="0" y="0" width="{W}" height="8" fill="url(#ages)" opacity="0.7"/>')
    elif kind == 'lobby':
        body = (backdrop(horizon_y=1335) + title(y=150, size=120, sub=False) +
                f'<text x="{W / 2}" y="215" text-anchor="middle" font-family="Josefin" font-weight="600" '
                f'font-size="30" letter-spacing="14" fill="#b8c7dc">MULTIPLAYER</text>')
    elif kind == 'tile':
        body = f'<rect width="{W}" height="{H}" fill="#0a1222"/>' + stars(40, seed=4, top=H)
    elif kind == 'splash':
        body = backdrop(horizon_y=1060, glow=1.3) + title(y=560, size=190)
    else:
        tint = {'victory': '#2a2410', 'defeat': '#2a0f12'}.get(kind)
        if kind == 'civ':           # wide layout: no side rails, small epoch tag in the corner
            c = era_color(era)
            body = (backdrop(horizon_y=1360, glow=0.7) + civbuilder_panels() +
                    f'<text x="{W - 60}" y="80" text-anchor="end" font-family="Cinzel" font-weight="700" font-size="40" '
                    f'letter-spacing="8" fill="{c}">CIVILIZATION BUILDER</text>' +
                    icon(era, W - 60 - 700, 66, 44, c, 3))
        else:
            body = backdrop(tint=tint, horizon_y=1360, glow=0.7) + side_frame() + era_plate(era)   # 3.5.1: no age timeline column
        if kind in ('victory', 'defeat'):
            word, col = ('VICTORY', '#f3c96f') if kind == 'victory' else ('DEFEAT', '#e0564f')
            body += (f'<text x="{W / 2}" y="{H - 70}" text-anchor="middle" font-family="Cinzel" font-weight="800" '
                     f'font-size="90" letter-spacing="40" fill="{col}" opacity="0.16">{word}</text>')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">'
            f'{defs((("#2a2410" if kind == "victory" else "#2a0f12") if kind in ("victory", "defeat") else None))}'
            f'{body}</svg>')


def button_svg(accent_a='#e8a048', accent_b='#58d4c4'):
    """256x256 atlas: normal state rows 0-81, active state rows 85-168 (same layout as the original)"""
    def plate(y0, active):
        fill = '#1d3350' if active else '#0b1526'
        op = 0.9 if active else 0.74
        sw = 3 if active else 2
        glow = (f'<rect x="4" y="{y0 + 6}" width="242" height="66" rx="12" fill="none" stroke="url(#bg)" '
                f'stroke-width="6" opacity="0.45" filter="url(#bl)"/>' if active else '')
        return (f'{glow}<rect x="4" y="{y0 + 6}" width="242" height="66" rx="12" fill="{fill}" opacity="{op}"/>'
                f'<rect x="5" y="{y0 + 7}" width="240" height="64" rx="11" fill="none" stroke="url(#bg)" stroke-width="{sw}"/>'
                f'<line x1="22" y1="{y0 + 12}" x2="228" y2="{y0 + 12}" stroke="#ffffff" stroke-width="1.5" opacity="0.10"/>'
                f'<path d="M14 {y0 + 39} l7 -7 l7 7 l-7 7 Z" fill="{accent_a}"/>'
                f'<path d="M222 {y0 + 39} l7 -7 l7 7 l-7 7 Z" fill="{accent_b}"/>')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256">'
            f'<defs><linearGradient id="bg" x1="0" x2="1"><stop offset="0" stop-color="{accent_a}"/>'
            f'<stop offset="0.5" stop-color="#e9d39a"/><stop offset="1" stop-color="{accent_b}"/></linearGradient>'
            f'<filter id="bl"><feGaussianBlur stdDeviation="3"/></filter></defs>'
            f'{plate(0, False)}{plate(85, True)}</svg>')


HUD_LINE = '#5dc8d2'                       # the in-game HUD's cyan trim (v2.7.1 dialogs and frames)


def dialog_button_svg():
    """Plain stretch-friendly plate for the engine's 'type 1' text buttons (dialogs, setup, settings).
    256x256: normal state y 0..64, pressed/active state y 128..192. No end caps, so it can be
    stretched to any width without distortion. v2.7.1: the in-game HUD's look - navy glass with
    one thin cyan line (it was a gold-to-teal line)."""
    def plate(y0, active):
        glow = (f'<rect x="2" y="{y0 + 2}" width="252" height="60" rx="8" fill="none" stroke="{HUD_LINE}" '
                f'stroke-width="5" opacity="0.45" filter="url(#bl)"/>' if active else '')
        return (f'{glow}<rect x="2" y="{y0 + 2}" width="252" height="60" rx="8" fill="url(#{"pa" if active else "pn"})" opacity="0.95"/>'
                f'<rect x="3" y="{y0 + 3}" width="250" height="58" rx="7" fill="none" stroke="{HUD_LINE}" '
                f'stroke-width="{2.5 if active else 1.6}" opacity="{1 if active else 0.85}"/>'
                f'<line x1="12" y1="{y0 + 8}" x2="244" y2="{y0 + 8}" stroke="#ffffff" stroke-width="1.2" opacity="0.10"/>')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256">'
            f'<defs><linearGradient id="pn" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#14233c"/>'
            f'<stop offset="1" stop-color="#0a1222"/></linearGradient>'
            f'<linearGradient id="pa" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#21405f"/>'
            f'<stop offset="1" stop-color="#132741"/></linearGradient>'
            f'<filter id="bl"><feGaussianBlur stdDeviation="2.5"/></filter></defs>'
            f'{plate(0, False)}{plate(128, True)}</svg>')


def frame_png(path):
    """v2.7.1: the frame of the in-game menu and the engine's dialogs (it replaces the gold
    'EEGenericBack_Gold' border). Same 64x64 layout as the original: corner piece at the top left
    (the engine turns it for the other corners), a small node, and the edge strip in columns 57..63
    (laid along every side). Every band is a navy rail with the HUD's cyan line in its middle, the
    corners meet in a mitre with a small diamond node, like the HUD's dividers."""
    from PIL import Image, ImageDraw
    k = 8                                       # drawn 8x larger, then reduced (smooth edges)
    big = Image.new('RGBA', (64 * k, 64 * k), (0, 0, 0, 0))
    line = tuple(int(HUD_LINE[i:i + 2], 16) for i in (1, 3, 5))
    prof = [(4, 7, 13, 255), (13, 24, 48, 255), None, line + (255,), None, (13, 24, 48, 255), (4, 7, 13, 255)]
    glow = tuple(round(0.22 * a + 0.78 * b) for a, b in zip(line, (13, 24, 48))) + (255,)
    prof = [p or glow for p in prof]
    px = big.load()
    W = 64 * k
    for Y in range(W):
        for X in range(W):
            x, y = X / k, Y / k
            idx = None
            if x >= 57:                         # edge strip (profile across x)
                idx = int(x - 57)
            elif x < 7 and y < 7:               # corner: mitred join
                idx = int(min(x, y))
            elif 49 <= x < 56 and y < 7:        # v2.7.2: the small corner (thin frames), also mitred
                idx = int(min(x - 49, y))
            elif 56 <= x < 57:                  # gap between the small corner and the strip
                idx = None
            elif y < 7 and x < 49:              # top band of the corner piece
                idx = int(y)
            elif x < 7:                         # left band of the corner piece
                idx = int(x)
            if idx is not None and 0 <= idx < 7:
                px[X, Y] = prof[idx]
    d = ImageDraw.Draw(big)

    def diamond(cx, cy, r, fill, outline=None, width=0):
        pts = [(cx * k, (cy - r) * k), ((cx + r) * k, cy * k), (cx * k, (cy + r) * k), ((cx - r) * k, cy * k)]
        d.polygon(pts, fill=fill, outline=outline, width=width)
    diamond(3.5, 3.5, 3.4, (4, 7, 13, 255))
    diamond(3.5, 3.5, 2.4, line + (255,))
    diamond(39.5, 9.5, 6, (11, 20, 36, 255), line + (255,), k // 2)  # the spare node
    diamond(39.5, 9.5, 3, line + (255,))
    diamond(52.5, 3.5, 3.0, (4, 7, 13, 255))
    diamond(52.5, 3.5, 2.0, line + (255,))
    big.resize((64, 64), Image.LANCZOS).save(path)
    return path


UIC_CELLS = {
    # (column, row) of a 20x20 cell in UIControls: (kind, dimmed). The dimmed twin of each pair is
    # the darker one in the original (pressed / disabled).
    (0, 0): ('check_on', 0), (1, 0): ('check_on', 1), (2, 0): ('check_off', 0), (3, 0): ('check_off', 1),
    (4, 0): ('radio_on', 0), (5, 0): ('radio_on', 1), (0, 1): ('radio_off', 0), (1, 1): ('radio_off', 1),
    (2, 1): ('up', 0), (3, 1): ('up', 1), (4, 1): ('down', 1), (5, 1): ('down', 0),
    (0, 2): ('right', 0), (1, 2): ('right', 1), (2, 2): ('left', 1), (3, 2): ('left', 0),
    (4, 2): ('thumb', 0), (0, 3): ('cross', 0), (1, 3): ('cross', 1), (2, 3): ('sort', 0), (3, 3): ('sort', 1),
}


def uicontrols_svg(scale=2):
    """v2.7.2: check boxes, radio buttons, scroll arrows, the slider / scroll thumb and the sort
    button of every menu screen ('textures\\UIControls'), in the HUD's navy and cyan. Drawn at
    twice the original size (same cell layout); the cells that are not listed (white blocks the
    engine uses for flat fills) are copied from the original by the build."""
    s = 20 * scale
    dim_line = '#3f8f99'
    out = []
    for (c, r), (kind, dim) in UIC_CELLS.items():
        ln = dim_line if dim else HUD_LINE
        g = [f'<g transform="translate({c * s} {r * s}) scale({scale})">']
        glow = f'filter="url(#gl)" opacity="{0.35 if dim else 0.6}"'
        if kind in ('check_on', 'check_off', 'cross'):
            g.append(f'<rect x="2.6" y="2.6" width="14.8" height="14.8" rx="2.6" fill="url(#pn)" stroke="{ln}" stroke-width="1.3"/>')
            if kind == 'check_on':
                p = 'M5.6 10.3 L8.7 13.4 L14.6 6.7'
                g.append(f'<path d="{p}" fill="none" stroke="{ln}" stroke-width="3.6" stroke-linecap="round" '
                         f'stroke-linejoin="round" {glow}/>')
                g.append(f'<path d="{p}" fill="none" stroke="{"#9fe6ec" if not dim else ln}" stroke-width="2.2" '
                         f'stroke-linecap="round" stroke-linejoin="round"/>')
            elif kind == 'cross':
                col = '#c8604a' if dim else '#ff7a5a'
                g.append(f'<path d="M6.4 6.4 L13.6 13.6 M13.6 6.4 L6.4 13.6" stroke="{col}" stroke-width="2.2" stroke-linecap="round"/>')
        elif kind in ('radio_on', 'radio_off'):
            g.append(f'<circle cx="10" cy="10" r="7.3" fill="url(#pn)" stroke="{ln}" stroke-width="1.3"/>')
            if kind == 'radio_on':
                g.append(f'<circle cx="10" cy="10" r="4.4" fill="{ln}" {glow}/>')
                g.append(f'<circle cx="10" cy="10" r="3.2" fill="{"#9fe6ec" if not dim else ln}"/>')
        elif kind in ('up', 'down', 'left', 'right'):
            rot = {'up': 0, 'right': 90, 'down': 180, 'left': 270}[kind]
            g.append(f'<rect x="1.2" y="1.2" width="17.6" height="17.6" rx="3" fill="url(#pn)" stroke="{ln}" stroke-width="1.2"/>')
            g.append(f'<path d="M10 5.6 L14.8 12.8 L5.2 12.8 Z" fill="{ln}" transform="rotate({rot} 10 10)"/>')
        elif kind == 'thumb':
            g.append(f'<path d="M10 1.4 L18.6 10 L10 18.6 L1.4 10 Z" fill="url(#pn)" stroke="{ln}" stroke-width="1.3" stroke-linejoin="round"/>')
            g.append(f'<path d="M10 5.8 L14.2 10 L10 14.2 L5.8 10 Z" fill="{ln}" {glow}/>')
            g.append(f'<path d="M10 6.6 L13.4 10 L10 13.4 L6.6 10 Z" fill="#9fe6ec"/>')
        elif kind == 'sort':
            g.append(f'<rect x="1.2" y="1.2" width="17.6" height="17.6" rx="3" fill="url(#pn)" stroke="{ln}" stroke-width="1.2"/>')
            g.append(f'<text x="7" y="9" text-anchor="middle" font-family="DejaVu Sans" font-weight="700" font-size="6.6" fill="{ln}">A</text>')
            g.append(f'<text x="7" y="16.2" text-anchor="middle" font-family="DejaVu Sans" font-weight="700" font-size="6.6" fill="{ln}">Z</text>')
            g.append(f'<path d="M14 4 L14 13" stroke="{ln}" stroke-width="1.4"/><path d="M11.4 12 L16.6 12 L14 16 Z" fill="{ln}"/>')
        g.append('</g>')
        out.append(''.join(g))
    w = 128 * scale
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{w}">'
            f'<defs><linearGradient id="pn" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#1a2d4a"/>'
            f'<stop offset="1" stop-color="#0a1424"/></linearGradient>'
            f'<filter id="gl" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="0.9"/></filter></defs>'
            f'{"".join(out)}</svg>')


def render_all(out_dir, keys=None):
    os.makedirs(out_dir, exist_ok=True)
    jobs = [(k, svg_for(k), (W, H)) for k in (keys or SCREENS)]
    jobs.append(('button', button_svg(), (256, 256)))
    jobs.append(('button_silver', button_svg('#7fb6d6', '#58d4c4'), (256, 256)))
    jobs.append(('dlgbutton', dialog_button_svg(), (256, 256)))
    jobs.append(('uicontrols', uicontrols_svg(), (256, 256)))
    from rv_icons import all_svgs as rv_svgs              # Re-Vision: the redrawn painted buttons
    for k, (svg, w, h) in rv_svgs().items():
        jobs.append((k, svg, (w, h)))
    def small_logo(w, h, size, sub):
        return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">{defs()}'
                f'<rect width="{w}" height="{h}" fill="#0a1222"/>'
                f'<rect x="0" y="{h - 3}" width="{w}" height="3" fill="url(#ages)"/>'
                f'<text x="{w / 2}" y="{h * 0.52}" text-anchor="middle" font-family="Cinzel" font-weight="800" '
                f'font-size="{size}" letter-spacing="{size * 0.1:.1f}" fill="url(#gold)">EMPIRE EARTH</text>'
                f'<text x="{w / 2}" y="{h * 0.84}" text-anchor="middle" font-family="Josefin" font-weight="600" '
                f'font-size="{size * 0.42:.1f}" letter-spacing="4" fill="#b8c7dc">{sub}</text></svg>')
    jobs.append(('lobby_logo', small_logo(166, 93, 16, 'MULTIPLAYER'), (166, 93)))
    jobs.append(('lobby_banner', small_logo(468, 60, 26, 'LAN AND DIRECT CONNECT PLAY'), (468, 60)))
    for key, kind in (('lobby_main', 'lobby'), ('lobby_panel', 'dialog'), ('lobby_tile', 'tile')):
        SCREENS[key] = (kind, None)
        jobs.append((key, svg_for(key), (W, H)))
    paths = {}
    with sync_playwright() as p:
        b = p.chromium.launch()
        pg = b.new_page()
        for key, svg, (w, h) in jobs:
            pg.set_viewport_size({'width': w, 'height': h})
            html = (f'<html><head><style>{_fonts()} html,body{{margin:0;background:transparent}}</style></head>'
                    f'<body>{svg}</body></html>')
            pg.set_content(html)
            pg.evaluate("Promise.all([document.fonts.load('700 40px Cinzel'), document.fonts.load('600 20px Josefin')])")
            pg.wait_for_timeout(150)
            name = key.split('\\')[-1].replace(' ', '_')
            path = os.path.join(out_dir, name + '.png')
            pg.screenshot(path=path, omit_background=True, clip={'x': 0, 'y': 0, 'width': w, 'height': h})
            paths[key] = path
        b.close()
    paths['frame'] = frame_png(os.path.join(out_dir, 'frame.png'))
    return paths


if __name__ == '__main__':
    import sys
    print(render_all(sys.argv[1] if len(sys.argv) > 1 else '/home/claude/work/theme/out'))
