import struct,sys
sys.path.insert(0,'/home/claude/work/re')
import eedis as g
N=open('/home/claude/neoee/Empire Earth.exe','rb').read()
pe=struct.unpack_from('<I',N,0x3c)[0]; n=struct.unpack_from('<H',N,pe+6)[0]; opt=struct.unpack_from('<H',N,pe+20)[0]
secs=[]
for i in range(n):
    o=pe+24+opt+i*40; vs,va,rs,ra=struct.unpack_from('<IIII',N,o+8); secs.append((N[o:o+8].rstrip(b'\0'),va,vs,ra,rs))
def noff(v):
    for nm,va,vs,ra,rs in secs:
        if 0x400000+va<=v<0x400000+va+rs: return v-0x400000-va+ra
def nb(v,k): o=noff(v); return N[o:o+k] if o is not None else None
def gb(v,k): o=g.off(v); return g.B[o:o+k] if o is not None else None
def ndis(a,cnt=30):
    o=noff(a)
    for i,ins in enumerate(g.md.disasm(N[o:o+cnt*8],a)):
        if i>=cnt: break
        print(f'{ins.address:08x}  {ins.mnemonic:6s} {ins.op_str}')
