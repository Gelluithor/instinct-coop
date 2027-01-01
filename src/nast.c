/* Pohodli: zorne pole, prima mys, cesta k cili, smer zasahu, titulky, uklid automatickych pozic.
   Hostitel -> hrac {EC,19} s typem 7/8 = cesta (cil/spinac), {EC,23} titulek, {EC,24} odkud prisel zasah. */
static int optn(const char*k,int d){for(int i=0;i<nopts;i++)if(seq(opts[i].k,k))return opts[i].n;return d;}
static int l_optn(LS*l){const char*s=lstr(l,1);lpn(l,s?optn(s,(int)lnum(l,2)):0);return 1;}
static void*wfn(const char*m,const char*n){H h=GetModuleHandleA(m);return h?(void*)GetProcAddress(h,n):0;}
/* ---- zorne pole ---- pohled ma na +0x104 uhel (vodorovny, stupne); z nej hra pocita obraz i to, co je videt */
static float na_tan(float st){float a=st*.00872665f,c=s_sin(a+1.5707963f);return c<.01f?100:s_sin(a)/c;}
static float na_atan(float t){float lo=1,hi=170;for(int i=0;i<22;i++){float m=(lo+hi)/2;if(na_tan(m)<t)lo=m;else hi=m;}return(lo+hi)/2;}
static void(TC*tt_pohled)(u32);static float na_fov(float f,int sire){ /* uhel hry je vodorovny (90) na kazde obrazovce, na sirokouhle je tedy obraz shora oriznuty; pri priblizeni se rozsireni ztraci */
  float k=na_tan((float)sire);if(k<1.01f)return f;return na_atan(na_tan(f)*(1+(k-1)*zf((f/90-.5f)/.5f,0,1)));}
static void TC pohled_c(u32 v){float*f=(float*)(v+0x104),puv=*f;static int s=-1;if(s<0)s=optn("fov",0);int zm=0;
#ifdef TEST_FOTO
  {static float p;if(s_abs(p-puv)>.5f){p=puv;L("FOV hry %d/10 hraje %d",(int)(puv*10),z_hraje());}}
#endif
  if((u32)__builtin_return_address(0)-rnd==0x41721&&s>90&&s<=130&&puv>5&&puv<120&&z_hraje()){*f=na_fov(puv,s);zm=1;}
  tt_pohled(v);if(zm)*f=puv;}
/* ---- prima mys: hra cte polohu kurzoru, takze dedi zrychleni ukazatele ze systemu. Tady se bere pohyb primo z mysi. ---- */
typedef struct{int x,y;}Bod;static int(SC*o_gcp)(Bod*);static int(SC*o_scp)(int,int);static volatile long mx_,my_,m_ud;static volatile int m_abs;static int m_stred[2],m_bez,m_vyp;
static u32 SC mys_okno(u32 h,u32 m,u32 w,u32 l){static u32(SC*dw)(u32,u32,u32,u32);static u32(SC*gr)(u32,u32,void*,u32*,u32);if(!dw)dw=wfn("user32.dll","DefWindowProcA");if(!gr)gr=wfn("user32.dll","GetRawInputData");
  if(m==0xff){u32 b[16],n=sizeof b;if(gr(l,0x10000003,b,&n,16)!=(u32)-1&&b[0]==0){if(((unsigned short*)(b+4))[0]&1)m_abs=1;else{__sync_fetch_and_add(&mx_,(long)b[7]);__sync_fetch_and_add(&my_,(long)b[8]);if(b[7]|b[8])__sync_fetch_and_add(&m_ud,1);}}}
  return dw(h,m,w,l);}
static u32 SC mys_vlakno(void*x){(void)x;static struct{u32 st,pr,ce,we,in,ic,cu,br;const char*mn,*cn;}wc;wc.pr=(u32)mys_okno;wc.cn="CoopMys";wc.in=(u32)GetModuleHandleA(0);((unsigned short(SC*)(void*))wfn("user32.dll","RegisterClassA"))(&wc);
  u32 h=((u32(SC*)(u32,const char*,const char*,u32,int,int,int,int,int,u32,u32,void*))wfn("user32.dll","CreateWindowExA"))(0,"CoopMys","",0,0,0,0,0,-3,0,wc.in,0);
  struct{unsigned short p,u;u32 f,h;}r={1,2,0x100,h};int ok=h&&((int(SC*)(void*,u32,u32))wfn("user32.dll","RegisterRawInputDevices"))(&r,1,12);L("MYS prima: %s",ok?"ano":"nejde");if(!ok){m_vyp=1;return 0;}
  int(SC*gm)(void*,u32,u32,u32)=wfn("user32.dll","GetMessageA");u32(SC*dm)(void*)=wfn("user32.dll","DispatchMessageA");u32 m[8];while(gm(m,0,0,0)>0)dm(m);return 0;}
