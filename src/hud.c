/* Mod "hud": maly moderni HUD misto puvodniho. Hra kresli kazdy ukazatel vlastni funkci (ds2GameUI_Instinct); tu zachytime, vezmeme si z prvku hodnotu
   a misto nej kreslime sve. Kdyz hra prvek schova (smrt, scena, nuz bez naboju), funkci nevola a my ho taky neukazeme. Diky tomu to plati i u pripojeneho hrace. */
#include "hudpismo.h"
static float s_ads; /* 0..1: jak moc se prave miri pres miridla */
enum{HD_ZDR=1,HD_VES=2,HD_NAB=4,HD_VSE=8,HD_ZBR=16,HD_ZAM=32,HD_DEN=64};
static struct{int zdr,ves,nab,vse,zbr;u32 m;}hd_n,hd_p;static int hd_hotovo;static u32 hd_tex,hd_t0;static float hd_dz=100,hd_dv=100;static int hd_oz=-1;static u32 hd_zt;
static int hd_zpms; /* 1 = zprava doprostred */ static char hd_zpr[96];static u32 hd_z0,hd_z1; /* hlaska hry, od kdy a naposledy kdy ji hra kreslila */
#ifdef TEST_FOTO /* obraz.txt = 9: pro srovnavaci fotky i puvodni HUD */
static int hd_zap(void){static int v=-1;if(v<0)v=opt("hud");return v&&ob_dbg!=9;}
#else
static int hd_zap(void){static int v=-1;if(v<0)v=opt("hud");return v;}
#endif
static void(SC*hC)(float,float,float,float),(SC*hT)(float,float),(SC*hV)(float,float),(SC*hB)(u32),(SC*hE)(void);
static float hS; /* 1 = jeden bod pri vysce 1080 */
static void hd_q(float x,float y,float w,float h){float t=(511.5f)/512;hT(t,t);hV(x,y);hT(t,t);hV(x+w,y);hT(t,t);hV(x+w,y+h);hT(t,t);hV(x,y+h);}
static float hd_zn(int k,float x,float y,float m,int kr){if(k<0x2e80)for(int i=0;i<(int)(sizeof(hf_)/sizeof(*hf_));i++)if(hf_[i].k==k){if(kr){float a=x+hf_[i].ox*m,b=y+hf_[i].oy*m,w=hf_[i].w*m,h=hf_[i].h*m,u=hf_[i].x/512.f,v=hf_[i].y/512.f,p=hf_[i].w/512.f,q=hf_[i].h/512.f;
    hT(u,v);hV(a,b);hT(u+p,v);hV(a+w,b);hT(u+p,v+q);hV(a+w,b+h);hT(u,v+q);hV(a,b+h);}return hf_[i].a*m;}return k>=0x2000?jp_zn(k,x,y,m*HF_M,kr):0;}
/* velikost = vyska velkych pismen; vraci sirku; zar 1 = zarovnat doprava */
static float hd_text(const char*s,int vel,float x,float y,float v,float mez,int zar,const float*c,float a){float m=v/(vel?HF_V:HF_M),w=0;for(int f=zar?0:1;f<3;f++){float p=x;if(f==1){hC(0,0,0,a*.55f);p+=1.6f*hS;}if(f==2)hC(c[0],c[1],c[2],a);
    for(const u8*q=(const u8*)s;*q;){int k=*q++;if(k>=0xe0&&*q&&q[1]){k=(k&15)<<12|(*q&63)<<6|(q[1]&63);q+=2;}else if(k>=0xc0&&*q)k=(k&31)<<6|(*q++&63);p+=hd_zn(k+(vel?0x1000:0),p,y+(f==1?1.6f*hS:0),m,f>0)+mez;}if(!f){w=p-x-mez;x-=w;}else w=p-x-mez;}return w;}
