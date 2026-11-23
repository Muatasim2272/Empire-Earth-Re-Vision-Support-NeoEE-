"""Re-Vision 3.9 (#15): sharp building and command buttons for the renderer's texture replacement.

The HD texture pack leaves out the buttons that the interface database addresses by texel rectangles (the
buildings' portraits and buttons, the formation and stance buttons): a bigger file would break those
rectangles. The renderer can swap them without that problem: it keeps the game's own texture size and
only shows a 4x picture in its place (the game's coordinates are fractions of the texture). This writes
those pictures to EE2K/hd/<key>.rvt, where key is the renderer's hash of the game's own texture (its size
and the top 4 bits of each colour, so 16-, 24- and 32-bit copies of the same picture give the same key).

.rvt: 'RVT1', width, height (uint32), then width*height BGRA bytes.
usage: gen_hdicons.py <out dir>"""
import os, sys, struct, io
import numpy as np, cv2
from PIL import Image

sys.path.insert(0, '/home/claude/work')
from sst import read_sst  # noqa: E402

TEX = '/home/claude/game/unpacked/data.ssa.decompressed/textures'
HD = '/home/claude/work/pkg/Empire-Earth-Re-Vision/files-hd/Data/Textures'
SR = '/home/claude/tools/sr'


def key(img):
    """the renderer's hash (dd_main.c hd_key): FNV-1a over w, h and r>>4, g>>4, b>>4 of each pixel"""
    a = np.asarray(img.convert('RGB'), dtype=np.uint8)
    h, w = a.shape[:2]
    v = 2166136261
    def mix(x):
        nonlocal v
        v = ((v ^ x) * 16777619) & 0xffffffff
    mix(w); mix(h)
    q = (a >> 4).reshape(-1, 3)
    # (the same loop as the renderer, written with numpy in chunks for speed)
    for r, g, b in q.tolist():
        mix(r); mix(g); mix(b)
    return v


_m = None
def edsr4(rgb):
    global _m
    if _m is None:
        _m = cv2.dnn_superres.DnnSuperResImpl_create()
        _m.readModel(f'{SR}/EDSR_x4.pb')
        _m.setModel('edsr', 4)
    bgr = cv2.cvtColor(np.asarray(rgb), cv2.COLOR_RGB2BGR)
    pad = 4                                                 # edge padding against border artefacts
    bgr = cv2.copyMakeBorder(bgr, pad, pad, pad, pad, cv2.BORDER_REPLICATE)
    up = _m.upsample(bgr)[4 * pad:-4 * pad, 4 * pad:-4 * pad]
    return up


def level0(path):
    h, body = read_sst(path)
    return Image.open(io.BytesIO(body))


def main(out):
    os.makedirs(out, exist_ok=True)
    have = set(os.listdir(HD)) if os.path.isdir(HD) else set()
    names = sorted(n for n in os.listdir(TEX) if n.startswith(('but_', 'act_', 'button_')) and n not in have)
    n = 0
    for name in names:
        try:
            img = level0(f'{TEX}/{name}')
        except Exception as e:
            print('skip', name, e); continue
        if img.width > 128 or img.height > 128:
            print('skip (large)', name, img.size); continue
        rgba = img.convert('RGBA')
        up = edsr4(rgba.convert('RGB'))
        alpha = np.asarray(rgba.split()[3].resize((img.width * 4, img.height * 4), Image.LANCZOS))
        bgra = np.dstack([up, alpha]).astype(np.uint8)
        k = key(img)
        with open(f'{out}/{k:08x}.rvt', 'wb') as f:
            f.write(b'RVT1' + struct.pack('<II', bgra.shape[1], bgra.shape[0]) + bgra.tobytes())
        print(f'{k:08x}  {name}  {img.size} -> {bgra.shape[1]}x{bgra.shape[0]}  {img.mode}')
        n += 1
    print(n, 'pictures')


if __name__ == '__main__':
    main(sys.argv[1])
