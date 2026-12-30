/* Mod "strelba": zbran ma vahu. Vsechno je jen obraz a zpetny raz na pocitaci, kde hrac sedi, po siti nejde nic navic.
   - zpetny raz: hra jim skocila v jednom snimku a pak ho rovnomerne vracela; tady ho vede pruzina. Kamera i mireni ctou stejnou funkci, strely tedy jdou porad do stredu zamerovace
   - model zbrane: zakluz, setrvacnost za mysi, houpani podle kroku, dopad po skoku, sklopeni pri sprintu (matice navic pred projekci zbrane)
   - kamera: kratke naklopeni pri vystrelu (stred obrazu se nehybe) */
typedef struct{float x,v;}Pr;
static void pr(Pr*p,float t,float w,float z,float dt){for(;dt>0;dt-=.004f){float h=dt>.004f?.004f:dt;p->v+=(w*w*(t-p->x)-2*z*w*p->v)*h;p->x+=p->v*h;}}
static float l_plyn(float x){x=x<0?0:x>1?1:x;return x*x*(3-2*x);}
static float s_sin(float a){__asm__("fsin":"+t"(a));return a;}
static float s_abs(float a){return a<0?-a:a;}
static float s_rnd(void){static u32 s=0x1234567;s=s*1664525+1013904223;return (float)(int)(s>>16)/32768.f-1;}
static float s_ads;static int s_dlouha;static int l_ads(LS*l){float v=(float)lnum(l,1);if(v<0){int d=(int)(-v-.5f);s_dlouha=d<0||d>3?3:d;return 0;}s_ads=v;return 0;}
static int s_on(void){static int v=-1;if(v<0)v=opt("strelba");return v;}
/* zpetny raz pohledu */
static float s_vys=-9999;static u32 s_own;static float s_own_t,s_t;static Pr rz[2],rh;static float rh_c;
static float*(TC*tt_rz)(u32,float*);static float*TC rz_c(u32 w,float*o){float*r=tt_rz(w,o);if(!s_on()){s_own=w;return r;}float t=cl_now();if(w!=s_own||t<s_own_t||t-s_own_t>400){for(int i=0;i<2;i++){rz[i].x=o[i+1];rz[i].v=0;}rh.x=rh.v=rh_c=0;s_own=w;s_own_t=t;return r;}
  float dt=(t-s_own_t)*.001f;s_own_t=t;rh_c-=rh_c*zf(dt*4.5f,0,1);pr(&rh,rh_c,42.f,.95f,dt);for(int i=0;i<2;i++){pr(&rz[i],o[i+1],42.f,.95f,dt);}
#ifdef TEST_FOTO
  {static float l1,l2;if(dt>0&&t-s_vys<250&&t-s_vys>=0){static int n;if(n++<120)L("RAZ %d puvodne %d (krok %d) ted %d (krok %d)",(int)(t-s_vys),(int)(o[1]*100),(int)((o[1]-l1)*100),(int)(rz[0].x*100),(int)((rz[0].x-l2)*100));}l1=o[1];l2=rz[0].x;}
#endif
  o[1]=rz[0].x;o[2]=rz[1].x+rh.x;return r;}
/* vystrel: this = slozka zbrane, a = velikost zpetneho razu ve stupnich */
static Pr sz,sp,sy,sr,skr,swx,swy,sdp,sbeh,stak;
/* drzeni pri sprintu: zdvih, naklon, natoceni (rad), posun x y z, stred otaceni x y z; [0] sprint [1] takticky,
   pak druh zbrane: 0 pistole, 1 dlouha (takticky v jedne ruce), 2 dlouha v obou rukou, 3 ostatni */