static void hd_cis(char*b,int n){char t[8];int k=0,j=0;if(n<0)n=0;do t[k++]='0'+n%10;while((n/=10)&&k<7);while(k)b[j++]=t[--k];b[j]=0;}
static void hd_atlas(void){static u8 a[512*512];int j=0;for(int i=0;i<(int)sizeof(hf_d)&&j<512*384;){if(hf_d[i]==0){int n=hf_d[i+1];i+=2;while(n--&&j<512*384)a[j++]=0;}else a[j++]=hf_d[i++];}
  for(int y=508;y<512;y++)for(int x=508;x<512;x++)a[y*512+x]=255; /* plny bod pro obdelniky */
  void(SC*tp)(u32,u32,int)=glp("glTexParameteri");void(SC*pi)(u32,int)=glp("glPixelStorei");((void(SC*)(int,u32*))glp("glGenTextures"))(1,&hd_tex);((void(SC*)(u32,u32))glp("glBindTexture"))(0xde1,hd_tex);
  pi(0xcf5,1);pi(0xcf2,0);pi(0xcf3,0);pi(0xcf4,0);tp(0xde1,0x2801,0x2703);tp(0xde1,0x2800,0x2601);tp(0xde1,0x2802,0x812f);tp(0xde1,0x2803,0x812f);tp(0xde1,0x813d,3);tp(0xde1,0x8191,1);
  ((void(SC*)(u32,int,int,int,int,int,u32,u32,const void*))glp("glTexImage2D"))(0xde1,0,0x803c,512,512,0,0x1906,0x1401,a);}
static const char*hd_zbran(int i){switch(i){case 0:return T_("CROWBAR","P\xc3\x81\xc4\x8cIDLO","バール");case 2:return"MOSSBERG";case 4:return"AK-47";case 6:return T_("MINIGUN","ROTA\xc4\x8cN\xc3\x8d KULOMET","ミニガン");case 8:return T_("KNIFE","N\xc5\xae\xc5\xbd","ナイフ");case 9:return T_("POISON","JED","毒");case 10:return"BERETTA";case 11:return T_("GRENADE","GRAN\xc3\x81T","手榴弾");case 12:return"HK G36";case 13:return T_("CROSSBOW","KU\xc5\xa0""E","クロスボウ");case 14:return"VINTOREZ";case 15:return"M4";}return 0;}
static void hd_stin(float x,float y,float w,float h,float a0,float a1){float t=511.5f/512;hC(0,0,0,a0);hT(t,t);hV(x,y+h);hC(0,0,0,0);hV(x,y);hC(0,0,0,0);hV(x+w,y);hC(0,0,0,a1);hV(x+w,y+h);}
static void hd_uk(int ik,int v,float*d,float x,float y,const float*c,float dt){char b[8];static const float bi[3]={.96f,.97f,.95f};float s=hS,f=zf(v/100.f,0,1);if(*d<v)*d=v;else *d+=(v-*d)*zf(dt*3.5f,0,1);
  hC(0,0,0,.5f);hd_zn(ik,x+1.5f*s,y-24*s+1.5f*s,24*s/48,1);hC(c[0],c[1],c[2],.95f);hd_zn(ik,x,y-24*s,24*s/48,1);hd_cis(b,v);hd_text(b,1,x+34*s,y,25*s,0,0,v<=25&&ik==1?c:bi,.96f);
  float X=x,Y=y+11*s,W=128*s,H_=4*s;hC(0,0,0,.45f);hd_q(X-s,Y-s,W+2*s,H_+2*s);hC(1,1,1,.13f);hd_q(X,Y,W,H_);hC(1,.95f,.85f,.55f);hd_q(X,Y,W*zf(*d/100.f,0,1),H_);hC(c[0],c[1],c[2],.95f);hd_q(X,Y,W*f,H_);}
