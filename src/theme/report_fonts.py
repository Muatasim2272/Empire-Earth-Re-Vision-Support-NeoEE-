"""report_fonts.py: the two fonts of the match report as fixed-weight TrueType files the renderer loads
privately (GDI), made from the theme's variable fonts. Both are SIL Open Font License fonts; the
instances get their own names (Josefin Sans has a Reserved Font Name), the copyright and licence
records stay. usage: report_fonts.py <out-folder>"""
import sys, os
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
JOBS = [('Cinzel.ttf', 800, 'RV Report Title', 'RVReportTitle.ttf'),
        ('JosefinSans.ttf', 700, 'RV Report Label', 'RVReportLabel.ttf')]
for src, wght, family, out in JOBS:
    f = TTFont(os.path.join(HERE, 'fonts', src))
    f = instancer.instantiateVariableFont(f, {'wght': wght}, updateFontNames=False)
    name = f['name']
    for rec in list(name.names):
        if rec.nameID in (16, 17, 21, 22, 25) or rec.nameID >= 256:
            name.removeNames(nameID=rec.nameID)
    ps = family.replace(' ', '')
    for nid, val in ((1, family), (2, 'Regular'), (3, ps + '-Regular'), (4, family), (6, ps + '-Regular')):
        name.setName(val, nid, 3, 1, 0x409)
        name.setName(val, nid, 1, 0, 0)
    f['OS/2'].usWeightClass = 400
    f['OS/2'].fsSelection = (f['OS/2'].fsSelection & ~0x61) | 0x40      # REGULAR
    f['head'].macStyle = 0
    if 'STAT' in f: del f['STAT']
    f.save(os.path.join(OUT, out))
    print(out, os.path.getsize(os.path.join(OUT, out)))
