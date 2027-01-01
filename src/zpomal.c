/* Mod "zpomal": zpomaleni casu jako ve F.E.A.R. Meritko casu ma engine na serveru (srv+0x1fc) a hostitel z nej bere cas i u sebe na obrazovce.
   Pripojeny hrac si cas pocital podle skutecnych hodin, takze by se mu svet rozjel: tady dostava stejne meritko od hostitele {EC,13,priznaky,energie,meritko,cas serveru}.
   Zapnout smi kdokoliv ({EC,14}), energie je spolecna. Pauza, komiks, filmova scena ani konec mise se nezpomaluji. */
#define ZMIN .35f
#define ZSKOK .28f   /* pri skoku stranou jeste pomaleji */
#define ZENE 5500.f   /* jak dlouho vydrzi plna energie (ms skutecneho casu) */
#define ZDOB 14000.f  /* za jak dlouho se dobije */
static volatile u32 zreq;static int z_skok,sk_n;static u32 z_fin; /* do kdy trva zpomaleni po poslednim nepriteli */static int z_on,z_own,z_vk=0x11,z_scena;static float z_sc=1,z_en=100;          /* hostitel */
static volatile int sk_ma;static volatile float zk_sc=1;static volatile int zk_en=100,zk_on;static volatile u32 zk_t;             /* pripojeny hrac: posledni zprava */
__attribute__((used)) static float kl_sc=1;                                                            /* meritko pro hodiny klienta v enginu */
static float z_now=1;                                                                                   /* co prave plati na tomhle pocitaci */
static float zf(float v,float a,float b){return v<a?a:v>b?b:v;}
/* rozdil hodin klient-server: nejmensi z poslednich zmereni (nejmene zdrzena zprava); po zpomaleni se pripadny posun plynule srovna */
static volatile float zd_m[4];static volatile int zd_n;static float zd_ref,zd_err;static int zd_ok,zd_was;
static float*z_clt(void){return (float*)(k+0x7bff8+0x13c);}
static float zd_min(void){float m=zd_m[0];for(int i=1;i<4;i++)if(zd_m[i]<m)m=zd_m[i];return m;}
static void z_rcv(const u8*d){float s=*(float*)(d+4),t=*(float*)(d+8);zk_en=d[3];zk_on=d[2]&1;sk_ma=(d[2]&4)!=0;if(s>=.05f&&s<=1.f)zk_sc=s;zk_t=GetTickCount()|1;if(!(d[2]&2)&&s>.999f){zd_m[zd_n&3]=*z_clt()-t;zd_n++;}else if(d[2]&2)zd_n=0;}
static u8*z_man(void){u8*gr=sv?*(u8**)(sv+0x170030):0;return gr?gr+0x4f8:0;}
static float*z_srv(void){return (float*)(k+0xbab30+0x1fc);}
static void z_send(int fl){u8*s=nsrv();if(!s[0xc])return;lk();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);u8 b[12]={0xEC,13,fl,(u8)(int)z_en};*(float*)(b+4)=z_sc;*(float*)(b+8)=*(float*)(k+0xbab30+0x1f8);if(p)for(p+=4;p<e;p+=4)dpsend(s,p[1],b,12,8);ulk();}
/* start kapitoly, nacteni hry: hned zpatky na normalni cas */
static void ti_zrus(void);
static void z_reset(void){ti_zrus();if(z_own&&z_man())*z_srv()=1;z_on=z_own=0;z_sc=1;z_en=100;zreq=0;z_scena=0;z_skok=sk_n=0;z_fin=0;}
static void zk_reset(void){ak_reset();zk_sc=1;zk_on=0;kl_sc=1;zd_n=0;zd_ok=0;zd_err=0;zd_was=0;}
static int z_leta(void){return ui_comics&&((u8*)ui_comics)[0x59];}
static void z_host(u32 dt){static u32 sent;static float last=1;u32 now=GetTickCount();u8*m=z_man();if(!m||!net)return;int st=*(int*)(m+0x1c),pz=waiting||z_leta()||z_scena||*z_srv()<=0;
  if(st>=1&&st<=3){if(z_own||z_on){L("zpomaleni: hra si meni cas sama, koncim");z_on=z_own=0;z_sc=1;}zreq=0;pz=1;}
  u32 rq=zreq;zreq=0;if(rq){int down_=0;u8*gr=m-0x4f8;for(u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c);p&&p<e;p+=4)if(p[0]&&(rq==1?p==*(u32**)(gr+0x528):pl_dpn(p)==rq))down_=ent_down(p[2]);
    z_skok=0;if(z_on)z_on=0;else if(!pz&&!down_&&z_en>=12)z_on=1;L("zpomaleni: %s zada %s, energie %d",rq==1?"hostitel":"spoluhrac",z_on?"zapnout":"vypnout",(int)z_en);}
  if(pz&&z_on)z_on=0;
  if(st!=4){if(z_on){z_en-=dt*(z_skok?65.f:100.f)/ZENE;if(z_en<=0){z_en=0;z_on=0;}}else z_en=zf(z_en+dt*100.f/ZDOB,0,100);
    int fi=z_fin&&(int)(z_fin-now)>0&&!pz;if(!fi)z_fin=0;if(z_on||fi||z_sc<1){z_own=1;{float mn=!z_on||z_skok?ZSKOK:ZMIN;z_sc=zf(z_sc+(z_on||fi?-(1-ZMIN)*dt/220.f:(1-ZMIN)*dt/380.f),mn,1);}*z_srv()=z_sc;}else if(z_own){z_own=0;*z_srv()=1;}}
  int fl=z_on|(pz||st==4?2:0)|(opt("skok")?4:0);u32 gap=z_sc!=last?25:z_on||z_sc<1?100:z_en<100?250:1000;if(now-sent>=gap){sent=now;last=z_sc;z_send(fl);}z_now=z_sc;}