static void hd_vykresli(float W,float Hh){u32 t=GetTickCount();float dt=zf((t-hd_t0)*.001f,0,.1f);hd_t0=t;hS=Hh/1080.f;if(hS<.62f)hS=.62f;float s=hS,L_=46*s,R=W-46*s,Y=Hh-52*s;static const float bi[3]={.96f,.97f,.95f},se[3]={.72f,.75f,.76f},cv[3]={.92f,.26f,.22f},zl[3]={.98f,.70f,.28f},mo[3]={.42f,.70f,.95f},ze[3]={.86f,.90f,.86f};
  hB(7);
  /* jemne ztmaveni v rozich, aby bylo cist i na svetlem podkladu */
  if(hd_p.m&(HD_ZDR|HD_VES))hd_stin(0,Hh-150*s,520*s,150*s,.42f,0);if(hd_p.m&(HD_NAB|HD_ZBR))hd_stin(W-460*s,Hh-160*s,460*s,160*s,0,.42f);
  if(hd_p.m&HD_ZDR){if(hd_oz>hd_p.zdr)hd_zt=t;hd_oz=hd_p.zdr;float c[3]={ze[0],ze[1],ze[2]};if(hd_p.zdr<=25){float a=(t%900)/900.f;a=a<.5f?a*2:2-a*2;c[0]=cv[0];c[1]=cv[1]+.25f*a;c[2]=cv[2]+.2f*a;}else if(t-hd_zt<260){c[0]=1;c[1]=.35f;c[2]=.3f;}hd_uk(1,hd_p.zdr,&hd_dz,L_,Y,c,dt);}
  if(hd_p.m&HD_VES&&hd_p.ves>0)hd_uk(2,hd_p.ves,&hd_dv,L_+168*s,Y,mo,dt);
  if(hd_p.m&HD_NAB){char b[12];float x=R;if(hd_p.m&HD_VSE){hd_cis(b,hd_p.vse);x-=hd_text(b,1,x,Y+15*s,20*s,0,1,se,.92f);x-=9*s;x-=hd_text("/",1,x,Y+15*s,20*s,0,1,se,.5f);x-=9*s;}hd_cis(b,hd_p.nab);hd_text(b,1,x,Y+15*s,38*s,0,1,hd_p.nab==0?cv:hd_p.nab<=5&&(hd_p.zbr==4||hd_p.zbr==12||hd_p.zbr==15||hd_p.zbr==10||hd_p.zbr==6)?zl:bi,.97f);}
  if(hd_p.m&HD_ZBR){const char*n=hd_zbran(hd_p.zbr);if(n)hd_text(n,0,R,hd_p.m&HD_NAB?Y-38*s:Y+15*s,(hd_p.m&HD_NAB?13:18)*s,1.6f*s,1,se,.9f);}
  if(hd_p.m&HD_DEN){float a=(t%1600)/1600.f;a=.6f+.4f*(a<.5f?a*2:2-a*2);hC(.98f,.86f,.5f,a);hd_zn(3,L_,40*s,24*s/48,1);hd_text(T_("NEW JOURNAL ENTRY","NOV\xc3\x9d Z\xc3\x81ZNAM V DEN\xc3\x8dKU","日誌に新しい記録"),0,L_+32*s,58*s,13*s,1.2f*s,0,se,a);}
  if(hd_zpr[0]){float a=zf((t-hd_z0)/250.f,0,1)*zf(1-((int)(t-hd_z1)-60)/350.f,0,1)*zf((3800-(int)(t-hd_z0))/600.f,0,1);if(a>0){if(hd_zpms){float w=hd_text(hd_zpr,0,0,-99*s,17*s,.6f*s,0,bi,0);hd_text(hd_zpr,0,(W-w)/2,Hh*.6f,17*s,.6f*s,0,bi,a*.95f);}else hd_text(hd_zpr,0,L_,96*s,15*s,.6f*s,0,bi,a*.95f);}else if(t-hd_z1>420)hd_zpr[0]=0;}
  if(hd_p.m&HD_ZAM){int g=(int)(6*s+.5f),d=(int)(8*s+.5f),w=(int)(2*s+.5f);if(w<1)w=1;float x=(float)(int)(W/2)-w/2,y=(float)(int)(Hh/2)-w/2;for(int f=0;f<2;f++){float o=f?0:1;if(f)hC(1,1,1,.88f);else hC(0,0,0,.45f);hd_q(x-g-d-o,y-o,d+2*o,w+2*o);hd_q(x+w+g-o,y-o,d+2*o,w+2*o);hd_q(x-o,y-g-d-o,w+2*o,d+2*o);hd_q(x-o,y+w+g-o,w+2*o,d+2*o);}}
  hE();}
