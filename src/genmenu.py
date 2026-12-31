# napisy, logo a ovladaci prvky menu (vlastni kresba) a pisma -> launcher/assets/. Podklad (mapa, okna, pruhy) tu neni:
# ten si launcher zaostri z textury ve hre hrace (launcher/src/menu.rs) a tuhle vrstvu na nej polozi.
# Pismo polozek je tahove podle loga (v puvodni verzi hry ho menu melo, cesky preklad mel Arial).
import os,re,sys,gzip,subprocess,numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter
JA=sys.argv[1:]==['ja'];EN=sys.argv[1:]==['en'] or JA # python3 src/genmenu.py [en|ja]: nápisy anglicky nebo japonsky
WD={'NOVÁ HRA':'NEW GAME','NAČÍST':'LOAD','NASTAVENÍ':'SETTINGS','AUTOŘI':'CREDITS','POKRAČOVAT':'CONTINUE','ULOŽIT':'SAVE','UKONČIT':'FINISH','KONEC':'EXIT','DÁLE':'NEXT','PŘESKOČIT':'SKIP','PŘEHRÁT':'REPLAY'}
WJ={'NOVÁ HRA':'ニューゲーム','NAČÍST':'ロード','NASTAVENÍ':'設定','AUTOŘI':'クレジット','POKRAČOVAT':'ゲームに戻る','ULOŽIT':'セーブ','UKONČIT':'ゲームをやめる','KONEC':'終了','DÁLE':'次へ','PŘESKOČIT':'スキップ','PŘEHRÁT':'もう一度'}
if JA:WD=WJ
pre=lambda t,tl=0:t if not EN else ('続ける' if JA else 'FINISH') if tl and t=='POKRAČOVAT' else WD[t]
O='src/build/menu/';os.makedirs(O,exist_ok=True);Q=4;R=np.random.default_rng(7)
BI=(238,238,232);SE=(172,172,168);CV=(238,44,34);CE=(0,0,0)
fa=lambda a:Image.fromarray(np.asarray(a,np.float32));ar=lambda i:np.asarray(i,np.float32)
bl=lambda a,r:ar(fa(a).resize((a.shape[1]//2,a.shape[0]//2),Image.BOX).resize((a.shape[1],a.shape[0]),Image.BICUBIC)) if r==0 else ar(Image.fromarray(np.uint8(np.clip(a,0,1)*255+.5)).filter(ImageFilter.GaussianBlur(r)))/255
def sum_(h,w,m,o=4):  # vrstveny sum 0..1, m = nejvetsi zrno v bodech
    s=np.zeros((h,w),np.float32);t=0;a=1
    for _ in range(o):
        if m<1:break
        g=R.random((int(h/m)+3,int(w/m)+3),np.float32);s+=a*ar(fa(g).resize((int(g.shape[1]*m),int(g.shape[0]*m)),Image.BICUBIC))[:h,:w];t+=a;a*=.6;m/=2.6
    return s/t
# --- kresba (premultiplied, ctyrnasobna)
C=np.zeros((1024*Q,1024*Q,4),np.float32)
def poloz(m,x,y,c,a=1):
    h,w=m.shape;s=C[y:y+h,x:x+w];m=m[:s.shape[0],:s.shape[1],None]*a;s[...]=s*(1-m)+np.concatenate([m*np.array(c,np.float32)/255,m],2)
def tvar(x,y,w,h,fn,c,a=1):
    i=Image.new('L',(round(w*Q),round(h*Q)));fn(ImageDraw.Draw(i),i.width,i.height);poloz(ar(i)/255,round(x*Q),round(y*Q),c,a)
def krivka(p,n=14): # hladka krivka body (Catmull-Rom)
    p=[p[0]]+list(p)+[p[-1]];o=[]
    for i in range(1,len(p)-2):
        a,b,c,d=(np.array(q,float) for q in p[i-1:i+3])
        for t in np.linspace(0,1,n,endpoint=i==len(p)-3):o.append(tuple(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3)))
    return o
def tah(d,p,s): # tah s kulatym koncem
    d.line(p,fill=255,width=max(1,round(s)));r=s/2
    for x,y in p:d.ellipse((x-r,y-r,x+r,y+r),fill=255)
# tahove pismo podle loga: sirka, seznam tahu (~ = hladky)
o_=[(.5,0),(.12,.13),(0,.36),(0,.64),(.12,.87),(.5,1),(.88,.87),(1,.64),(1,.36),(.88,.13),(.5,0)]
F={'I':(.0,[[(0,.02),(0,1)]]),'N':(.62,[[(0,1),(0,0),(1,1),(1,.02)]]),'O':(.62,['~',o_]),'V':(.66,[[(0,.02),(.5,1),(1,0)]]),'A':(.68,[[(0,1),(.5,0),(1,1)],[(.2,.66),(.8,.66)]]),
'H':(.62,[[(0,0),(0,1)],[(1,.03),(1,1)],[(0,.52),(1,.5)]]),'R':(.60,[[(0,1),(0,0),(.55,0)],'~',[(.55,0),(.9,.09),(1,.27),(.9,.45),(.55,.54)],[(.55,.54),(0,.54)],[(.45,.54),(1,1)]]),
'P':(.60,[[(0,1),(0,0),(.55,0)],'~',[(.55,0),(.9,.09),(1,.29),(.9,.49),(.55,.58)],[(.55,.58),(0,.58)]]),'C':(.62,['~',[(1,.22),(.82,.05),(.5,0),(.14,.12),(0,.36),(0,.64),(.14,.88),(.5,1),(.82,.95),(1,.78)]]),
'S':(.60,['~',[(1,.2),(.82,.04),(.48,0),(.1,.08),(0,.26),(.14,.42),(.5,.5),(.88,.59),(1,.77),(.88,.94),(.48,1),(.14,.95),(0,.79)]]),'T':(.66,[[(0,0),(1,0)],[(.5,0),(.5,1)]]),
'E':(.54,[[(1,0),(0,0),(0,1),(1,1)],[(0,.5),(.86,.5)]]),'U':(.62,['~',[(0,0),(0,.35),(0,.68),(.14,.9),(.5,1),(.86,.9),(1,.68),(1,.35),(1,.02)]]),'K':(.60,[[(0,0),(0,1)],[(1,0),(0,.6)],[(.34,.4),(1,1)]]),
'Z':(.60,[[(0,0),(1,0),(0,1),(1,1)]]),'D':(.62,[[(0,0),(0,1),(.4,1)],'~',[(.4,1),(.82,.88),(1,.62),(1,.38),(.82,.12),(.4,0)],[(.4,0),(0,0)]]),'L':(.52,[[(0,0),(0,1),(1,1)]]),
'W':(.92,[[(0,0),(.25,1),(.5,.22),(.75,1),(1,.02)]]),'G':(.64,['~',[(1,.2),(.82,.04),(.5,0),(.14,.12),(0,.36),(0,.64),(.14,.88),(.5,1),(.84,.93),(1,.76)],[(1,.76),(1,.53),(.6,.53)]]),
'M':(.74,[[(0,1),(0,0),(.5,.62),(1,0),(1,1)]]),'F':(.54,[[(1,0),(0,0),(0,1)],[(0,.5),(.84,.5)]]),'X':(.62,[[(0,0),(1,1)],[(1,.02),(0,1)]]),'Y':(.64,[[(0,0),(.5,.5),(1,.02)],[(.5,.5),(.5,1)]])}
DI=dict(zip('ÁČÉĚÍŇÓŘŠŤÚÝŽ',('A´','Cˇ','E´','Eˇ','I´','Nˇ','O´','Rˇ','Sˇ','Tˇ','U´','Y´','Zˇ')))
def napis_ja(s,x,y,h,c,a,stred,opot): # M PLUS Rounded 1c (SIL OFL), kulate konce jako tahove pismo; stejne opotrebeni
    S=4;M=6;f=ImageFont.truetype('toolchain/pisma/MPLUSRounded1c-Bold.ttf',round(h*1.28*Q*S));mz=h*.10*Q*S;W=sum(f.getlength(k)+mz for k in s)-mz
    if stred:x-=W/(Q*S)/2
    i=Image.new('L',(round(W+2*M*Q*S),round((h*1.7+2*M)*Q*S)));d=ImageDraw.Draw(i);px=M*Q*S
    for k in s:d.text((px,(M+h*1.3)*Q*S+R.normal(0,.006*h*Q*S)),k,font=f,fill=255,anchor='ls');px+=f.getlength(k)+mz
    m=ar(i.resize((i.width//S,i.height//S),Image.BOX))/255
    if opot:m=m*np.clip(1.12-opot*np.clip(sum_(*m.shape,9,3)-.52,0,1)*5,.35,1)
    poloz(m,round((x-M)*Q),round((y-M-h*1.3+h*.05)*Q),c,a);return W/(Q*S)
def napis(s,x,y,h,c,a=1,stred=0,sil=.155,mez=.40,uz=1.0,opot=.0): # y = ucari
    if JA:return napis_ja(s,x,y,h,c,a,stred,opot)
    W=sum((F[DI.get(k,k)[0]][0]*h*uz+mez*h) if k!=' ' else .45*h for k in s)-mez*h
    if stred:x-=W/2
    S=8;M=6;i=Image.new('L',(round((W+2*M)*S),round((h*1.45+2*M)*S)));d=ImageDraw.Draw(i);px=M*S;py=(M+h*.45)*S;H=h*S
    for k in s:
        if k==' ':px+=.45*H;continue
        z=DI.get(k,k);w,t=F[z[0]];w*=H*uz;hl=0;s_=sil*H
        for q in t:
            if q=='~':hl=1;continue
            p=[(px+X*w+R.normal(0,.006*H),py+Y*H) for X,Y in q];tah(d,krivka(p) if hl else p,s_);hl=0
        cx=px+w/2
        if len(z)>1:
            if z[1]=='´':tah(d,[(cx-.04*H,py-.20*H),(cx+.13*H,py-.36*H)],s_*.85)
            else:tah(d,[(cx-.17*H,py-.36*H),(cx,py-.20*H),(cx+.17*H,py-.36*H)],s_*.8)
        px+=w+mez*H
    m=ar(i.resize((i.width*Q//S,i.height*Q//S),Image.BOX))/255
    if opot:m=m*np.clip(1.12-opot*np.clip(sum_(*m.shape,9,3)-.52,0,1)*5,.35,1)
    poloz(m,round((x-M)*Q),round((y-h-M-h*.45)*Q),c,a);return W
# logo: stejne misto a tvary jako v puvodnim, k tomu svisle zare
def logo():
    S=16;w,h=250,70;x0,y0=26,40;i=Image.new('L',(w*S,h*S));d=ImageDraw.Draw(i);p=lambda q:[((x-x0)*S,(y-y0)*S) for x,y in q]
    def I(x):tah(d,p([(x,62),(x,91.4)]),5.1*S)
    def N(o):tah(d,p([(61.6+o,60),(61.6+o,90.2)]),5*S);tah(d,p([(62.4+o,59.9),(78.4+o,91.1)]),5.6*S);tah(d,p([(80.2+o,60.7),(80.2+o,90.6)]),5*S)
    def T(x):
        d.polygon(p([(x-9,58.2),(x+9,58.2),(x+9.2,60.6),(x+7.6,62.6),(x+3,65.2),(x-3,65.2),(x-7.6,62.6),(x-9.2,60.6)]),fill=255);tah(d,p([(x-7.4,60.2),(x+7.4,60.2)]),4*S);tah(d,p([(x,62),(x,91.2)]),5.8*S)
    I(39.5);N(0);tah(d,krivka(p([(115,64.2),(113,59.6),(107.3,58.1),(101.4,60),(99.4,65.4),(101.2,71),(107.5,73.8),(113.8,76.8),(116,82.4),(113.6,88.8),(107,91.4),(101.2,89),(98.9,84)])),5.5*S);T(137.6);I(159.6);N(119)
    tah(d,krivka(p([(232.4,65.6),(229.6,60),(223.8,58),(218,60.4),(215.9,66),(215.7,74.6),(215.9,83),(218,88.8),(223.8,91.3),(229.6,89),(232.4,83.4)])),5.4*S);T(256.5)
    m=ar(i.resize((w*Q,h*Q),Image.BOX))/255;k=np.zeros_like(m);n=17*Q
    for j in range(-n,n+1,2):k=np.maximum(k,np.roll(m,j,0)*(1-abs(j)/n)**1.3)
    k=ar(fa(k).resize((w*Q//4,h*Q//4),Image.BOX).resize((w*Q,h*Q),Image.BICUBIC));poloz(np.clip(k,0,1),x0*Q,y0*Q,(196,198,196),.34)
    r=np.clip(sum_(*m.shape,26,5),0,1);poloz(m*np.clip(1.1-np.clip(r-.55,0,1)*2.4,.55,1),x0*Q,y0*Q,(222,223,220),1)
logo()
# popisky mapy
L=ImageFont.truetype('/usr/share/fonts/liberation/LiberationSans-Regular.ttf',36);L2=ImageFont.truetype('/usr/share/fonts/liberation/LiberationSans-Regular.ttf',30);LB=ImageFont.truetype('/usr/share/fonts/liberation/LiberationSans-Bold.ttf',34)
def popis(t,x,y,f=L,a=.5):
    i=Image.new('L',(int(f.getlength(t))+16,60));ImageDraw.Draw(i).text((4,44),t,font=f,fill=255,anchor='ls');poloz(ar(i)/255,round(x*Q)-4,round(y*Q)-44,(6,8,7),a)
def zn(x,y,kr=0,a=.55): tvar(x-4,y-4,8,8,(lambda d,W,H:(d.ellipse((3,3,W-4,H-4),outline=255,width=3),d.ellipse((W/2-3,H/2-3,W/2+3,H/2+3),fill=255))) if kr else (lambda d,W,H:d.rectangle((7,7,W-8,H-8),outline=255,width=4)),(6,8,7),a)
for t,x,y in(('Huinan',91.5,129),('Shanchengzhen',46,148.5),('Helong',241,134),('Qingyuan',19,166),('Linjiang',127,189),('Tiechang',88,204),('Xinbin',23.5,194),('Hyesan',154,225),("Ji'an",86,240),("Ch'osan-ŭp",64.5,261),("Tanch'ŏn",239.5,294),("Sinch'ang",213.5,318.5)):popis(t,x,y,L2,.42)
for t,x,y in(('Hunjiang',102.5,179),('Tonghua',74,194),('Sŏngjin',209.5,271.5)):popis(t,x,y,L,.46)
popis('Paektu-san',191.5,174.5,L2,.36)
for x,y in((86.5,127.5),(41.5,146),(236,133),(122,188),(83.5,197),(18,193),(191.5,219),(81,238.5),(60,260),(234.5,288),(208.5,312)):zn(x,y)
for x,y in((97.5,179),(68.5,194),(251.5,272)):zn(x,y,1)
for i,k in enumerate('JILIN PROVINCE'):popis(k,36+i*16.2,114.5,L,.22)
for k,x in zip('ORTHKOREA',(36,53.5,70.5,87.5,115.5,133,150,167,184)):tvar(x-6,299,12,13,lambda d,W,H:d.rectangle((0,0,W,H),fill=255),(150,150,146),.13);popis(k,x-LB.getlength(k)/8,309.5,LB,.62)
# polozky menu
def polozka(t,n,h,z):
    for (x,y),k in((n,0),(h,1),(z,2)):
        if k:tvar(x+8,y+7,3,30,lambda d,W,H:d.rectangle((0,0,W,H),fill=255),CV,.95 if k==2 else .8)
        if not k:napis(t,x+25,y+31.8,17.2,CE,.6,uz=.84,mez=.33)
        napis(t,x+24,y+31,17.2,(SE,BI,CV)[k],1,opot=.28,uz=.84,mez=.33)
for t,a,b,c in(('NOVÁ HRA',(559,13),(559,57),(559,762)),('NAČÍST',(559,100),(559,144),(559,806)),('NASTAVENÍ',(559,188),(559,232),(559,850)),('AUTOŘI',(559,276),(559,320),(559,894)),('POKRAČOVAT',(559,542),(559,586),(287,850)),('ULOŽIT',(559,454),(559,498),(287,806)),('UKONČIT',(559,630),(559,674),(287,894)),('KONEC',(559,364),(559,408),(559,938))):polozka(pre(t),a,b,c)
def hruby(x,y,w,h,c,a=1,t=1.1,vypln=None,nep=.7): # rucne tazeny ramecek
    if vypln is not None:tvar(x,y,w,h,lambda d,W,H:d.rectangle((3,3,W-4,H-4),fill=255),CE,vypln)
    def f(d,W,H):
        for vr in range(2):
            for A,E in(((5,5),(W-6,5)),((W-6,5),(W-6,H-6)),((W-6,H-6),(5,H-6)),((5,H-6),(5,5))):
                n=max(3,int((abs(E[0]-A[0])+abs(E[1]-A[1]))/22));p=[(A[0]+(E[0]-A[0])*k/n+R.normal(0,nep*(1+vr)),A[1]+(E[1]-A[1])*k/n+R.normal(0,nep*(1+vr))) for k in range(n+1)]
                for u,v in zip(p,p[1:]):
                    if R.random()>.10+.45*vr:d.line((*u,*v),fill=int(255*(R.uniform(.65,1) if vr==0 else R.uniform(.2,.6))),width=max(1,round(t*Q*(1 if vr==0 else .5))))
    tvar(x,y,w,h,f,c,a)
for t,r in(('DÁLE',((896,0),(896,64),(896,128))),('PŘESKOČIT',((896,192),(896,256),(896,320))),('POKRAČOVAT',((896,384),(896,448),(896,512))),('PŘEHRÁT',((361,411),(296,954),(426,954)))):
    for k,(x,y) in enumerate(r):
        hruby(x+5,y+7,118,50,(SE,BI,CV)[k],(.35,.75,.9)[k]);napis(pre(t,1),x+64,y+39,11.5,(SE,BI,CV)[k],1,1,mez=.36,uz=.94,opot=.2)
hruby(385,111,165,23,SE,.85,1,.30);hruby(332,89,21,157,SE,.55,1,.25)
SI=lambda b:(lambda d,W,H:d.polygon([(X*W,Y*H) for X,Y in b],fill=255))
for y,c in((153,SE),(182,CV),(211,BI)):
    for x,b in((388,((.72,.14),(.2,.5),(.72,.86))),(419,((.28,.14),(.8,.5),(.28,.86)))):tvar(x+4,y+3,13,13,SI(b),c)
for x,c in((450,SE),(479,CV),(508,BI)):
    for y,b in((154,((.12,.74),(.5,.2),(.88,.74))),(185,((.12,.26),(.5,.8),(.88,.26)))):tvar(x+3,y+4,13,13,SI(b),c)
for x,c in((428,SE),(409,BI),(392,CV)):tvar(x+1.5,89.5,7,14,lambda d,W,H:d.rectangle((0,0,W,H),fill=255),c);tvar(x+4.5,93,1,7,lambda d,W,H:d.rectangle((0,0,W,H),fill=255),CE,.55)
for y,c in((91,SE),(109,BI),(126,CV)):tvar(365,y,10,10,lambda d,W,H:d.rectangle((0,0,W,H),fill=255),c);tvar(367,y+4.5,6,1,lambda d,W,H:d.rectangle((0,0,W,H),fill=255),CE,.55)
for y,c in((265,SE),(316,BI),(371,CV)):hruby(328,y,155,33,c,.75,1.1,.36);tvar(460,y+10,15,13,lambda d,W,H:tah(d,[(8,12),(W/2,H-12),(W-9,12)],9),c)
for y in(413,447,482):
    hruby(331,y+.5,20,23,BI if y!=413 else SE,.9,1.3,.42)
    if y==482:tvar(329,y-1,25,25,lambda d,W,H:(tah(d,krivka([(26,30),(48,52),(74,76)]),9),tah(d,krivka([(76,24),(50,50),(25,78)]),8)),CV)
# --- vrstva: 2048x2048 RGBA nasobene pruhlednosti, po kanalech a radky jako rozdil (lepe se zabali)
K=np.stack([ar(fa(C[...,i]).resize((2048,2048),Image.BOX)) for i in range(4)],2);k=(np.clip(K,0,1)*255+.5).astype(np.uint8);Image.fromarray(k).save(O+('vrstva_ja.png' if JA else 'vrstva_en.png' if EN else 'vrstva.png'))
z=k.transpose(2,0,1).copy();z[:,1:]-=k.transpose(2,0,1)[:,:-1];open('launcher/assets/menu_vrstva'+('_ja' if JA else '_en'*EN)+'.bin.gz','wb').write(gzip.compress(z.tobytes(),9,mtime=0))
if EN:sys.exit() # pisma jsou spolecna
# --- pisma: 16x16 policek, kod 1250, sirky v .size
def font(n,vaha,cap,uc,h,uz):
    B_=128;f=ImageFont.truetype(FN,400);f.set_variation_by_axes([vaha]);z=ImageFont.truetype('/usr/share/fonts/TTF/DejaVuSans.ttf',400);nic=bytes(f.getmask('\uffff'));cp=-f.getbbox('H',anchor='ls')[1];m=cap*B_/32/cp;A=np.zeros((16*B_,16*B_),np.float32);S=[]
    for c in range(256):
        u=bytes([c]).decode('cp1250','replace') if c>=32 else ' '
        if u=='\ufffd' or c==127:u=' '
        g=z if u!=' ' and bytes(f.getmask(u))==nic else f;adv=g.getlength(u);i=Image.new('L',(int(adv)+160,900));ImageDraw.Draw(i).text((80,560),u,font=g,fill=255,anchor='ls')
        k=min(1,31/32*B_/(adv*m*uz)) if adv else 1;i=i.resize((max(1,round(i.width*m*uz*k)),round(900*m)),Image.LANCZOS);t=ar(i)/255
        x=round(80*m*uz*k+max(0,min(g.getbbox(u,anchor='ls')[0]*m*uz*k,1.1*B_/32)));y=round(560*m-uc*B_/32);t=t[max(y,0):];oy=max(-y,0);gx=t[:B_-oy,x:x+B_];A[c//16*B_+oy:c//16*B_+oy+gx.shape[0],c%16*B_:c%16*B_+gx.shape[1]]=gx
        q=np.nonzero(gx.max(0)>.3)[0];S.append(max(adv*m*uz*k,(q[-1]+1+.055*B_) if len(q) else 0)/B_) # hra orezava sirku znaku na cele body, proto rezerva za kresbou
    P=ar(fa(A).resize((1024,1024),Image.BOX));Image.fromarray(np.dstack([np.full((1024,1024,3),255,np.uint8),(np.clip(P,0,1)*255+.5).astype(np.uint8)])).save(O+n+'.png')
    subprocess.run(['magick',O+n+'.png','-define','dds:compression=dxt5','-define','dds:mipmaps=10',O+n+'.dds'],check=True)
    open(O+n+'.size','w',newline='').write('[common]\r\nfont1 = Arial\r\nfont_h = %.6f\r\n[chars]\r\n'%h+''.join('%d = %.6f\r\n'%(i,v) for i,v in enumerate(S)))
FN=subprocess.run(['fc-match','-f','%{file}','Cantarell:variable=true'],capture_output=True,text=True).stdout
font('pmuzok',500,14.6,19,.75,.80);font('pmuzok_big',800,16,23,.90625,.80)
for f in('pmuzok.dds','pmuzok_big.dds'): open('launcher/assets/'+f+'.gz','wb').write(gzip.compress(open(O+f,'rb').read(),9,mtime=0))
for f in('pmuzok.size','pmuzok_big.size'): open('launcher/assets/'+f,'wb').write(open(O+f,'rb').read())