static void z_klient(void){u32 now=GetTickCount();if(zk_t&&now-zk_t>4000&&zk_sc!=1){L("zpomaleni: hostitel mlci, normalni cas");zk_reset();}float s=zk_sc;
  if(s<.999f){if(!zd_was){zd_was=1;zd_ok=zd_n>=4;if(zd_ok)zd_ref=zd_min()-zd_err;zd_err=0;zd_n=0;}}
  else if(zd_was&&zd_n>=4){zd_was=0;if(zd_ok){zd_err=zd_min()-zd_ref;if(zd_err>2000||zd_err<-2000)zd_err=0;L("zpomaleni: hodiny se rozesly o %d ms",(int)zd_err);}}
  /* srovnat nejvys o 10 % rychlosti */
  if(s>.999f&&zd_err!=0){static u32 t;float d=(now-t>100?16:now-t)*.1f;t=now;float a=zd_err>0?zd_err:-zd_err;if(a<=8)zd_err=0;else{s=zd_err>0?.9f:1.1f;zd_err+=zd_err>0?-d:d;}}
  kl_sc=s;z_now=zk_sc;}
static int z_hraje(void);static void sk_klavesa(void);static void tk_klavesa(void);
static void z_klavesa(void){static int was;u32 pid=0;int dn=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid==GetCurrentProcessId()){int a=GetAsyncKeyState(z_vk);dn=(a&0x8000)!=0;if(a&1&&!was)dn=1;} /* bit 0 = kratke tuknuti mezi snimky */
  if(dn&&!was&&z_hraje()&&!z_leta()){if(remote_seen){u8 b[4]={0xEC,14};u32 ds[2]={4,(u32)b},h=0;void**o=*(void***)(ncli()+4);if(o)cl_send(o,ds,1,0,0,&h,8);}else zreq=1;}was=dn;}