static int SC scp_c(int x,int y){int r=o_scp(x,y);m_stred[0]=x;m_stred[1]=y;return r;}
static int SC gcp_c(Bod*p){int r=o_gcp(p);long dx=__sync_lock_test_and_set(&mx_,0),dy=__sync_lock_test_and_set(&my_,0),ud=__sync_lock_test_and_set(&m_ud,0);if(m_vyp)return r;
  if(m_abs){m_vyp=1;L("MYS: zarizeni s absolutni polohou, zustava kurzor");return r;}int px=p->x-m_stred[0],py=p->y-m_stred[1];
  if(ud){m_bez=0;u32 pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid==GetCurrentProcessId()){p->x=m_stred[0]+(int)dx;p->y=m_stred[1]+(int)dy;}
#ifdef TEST_FOTO
    static int q;if(q++<12)L("MYS kurzor %d %d, prima %d %d",px,py,(int)dx,(int)dy);
#endif
  }else if((px||py)&&++m_bez>40){m_vyp=1;L("MYS: system pohyb neposila, zustava kurzor");}
  return r;}
static void na_iat(u32 at,void*fn){u32 o;((int(SC*)(u32,u32,u32,u32*))wfn("kernel32.dll","VirtualProtect"))(at,4,0x40,&o);*(void**)at=fn;}
static void na_hooks(void){static int d;if(d)return;d=1;static const u8 b[]={0x81,0xec,0x4c,1,0,0};if(rnd&&same(rnd+0x8660,b,6))tt_pohled=hook(rnd+0x8660,(void*)pohled_c,6);else L("FOV: jiny render");
  if(opt("mys")){o_gcp=*(void**)(k+0x66180);o_scp=*(void**)(k+0x6616c);if((void*)o_gcp==wfn("user32.dll","GetCursorPos")&&(void*)o_scp==wfn("user32.dll","SetCursorPos")){na_iat(k+0x66180,(void*)gcp_c);na_iat(k+0x6616c,(void*)scp_c);((u32(SC*)(void*,u32,void*,void*,u32,u32*))wfn("kernel32.dll","CreateThread"))(0,0,(void*)mys_vlakno,0,0,0);}else L("MYS: jiny kernel");}}
/* ---- soubory ---- */
static u8*na_soubor(const char*n,u32*len){H f=CreateFileA(n,0x80000000,3,0,3,0,0);if(f==(H)-1)return 0;u32 l=((u32(SC*)(H,u32*))wfn("kernel32.dll","GetFileSize"))(f,0),r=0;u8*b=VirtualAlloc(0,l+16,0x3000,4);if(b)((int(SC*)(H,void*,u32,u32*,void*))wfn("kernel32.dll","ReadFile"))(f,b,l,&r,0);((int(SC*)(H))wfn("kernel32.dll","CloseHandle"))(f);if(len)*len=r;return b;}
/* ---- cesta k cili: hruba navigacni sit z gencesty.py ---- */
typedef unsigned short u16_;static u8*ce_b;static u32 ce_l;static struct{char m[20];int n,h;short*p;u16_*e;u32*z,*s;float*d;u16_*pr;u32*hp;int*hi;u8*bl;}ce;
static float ce_dv[96][3];static int ce_nd;
static int ce_mapa(const char*m){if(ce.n&&seq(ce.m,m))return 1;if(!ce_b){ce_b=na_soubor("gameres/coop_cesty.bin",&ce_l);if(!ce_b){static int q;if(!q++)L("CESTA: chybi coop_cesty.bin");return 0;}}
  u8*b=ce_b+4,*k_=ce_b+ce_l;if(ce_l<8||*(u32*)ce_b!=0x31534543)return 0;while(b+28<=k_){int n=*(int*)(b+20),h=*(int*)(b+24);if(n<=0||n>65000||h<0||h>400000||b+28+n*6+h*6>k_)return 0;if(!seq((char*)b,m)){b+=28+n*6+h*6;continue;}
    static u8*pam;if(pam)((int(SC*)(void*,u32,u32))wfn("kernel32.dll","VirtualFree"))(pam,0,0x8000);u32 v=(n+1)*4+h*8+n*4+n*2+n*4+n*4+h+64;pam=VirtualAlloc(0,v,0x3000,4);if(!pam){ce.n=0;return 0;}
    memcpy(ce.m,b,20);ce.n=n;ce.h=h;ce.p=(short*)(b+28);ce.e=(u16_*)(b+28+n*6);u8*q=pam;ce.z=(u32*)q;q+=(n+1)*4;ce.s=(u32*)q;q+=h*8;ce.d=(float*)q;q+=n*4;ce.hp=(u32*)q;q+=n*4;ce.hi=(int*)q;q+=n*4;ce.pr=(u16_*)q;q+=n*2;ce.bl=q;
    for(int i=0;i<h;i++){ce.z[ce.e[i*3]+1]++;ce.z[ce.e[i*3+1]+1]++;}for(int i=0;i<n;i++)ce.z[i+1]+=ce.z[i];u32*t=(u32*)ce.d;for(int i=0;i<n;i++)t[i]=ce.z[i];for(int i=0;i<h;i++){ce.s[t[ce.e[i*3]]++]=i;ce.s[t[ce.e[i*3+1]]++]=i;}
    L("CESTA: sit %s, %d bodu, %d spoju",m,n,h);return 1;}
  return 0;}
