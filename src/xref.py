import struct,re,sys
p=sys.argv[1]; d=open(p,'rb').read()
pe=struct.unpack_from('<I',d,60)[0];n=struct.unpack_from('<H',d,pe+6)[0];o=struct.unpack_from('<H',d,pe+20)[0];base=struct.unpack_from('<I',d,pe+52)[0]
secs=[struct.unpack_from('<IIII',d,pe+24+o+40*i+8) for i in range(n)]
def va(off):
    for vs,v,rs,r in secs:
        if r<=off<r+rs: return base+v+off-r
for s in sys.argv[2:]:
    for m in re.finditer(re.escape(s.encode()),d):
        st=m.start()
        while d[st-1]: st-=1
        a=va(st)
        if a: print(s,hex(a),[hex(va(x.start())) for x in re.finditer(re.escape(struct.pack('<I',a)),d) if va(x.start())])