/* ---- zvuk: OpenAL, vsechny zdroje dostanou nizsi vysku ---- */
static struct{u32 id;float p;}za[256];static int za_n;static float za_k=1;static u32 snd;static void(*o_srcf)(u32,int,float),(*o_gens)(int,u32*),(*o_dels)(int,const u32*);static int(*o_err)(void);
static int za_i(u32 id){for(int i=0;i<za_n;i++)if(za[i].id==id)return i;if(za_n<256){za[za_n].id=id;za[za_n].p=1;return za_n++;}return -1;}
static void srcf_c(u32 id,int w,float v){if(w==0x1003){int i=za_i(id);if(i>=0)za[i].p=v;v*=za_k;}o_srcf(id,w,v);}
static void gens_c(int n,u32*r){o_gens(n,r);if(za_k!=1)for(int i=0;i<n;i++){za_i(r[i]);o_srcf(r[i],0x1003,za_k);}else for(int i=0;i<n;i++)za_i(r[i]);}
static void dels_c(int n,const u32*r){for(int j=0;j<n;j++)for(int i=0;i<za_n;i++)if(za[i].id==r[j]){za[i]=za[--za_n];break;}o_dels(n,r);}
static void z_zvuk(void){static int d;if(!d){u32 b=(u32)GetModuleHandleA("ds2soundsystem.dll");if(!b)return;d=1;H al=GetModuleHandleA("OpenAL32.dll");
    void*a=al?GetProcAddress(al,"alSourcef"):0;if(!a||*(void**)(b+0x3e17c)!=a){L("zpomaleni: zvuk nesedi, zustane bez zmeny");return;}snd=b;o_err=(void*)GetProcAddress(al,"alGetError");
    o_srcf=*(void**)(b+0x3e17c);o_gens=*(void**)(b+0x3e1ac);o_dels=*(void**)(b+0x3e1a8);iat(b+0x3e17c,(void*)srcf_c);iat(b+0x3e1ac,(void*)gens_c);iat(b+0x3e1a8,(void*)dels_c);}
  if(!snd)return;float q=1-(1-zf(z_now,ZMIN,1))*.72f;float df=q-za_k;if(!(df>.012f||df<-.012f||(q==1&&za_k!=1)))return;za_k=q;for(int i=0;i<za_n;i++)o_srcf(za[i].id,0x1003,za[i].p*q);if(o_err)o_err();}
/* ---- hodiny klienta v enginu ---- */
__attribute__((naked)) static void st_zadd(void){__asm__ volatile("fmuls _kl_sc\n fadds 0x13c(%esi)\n ret\n");}
__attribute__((naked)) static void st_zsch(void){__asm__ volatile("movl _kl_sc,%edx\n movl %edx,0x14(%esp)\n ret\n");}
static int z_ok;
static void z_hooks(void){static const u8 a[]={0xd8,0x86,0x3c,1,0,0},b[]={0xc7,0x44,0x24,0x10,0,0,0x80,0x3f};if(!same(k+0x6440,a,6)||!same(k+0x6481,b,8)){L("zpomaleni: hodiny nesedi, mod vypnut");return;}
  u8 c[8]={0xe8,0,0,0,0,0x90,0x90,0x90};*(u32*)(c+1)=(u32)st_zadd-(k+0x6440)-5;patch((void*)(k+0x6440),c,6);*(u32*)(c+1)=(u32)st_zsch-(k+0x6481)-5;patch((void*)(k+0x6481),c,8);z_ok=1;}
