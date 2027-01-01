# gentitulky.py: casovani titulku -> launcher/assets/titulky.txt (nahravka a zacatek:delka radku v ms podle ticha; texty si launcher bere ze hry hrace)
import re,subprocess,os,glob,sys
EN=sys.argv[2:] and sys.argv[1]=='en' # python3 src/gentitulky.py en <slozka anglicke hry> -> titulky_en.txt
T='/mnt/nvme0n1p1/instinct-coop/';P=T+'rozbor/pak/scripts_instinct/';H=(sys.argv[2].rstrip('/')+'/' if EN else T+'host/')+'gameres/localization/';S=H+'sounds/'
lang=open(H+'scripts/instinct/ui_strings.lang','rb').read().decode('cp1250','replace')
TX={m[1]:re.sub('<[^>]*>','',m[2]) for m in re.finditer(r'^(STR_DIALOG_\S*)\s+"([^"]*)"',lang,re.M)}
V=H+'../scripts/instinct/' # volne soubory jsou novejsi nez v baliku
ui=open(V+'ui/ui_dialogs.lua',encoding='cp1251').read();D={}
for m in re.finditer(r'\n\s*(dialog_\w+)\s*=\s*\{(.*?)\n\s*\},',ui,re.S):
    k=re.findall(r'string\s*=\s*"(STR_DIALOG_[^"]*)"',m[2]);l=[];kdo=''
    for s in k:
        if re.match(r'STR_DIALOG_\d',s):l.append((kdo,s))
        else:kdo=s
    D[m[1]]=l
soub={os.path.basename(f)[:-4].lower():f for f in glob.glob(S+'**/*.ogg',recursive=True)}
o=[];bez=[]
for zv,di in re.findall(r'^COROUTINE_DIALOG\(\w+,\s*\w+,\s*"([^"]*)",\s*"([^"]*)"',open(V+'coroutines/coroutines_definitions.lua',encoding='cp1251').read(),re.M):
    l=[(a,b) for a,b in D.get(di,[]) if TX.get(b)]
    if not l:bez.append((zv,di));continue
    f=soub.get(zv.lower());w=[len(TX[b])+8 for a,b in l]
    if f:
        r=subprocess.run(['ffmpeg','-hide_banner','-nostdin','-i',f,'-af','silencedetect=noise=-32dB:d=0.08','-f','null','-'],capture_output=True,text=True).stderr
        h,m,s=re.search(r'Duration: (\d+):(\d+):([\d.]+)',r).groups();dur=int(h)*3600+int(m)*60+float(s)
        st=[float(x) for x in re.findall(r'silence_start: (-?[\d.]+)',r)];en=[float(x) for x in re.findall(r'silence_end: (-?[\d.]+)',r)]
        ti=list(zip(st,en));z0=ti[0][1] if ti and ti[0][0]<=.05 else 0
        if len(st)>len(en):dur=min(dur,st[-1]+.3)
    else:bez.append((zv,'bez zvuku'));dur=sum(w)*.065;ti=[];z0=0
    # hranice radku: predpoklad podle delky textu, prisazeny k tichu (delsi ticho ma prednost); DP drzi poradi
    exp=[];a=0
    for x in w[:-1]:a+=x;exp.append(z0+(dur-z0)*a/sum(w))
    kand=[((s+e)/2,e-s,s,e) for s,e in ti if e-.02>z0 and e<dur-.35]
    B=[]
    if exp:
        if len(kand)>=len(exp):
            import math
            n=len(exp);K=len(kand);tot=sum(w)
            seg=lambda i,t0,t1:20 if t1-t0<.35 else math.log((t1-t0)/((dur-z0)*w[i]/tot))**2*(1+w[i]/60)
            F=[{} for _ in range(n)]
            for i in range(n):
                for j in range(i,K):
                    bon=-min(kand[j][1],1.0)*.5
                    if i==0:F[0][j]=(seg(0,z0,kand[j][2])+bon,-1)
                    else:
                        c=min(((F[i-1][k][0]+seg(i,kand[k][3],kand[j][2]),k) for k in range(i-1,j) if k in F[i-1]),default=None)
                        if c:F[i][j]=(c[0]+bon,c[1])
            j=min(F[n-1],key=lambda j:F[n-1][j][0]+seg(n,kand[j][3],dur));r=[]
            for i in range(n-1,-1,-1):r.append(j);j=F[i][j][1]
            B=[kand[j][3] for j in r[::-1]]
        else:B=exp
    od=[z0]+B;do=B+[dur]
    o.append(zv+' '+' '.join('%d:%d'%(x*1000,max(700,(y-x)*1000)) for x,y in zip(od,do)))
open(T+'launcher/assets/titulky'+'_en'*bool(EN)+'.txt','w').write('\n'.join(o)+'\n');print('nahravek',len(o),'bez textu/zvuku',bez)
