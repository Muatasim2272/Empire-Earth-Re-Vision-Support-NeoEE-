"""Minimal SST (Empire Earth texture) reader/writer: 15-byte header + TGA body (rev0/unk0)."""
import io, struct
from PIL import Image

def read_sst(path):
    b = open(path, 'rb').read()
    rev, nres, ntiles = b[0], b[1], b[2]
    xres, yres = struct.unpack('<II', b[6:14]); unk = b[14]
    body = b[15:]
    return dict(rev=rev, nres=nres, ntiles=ntiles, x=xres, y=yres, unk=unk), body

def sst_to_image(path):
    h, body = read_sst(path)
    if h['rev'] == 0 and h['unk'] == 0:
        return h, Image.open(io.BytesIO(body))
    if h['unk'] == 3:
        return h, Image.open(io.BytesIO(body))
    raise ValueError(f"unsupported SST {h}")

def stitch(texdir, prefix, rows, cols):
    tiles = [[sst_to_image(f"{texdir}/{prefix}_{r}_{c}.sst")[1].convert('RGBA') for c in range(1, cols+1)] for r in range(1, rows+1)]
    w = sum(t.width for t in tiles[0]); hgt = sum(row[0].height for row in tiles)
    out = Image.new('RGBA', (w, hgt)); y = 0
    for row in tiles:
        x = 0
        for t in row: out.paste(t, (x, y)); x += t.width
        y += row[0].height
    return out
