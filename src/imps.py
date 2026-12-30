import struct,sys
d=open(sys.argv[1],'rb').read()
pe=struct.unpack_from('<I',d,60)[0];n=struct.unpack_from('<H',d,pe+6)[0];o=struct.unpack_from('<H',d,pe+20)[0];B=struct.unpack_from('<I',d,pe+52)[0]
S=[struct.unpack_from('<IIII',d,pe+24+o+40*i+8) for i in range(n)]
off=lambda a:next((a-v+r for vs,v,rs,r in S if v<=a<v+max(vs,rs)),0)
s=lambda q:d[q:d.index(b'\0',q)].decode('latin1')
p=off(struct.unpack_from('<I',d,pe+24+104)[0])
while 1:
    il,_,_,nm,ft=struct.unpack_from('<IIIII',d,p)
    if not nm: break
    i=0
    while 1:
        t=struct.unpack_from('<I',d,off(il or ft)+4*i)[0]
        if not t: break
        print(hex(B+ft+4*i),s(off(nm)),('ord%d'%(t&0xffff)) if t>>31 else s(off(t)+2)); i+=1
    p+=20