static void ce_bod(int i,float*o){for(int j=0;j<3;j++)o[j]=ce.p[i*3+j]*4.f;}
static int ce_blizko(const float*p){int r=-1;float n=1e18f;for(int i=0;i<ce.n;i++){float q[3];ce_bod(i,q);float x=q[0]-p[0],y=q[1]-p[1],z=q[2]-p[2],d=x*x+y*y+9*z*z;if(d<n){n=d;r=i;}}return r;}
static int ce_pres(const float*a,const float*b,const float*d){float x=b[0]-a[0],y=b[1]-a[1],l=x*x+y*y,t=l<1?0:zf(((d[0]-a[0])*x+(d[1]-a[1])*y)/l,0,1),u=a[0]+x*t-d[0],v=a[1]+y*t-d[1],z=a[2]+(b[2]-a[2])*t-d[2];return u*u+v*v<70*70&&z<150&&z>-170;}
/* coop_c_dvere(poradi od 1, x, y, z): zamcene dvere; 0 = smazat seznam */
static int l_dvere(LS*l){int i=(int)lnum(l,1);if(i<=0){ce_nd=0;return 0;}if(i<=96){for(int j=0;j<3;j++)ce_dv[i-1][j]=(float)lnum(l,2+j);if(i>ce_nd)ce_nd=i;}return 0;}
static void ce_tam(int*pn,int v){int i=ce.hi[v];if(i<0){i=(*pn)++;ce.hp[i]=v;ce.hi[v]=i;}while(i){int r=(i-1)/2;if(ce.d[ce.hp[r]]<=ce.d[v])break;ce.hp[i]=ce.hp[r];ce.hi[ce.hp[i]]=i;i=r;}ce.hp[i]=v;ce.hi[v]=i;}
static int ce_ven(int*pn){int r=ce.hp[0],n=--*pn;ce.hi[r]=-2;if(n){int v=ce.hp[n],i=0;for(;;){int c=2*i+1;if(c>=n)break;if(c+1<n&&ce.d[ce.hp[c+1]]<ce.d[ce.hp[c]])c++;if(ce.d[v]<=ce.d[ce.hp[c]])break;ce.hp[i]=ce.hp[c];ce.hi[ce.hp[i]]=i;i=c;}ce.hp[i]=v;ce.hi[v]=i;}return r;}
/* coop_c_cesta(sit, id hrace, cil x,y,z) -> metry (-1 = nejde), cena, cislo prvnich zamcenych dveri na ceste, dalsi bod x,y,z */
static int l_cesta(LS*l){const char*m=lstr(l,1);u32 a=ak_postava(pl_by_id((u32)(long long)lnum(l,2)));if(!m||!a||!ce_mapa(m)){lpn(l,-1);return 1;}float g[3],o[4],od[3];for(int i=0;i<3;i++)g[i]=(float)lnum(l,3+i);float*e=((float*TC(*)(u32,float*))VT(a,0x104))(a,o);for(int i=0;i<3;i++)od[i]=e[i];
  float noh[3]={od[0],od[1],od[2]-60},gd[3]={g[0],g[1],g[2]};{float dolu[3]={0,0,-1},q[3]={g[0],g[1],g[2]};float d=ak_paprsek(a,q,dolu,600,0x103);if(d<600)gd[2]=g[2]-d+10;}
  int z=ce_blizko(noh),c=ce_blizko(gd);
  /* zamcene dvere zdrazi spoje, ktere jimi vedou */
  memset(ce.bl,0,ce.h);for(int i=0;i<ce.h&&ce_nd;i++){float p[3],q[3];ce_bod(ce.e[i*3],p);ce_bod(ce.e[i*3+1],q);for(int d=0;d<ce_nd;d++)if(s_abs(p[0]-ce_dv[d][0])<700&&s_abs(p[1]-ce_dv[d][1])<700&&ce_pres(p,q,ce_dv[d])){ce.bl[i]=d+1;break;}}
  for(int i=0;i<ce.n;i++){ce.d[i]=1e18f;ce.hi[i]=-1;}int n=0;ce.d[c]=0;ce.pr[c]=c;ce_tam(&n,c); /* od cile k hraci, cesta se pak cte dopredu */
  while(n){int u=ce_ven(&n);if(u==z)break;for(u32 q=ce.z[u];q<ce.z[u+1];q++){int h=ce.s[q],v=ce.e[h*3]==u?ce.e[h*3+1]:ce.e[h*3];float d=ce.d[u]+ce.e[h*3+2]*4.f+(ce.bl[h]?30000.f:0);if(d<ce.d[v]&&ce.hi[v]!=-2){ce.d[v]=d;ce.pr[v]=u;ce_tam(&n,v);}}}
  if(ce.d[z]>=1e18f){lpn(l,-1);return 1;}
  float del=0,b[3],p[3],vid[3];int dv=0,mam=0,i=z,kr=0;for(int j=0;j<3;j++){p[j]=noh[j];vid[j]=gd[j];}
  for(;kr<6000;kr++){ce_bod(i,b);float x=b[0]-p[0],y=b[1]-p[1],w=b[2]-p[2];del+=l_odm(x*x+y*y+w*w);
    if(del<1100||!mam){float s[3]={b[0]-od[0],b[1]-od[1],b[2]+45-od[2]},v=l_odm(s[0]*s[0]+s[1]*s[1]+s[2]*s[2]);if(s[0]*s[0]+s[1]*s[1]>64*64||s[2]>50||s[2]<-130){for(int j=0;j<3;j++)s[j]/=v;int vi=ak_paprsek(a,od,s,v,0x103)>=v-12;if(vi||!mam){if(vi||del>100||i==c){for(int j=0;j<3;j++)vid[j]=b[j]+(j==2?45:0);mam=vi?2:1;}}}}
    memcpy(p,b,12);if(i==c)break;int nx=ce.pr[i];if(!dv)for(u32 q=ce.z[i];q<ce.z[i+1];q++){int h=ce.s[q];if((ce.e[h*3]==nx||ce.e[h*3+1]==nx)&&ce.bl[h]){dv=ce.bl[h];break;}}i=nx;}
  {float x=g[0]-od[0],y=g[1]-od[1],w=g[2]-od[2],v=l_odm(x*x+y*y+w*w);if(!mam||v<260||(del<1100&&i==c&&v<900)){float s[3]={x/v,y/v,w/v};if(!mam||v<260||ak_paprsek(a,od,s,v,0x103)>=v-60)for(int j=0;j<3;j++)vid[j]=g[j];}x=vid[0]-od[0];y=vid[1]-od[1];if(del<260||(x*x+y*y<75*75&&s_abs(vid[2]-od[2])<130))for(int j=0;j<3;j++)vid[j]=g[j];/* sit tu konci: rovnou k cili */x=g[0]-p[0];y=g[1]-p[1];w=g[2]-p[2];del+=l_odm(x*x+y*y);if(v<300)del=v;}
  lpn(l,del/64);lpn(l,ce.d[z]);lpn(l,dv);for(int j=0;j<3;j++)lpn(l,vid[j]);return 6;}
