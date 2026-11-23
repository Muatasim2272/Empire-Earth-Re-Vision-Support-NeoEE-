import struct, sys, capstone
B=open('/home/claude/basegame/Empire Earth.exe','rb').read()
pe=struct.unpack_from('<I',B,0x3c)[0]; nsec=struct.unpack_from('<H',B,pe+6)[0]; opt=struct.unpack_from('<H',B,pe+20)[0]
BASE=struct.unpack_from('<I',B,pe+24+28)[0]
SECS=[]
for i in range(nsec):
    o=pe+24+opt+i*40; vs,va,rs,ra=struct.unpack_from('<IIII',B,o+8); SECS.append((B[o:o+8].rstrip(b'\0'),va,vs,ra,rs))
def off(v):
    for n,va,vs,ra,rs in SECS:
        if BASE+va<=v<BASE+va+rs: return v-BASE-va+ra
def va(o):
    for n,va_,vs,ra,rs in SECS:
        if ra<=o<ra+rs: return BASE+va_+o-ra
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def dis(a,n=60):
    o=off(a)
    for i,ins in enumerate(md.disasm(B[o:o+n*8],a)):
        if i>=n: break
        print(f'{ins.address:08x}  {ins.mnemonic:6s} {ins.op_str}')
def refs(v):
    pat=struct.pack('<I',v); j=-1; r=[]
    while True:
        j=B.find(pat,j+1)
        if j<0: return r
        r.append(va(j))
def cstr(v):
    o=off(v); return B[o:B.index(b'\0',o)].decode('latin-1') if o is not None else None
if __name__=='__main__':
    dis(int(sys.argv[1],16), int(sys.argv[2]) if len(sys.argv)>2 else 60)