static void z_tick(void){static u32 t;u32 n=GetTickCount(),dt=n-t;t=n;if(dt>200)dt=200;if(!z_ok||!cl)return;
  sk_klavesa();tk_klavesa();ak_klavesy();if(remote_seen)z_klient();else{kl_sc=1;if(!opt("zpomal"))return;z_host(dt);}
  z_zvuk();if(remote_seen?zk_t!=0:1)z_klavesa();
#ifdef TEST_FOTO
  {static u32 lt;static float lo,lc;float ct=*z_clt();if(n-lt>=1000){if(z_now<1||lo<1)L("ZCAS meritko %d/100 cas klienta %d (za %d ms o %d) energie %d vyska %d",(int)(z_now*100),(int)ct,n-lt,(int)(ct-lc),remote_seen?zk_en:(int)z_en,(int)(za_k*100));lt=n;lo=z_now;lc=ct;}}
#endif
}
/* ---- obraz: rozmazane a ztmavene okraje, lehce do modra ---- */
static void z_obraz(int W,int H_){float a=zf((1-z_now)/(1-ZMIN),0,1);if(a<=.01f)return;static u32 tex;static int tw,th;
  static void(SC*tc)(float,float),(SC*vx)(float,float),(SC*col)(float,float,float,float),(SC*bg)(u32),(SC*en)(void),(SC*bt)(u32,u32),(SC*cp)(u32,int,int,int,int,int,int,int),(SC*te)(u32,u32,int),(SC*ge)(u32),(SC*gd)(u32),(SC*bl)(u32,u32);
  if(!tc){tc=glp("glTexCoord2f");vx=glp("glVertex2f");col=glp("glColor4f");bg=glp("glBegin");en=glp("glEnd");bt=glp("glBindTexture");cp=glp("glCopyTexSubImage2D");te=glp("glTexEnvi");ge=glp("glEnable");gd=glp("glDisable");bl=glp("glBlendFunc");}
  static const float cs[33]={1,.980785f,.92388f,.83147f,.707107f,.55557f,.382683f,.19509f,0,-.19509f,-.382683f,-.55557f,-.707107f,-.83147f,-.92388f,-.980785f,-1,-.980785f,-.92388f,-.83147f,-.707107f,-.55557f,-.382683f,-.19509f,0,.19509f,.382683f,.55557f,.707107f,.83147f,.92388f,.980785f,1};
  bt(0xde1,tex);if(tw<W||th<H_||!tex){if(!tex)((void(SC*)(int,u32*))glp("glGenTextures"))(1,&tex);bt(0xde1,tex);for(tw=256;tw<W;tw*=2);for(th=256;th<H_;th*=2);((void(SC*)(u32,int,int,int,int,int,u32,u32,const void*))glp("glTexImage2D"))(0xde1,0,0x1907,tw,th,0,0x1907,0x1401,0);
    void(SC*tp)(u32,u32,int)=glp("glTexParameteri");tp(0xde1,0x2801,0x2601);tp(0xde1,0x2800,0x2601);tp(0xde1,0x2802,0x812f);tp(0xde1,0x2803,0x812f);}
  cp(0xde1,0,0,0,0,0,W,H_);ge(0xde1);te(0x2300,0x2200,0x2100);bl(0x302,0x303);float cx=W*.5f,cy=H_*.5f,ux=(float)W/tw,uy=(float)H_/th;
#define ZR(r,z,al,cr,cg,cb) {float px=cs[i&31]*(r)*1.45f*cx,py=cs[(i+24)&31]*(r)*1.45f*cy;col(cr,cg,cb,al);tc((.5f+px/W*(z))*ux,(.5f-py/H_*(z))*uy);vx(cx+px,cy+py);}
  for(int p=1;p<=4;p++){float z=1-p*.016f*a,al=a*(.62f-p*.09f);bg(8);for(int i=0;i<=32;i++){ZR(.42f,z,0,1,1,1)ZR(1.f,z,al,1,1,1)}en();}
  gd(0xde1);bg(8);for(int i=0;i<=32;i++){ZR(.45f,1,0,.01f,.04f,.09f)ZR(1.f,1,a*.42f,.01f,.04f,.09f)}en();
  bl(0x306,0);col(1-.09f*a,1-.02f*a,1,1);bg(7);vx(0,0);vx(W,0);vx(W,H_);vx(0,H_);en();bl(0x302,0x303);}
/* pruh energie: ukazat, kdyz neni plny nebo se prave zpomaluje; pri prvnim hrani napoveda */
static int z_stav(int*en){int on=remote_seen?zk_t!=0:opt("zpomal")&&z_ok;if(!on)return 0;static u32 t;static int hint;*en=remote_seen?zk_en:(int)z_en;if(!hint&&z_hraje()&&!z_leta()&&!z_scena&&!waiting){if(!t)t=GetTickCount()|1;else if(GetTickCount()-t>4000&&!lw[0]){hint=1;u8 b[4]={16};lw_set(b);}}return *en<100||z_now<1;}
/* rychlost hrace: ve zpomaleni se hybe rychleji nez zbytek sveta; Lua si pta na nasobek */
static int l_zkrok(LS*l){lpn(l,z_now<1&&!remote_seen?1+(1/z_now-1)*.38:1);return 1;}