#define DR_L {.32f,.32f,.55f,0,-5,0,9,-14,-55}
#define DR_Z {-.13f,.10f,.24f,0,-2.2f,1.5f,9,-11,-24}
static float s_dr[2][4][9]={{DR_Z,DR_L,DR_L,DR_Z},{{1.2f,.12f,.3f,2,-3,0,9,-14,-55},{1.25f,.15f,.35f,1,-3,0,9,-14,-57},{.58f,.32f,.45f,2,-6,0,9,-14,-60},{.12f,.1f,.1f,0,-2,0,9,-14,-50}}};
static int s_test;
static void*tt_vy;static void __cdecl tl_vy(u32 w,u32*a){if(w==s_own)ob_vystrel=cl_now();if(!s_on()||w!=s_own)return;float r=*(float*)&a[1];if(!(r>=0&&r<20))return;if(r>6)r=6;float k=1-.55f*s_ads,q=.6f+r*.45f;s_vys=cl_now();rh_c=zf(rh_c+s_rnd()*r*.28f,-2.5f,2.5f); /* puvodni hra vodorovny raz nasobi nulou */
  sz.v+=q*52.f*k;sp.v+=q*.62f*k;sy.v+=s_rnd()*q*.22f*k;sr.v+=s_rnd()*q*.55f*k;skr.v+=(s_rnd()>0?1:-1)*(.10f+.05f*r)*(1-.4f*s_ads);if(sz.v>240)sz.v=240;if(sp.v>3.2f)sp.v=3.2f;}