static void hd_kresli(void){void*dc=((void*(SC*)(void))GetProcAddress(GetModuleHandleA("opengl32.dll"),"wglGetCurrentDC"))();if(!dc)return;int rc[4]={0};H u=GetModuleHandleA("user32.dll");void*w=((void*(SC*)(void*))GetProcAddress(u,"WindowFromDC"))(dc);if(!w)return;((int(SC*)(void*,int*))GetProcAddress(u,"GetClientRect"))(w,rc);float W=rc[2],Hh=rc[3];if(W<100||Hh<100)return;
#define G(r,n,a) static r(SC*n)a;if(!n)n=glp(#n);
  G(void,glEnable,(u32)) G(void,glDisable,(u32)) G(void,glPushAttrib,(u32)) G(void,glPopAttrib,(void)) G(void,glPushClientAttrib,(u32)) G(void,glPopClientAttrib,(void)) G(void,glMatrixMode,(u32)) G(void,glPushMatrix,(void)) G(void,glPopMatrix,(void)) G(void,glLoadIdentity,(void)) G(void,glOrtho,(double,double,double,double,double,double)) G(void,glViewport,(int,int,int,int)) G(void,glBlendFunc,(u32,u32)) G(void,glTexEnvi,(u32,u32,int)) G(void,glBindTexture,(u32,u32)) G(void,glActiveTextureARB,(u32)) G(void,glColorMask,(u8,u8,u8,u8)) G(void,glPolygonMode,(u32,u32)) G(void,glGetIntegerv,(u32,int*))
#undef G
  if(!hC){hC=glp("glColor4f");hT=glp("glTexCoord2f");hV=glp("glVertex2f");hB=glp("glBegin");hE=glp("glEnd");}
  glPushAttrib(0xfffff);glPushClientAttrib(0xffffffff);int nu=0;glGetIntegerv(0x84e2,&nu);if(nu>8)nu=8;if(glActiveTextureARB)for(int i=nu-1;i>=0;i--){glActiveTextureARB(0x84c0+i);glDisable(0xde1);glDisable(0x806f);glDisable(0x8513);glDisable(0xde0);glDisable(0x84f5);glDisable(0xc60);glDisable(0xc61);glDisable(0xc62);}
  static const unsigned short of[]={0x8620,0x8804,0xb71,0xb44,0xb50,0xb60,0xc11,0xb90,0xbc0};for(int i=0;i<9;i++)glDisable(of[i]);glPolygonMode(0x408,0x1b02);glColorMask(1,1,1,0);
  glMatrixMode(0x1702);glPushMatrix();glLoadIdentity();glMatrixMode(0x1701);glPushMatrix();glLoadIdentity();glOrtho(0,W,Hh,0,-1,1);glMatrixMode(0x1700);glPushMatrix();glLoadIdentity();glViewport(0,0,rc[2],rc[3]);
  glEnable(0xbe2);glBlendFunc(0x302,0x303);glEnable(0xde1);glTexEnvi(0x2300,0x2200,0x2100);if(!hd_tex)hd_atlas();glBindTexture(0xde1,hd_tex);hd_vykresli(W,Hh);
  glMatrixMode(0x1700);glPopMatrix();glMatrixMode(0x1701);glPopMatrix();glMatrixMode(0x1702);glPopMatrix();glPopClientAttrib();glPopAttrib();}
