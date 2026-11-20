"""Write Empire Earth SST textures (15-byte header + uncompressed TGA) and tile big images."""
import os
import struct
from PIL import Image

TILE = 256


def tga_bytes(img: Image.Image):
    """Uncompressed true-colour TGA, bottom-left origin (same layout as the game's own tiles)."""
    has_alpha = img.mode == 'RGBA'
    img = img.convert('RGBA' if has_alpha else 'RGB')
    w, h = img.size
    bpp = 32 if has_alpha else 24
    hdr = struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, w, h, bpp, 8 if has_alpha else 0)
    flipped = img.transpose(Image.FLIP_TOP_BOTTOM)
    raw = flipped.tobytes('raw', 'BGRA' if has_alpha else 'BGR')
    return hdr + raw


def write_sst(path, img: Image.Image):
    w, h = img.size
    header = bytes([0, 1, 1]) + b'\0\0\0' + struct.pack('<II', w, h) + b'\0'
    with open(path, 'wb') as f:
        f.write(header + tga_bytes(img))


def write_tiles(img: Image.Image, outdir, name):
    """Split img into 256px tiles named name_<row>_<col>.sst. Returns (cols, rows)."""
    cols = -(-img.width // TILE)
    rows = -(-img.height // TILE)
    canvas = Image.new(img.mode, (cols * TILE, rows * TILE))
    canvas.paste(img, (0, 0))
    os.makedirs(outdir, exist_ok=True)
    for r in range(rows):
        for c in range(cols):
            tile = canvas.crop((c * TILE, r * TILE, (c + 1) * TILE, (r + 1) * TILE))
            write_sst(os.path.join(outdir, f'{name}_{r + 1}_{c + 1}.sst'), tile)
    return cols, rows
