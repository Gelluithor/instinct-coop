# genbanner.py: animovany banner pro README -> repo/docs/banner.svg (vlastni kresba; pismo je tahove z genmenu.py)
import re,random
s=open('src/genmenu.py').read();i=s.index('o_=[(');j=s.index('DI=dict');ns={};exec(s[i:j],ns);F=ns['F'];R=random.Random(5)
F['-']=(.34,[[(0,.52),(1,.52)]]);W,H=1280,400;VX,VY=640,262
def hl(p): # Catmull-Rom -> bezier
    q=[p[0]]+list(p)+[p[-1]];o='M%.1f %.1f'%p[0]
    for a,b,c,d in zip(q,q[1:],q[2:],q[3:]):o+='C%.1f %.1f %.1f %.1f %.1f %.1f'%(b[0]+(c[0]-a[0])/6,b[1]+(c[1]-a[1])/6,c[0]-(d[0]-b[0])/6,c[1]-(d[1]-b[1])/6,*c)
    return o
def sirka(t,h,mez):return sum(F[c][0]*h+mez*h if c!=' ' else .5*h for c in t)-mez*h
def text(t,cx,y,h,mez): # y = horni hrana; vraci cestu pro kazde pismeno
    x=cx-sirka(t,h,mez)/2;o=[]
    for c in t:
        if c==' ':x+=.5*h;continue
        w,ta=F[c];d='';k=0
        for q in ta:
            if q=='~':k=1;continue
            p=[(x+a*w*h,y+b*h) for a,b in q];d+=hl(p) if k else 'M'+'L'.join('%.1f %.1f'%z for z in p);k=0
        o.append(d);x+=w*h+mez*h
    return o
# chodba: body na stene v perspektive; k = 1 u kamery, mensi dal
P=lambda x,y,k:(VX+(x-VX)*k,VY+(y-VY)*k)
pg=lambda pts,extra:'<path d="M'+'L'.join('%.1f %.1f'%p for p in pts)+'Z" '+extra+'/>'
L,Rr,T,B=-260,1540,-250,560;Z=.062;o=[];TL='LIGHT REMASTER    NEW MECHANICS    ONLINE CO-OP'
o.append(pg([P(L,T,1),P(Rr,T,1),P(Rr,T,Z),P(L,T,Z)],'fill="url(#ceil)"'));o.append(pg([P(L,B,1),P(Rr,B,1),P(Rr,B,Z),P(L,B,Z)],'fill="url(#floor)"'))
o.append(pg([P(L,T,1),P(L,B,1),P(L,B,Z),P(L,T,Z)],'fill="url(#wl)"'));o.append(pg([P(Rr,T,1),P(Rr,B,1),P(Rr,B,Z),P(Rr,T,Z)],'fill="url(#wr)"'))
K=[.86,.62,.45,.33,.245,.18,.135,.1,.078];d=''
for k in K:d+='M'+'L'.join('%.1f %.1f'%P(x,y,k) for x,y in((L,B),(L,T),(Rr,T),(Rr,B)))+'Z'
for x in(80,360,640,920,1200):d+='M%.1f %.1fL%.1f %.1f'%(*P(x,B,1),*P(x,B,Z))
for y in(20,330):
    for x in(L,Rr):d+='M%.1f %.1fL%.1f %.1f'%(*P(x,y,1),*P(x,y,Z))
o.append('<path d="%s" fill="none" stroke="#000" stroke-opacity=".38" stroke-width="1.6"/>'%d)
for x,y,r in((L+40,-70,15),(L+40,-112,8),(Rr-40,-90,11)): # trubky
    a,b=P(x,y-r,1),P(x,y+r,1);c,e=P(x,y+r,Z),P(x,y-r,Z);o.append(pg([a,b,c,e],'fill="url(#pipe)"'))
for k in(.62,.33,.18,.1): # vystrazne pruhy na podlaze u sten
    for x0,x1 in((L+30,L+150),(Rr-150,Rr-30)):o.append(pg([P(x0,B,k*1.09),P(x1,B,k*1.09),P(x1,B,k*.97),P(x0,B,k*.97)],'fill="#b98a1f" fill-opacity=".34"'))
lam=''
for n,k in enumerate((.74,.4,.215,.118)): # svitidla a kuzely
    a=[P(520,T,k*1.1),P(760,T,k*1.1),P(760,T,k*.93),P(520,T,k*.93)];c=[P(530,T,k),P(750,T,k),P(1180,B,k),P(100,B,k)]
    lam+='<g class="l l%d">'%n+pg(c,'fill="url(#cone)"')+pg(a,'fill="#eef3df"')+'</g>'
