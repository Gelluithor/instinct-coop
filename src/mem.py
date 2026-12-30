# mem.py [sekund] - obsazeny 32bit adresni prostor kazde instance hry (MB): pod 2 GB, nad 2 GB, nejvetsi dira pod 2 GB
import os,sys,time,glob
def scan(pid):
    lo=hi=big=0;prev=0x10000;G=1<<31
    for l in open(f'/proc/{pid}/maps'):
        a,b=[int(x,16) for x in l.split()[0].split('-')]
        if a>=1<<32: break
        big=max(big,min(a,G)-min(prev,G)); prev=max(prev,b)
        lo+=max(0,min(b,G)-min(a,G)); hi+=max(0,min(b,1<<32)-max(a,G))
    big=max(big,G-min(prev,G))
    return lo>>20,hi>>20,big>>20
end=time.time()+float(sys.argv[1]) if len(sys.argv)>1 else 0;pk={}
while 1:
    for p in glob.glob('/proc/[0-9]*'):
        try:
            c=open(p+'/cmdline').read().split('\0')
            if not c[0].endswith('instinct.exe'): continue
            n=os.path.basename(os.readlink(p+'/cwd')); s=scan(p[6:])
        except OSError: continue
        o=pk.get(n,(0,0,1<<20)); pk[n]=(max(o[0],s[0]),max(o[1],s[1]),min(o[2],s[2]))
    if time.time()>end: break
    time.sleep(.3)
for n,v in pk.items(): print(f'{n}: pod2GB max {v[0]} MB, nad2GB max {v[1]} MB, nejvetsi dira min {v[2]} MB')
