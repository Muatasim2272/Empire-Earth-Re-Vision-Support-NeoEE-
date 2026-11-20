#!/usr/bin/env python3
"""3.9: give finished interface sets (dbuifonts.dat + dbuicontrols.dat side by side) the larger
production-queue font (build_mod.queue_font). usage: queue_font.py <folder with dbui*.dat> ..."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import build_mod as bm  # noqa: E402
for d in sys.argv[1:]:
    f = bm.DB(os.path.join(d, 'dbuifonts.dat'))
    c = bm.DB(os.path.join(d, 'dbuicontrols.dat'))
    if bm.queue_font(f, c):
        f.save(os.path.join(d, 'dbuifonts.dat'))
        c.save(os.path.join(d, 'dbuicontrols.dat'))
    print(d)
