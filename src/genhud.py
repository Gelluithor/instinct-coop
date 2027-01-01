# pismo a ikony HUDu -> hudpismo.h (Oswald, licence SIL OFL)
from PIL import Image,ImageDraw,ImageFont
D='/usr/share/fonts/Oswald/static/Oswald-'
A=Image.new('L',(512,512));x=y=2;rh=0;G=[]
def vloz(k,im,ox,oy,adv):
    global x,y,rh
    if x+im.width+2>512: x=2;y+=rh+2;rh=0
    A.paste(im,(x,y));G.append((k,x,y,im.width,im.height,ox,oy,adv));x+=im.width+2;rh=max(rh,im.height)
def pismo(f,v,znaky,z):
    F=ImageFont.truetype(D+f+'.ttf',v);asc=F.getmetrics()[0]
    H=-F.getbbox('H',anchor='ls')[1]
    for c in znaky:
        b=F.getbbox(c,anchor='ls');w,h=max(1,b[2]-b[0]+2),max(1,b[3]-b[1]+2)
        im=Image.new('L',(w,h));ImageDraw.Draw(im).text((1-b[0],1-b[1]),c,font=F,fill=255,anchor='ls');vloz(z+ord(c),im,b[0]-1,b[1]-1,F.getlength(c))
    return H
h1=pismo('SemiBold',72,'0123456789/-',0x1000)
h2=pismo('Medium',34,' ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-/.:ÁČĎÉĚÍŇÓŘŠŤÚŮÝŽabcdefghijklmnopqrstuvwxyzáčďéěíňóřšťúůýž,()…!?+%"\'«»;&ąćęłńśźżĄĆĘŁŃŚŹŻАБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя',0)
def ikona(k,fn,n=48):
    im=Image.new('L',(n*8,n*8));fn(ImageDraw.Draw(im),n*8);vloz(k,im.resize((n,n),Image.LANCZOS),0,0,n)
def kriz(d,n): a=n*.36;b=n*.64;m=n*.06;r=n*.04;d.rounded_rectangle((a,m,b,n-m),r,fill=255);d.rounded_rectangle((m,a,n-m,b),r,fill=255)
def stit(d,n):
    d.polygon([(n*.5,n*.03),(n*.9,n*.17),(n*.9,n*.5),(n*.82,n*.7),(n*.68,n*.86),(n*.5,n*.97),(n*.32,n*.86),(n*.18,n*.7),(n*.1,n*.5),(n*.1,n*.17)],fill=255)
def list_(d,n): d.rounded_rectangle((n*.18,n*.06,n*.82,n*.94),n*.06,fill=255);[d.rectangle((n*.3,n*q,n*.7,n*(q+.07)),fill=0) for q in(.26,.44,.62)]
ikona(1,kriz);ikona(2,stit);ikona(3,list_)
V=y+rh+2;assert V<=504,V # posledni radky ma plny bod (hd_atlas)
b=A.crop((0,0,512,504)).tobytes()
o='/* genhud.py: pismo Oswald (SIL OFL) a ikony; znak, x, y, sirka, vyska, posun x/y od ucari, krok */\n#define HF_V %d\n#define HF_M %d\n'%(h1,h2)
o+='static const struct{unsigned short k;short x,y,w,h,ox,oy;float a;}hf_[]={'+','.join('{%d,%d,%d,%d,%d,%d,%d,%.2ff}'%g for g in G)+'};\n'
# jednoduche RLE: nula + pocet
r=[];i=0
while i<len(b):
    if b[i]==0:
        n=1
        while i+n<len(b) and n<255 and b[i+n]==0:n+=1
        r+=[0,n];i+=n
    else: r.append(b[i]);i+=1
o+='static const u8 hf_d[]={'+','.join(map(str,r))+'};\n';open('src/hudpismo.h','w').write(o);print(len(G),V,len(r),h1,h2);A.crop((0,0,512,504)).save('/tmp/claude-1000/s/809036990228/scratchpad/atlas.png')