bw=[P(L,T,Z),P(Rr,T,Z),P(Rr,B,Z),P(L,B,Z)];o.append(pg(bw,'fill="#dfe6c8"'))
o.append(lam);o.append('<ellipse class="glow" cx="640" cy="262" rx="330" ry="150" fill="url(#gl)"/>')
# dva hraci proti svetlu
def hrac(x,y,m,zrc,cls,barva):
    b='M-6.6 -61a6.6 7.4 0 0 1 13.2 0c0 3 -1 5 -2.6 6.6l.4 2.2c4 .6 7 1.600 8.600 3.600l3 18l-4.600 3.400l-2 -5l-.6 10h-18.800l-.6 -10l-2 5l-4.600 -3.400l3 -18c1.600 -2 4.600 -3 8.600 -3.600l.4 -2.200c-1.600 -1.600 -2.600 -3.600 -2.600 -6.600zM-9.4 -24h18.8l0 6l1.500 24l1.500 20h-8l-3 -26l-1.500 -8l-1.500 8l-4 26h-8l2.500 -21z'
    g='M2 -39l25 -7l.7 2.400l-9.500 3.200l-1 5.800l-3.400 .6l.4 -4.600l-10 4z'
    return '<g transform="translate(%g %g) scale(%g %g)"><g class="%s"><path d="%s" fill="#050706"/><path d="%s" fill="#050706"/></g></g><path class="%s" d="M%g %gl7 0l-3.5 5z" fill="%s"/>'%(x,y,m*zrc,m,cls,b,g,cls,x-3.5,y-66*m-9,barva)
o.append('<g opacity=".5" fill="#000"><ellipse cx="606" cy="333" rx="24" ry="4"/><ellipse cx="676" cy="341" rx="27" ry="4.5"/></g>')
o.append(hrac(606,321,.95,-1,'p1','#57c7ff'));o.append(hrac(676,328,1.08,1,'p2','#ffc34d'))
pr='' # prach
for n in range(34):
    x,y=R.uniform(180,1100),R.uniform(120,380);pr+='<circle cx="%.0f" cy="%.0f" r="%.1f" style="animation-duration:%.1fs;animation-delay:-%.1fs"/>'%(x,y,R.uniform(.7,1.9),R.uniform(9,19),R.uniform(0,19))