/* zprava jen jednomu hraci */
static void na_jednomu(u32 id,u8*b,int n){u32*p=pl_by_id(id);if(!p)return;u32 d=ak_dpn(p);if(d==1||!d)ak_prijem(b,n);else raw_to(d,b,n);}
/* coop_c_cznacka(id, typ 7 cil / 8 spinac / 0 zrusit, metry, x, y, z) */
static int l_cznacka(LS*l){u8 b[20]={0xEC,19,(u8)(int)lnum(l,2),4};*(u32*)(b+4)=(u32)(int)lnum(l,3);for(int i=0;i<3;i++)*(float*)(b+8+4*i)=(float)lnum(l,4+i);na_jednomu((u32)(long long)lnum(l,1),b,20);return 0;}
/* ---- misto vedle spoluhrace ---- coop_c_misto(id, poradi) -> x,y volneho mista, nebo nic; poradi -1 = x,y,z podlahy pod hracem */
static int l_misto(LS*l){u32 a=ak_postava(pl_by_id((u32)(long long)lnum(l,1)));int k0=(int)lnum(l,2);if(!a)return 0;float o[4],*e=((float*TC(*)(u32,float*))VT(a,0x104))(a,o),od[3]={e[0],e[1],e[2]-20},dolu[3]={0,0,-1};float zem=ak_paprsek(a,od,dolu,900,0x103);if(zem>=900)return 0;if(k0<0){lpn(l,od[0]);lpn(l,od[1]);lpn(l,od[2]-zem);return 3;}
  for(int r=0;r<2;r++)for(int i=0;i<12;i++){float u=(k0*4+i*5)%12*.5235988f,s[3]={s_sin(u+1.5707963f),s_sin(u),0},R=r?58:78;if(ak_paprsek(a,od,s,R+26,0x103)<R+25)continue;float n[3]={od[0],od[1],od[2]-(zem>64?24:zem*.4f)};if(ak_paprsek(a,n,s,R+26,0x103)<R+25)continue;
    float q[3]={od[0]+s[0]*R,od[1]+s[1]*R,od[2]};float z=ak_paprsek(a,q,dolu,900,0x103);if(z>zem+30||z<zem-30)continue;lpn(l,q[0]);lpn(l,q[1]);return 2;}
  return 0;}
