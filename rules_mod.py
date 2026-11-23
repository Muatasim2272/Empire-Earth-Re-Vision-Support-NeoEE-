#!/usr/bin/env python3
"""Re-Vision rules (3.5): the German campaign's Engineer in random maps and multiplayer.

The Engineer (tech 10016, unit 'x10 Engineer') is already in the Barracks' build list; the game
hides it outside scenarios with the tech's 'Only in scenario' flag. The same holds for the two
structures only the Engineer builds, Barbed Wire (10011) and the Pillbox (10019). This writes a
dbtechtree.dat with:
  - the three techs available outside scenarios,
  - the Engineer trainable from the World War I Age to the end (the campaign stops at Modern),
  - a price for the Pillbox (free in the campaign): 100 stone + 30 iron, 45 s
    (a WWI Guard Tower costs 175 stone, 150 s, and has three times its hit points).
usage: rules_mod.py <original dbtechtree.dat> <output dbtechtree.dat>
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import techtree as tt  # noqa: E402

src, dst = sys.argv[1], sys.argv[2]
g = tt.read(src)
N = tt.NAMES
I = {k: N.index(k) for k in ('ID', 'Ending epoch', 'Only in scenario', 'Stone cost', 'Iron cost', 'Build time')}
done = set()
for recs in g:
    for v, b in recs:
        tid = v[I['ID']]
        if tid not in (10016, 10011, 10019):
            continue
        v[I['Only in scenario']] = 0
        if tid == 10016:
            v[I['Ending epoch']] = 14
        if tid == 10019:
            v[I['Stone cost']] = 100
            v[I['Iron cost']] = 30
            v[I['Build time']] = 45000
        done.add(tid)
assert done == {10016, 10011, 10019}, done
tt.write(g, dst)
print('rules: Engineer, Barbed Wire and Pillbox available in random maps and multiplayer ->', dst)
