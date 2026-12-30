# trasy.py [mapa...]: cesta kapitolou z navigacni site (.ds2aim) a udalosti mapy; vystup rozbor/trasy.txt + src/lua/instinct/coop_trasy.lua
import re,struct,heapq,sys,os,math,collections,glob
R='/mnt/nvme0n1p1/instinct-coop/rozbor/'
def edf(m):
    t='\n'+open(R+'edf/'+m+'.edf').read();E={}
    for b in re.split(r'\n(?=  entities\[")',t)[1:]:
        g=lambda p,d=None:(lambda x:x.group(1) if x else d)(re.search(p,b))
        nm=g(r'\n    name = "([^"]*)"');tm=re.search(r'tm = \{([^}]*)\}',b)
        v=[float(x) for x in re.findall(r'-?\d+\.\d+|-?\d+',tm.group(1))] if tm else []
        pos=v[12:15] if len(v)>=16 else v[9:12] if len(v)==12 else v[-3:]
        ev=[];evn=None
        i=b.find('events = {')
        if i>=0:
            for m2 in re.finditer(r'\n        (\w+) = \{|target = "([^"]*)",\s*command = "([^"]*)",\s*delay = [^\n]*\s*count = [^\n]*(?:\s*parameters = \{([^}]*)\})?',b[i:]):
                if m2.group(1):evn=m2.group(1)
                else:ev.append((evn,m2.group(2),m2.group(3),m2.group(4) or ''))
        E[nm]=dict(n=nm,c=g(r'classname = "([^"]*)"'),p=pos,ev=ev,b=b)
    return E
def sit(m):
    f=glob.glob(R+'aim/'+m+'.ds2aim');d=open(f[0],'rb').read();n=struct.unpack_from('<I',d,8)[0];P=[];N=[]
    for i in range(n):
        x,y,z,fl,*r=struct.unpack_from('<iiiB9i',d,12+49*i);P.append((x,y,z));N.append(r[:8])
    return P,N
if __name__=='__main__' and len(sys.argv)>1 and sys.argv[1]=='info':
    for f in sorted(glob.glob(R+'edf/*.edf')):
        m=os.path.basename(f)[:-4]
        if os.path.getsize(f)<20000:continue
        E=edf(m);out=[]
        for e in E.values():
            for v in e['ev']:
                if v[2] in('next_level','mission_failed','autosave') or 'next_level' in v[3]:out.append((e['n'],e['c'],[int(q) for q in e['p']],v[0],v[2],re.sub(r'\s+',' ',v[3])[:60]))
        st=[(e['c'],[int(q) for q in e['p']]) for e in E.values() if (e['c']or'').startswith('actor_player')]
        base=re.search(r'"([^"]*)\.ds2"|map_name = "([^"]*)"|geometry[^"]*"([^"]*)"',open(f).read()[:3000]);print('#',m,len(E),'zaklad',base and base.groups(),'start',st)
        for o in out:print('   ',o)