/* ---- odkud prisel zasah ---- */
static struct{float p[3];u32 t;float s;}zs_[4];
static int l_odkud(LS*l){u8 b[20]={0xEC,24,(u8)zf((float)lnum(l,5),1,100),0};for(int i=0;i<3;i++)*(float*)(b+4+4*i)=(float)lnum(l,2+i);na_jednomu((u32)(long long)lnum(l,1),b,16);return 0;}
/* ---- titulky: hostitel posle klice textu, kazdy hrac si je precte ve svem jazyce ---- */
static struct{char kdo[64],t[900];u32 od,ms;}ti_;static u8*lg_;static u32 lg_l;
static const u16_ cp50[128]={0x20ac,0,0x201a,0,0x201e,0x2026,0x2020,0x2021,0,0x2030,0x160,0x2039,0x15a,0x164,0x17d,0x179,0,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0,0x2122,0x161,0x203a,0x15b,0x165,0x17e,0x17a,0xa0,0x2c7,0x2d8,0x141,0xa4,0x104,0xa6,0xa7,0xa8,0xa9,0x15e,0xab,0xac,0xad,0xae,0x17b,0xb0,0xb1,0x2db,0x142,0xb4,0xb5,0xb6,0xb7,0xb8,0x105,0x15f,0xbb,0x13d,0x2dd,0x13e,0x17c,0x154,0xc1,0xc2,0x102,0xc4,0x139,0x106,0xc7,0x10c,0xc9,0x118,0xcb,0x11a,0xcd,0xce,0x10e,0x110,0x143,0x147,0xd3,0xd4,0x150,0xd6,0xd7,0x158,0x16e,0xda,0x170,0xdc,0xdd,0x162,0xdf,0x155,0xe1,0xe2,0x103,0xe4,0x13a,0x107,0xe7,0x10d,0xe9,0x119,0xeb,0x11b,0xed,0xee,0x10f,0x111,0x144,0x148,0xf3,0xf4,0x151,0xf6,0xf7,0x159,0x16f,0xfa,0x171,0xfc,0xfd,0x163,0x2d9};
static int lg_cti(void){if(!lg_)lg_=na_soubor("gameres/localization/scripts/instinct/ui_strings.lang",&lg_l);return lg_!=0;}
/* ruska verze hry ma texty v kodovani 1251 (cestina, polstina a anglictina 1250): v uvozovkach je vic azbuky nez latinky */
static int rusky(void){static int r=-1;if(r<0){if(jz()==2||!lg_cti())return 0;int hi=0,lo=0,q=0;for(u32 i=0;i<lg_l;i++){u8 c=lg_[i];if(c=='"')q=!q;else if(c=='\n')q=0;else if(q){if(c>=0xc0)hi++;else if((c|32)>='a'&&(c|32)<='z')lo++;}}r=hi>lo;if(r)L("TITULKY: azbuka");}return r;}
static u32 kod(u8 c){if(c<128)return c;if(rusky()){if(c>=0xc0)return 0x410+c-0xc0;if(c==0xa8)return 0x401;if(c==0xb8)return 0x451;}return cp50[c-128];}
static int ti_text(const char*kl,char*o,int max){if(!lg_cti())return 0;int kn=l_delka(kl);if(!kn)return 0;
  for(u8*p=lg_,*e=lg_+lg_l;p+kn<e;){int i=0;while(i<kn&&p[i]==(u8)kl[i])i++;if(i==kn&&(p[i]==' '||p[i]=='\t')){p+=kn;while(p<e&&*p!='"'&&*p!='\n')p++;if(*p!='"')return 0;p++;int j=0,tg=0;for(;p<e&&*p!='"'&&*p!='\r'&&*p!='\n'&&j<max-4;p++){u32 c=*p;if(c=='<'){tg=1;continue;}if(tg){if(c=='>')tg=0;continue;}if(c=='\\'&&p[1]=='n'){p++;if(jz()==2)continue;c=' ';}if(c>=128&&jz()==2){o[j++]=c;continue;}c=kod(c);if(c==0x2013||c==0x2014)c='-';if(c==0x201e||c==0x201c||c==0x201d)c='"';if(c==0x2018||c==0x2019)c='\'';if(c==0xa0)c=' ';if(!c)continue;if(c<128)o[j++]=c;else if(c<0x800){o[j++]=0xc0|c>>6;o[j++]=0x80|(c&63);}else{o[j++]=0xe0|c>>12;o[j++]=0x80|(c>>6&63);o[j++]=0x80|(c&63);}}o[j]=0;return j;}
    while(p<e&&*p!='\n')p++;p++;}
  return 0;}
