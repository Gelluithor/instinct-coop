# genzaplaty.py: upravene skripty hry (src/lua/engine, jen u vyvojare) -> launcher/assets/zaplaty/*.txt. V zaplate jsou jen nase radky a cisla radku, nic z originalu.
# genzaplaty.py zpet: z vlastni hry a zaplat znovu vytvori src/lua/engine
import difflib,hashlib,os,sys,zipfile,re
T=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/';G=os.environ.get('INSTINCT_DIR','/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Instinct')+'/gameres/scripts/engine/'
F=[('scripts_engine.pak','prototypes/actors/actor_player.lua'),('scripts_engine.pak','prototypes/weapons/weapon_basic.lua'),('scripts_engine.pak','prototypes/coroutines/coroutines_common.lua'),('','prototypes/coroutines/coroutines_prototypes.lua')] # '' = volny soubor vedle baliku (novejsi nez v patch_0; zaplata na tu z patch_0 je coroutines_prototypes_pak.txt)
def pouzij(o,z):
    r=o.split(b'\n');v=[];i=0
    for l in z.split(b'\n'):
        if l[:1]==b'@':a,n=map(int,l[1:].split());v+=r[i:a];i=a+n
        elif l[:1]==b'+':v.append(l[1:])
    return b'\n'.join(v+r[i:])
for pak,f in F:
    o=zipfile.ZipFile(G+pak).read(f) if pak else open(G+f,'rb').read();c=T+'launcher/assets/zaplaty/'+os.path.basename(f)[:-4]+'.txt'
    if 'zpet' in sys.argv:
        z=open(c,'rb').read();assert z.split(b'\n')[0].split()[1].decode()==hashlib.sha256(o).hexdigest();os.makedirs(os.path.dirname(T+'src/lua/engine/'+f),exist_ok=True);open(T+'src/lua/engine/'+f,'wb').write(pouzij(o,z));continue
    n=open(T+'src/lua/engine/'+f,'rb').read();a,b=o.split(b'\n'),n.split(b'\n');z=[b'# '+hashlib.sha256(o).hexdigest().encode()]
    for t,i,j,k,l in difflib.SequenceMatcher(None,a,b,autojunk=False).get_opcodes():
        if t!='equal':z+=[b'@%d %d'%(i,j-i)]+[b'+'+x for x in b[k:l]]
    z=b'\n'.join(z)+b'\n';assert pouzij(o,z)==n,f;open(c,'wb').write(z)
    s={re.sub(rb'\s+',b'',x) for x in a};print(f,len(z),'radku',z.count(b'\n+'),'shodne s originalem:',[x.strip()[:90].decode('latin1') for x in z.split(b'\n') if x[:1]==b'+' and len(x.strip())>24 and re.sub(rb'\s+',b'',x[1:]) in s])
