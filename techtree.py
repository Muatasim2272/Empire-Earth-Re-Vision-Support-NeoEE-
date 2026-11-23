"""dbtechtree.dat: fixed records (DB Editor layout) each followed by 'Num of tech builders' object IDs."""
import struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from eedb import load_struct

F = load_struct('dbtechtree.dat')
NAMES = [f[0] for f in F]


def read(path):
    B = open(path, 'rb').read()
    o = 0
    groups = []
    while o < len(B):
        n = struct.unpack_from('<i', B, o)[0] + 1; o += 4      # the count is one less than the entries (DB Editor: adjustNumEntries)
        recs = []
        for _ in range(n):
            vals = []
            for name, size, typ in F:
                if typ in ('STRING', 'DYNAMIC_STRING'):
                    vals.append(B[o:o + size]); o += size
                elif typ == 'FLOAT':
                    vals.append(struct.unpack_from('<f', B, o)[0]); o += 4
                elif size == 1:
                    vals.append(struct.unpack_from('<b', B, o)[0]); o += 1
                else:
                    vals.append(struct.unpack_from('<i', B, o)[0]); o += 4
            nb = vals[-1]
            builders = list(struct.unpack_from('<%di' % nb, B, o)); o += 4 * nb
            recs.append([vals, builders])
        groups.append(recs)
    assert o == len(B), (o, len(B))
    return groups


def write(groups, path):
    out = bytearray()
    for recs in groups:
        out += struct.pack('<i', len(recs) - 1)
        for vals, builders in recs:
            vals = list(vals)
            vals[-1] = len(builders)
            for (name, size, typ), v in zip(F, vals):
                if typ in ('STRING', 'DYNAMIC_STRING'):
                    out += v
                elif typ == 'FLOAT':
                    out += struct.pack('<f', v)
                elif size == 1:
                    out += struct.pack('<b', v)
                else:
                    out += struct.pack('<i', v)
            out += struct.pack('<%di' % len(builders), *builders)
    open(path, 'wb').write(out)


def name(v):
    return v[0].split(b'\0', 1)[0].decode('latin-1')