STB(vy)
static Pr skn;
/* uder zbrani: napraseni dozadu, rychly svih pres obraz, navrat */
static float ud_mira(void){if(!ud_t)return 0;float a=(float)(GetTickCount()-ud_t);
#ifdef TEST_FOTO
 {static u32(SC*ga)(const char*);if(!ga)ga=(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetFileAttributesA");if(ga("ud60")!=(u32)-1)a=60;if(ga("ud130")!=(u32)-1)a=130;if(ga("ud190")!=(u32)-1)a=190;if(ga("ud300")!=(u32)-1)a=300;}
#endif
 if(a>=430)return 0;if(a<85)return -.22f*l_plyn(a/85);if(a<165)return -.22f+1.22f*l_plyn((a-85)/80);if(a<215)return 1;return 1-l_plyn((a-215)/215);}
static const float s_ud[4][9]={{-.06f,.20f,.55f,-6,3.5f,-4,9,-14,-24},{.55f,1.0f,1.0f,-6,-2,-15,9,-14,-40},{.55f,1.0f,1.0f,-6,-2,-15,9,-14,-40},{.5f,.6f,.8f,-7,0,-16,9,-14,-30}};
static float sD[16];static int sD_ok;
#ifdef TEST_FOTO
static void tk_test(void){static u32 t;if(GetTickCount()-t<250)return;t=GetTickCount();H f=CreateFileA("takt.txt",0x80000000,3,0,3,0,0);if(f==(H)-1){s_test=0;return;}char b[120];u32 n=0;((int(SC*)(H,void*,u32,u32*,void*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"ReadFile"))(f,b,119,&n,0);((int(SC*)(H))GetProcAddress(GetModuleHandleA("kernel32.dll"),"CloseHandle"))(f);b[n]=0;char*p=b;int w[10];
  for(int i=0;i<10;i++){while(*p==' ')p++;int g=1,v=0;if(*p=='-'){g=-1;p++;}while(*p>='0'&&*p<='9')v=v*10+*p++-48;w[i]=g*v;}if(!w[0]){s_test=0;return;}s_test=w[0];if(w[7]||w[8]||w[9])for(int i=0;i<9;i++)s_dr[w[0]==2][s_dlouha][i]=w[i+1]*.01f;}
#else
#define tk_test()
#endif
/* jednou za snimek z matice kamery: otaceni a pohyb hrace */
static void s_snimek(void){if(cl){static float t0;float t=cl_now(),d=(t-t0)*.001f;t0=t;if(d<0||d>.3f)skn=(Pr){0,0};else pr(&skn,s_naklon,11.f,.85f,d);}ak_snimek();tk_test();float mo=s_on()?1:0,ud=ud_mira();if(!cl||(mo==0&&!takt&&ud==0&&s_abs(stak.x)<.002f&&!s_test)){sD_ok=0;return;}float t=cl_now(),dt=(t-s_t)*.001f;if(dt<=0&&dt>-1)return;s_t=t;static float f0[3],p0[3],faze,vz0,rych,stoj;float f[3]={mV[2],mV[6],mV[10]},p[3];for(int i=0;i<3;i++)p[i]=-(mV[4*i]*mV[12]+mV[4*i+1]*mV[13]+mV[4*i+2]*mV[14]);
  float sc=z_now>.05f?z_now:1,yw=0,pt=0,d2=0;for(int i=0;i<3;i++){yw+=f0[i]*mV[4*i];pt+=f0[i]*mV[4*i+1];d2+=(p[i]-p0[i])*(p[i]-p0[i]);}
  float vx=(p[0]-p0[0])/dt,vy=(p[1]-p0[1])/dt,vz=(p[2]-p0[2])/dt;for(int i=0;i<3;i++){f0[i]=f[i];p0[i]=p[i];}
  if(dt<0||dt>.25f||d2>150*150||s_abs(yw)>.6f||s_abs(pt)>.6f){yw=pt=vx=vy=0;vz=vz0=0;if(dt<0||dt>.25f){sz=sp=sy=sr=skr=swx=swy=sdp=sbeh=stak=(Pr){0,0};sD_ok=0;return;}}
  float kk=1-.8f*s_ads,rdt=dt/sc; /* mys jede skutecnym casem, i kdyz je svet zpomaleny */
  float ax=zf(yw/rdt*.016f,-.075f,.075f)*kk,ay=zf(pt/rdt*.016f,-.06f,.06f)*kk;pr(&swx,ax,13.f,.8f,rdt);pr(&swy,ay,13.f,.8f,rdt);
  float sp2=vx*vx+vy*vy,vh;__asm__("fsqrt":"=t"(vh):"0"(sp2));vh/=sc<1?1+(1/sc-1)*.38f:1;rych+=(vh-rych)*zf(dt*9,0,1);
  if(vz0<-170&&vz>-60){sdp.v-=zf(-vz0*.09f,0,45);}vz0+=(vz-vz0)*zf(dt*25,0,1);
  int leti=s_abs(vz0)>90;faze+=leti?0:vh*dt*.0245f;if(faze>6.2831853f)faze-=6.2831853f;float ka=zf(rych/220.f,0,1.5f)*kk*(leti?.2f:1);stoj+=rdt*1.3f;if(stoj>6.2831853f)stoj-=6.2831853f;
  int beh=rych>330&&s_ads<=0&&t-s_vys>350&&!leti,tb=(takt&&rych>200&&s_ads<=0&&t-s_vys>350)||s_test==2;beh=beh||s_test==1;pr(&sbeh,beh&&!tb,9.f,1.f,dt);pr(&stak,tb,tb?11.f:15.f,.82f,dt);
  pr(&sz,0,24.f,.62f,dt);pr(&sp,0,20.f,.6f,dt);pr(&sy,0,18.f,.55f,dt);pr(&sr,0,18.f,.5f,dt);pr(&skr,0,20.f,.55f,dt);pr(&sdp,0,14.f,.6f,dt);
  float b=sbeh.x,h1=s_sin(faze),h2=s_sin(2*faze),dy=s_sin(stoj)*.09f*kk;
  float pitch=sp.x*.9f-swy.x+h2*.0035f*ka+dy*.012f,yaw=sy.x+swx.x+h1*.005f*ka*(1+b),roll=sr.x+swx.x*.7f+h1*.008f*ka;
  float tx=h1*.32f*ka*(1+1.5f*b)-swx.x*9,ty=-s_abs(h1)*.34f*ka*(1+b)+sdp.x+dy-swy.x*7,tz=sz.x;
  pitch*=mo;yaw*=mo;roll*=mo;tx*=mo;ty*=mo;tz*=mo;
  static const float pv[3]={9,-11,-24};float R[9]={1,-roll,yaw,roll,1,-pitch,-yaw,pitch,1};
  /* sloupce po sobe jako v OpenGL; otaci se kolem rukojeti */
  float o[3]={tx,ty,tz};for(int i=0;i<3;i++){o[i]+=pv[i];for(int j=0;j<3;j++)o[i]-=R[i*3+j]*pv[j];}
    /* drzeni pri behu: velke uhly, proto poradna otoceni; pri kroku se zbran kyve do stran */
  for(int tk=0;tk<3;tk++){float q=tk==2?ud:tk?stak.x:b*mo;const float*D=tk==2?s_ud[s_dlouha]:s_dr[tk][!tk&&lw[0]>0&&lw[0]<8?0:s_dlouha]; /* dve dlouhe zbrane by se pred telem krizily */if(s_abs(q)<.002f)continue;float kv=tk==2?0:tk?1:.35f;
    float a=q*(D[0]+h2*.035f*kv),bz=q*(D[1]+h1*.07f*kv),c=q*(D[2]+h1*.03f*kv),sa=s_sin(a),ca=s_sin(a+1.5707963f),sb=s_sin(bz),cb=s_sin(bz+1.5707963f),sc_=s_sin(c),cc=s_sin(c+1.5707963f);
    float X[9]={1,0,0,0,ca,-sa,0,sa,ca},Yy[9]={cc,0,sc_,0,1,0,-sc_,0,cc},Zz[9]={cb,-sb,0,sb,cb,0,0,0,1},A[9],Q[9],R2[9],o2[3];
    for(int i=0;i<3;i++)for(int j=0;j<3;j++){A[i*3+j]=0;for(int m=0;m<3;m++)A[i*3+j]+=Yy[i*3+m]*X[m*3+j];}
    for(int i=0;i<3;i++)for(int j=0;j<3;j++){Q[i*3+j]=0;for(int m=0;m<3;m++)Q[i*3+j]+=Zz[i*3+m]*A[m*3+j];}
    float ps[3]={q*(D[3]+h1*.9f*kv),q*(D[4]-s_abs(h1)*1.1f*kv),q*D[5]};
    for(int i=0;i<3;i++){o2[i]=ps[i]+D[6+i];for(int m=0;m<3;m++)o2[i]+=Q[i*3+m]*(o[m]-D[6+m]);for(int j=0;j<3;j++){R2[i*3+j]=0;for(int m=0;m<3;m++)R2[i*3+j]+=Q[i*3+m]*R[m*3+j];}}
    for(int i=0;i<9;i++)R[i]=R2[i];for(int i=0;i<3;i++)o[i]=o2[i];}
  for(int j=0;j<3;j++){for(int i=0;i<3;i++)sD[j*4+i]=R[i*3+j];sD[j*4+3]=0;sD[12+j]=o[j];}sD[15]=1;sD_ok=1;}
/* projekce zbrane krat posun; zrcadlena leva zbran ma svuj odraz uz v projekci */
static const float*s_zbran(const float*m){static float n[16];if(!sD_ok)return m;for(int c=0;c<4;c++)for(int r=0;r<4;r++){float s=0;for(int q=0;q<4;q++)s+=m[q*4+r]*sD[c*4+q];n[c*4+r]=s;}return n;}
/* efektova uhlova slozka kamery: [0] = naklon; pri skoku stranou se obraz nakloni po smeru letu */
static void ob_roll(float*m,float u,int zb){if(s_abs(u)<.0005f)return;float c=s_sin(u+1.5707963f),s=s_sin(u),k=1-c,x=!zb,y=zb,z=0; /* osa pohledu v souradnicich hlavy; model zbrane je proti ni o 90 stupnu pootoceny */
  float R[9]={c+k*x*x,k*x*y-s*z,k*x*z+s*y,k*x*y+s*z,c+k*y*y,k*y*z-s*x,k*x*z-s*y,k*y*z+s*x,c+k*z*z};
  for(int i=0;i<3;i++){float a[3]={m[i*4],m[i*4+1],m[i*4+2]};for(int j=0;j<3;j++)m[i*4+j]=R[j*3]*a[0]+R[j*3+1]*a[1]+R[j*3+2]*a[2];}}
static float ln_px(void);static void*tt_ef;static void TC ef_c(u8*m,float*mt,float*an){((void TC(*)(void*,float*,float*))tt_ef)(m,mt,an);u32 od=(u32)__builtin_return_address(0)-cl;if(od==0x3e178||od==0x3ef47){float r[3]={mV[0],mV[4],mV[8]},x=ln_px(),z=s_abs(x)*.16f;if(od!=0x3e178){x=-x;z=-z;}/* kamera zbrane uz posun ma v sobe, zbran zustava v ruce */an[0]-=r[0]*x;an[1]-=r[1]*x;an[2]-=r[2]*x-z;ob_roll(mt,ak_roll()*(od==0x3e178?.0174533f:-.0174533f),od!=0x3e178);}}
/* znacka zasahu: server ji posle jen tomu, kdo trefil */
static volatile u32 zn_t;static volatile int zn_k;static void s_znacka(int kill){if(!s_on())return;
#ifdef TEST_FOTO
  L("ZNACKA %d",kill);
#endif
  u32 n=GetTickCount();if(!kill&&zn_k&&n-zn_t<250)return;zn_k=kill;zn_t=n|1;}
static int s_zn(void){return zn_t&&GetTickCount()-zn_t<(zn_k?320:170);}
static void s_kresli(float W,float H_){if(!s_zn())return;float a=1-(GetTickCount()-zn_t)/(zn_k?320.f:170.f);a=zf(a*1.6f,0,1);void(SC*col)(float,float,float,float)=glp("glColor4f");void(SC*vx)(float,float)=glp("glVertex2f");void(SC*bg)(u32)=glp("glBegin");void(SC*en)(void)=glp("glEnd");
  float x=W/2,y=H_/2,u=H_/600.f,r0=6*u,r1=(zn_k?13:11)*u;for(int p=0;p<2;p++){float w=(p?.75f:1.5f)*u;if(!p)col(0,0,0,a*.5f);else if(zn_k)col(1,.25f,.18f,a);else col(1,1,1,a*.9f);bg(7);for(int i=0;i<4;i++){float sx=i&1?1:-1,sy_=i&2?1:-1,e=p?0:.8f*u;float ax=x+sx*(r0-e),ay=y+sy_*(r0-e),bx=x+sx*(r1+e),by=y+sy_*(r1+e);vx(ax-sx*w,ay+sy_*w);vx(ax+sx*w,ay-sy_*w);vx(bx+sx*w,by-sy_*w);vx(bx-sx*w,by+sy_*w);}en();}}
static void s_hooks(void){static const u8 a[]={0x6a,0xff,0x68,0x38,0x31,0x0c},b[]={0x56,0x57,0x8b,0xf9,0x8d,0xb7},c[]={0x8b,0x51,0x38,0x8b,0x44,0x24,4};if(!same(cl+0x66120,a,3)||!same(cl+0x66030,b,6)||!same(cl+0x34c00,c,7)){L("strelba: jiny kod, mod vypnut");return;}
  tt_rz=hook(cl+0x66120,(void*)rz_c,7);tt_vy=hook(cl+0x66030,(void*)ts_vy,10);tt_ef=hook(cl+0x34c00,(void*)ef_c,7);L("strelba ok");}
