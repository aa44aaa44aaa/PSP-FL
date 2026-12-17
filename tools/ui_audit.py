#!/usr/bin/env python3
"""Measured UI checks on the PC-test screenshots (same idea as DS-FL's tests/ui_audit.py).
Every centred label is re-measured from the pixels: the ink must sit in the middle of its box
(<= 1 px difference left vs right). Overlaps and cut text come from the app's own logs."""
import sys, glob, os
from collections import Counter
from PIL import Image

d = sys.argv[1] if len(sys.argv) > 1 else "shots"
issues = []
for cf in sorted(glob.glob(d + "/*.centre.txt")):
    name = os.path.basename(cf)[:-11]
    png = d + "/" + name + ".png"
    if not os.path.exists(png): continue
    im = Image.open(png).convert("RGB"); px = im.load()
    for line in open(cf):
        p = line.rstrip("\n").split(" ", 4)
        if len(p) < 5: continue
        x, y, w, h = map(int, p[:4]); t = p[4]
        y0, y1 = max(0, y + 2), min(271, y + h - 3)
        x0, x1 = max(0, x), min(479, x + w - 1)
        if x1 <= x0 or y1 <= y0: continue
        bgs = {j: Counter(px[i, j] for i in range(x0, x1 + 1)).most_common(1)[0][0] for j in range(y0, y1 + 1)}
        diff = {(i, j): sum(abs(a - b) for a, b in zip(px[i, j], bgs[j])) for j in range(y0, y1 + 1) for i in range(x0, x1 + 1)}
        top = max(diff.values())
        if top < 90: continue
        xs = [k[0] for k, v in diff.items() if v > top * 0.2]
        if not xs: continue
        l, r = min(xs) - x0, x1 - max(xs)
        if abs(l - r) > 1: issues.append("%s: '%s' off centre (%d px left, %d px right)" % (name, t, l, r))
# Frames: every registered border / divider line must be one clean colour. Anything drawn
# over it (an icon poking out of a title bar, a box sitting on a line) shows up here.
broken = []
for ff in sorted(glob.glob(d + "/*.frames.txt")):
    name = os.path.basename(ff)[:-11]
    png = d + "/" + name + ".png"
    if not os.path.exists(png): continue
    px = Image.open(png).convert("RGB").load()
    seen = set()
    for line in open(ff):
        p = line.rstrip("\n").split(" ", 4)
        if len(p) < 5: continue
        x, y, w, h = map(int, p[:4])
        pts = [(i, j) for j in range(y, y + h) for i in range(x, x + w) if 0 <= i < 480 and 0 <= j < 272]
        if not pts: continue
        dom = Counter(px[q] for q in pts).most_common(1)[0][0]
        bad = [q for q in pts if sum(abs(a - b) for a, b in zip(px[q], dom)) > 60]
        if bad and (p[4], x, y) not in seen:
            seen.add((p[4], x, y))
            broken.append("%s: %s at %d,%d has %d foreign px, first at %d,%d" % (name, p[4], x, y, len(bad), bad[0][0], bad[0][1]))
place = open(d + "/place.txt").read().splitlines() if os.path.exists(d + "/place.txt") else []
ov = open(d + "/overlap.txt").read().splitlines() if os.path.exists(d + "/overlap.txt") else []
cut = open(d + "/cut.txt").read().splitlines() if os.path.exists(d + "/cut.txt") else []
shots = len(glob.glob(d + "/*.png"))
print("%d screens | overlaps: %d | cut / off-screen text: %d | off-centre labels: %d | broken frames: %d | misplaced parts: %d"
      % (shots, len(set(ov)), len(set(cut)), len(issues), len(broken), len(set(place))))
for k in broken: print("  FRAME " + k)
for k in sorted(set(place)): print("  PLACE " + k)
for k in sorted(set(ov)): print("  OVERLAP " + k)
for k in sorted(set(cut)): print("  CUT " + k)
for k in issues: print("  CENTRE " + k)
sys.exit(1 if (ov or cut or issues or broken or place) else 0)