/* coop_c_titulek(klic mluvciho, klic textu, ms, za kolik ms od zacatku nahravky, 1 = prvni radek rozhovoru)
   Cely rozpis odejde hned se zvukem a kazdy pocitac si ho odmeruje sam: pri uvodni obrazovce kapitoly cas hry stoji, ale zvuk uz hraje */
static int l_titulek(LS*l){const char*a=lstr(l,1),*t=lstr(l,2);if(!a||!t)return 0;int ms=(int)lnum(l,3)/10,za=(int)lnum(l,4)/10,n=l_delka(a),m=l_delka(t);if(n+m>120)return 0;u8 b[140]={0xEC,23,(u8)ms,(u8)(ms>>8),(u8)za,(u8)(za>>8),(u8)(int)lnum(l,5)};memcpy(b+7,a,n);b[7+n]='\t';memcpy(b+8+n,t,m);ak_vsem(b,8+n+m);ak_prijem(b,8+n+m);return 0;}
static struct{char k[124];u32 za,ms;}tf_[48];static int tf_n,tf_i;static float tf_c;
static int ti_ukaz(char*b,u32 ms){char*t=b;while(*t&&*t!='\t')t++;if(!*t)return 1;*t++=0;static char x[900];if(!ti_text(t,x,sizeof x)){L("TITULKY: chybi %s",t);return 1;}
    char w[64];w[0]=0;ti_text(b,w,sizeof w);char*q=w;while(*q=='-'||*q==' ')q++;int i=0;while(q[i]&&i<62){ti_.kdo[i]=q[i];i++;}ti_.kdo[i]=0;memcpy(ti_.t,x,sizeof x);ti_.od=GetTickCount();ti_.ms=ms;
#ifdef TEST_FOTO
    L("TITULEK %d ms: %s",(int)tf_c,t);
#endif
    return 1;}
static void ti_zrus(void){tf_n=tf_i=0;ti_.ms=0;}
/* komiks s vlastnim textem (konec kapitoly, titulky hry): rozhovor tim skoncil; uvodni obrazovky s datem ne */
static void ti_komiks(const char*n){for(const char*c=n;c&&*c;c++)if(pre(c,"intro")||pre(c,"black"))return;ti_zrus();}
static void na_snimek(void){static u32 t0;static float g0;u32 t=GetTickCount();float r=(float)(t-t0),g=cl?cl_now():0,d=g-g0;t0=t;g0=g;if(tf_i>=tf_n)return;if(z_leta())d=r;else if(d<0)d=0;else if(d>r+250)d=r;tf_c+=d;
  while(tf_i<tf_n&&tf_c>=tf_[tf_i].za){int i=tf_i++;if(tf_c<tf_[i].za+tf_[i].ms)ti_ukaz(tf_[i].k,tf_[i].ms-(u32)(tf_c-tf_[i].za));}}
static int na_prijem(const u8*d,u32 n){if(d[1]==24&&n==16){float p[3];memcpy(p,d+4,12);int j=0;u32 t=GetTickCount();for(int i=0;i<4;i++){float x=zs_[i].p[0]-p[0],y=zs_[i].p[1]-p[1];if(zs_[i].t&&t-zs_[i].t<1500&&x*x+y*y<200*200){j=i;break;}if(zs_[i].t<zs_[j].t)j=i;}memcpy(zs_[j].p,p,12);zs_[j].t=t;zs_[j].s=.45f+d[2]*.02f;if(zs_[j].s>1)zs_[j].s=1;return 1;}
  if(d[1]==23&&n>8&&n<131){if(!optn("titulky",2))return 1;if(d[6]){tf_n=tf_i=0;tf_c=0;ti_.ms=0;}if(tf_n>=48)return 1;memcpy(tf_[tf_n].k,d+7,n-7);tf_[tf_n].k[n-7]=0;tf_[tf_n].ms=(d[2]|d[3]<<8)*10;tf_[tf_n].za=(d[4]|d[5]<<8)*10;tf_n++;return 1;}
  return 0;}