/* prvni zachyceny ukazatel snimku nakresli cely HUD (hodnoty z minuleho snimku), takze lezi pod nabidkou a diarem */
static void hd_zachyt(u32 b){if(!hd_hotovo){hd_hotovo=1;hd_p=hd_n;hd_n.m=0;if(!z_kr&&ob_ma())z_podklad();if(hd_p.m||hd_zpr[0])hd_kresli();}hd_n.m|=b;}
static const char*hd_jm(u32 e){static const char*TC(*g)(u32);if(!g)g=(void*)GetProcAddress(GetModuleHandleA("ds2ui.dll"),"?get_name@CWindow@ds2ui@@QBEPBDXZ");const char*n=g?g(e):0;return n?n:"";}
static void(TC*tt_hci)(u32,u32),(TC*tt_hob)(u32,u32);
#ifdef TEST_FOTO
static void hd_log(const char*n,int v){static char z[24][24];static int c;for(int i=0;i<c;i++)if(seq(z[i],n))return;if(c<24){int i=0;for(;n[i]&&i<23;i++)z[c][i]=n[i];z[c++][i]=0;L("HUD prvek %s = %d (z_kr %d)",n,v,z_kr);}}
#else
#define hd_log(n,v)
#endif
static void __attribute__((fastcall)) hci_c(u32 e,u32 x,u32 a){const char*n=hd_jm(e);int v=*(int*)(e+0x1b4);hd_log(n,v);
#ifdef TEST_FOTO
  if(ob_dbg==9){tt_hci(e,a);return;}
#endif
  if(seq(n,"health")){hd_zachyt(HD_ZDR);hd_n.zdr=v;}else if(seq(n,"armor")){hd_zachyt(HD_VES);hd_n.ves=v;}else if(seq(n,"loaded")){hd_zachyt(HD_NAB);hd_n.nab=v;}else if(seq(n,"all")){hd_zachyt(HD_VSE);hd_n.vse=v;}else tt_hci(e,a);}
static void __attribute__((fastcall)) hob_c(u32 e,u32 x,u32 a){const char*n=hd_jm(e);if(s_ads>.35f&&ob_zac(n,"sight_weapon_")&&!ob_ma2(n,"zoom"))return;if(!hd_zap()){tt_hob(e,a);return;}int v=*(int*)(e+0x1b8);hd_log(n,v);
  if(seq(n,"weapon_icons")){hd_zachyt(HD_ZBR);hd_n.zbr=v;}else if(seq(n,"journal_has_unread_pages"))hd_zachyt(HD_DEN);else if(ob_zac(n,"sight_weapon_")&&!ob_ma2(n,"zoom"))hd_zachyt(HD_ZAM);
  else if(seq(n,"hero_icons")||seq(n,"__icon_health")||seq(n,"__armor_icon")||seq(n,"__ammo")||seq(n,"__ammo_icons"))hd_zachyt(0);else tt_hob(e,a);}
static int hd_ma(int k){for(int i=0;i<(int)(sizeof(hf_)/sizeof(*hf_));i++)if(hf_[i].k==k)return 1;return jp_ma(k);}
/* "Hra byla ulozena" apod.; kdyz nase pismo nejaky znak nema (rustina), necha se puvodni */

