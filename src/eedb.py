"""Empire Earth .dat database reader/writer, driven by the DB Editor's .dats structure files.

File layout: one or more groups; each group = int32 count + count fixed-layout records (little endian).
"""
import struct

DATS = '/home/claude/tools/dbeditor/EEEditorData/Vanilla'


def load_common():
    common = {}
    for line in open(f'{DATS}/common.dats', encoding='latin-1'):
        if not line.strip() or line.startswith('#'):
            continue
        p = line.rstrip('\n').split('\t')
        key, size, typ = p[0], int(p[1]), p[2]
        name = p[4] if typ in ('LINK',) else p[3]
        common[key] = (size, typ, name)
    return common


def load_struct(fname):
    common = load_common()
    fields = []
    for line in open(f'{DATS}/{fname}s', encoding='latin-1'):
        if not line.strip() or line.startswith('#'):
            continue
        p = line.rstrip('\n').split('\t')
        if p[1].startswith('@'):
            size, typ, name = common[p[1][1:]]
            name = p[1][1:]
        else:
            size, typ = int(p[1]), p[2]
            name = p[4] if typ == 'LINK' else p[3]
        fields.append((name, size, typ))
    return fields


class DB:
    def __init__(self, path, fname=None):
        import os
        self.path = path
        self.fname = fname or os.path.basename(path)
        self.fields = load_struct(self.fname)
        self.groups = []  # list of list of records (list of values)
        self._read()

    def _read(self):
        b = open(self.path, 'rb').read()
        o = 0
        while o < len(b):
            n = struct.unpack_from('<i', b, o)[0]; o += 4
            recs = []
            for _ in range(n):
                vals = []
                for name, size, typ in self.fields:
                    if typ in ('STRING', 'DYNAMIC_STRING'):
                        vals.append(b[o:o + size]); o += size
                    elif typ == 'FLOAT':
                        vals.append(struct.unpack_from('<f', b, o)[0]); o += 4
                    elif size == 1:
                        vals.append(struct.unpack_from('<b', b, o)[0]); o += 1
                    else:
                        vals.append(struct.unpack_from('<i', b, o)[0]); o += 4
                recs.append(vals)
            self.groups.append(recs)
        assert o == len(b), (o, len(b))

    def to_bytes(self):
        out = bytearray()
        for recs in self.groups:
            out += struct.pack('<i', len(recs))
            for vals in recs:
                for (name, size, typ), v in zip(self.fields, vals):
                    if typ in ('STRING', 'DYNAMIC_STRING'):
                        assert len(v) == size; out += v
                    elif typ == 'FLOAT':
                        out += struct.pack('<f', v)
                    elif size == 1:
                        out += struct.pack('<b', v)
                    else:
                        out += struct.pack('<i', v)
        return bytes(out)

    def save(self, path):
        open(path, 'wb').write(self.to_bytes())

    def idx(self, name, nth=0):
        hits = [i for i, f in enumerate(self.fields) if f[0] == name]
        return hits[nth]

    @staticmethod
    def s(v):
        return v.split(b'\0', 1)[0].decode('latin-1')

    @staticmethod
    def mk(text, size=100):
        b = text.encode('latin-1')
        return b + b'\0' * (size - len(b))

    def records(self):
        for recs in self.groups:
            for r in recs:
                yield r