static void na_reset(void){memset(zs_,0,sizeof zs_);}
static int ti_on(void){return ti_.ms&&GetTickCount()-ti_.od<ti_.ms;}
static int na_vidi(void){u32 n=GetTickCount();if(ti_.ms&&n-ti_.od<ti_.ms)return 1;for(int i=0;i<4;i++)if(zs_[i].t&&n-zs_[i].t<1400)return 1;return 0;}
/* delka kousku, ktery se nesmi roztrhnout: slovo, nebo jeden japonsky znak s interpunkci, ktera nesmi zacinat radek (a s uvozovkou, ktera nesmi koncit) */
static int ti_cj(const u8*p){return p[0]>=0xe3&&p[0]<0xf0&&p[1]&&p[2]?(p[0]&15)<<12|(p[1]&63)<<6|(p[2]&63):0;}
static int ti_kus(const char*q0){const u8*q=(const u8*)q0,*p=q;static const u16_ ne[]={0x3001,0x3002,0x300d,0x300f,0x3041,0x3043,0x3045,0x3047,0x3049,0x3063,0x3083,0x3085,0x3087,0x30a1,0x30a3,0x30a5,0x30a7,0x30a9,0x30c3,0x30e3,0x30e5,0x30e7,0x30fb,0x30fc,0xff01,0xff09,0xff0c,0xff1a,0xff1f};
  if(!ti_cj(p)){while(*p&&*p!=' '&&!ti_cj(p))p++;if(p-q>90)return 90;}else{while(ti_cj(p)==0x300c||ti_cj(p)==0xff08)p+=3;if(ti_cj(p))p+=3;}
  for(;;){int c=ti_cj(p),j=0;for(int i=0;i<(int)(sizeof ne/sizeof*ne);i++)j|=ne[i]==c;if(c&&j)p+=3;else if(p[0]==0xe2&&p[1]==0x80&&p[2]==0xa6)p+=3;else break;}return(int)(p-q);}
static void na_kresli(float W,float Hh,float s){u32 n=GetTickCount();
  if(opt("smer")&&!ti_jen)for(int i=0;i<4;i++){u32 a=n-zs_[i].t;if(!zs_[i].t||a>=1400)continue;float*p=zs_[i].p,x=mV[0]*p[0]+mV[4]*p[1]+mV[8]*p[2]+mV[12],z=mV[2]*p[0]+mV[6]*p[1]+mV[10]*p[2]+mV[14],l=l_odm(x*x+z*z);if(l<1)continue;x/=l;z/=l; /* dopredu = nahoru na obrazovce */
    float al=(a<900?1:(1400-a)/500.f)*zs_[i].s,r0=128*s,t=511.5f/512;for(int v=0;v<2;v++){float r1=r0-(v?0:2)*s,r2=r0+(v?9:11)*s;hC(v?.95f:0,v?.22f:0,v?.16f:0,al*(v?.9f:.4f));for(int j=-5;j<5;j++){float u0=j*.075f,u1=(j+1)*.075f,k0=1-s_abs((float)j)/5.5f,k1=1-s_abs((float)(j+1))/5.5f,c0=s_sin(u0+1.5707963f),s0=s_sin(u0),c1=s_sin(u1+1.5707963f),s1=s_sin(u1);
      float ax=x*c0-z*s0,ay=x*s0+z*c0,bx=x*c1-z*s1,by=x*s1+z*c1,q0=r1+(r2-r1)*(.25f+.75f*k0),q1=r1+(r2-r1)*(.25f+.75f*k1);hT(t,t);hV(W/2+ax*r1,Hh/2+ay*r1);hT(t,t);hV(W/2+bx*r1,Hh/2+by*r1);hT(t,t);hV(W/2+bx*q1,Hh/2+by*q1);hT(t,t);hV(W/2+ax*q0,Hh/2+ay*q0);}}}
  if(ti_.ms&&n-ti_.od<ti_.ms){u32 a=n-ti_.od;float al=zf(a/150.f,0,1)*zf((ti_.ms-a)/200.f,0,1);int vel=optn("titulky",2);float v=(vel==1?17:vel==3?29:22)*s,mez=.5f*s,mx=W*.66f<1150*s?W*.66f:1150*s;static char r[14][200];int nr=0,j=0;const char*q=ti_.t;
    while(*q&&nr<14){int mz=0;while(*q==' '){q++;mz=1;}const char*w=q+ti_kus(q);int d=(int)(w-q);if(!d)break;if(d>90)d=90;char z[300];int m=j;memcpy(z,r[nr],j);if(j&&mz)z[m++]=' ';memcpy(z+m,q,d);z[m+d]=0;if(j&&(m+d>190||ak_sirka(z,0,v,mez)>mx)){r[nr][j]=0;if(++nr>=14){j=0;break;}memcpy(r[nr],q,d);j=d;}else{memcpy(r[nr],z,m+d);j=m+d;}r[nr][j]=0;q=w;}
    if(nr<14&&j)nr++;int pr0=0;if(nr>2){/* dlouha replika po dvou radcich, cas podle delky */int ce_=0,po=0;for(int i=0;i<nr;i++)for(char*c=r[i];*c;c++)ce_++;for(pr0=0;pr0+2<nr;pr0+=2){for(int i=pr0;i<pr0+2;i++)for(char*c=r[i];*c;c++)po++;if(a<(float)ti_.ms*po/ce_)break;}nr=nr-pr0<2?nr-pr0:2;}
    float rh=v*1.75f,sm=0;for(int i=0;i<nr;i++){float w=ak_sirka(r[pr0+i],0,v,mez);if(w>sm)sm=w;}float kv=v*.72f,kw=ak_sirka(ti_.kdo,0,kv,1.2f*s);if(kw>sm)sm=kw;float y=Hh*.865f-nr*rh;hC(0,0,0,al*.52f);hd_q(W/2-sm/2-20*s,y-rh*1.55f,sm+40*s,nr*rh+rh*1.05f);
    static const float zl[3]={1,.82f,.42f},bi[3]={.97f,.97f,.95f};ak_stred(ti_.kdo,W/2,y-rh*.72f,kv,1.2f*s,zl,al);for(int i=0;i<nr;i++)ak_stred(r[pr0+i],W/2,y+i*rh+v*.25f,v,mez,bi,al);}}