/* text prvku: siroke znaky, ale s hodnotami kodovani 1250 */
static int hd_zprava(u32 e,int ms){
#ifdef TEST_FOTO
  if(ob_dbg==9)return 0;
#endif
  static int(SC*mb)(u32,u32,const char*,int,unsigned short*,int);if(!mb)mb=(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"MultiByteToWideChar");
  u32*q=(u32*)(e+0x1b0),n=q[6];const unsigned short*w=q[7]>=8?(const unsigned short*)q[2]:(const unsigned short*)(q+2);if(!n||n>60||!w)return 0;char b[96];int j=0;
  for(u32 i=0;i<n&&w[i]&&j<92;i++){int k=w[i];if(k=='\n'||k=='\r')k=' ';if(k>=0x80&&k<0x100){char c=k;unsigned short v=0;mb(1250,0,&c,1,&v,1);k=v;}if(!hd_ma(k))return 0;if(k<0x80)b[j++]=k;else if(k<0x800){b[j++]=0xc0|k>>6;b[j++]=0x80|(k&63);}else{b[j++]=0xe0|k>>12;b[j++]=0x80|(k>>6&63);b[j++]=0x80|(k&63);}}b[j]=0;if(!j)return 0;
  u32 t=GetTickCount();if(!seq(hd_zpr,b)||t-hd_z1>400){hd_z0=t;for(int i=0;i<=j;i++)hd_zpr[i]=b[i];}hd_z1=t;hd_zpms=ms;hd_zachyt(0);return 1;}
static void(TC*tt_est)(u32,u32);
static void __attribute__((fastcall)) est_c(u32 e,u32 x,u32 a){if(ob_ma2(hd_jm(e),"InfoMessage")){int p[2]={0,0},*q=((int*TC(*)(u32,int*))VT(e,0x40))(e,p);if(hd_zprava(e,q&&q[0]>200))return;}tt_est(e,a);}
static void hd_hooks(void){static int d;u32 u=(u32)GetModuleHandleA("ds2GameUI_Instinct.dll");static const u8 a[]={0x6a,0xff,0x68},b[]={0x83,0xec,0x10,0x8b,0x44,0x24,0x14};if(d||!u||!(hd_zap()||opt("mireni")))return;d=1;
  if(!same(u+0xc4b0,a,3)||!same(u+0xb210,b,7)){L("HUD: jiny kod, zustava puvodni");return;}tt_hob=hook(u+0xb210,(void*)hob_c,7);if(!hd_zap())return;tt_hci=hook(u+0xc4b0,(void*)hci_c,7);L("HUD ok");
{u32 y=(u32)GetModuleHandleA("ds2ui.dll");static const u8 c[]={0x6a,0xff,0x68};if(y&&same(y+0x41420,c,3))tt_est=hook(y+0x41420,(void*)est_c,7);}}
/* napovedy a leva zbran stejnym pismem; vola overlay() uvnitr sveho nastaveni GL */
static int ti_on(void);static void hd_hlaska(const char*t,int leva,float W,float Hh){static const float bi[3]={.96f,.97f,.95f},se[3]={.72f,.75f,.76f};if(!hd_tex||!hC)return;hS=Hh/1080.f;if(hS<.62f)hS=.62f;((void(SC*)(u32,u32))glp("glBindTexture"))(0xde1,hd_tex);hB(7);
  if(leva)hd_text(t,0,W-46*hS,Hh-116*hS,13*hS,.8f*hS,1,se,.9f);else{{float w=0,m=17*hS/HF_M;for(const u8*q=(const u8*)t;*q;){int c=*q++;if(c>=0xe0&&*q&&q[1]){c=(c&15)<<12|(*q&63)<<6|(q[1]&63);q+=2;}else if(c>=0xc0&&*q)c=(c&31)<<6|(*q++&63);w+=hd_zn(c,0,0,m,0)+.6f*hS;}
    float y=Hh*(ti_on()?.64f:.76f),h=40*hS,x=(W-w)/2,e=60*hS,u=511.5f/512;hC(0,0,0,.42f);hd_q(x,y-h*.72f,w,h);for(int z=0;z<2;z++){float a=z?x+w+e:x-e,b=z?x+w:x;hC(0,0,0,0);hT(u,u);hV(a,y-h*.72f);hC(0,0,0,.42f);hV(b,y-h*.72f);hV(b,y+h*.28f);hC(0,0,0,0);hV(a,y+h*.28f);}
    hd_text(t,0,x,y,17*hS,.6f*hS,0,bi,.95f);}}hE();}
