# gencesty.py: navigacni site hry -> predloha pro launcher/src/data.rs, ktery totez dela u hrace; vystup slouzi jen k porovnani v testu
import sys,math,struct,gzip,collections,heapq,re,os
sys.path.insert(0,'/mnt/nvme0n1p1/instinct-coop/src')
from trasy import edf,sit,R
T='/mnt/nvme0n1p1/instinct-coop/'
Z={'dark_genroom_full':'dark_genroom','dark_kitchen_full':'dark_kitchen','elev_full':'elev','elev_part2':'elev','gen_room_part_01':'gen_room','gen_room_part_02':'gen_room','kitchen_full':'kitchen','lab_01_part_01':'lab_01','lab_01_part_02':'lab_01','lab_02_full':'lab_02','level_domnin_female_full':'level_domnin','level_domnin_full':'level_domnin','out':'out','out_part2':'out','silo_full':'silo','silo_full_part2':'silo','storage':'storage','tunnels':'tunnels','urban_full':'urban','urban_part2':'urban','vivarium_female_full':'vivarium_female','vivarium_full':'vivarium'}
RAD=3
def hruba(b):
    P,N=sit(b);n=len(P);adj=[[] for _ in range(n)]
    for u in range(n):
        for v in N[u]:
            if 0<=v<n and v!=u and abs(P[v][0]-P[u][0])<=32 and abs(P[v][1]-P[u][1])<=32 and abs(P[v][2]-P[u][2])<=96:adj[u].append(v);adj[v].append(u)
    own=[-1]*n;C=[]
    for s in range(n):
        if own[s]>=0:continue
        c=len(C);q=collections.deque([(s,0)]);own[s]=c;mem=[s]
        while q:
            u,d=q.popleft()
            if d==RAD:continue
            for v in adj[u]:
                if own[v]<0 and abs(P[v][2]-P[s][2])<100:own[v]=c;mem.append(v);q.append((v,d+1))
        mx=[sum(P[i][k] for i in mem)/len(mem) for k in range(3)]
        C.append(P[min(mem,key=lambda i:(P[i][0]-mx[0])*(P[i][0]-mx[0])+(P[i][1]-mx[1])*(P[i][1]-mx[1])+(P[i][2]-mx[2])*(P[i][2]-mx[2]))])
    E={}
    for u in range(n):
        for v in adj[u]:
            a,c=own[u],own[v]
            if a<c:E[a,c]=math.dist(C[a],C[c])
    return C,E
def slozky(n,E):
    p=list(range(n))
    def f(x):
        while p[x]!=x:p[x]=p[p[x]];x=p[x]
        return x
    for a,b in E:p[f(a)]=f(b)
    return p,f