/* ---- automaticke pozice: mod si pamatuje jen ty, ktere sam vyvolal, a nechava jich poslednich 8 ---- */
typedef struct{u32 at,ct[2],la[2],wt[2],sh,sl,r0,r1;char n[260];char a[14];}Naj;
static int au_slot(const char*n){int v=0;if(!(n[0]=='S'&&n[1]=='a'&&n[2]=='v'&&n[3]=='e'))return-1;const char*q=n+4;if(*q<'0'||*q>'9')return-1;while(*q>='0'&&*q<='9')v=v*10+*q++-48;return seq(q,".ds2gsf")?v:-1;}
static int au_nej(u32*t){Naj f;H h=((H(SC*)(const char*,void*))wfn("kernel32.dll","FindFirstFileA"))("user_data/savegames/Save*.ds2gsf",&f);int r=-1;t[0]=t[1]=0;if(h==(H)-1)return-1;do{int s=au_slot(f.n);if(s>=0&&(f.wt[1]>t[1]||(f.wt[1]==t[1]&&f.wt[0]>t[0]))){r=s;t[0]=f.wt[0];t[1]=f.wt[1];}}while(((int(SC*)(H,void*))wfn("kernel32.dll","FindNextFileA"))(h,&f));((int(SC*)(H))wfn("kernel32.dll","FindClose"))(h);return r;}
/* coop_c_ulozeno(0) pred ulozenim, coop_c_ulozeno(1) po nem: vrati cislo nove pozice */
static int l_ulozeno(LS*l){static u32 pred[2];u32 t[2];int f=(int)lnum(l,1),s=au_nej(t);if(!f){pred[0]=t[0];pred[1]=t[1];return 0;}if(s<0||(t[0]==pred[0]&&t[1]==pred[1])){lpn(l,-1);return 1;}
  int c[16],n=0;u8*b=na_soubor("coop_autosave.txt",0);if(b)for(u8*q=b;*q&&n<15;){int v=0,z=0;while(*q>='0'&&*q<='9'){v=v*10+*q++-48;z=1;}if(z&&v!=s)c[n++]=v;while(*q&&(*q<'0'||*q>'9'))q++;}if(b)((int(SC*)(void*,u32,u32))wfn("kernel32.dll","VirtualFree"))(b,0,0x8000);c[n++]=s;
  int od=n>8?n-8:0;for(int i=0;i<od;i++){static const char*k_[]={".ds2gsf",".ds2gsf_description",".tga"};for(int j=0;j<3;j++){char p[80]="user_data/savegames/Save";int m=l_delka(p);hd_cis(p+m,c[i]);m=l_delka(p);memcpy(p+m,k_[j],l_delka(k_[j])+1);((int(SC*)(const char*))wfn("kernel32.dll","DeleteFileA"))(p);}L("ULOZENI: stara automaticka pozice %d smazana",c[i]);}
  char o[200];int j=0;for(int i=od;i<n;i++){hd_cis(o+j,c[i]);while(o[j])j++;o[j++]='\n';}H h=CreateFileA("coop_autosave.txt",0x40000000,0,0,2,0,0);if(h!=(H)-1){u32 w;WriteFile(h,o,j,&w,0);((int(SC*)(H))wfn("kernel32.dll","CloseHandle"))(h);}lpn(l,s);return 1;}