o.append('<g class="dust" fill="#f3f4dc">'+pr+'</g><rect width="1280" height="400" fill="url(#vig)"/><rect width="1280" height="230" fill="url(#top)"/>')
A=text('INSTINCT',VX,62,92,.42);zare=''.join(A)
o.append('<g fill="none" stroke-linecap="round" stroke-linejoin="round"><path class="halo" d="%s" stroke="#dfe9d8" stroke-width="26" filter="url(#b)"/><path d="%s" stroke="#59635c" stroke-width="13"/><g class="t" stroke="#eceee6" stroke-width="14">'%(zare,zare)+''.join('<path pathLength="100" d="%s" style="animation-delay:%.2fs"/>'%(p,.12*n) for n,p in enumerate(A))+'</g>')
o.append('<path d="%s" stroke="#e8352b" stroke-width="5.4"/>'%''.join(text('CO-OP',VX,186,31,.62)))
o.append('<path d="M430 201.5H%.0fM%.0f 201.5H850" stroke="#e8352b" stroke-width="2" class="car"/>'%(VX-sirka('CO-OP',31,.62)/2-22,VX+sirka('CO-OP',31,.62)/2+22))
o.append('<path d="%s" stroke="#b9bdb0" stroke-width="2.3"/>'%''.join(text('LIGHT REMASTER    NEW MECHANICS    ONLINE CO-OP',VX,365,13,.5)))
o.append('<path d="M%.1f 371.5h.1M%.1f 371.5h.1" stroke="#e8352b" stroke-width="5"/>'%tuple(VX-sirka(TL,13,.5)/2+sirka(q,13,.5)+1.25*13 for q in('LIGHT REMASTER','LIGHT REMASTER    NEW MECHANICS')))
o.append('<path d="%s" stroke="#d8dbd0" stroke-width="2.2"/></g><circle class="rec" cx="1166" cy="48.5" r="6" fill="#e8352b"/>'%''.join(text('REC',1202,42,13,.45)))
o.append('<path d="M24 52V24H52M1228 24H1256V52M24 348V376H52M1228 376H1256V348" fill="none" stroke="#d8dbd0" stroke-opacity=".55" stroke-width="2"/><rect width="1280" height="400" fill="url(#scan)"/><rect class="roll" y="-70" width="1280" height="70" fill="url(#rl)"/>')
gr=lambda i,a,st:'<linearGradient id="%s" %s>%s</linearGradient>'%(i,a,''.join('<stop offset="%s" stop-color="%s" stop-opacity="%s"/>'%q for q in st));rg=lambda i,st,a='':'<radialGradient id="%s" %s>%s</radialGradient>'%(i,a,''.join('<stop offset="%s" stop-color="%s" stop-opacity="%s"/>'%q for q in st))
us='gradientUnits="userSpaceOnUse" '
D=gr('wl',us+'x1="0" y1="0" x2="590" y2="0"',((0,'#0b1719',1),(.6,'#23454a',1),(1,'#8fa88f',1)))+gr('wr',us+'x1="1280" y1="0" x2="690" y2="0"',((0,'#0b1719',1),(.6,'#23454a',1),(1,'#8fa88f',1)))
D+=gr('ceil',us+'x1="0" y1="0" x2="0" y2="235"',((0,'#0c1110',1),(.7,'#1c2722',1),(1,'#75846c',1)))+gr('floor',us+'x1="0" y1="400" x2="0" y2="280"',((0,'#151a12',1),(.6,'#39432c',1),(1,'#a9b48a',1)))
D+=gr('pipe',us+'x1="0" y1="0" x2="640" y2="0" spreadMethod="reflect"',((0,'#15100a',1),(.6,'#4d4327',1),(1,'#a49a68',1)))+gr('cone','x1="0" y1="0" x2="0" y2="1"',((0,'#eef3d4',.34),(1,'#eef3d4',0)))
D+=rg('gl',((0,'#f0f4d2',.75),(.3,'#dfe7bd',.32),(1,'#c9d6a8',0)))+rg('vig',((.35,'#000',0),(1,'#000',.78)),'cx=".5" cy=".6" r=".72"')+gr('top','x1="0" y1="0" x2="0" y2="1"',((0,'#030606',.82),(.72,'#030606',.5),(1,'#030606',0)))+gr('rl','x1="0" y1="0" x2="0" y2="1"',((0,'#fff',0),(.5,'#fff',.045),(1,'#fff',0)))
D+='<pattern id="scan" width="4" height="4" patternUnits="userSpaceOnUse"><rect width="4" height="1.4" fill="#000" fill-opacity=".2"/></pattern><filter id="b" x="-10%" y="-60%" width="120%" height="220%"><feGaussianBlur stdDeviation="13"/></filter>'
C='''.t path{stroke-dasharray:100;animation:kresli 1.5s cubic-bezier(.5,0,.2,1) backwards}@keyframes kresli{from{stroke-dashoffset:100;opacity:0}15%{opacity:1}to{stroke-dashoffset:0}}
.halo{opacity:.42;animation:halo 7s ease-in-out infinite}@keyframes halo{0%,100%{opacity:.34}45%{opacity:.6}52%{opacity:.4}58%{opacity:.58}}
.l1{animation:lampa 8s linear infinite}@keyframes lampa{0%,61%,72%,100%{opacity:1}63%{opacity:.35}65%{opacity:.85}68%{opacity:.25}}
.glow{animation:glow 6s ease-in-out infinite}@keyframes glow{0%,100%{opacity:.85}50%{opacity:1}}
.dust circle{opacity:0;animation:prach 14s linear infinite}@keyframes prach{0%{opacity:0;transform:translate(0,20px)}25%{opacity:.6}70%{opacity:.4}100%{opacity:0;transform:translate(38px,-58px)}}
.p1{animation:dech 3.6s ease-in-out infinite}.p2{animation:dech 4.3s ease-in-out -1.4s infinite}@keyframes dech{0%,100%{transform:translateY(0)}50%{transform:translateY(-1.5px)}}
.rec{animation:rec 2.4s ease-in-out infinite}@keyframes rec{0%,45%,100%{opacity:1}65%,80%{opacity:.12}}
.roll{animation:roll 9s linear infinite}@keyframes roll{to{transform:translateY(470px)}}
@media(prefers-reduced-motion:reduce){*{animation:none!important}.dust circle{opacity:.4}}'''
v='<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1280 400" role="img" aria-label="Instinct Co-op"><title>Instinct Co-op</title><style>'+C+'</style><defs>'+D+'<clipPath id="r"><rect width="1280" height="400" rx="14"/></clipPath></defs><g clip-path="url(#r)">'+''.join(o)+'</g></svg>\n'
open('repo/docs/banner.svg','w').write(v);print(len(v))