def spoje(C,E,zeb):
    """premosti oddelene kusy: dvere, zebriky, seskoky; svisle a daleko = draze"""
    n=len(C);G=collections.defaultdict(list)
    for i,c in enumerate(C):G[c[0]//256,c[1]//256].append(i)
    p,f=slozky(n,E);S=[]
    for i,c in enumerate(C):
        best={}
        for dx in(-1,0,1):
            for dy in(-1,0,1):
                for j in G[c[0]//256+dx,c[1]//256+dy]:
                    if j<=i or f(j)==f(i):continue
                    h=math.hypot(C[j][0]-c[0],C[j][1]-c[1]);z=abs(C[j][2]-c[2])
                    if h>256 or z>700:continue
                    k=4*h+200+(30*(z-40) if z>40 else 0);fj=f(j)
                    if fj not in best or k<best[fj][0]:best[fj]=(k,j)
        for fj,(k,j) in best.items():S.append((k,i,j))
    # zebriky: dole a nahore
    for z in zeb:
        kol=[i for i,c in enumerate(C) if math.hypot(c[0]-z[0],c[1]-z[1])<220 and abs(c[2]-z[2])<900]
        for i in kol:
            for j in kol:
                if i<j and abs(C[i][2]-C[j][2])>90 :S.append((300+abs(C[i][2]-C[j][2])*1.5+math.hypot(C[i][0]-C[j][0],C[i][1]-C[j][1]),i,j))
    best={}
    for k,i,j in sorted(S):
        d=(f(i),f(j));d=min(d),max(d)
        best.setdefault(d,[]) 
        if len(best[d])<6 or k<1200:best[d].append((k,i,j))
    Q=dict(E)
    for l in best.values():
        for k,i,j in l:Q[i,j]=min(k,Q.get((i,j),1e9))
    # co porad visi samo, pripojit nejblizsim bodem
    p,f=slozky(n,Q);import random
    H=collections.defaultdict(list)
    for i in range(n):H[f(i)].append(i)
    big=max(H.values(),key=len);hl=set(big)
    for r,l in sorted(H.items(),key=lambda x:-len(x[1])):
        if l is big or len(l)<3:continue
        a=l[::max(1,len(l)//25)];o=sorted(hl)[::max(1,len(hl)//1500)]
        k,i,j=min((math.hypot(C[i][0]-C[j][0],C[i][1]-C[j][1])*6+30*abs(C[i][2]-C[j][2])+500,i,j) for i in a for j in o)
        Q[min(i,j),max(i,j)]=k;hl|=set(l)
    return Q
def cesta(C,Q,a,b,blok=()):
    A=collections.defaultdict(list)
    for (i,j),k in Q.items():A[i].append((j,k));A[j].append((i,k))
    D={a:0};pr={};h=[(0,a)]
    while h:
        d,u=heapq.heappop(h)
        if u==b:break
        if d>D[u]:continue
        for v,k in A[u]:
            nd=d+k+(20000 if v in blok else 0)
            if nd<D.get(v,1e18):D[v]=nd;pr[v]=u;heapq.heappush(h,(nd,v))
    if b not in D:return None
    r=[b]
    while r[-1]!=a:r.append(pr[r[-1]])
    return r[::-1]
def blizko(C,p,vys=0):return min(range(len(C)),key=lambda i:math.hypot(C[i][0]-p[0],C[i][1]-p[1])+3*abs(C[i][2]-p[2]+vys))
def cil(E):
    for e in E.values():
        for v in e['ev']:
            if v[2]=='next_level' and 'VREMENNO' not in e['n'] and e['c'] in('Trigger','button'):return e
    return None
if __name__=='__main__':
    H={}
    for b in sorted(set(Z.values())):
        zb=[]
        for m in Z:
            if Z[m]==b:zb+=[e['p'] for e in edf(m).values() if e['c']=='Ladder']
        C,E=hruba(b);Q=spoje(C,E,zb);p,f=slozky(len(C),Q);ko=collections.Counter(f(i) for i in range(len(C)))
        H[b]=(C,Q);print(b,'bodu',len(C),'hran',len(Q),'premosteni',len(Q)-len(E),'casti',len(ko),'hlavni %d%%'%(100*max(ko.values())/len(C)))
    import pickle;pickle.dump(H,open(R+'cesty.pkl','wb'))
    # ---- zapis: hruba sit pro hru ----
    o=b'CES1'
    for b,(C,Q) in H.items():
        o+=b.encode().ljust(20,b'\0')+struct.pack('<ii',len(C),len(Q))+b''.join(struct.pack('<3h',*(max(-32768,min(32767,round(v/4))) for v in c)) for c in C)+b''.join(struct.pack('<3H',i,j,min(65535,max(1,round(k/4)))) for (i,j),k in Q.items())
        m=max(abs(v) for c in C for v in c);assert m<131000,(b,m)
    for i in('host',):
        if os.path.isdir(T+i):open((os.environ.get('VZOR') or R)+'/coop_cesty.bin','wb').write(o)
    print('cesty',len(o))
    # ---- cile a cim se co odemyka ----
    L=['-- vytvoril src/gencesty.py: sit, vychody kapitoly a cim se odemykaji dvere','COOP_CILE = {']
    for m,b in Z.items():
        E=edf(m);g=[]
        for e in E.values():
            if any(v[2]=='next_level' for v in e['ev']) and 'VREMENNO' not in e['n'] and e['c']!='AnimationScene':g.append(e)
        if m=='silo_full_part2':g=[E['TRIGGER_The_end']]
        assert g,m
        od=[]
        for d in E.values():
            if 'door' not in (d['c']or'').lower():continue
            k=[]
            for e in E.values():
                for v in e['ev']:
                    if v[1]==d['n'] and v[2] in('unlock','open','destroy','break') and e['n'] not in k and e['c'] in('Button','button','Trigger','button_no_model','Button_no_model'):k.append(e['n'])
            k.sort(key=lambda n:(E[n]['c'].lower().find('button')<0,n))
            if k:od.append('["%s"] = {%s}'%(d['n'],', '.join('{"%s", %d, %d, %d}'%(n,*E[n]['p']) for n in k[:4])))
        zam=[d['n'] for d in E.values() if (d['c']or'').lower()=='door' and ('is_locked = true' in d['b'] or any(v[1]==d['n'] and v[2]=='lock' for e in E.values() for v in e['ev']))]
        L.append('\t["%s"] = {"%s", {%s}, {%s}, {%s}},'%(m,b,', '.join('{%d, %d, %d}'%tuple(e['p']) for e in g),', '.join(od),', '.join('"%s"'%n for n in zam[:96])))
    L.append('}');open((os.environ.get('VZOR') or R)+'/coop_cile.lua','w').write('\r\n'.join(L)+'\r\n')
