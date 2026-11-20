"""Re-Vision 3.5.1: the Setup's side banner (wizard.bmp, 164x314) without the "Age Timeline" name.
Keeps the top of the old banner (title, RE-VISION), clears the dot timeline and the feature lines,
and writes three plain lines about what the player gets."""
import sys
from PIL import Image, ImageDraw, ImageFont
import numpy as np

src, dst = sys.argv[1], sys.argv[2]
im = Image.open(src).convert('RGB')
a = np.array(im).astype(np.float32)
W, H = im.size
y0, y1 = 158, 244                       # dot timeline + the three old lines
edge = np.concatenate([a[:, :8], a[:, W - 8:]], axis=1)
for y in range(y0, y1):
    a[y, :] = np.median(edge[y], axis=0)
im = Image.fromarray(a.clip(0, 255).astype(np.uint8))

S = 4                                   # draw the text at 4x, then shrink: smooth small text
big = im.resize((W * S, H * S), Image.LANCZOS)
d = ImageDraw.Draw(big)
f = ImageFont.truetype('/home/claude/work/launcher/ee2k_ui.ttf', 11 * S)
lines = ['Sharp menus and HUD', 'up to 4K', 'Shadows, water, weather', 'Report after every match']
ys = [174, 187, 206, 225]
cols = [(214, 222, 233), (150, 165, 186), (214, 222, 233), (214, 222, 233)]
for t, y, c in zip(lines, ys, cols):
    w = d.textlength(t, font=f)
    d.text(((W * S - w) / 2, y * S), t, font=f, fill=c)
out = big.resize((W, H), Image.LANCZOS)
out.save(dst)
