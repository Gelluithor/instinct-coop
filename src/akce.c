/* Mody "uder", "znacky", "vyklon", "statistiky" a texty pro preziti.
   Hrac -> hostitel {EC,18,co,hodnota}: 1 uder, 2 znacka, 3 naklon (0 nic, 1 vlevo, 2 vpravo).
   Hostitel -> hraci {EC,19} znacka na misto nebo na postavu, {EC,20} text, {EC,21} tabulka, {EC,22} naklon hrace (uz zkraceny o zed). */
static int na_prijem(const u8*,u32);static int na_vidi(void);static void na_kresli(float,float,float);static void na_reset(void);static int pre(const char*,const char*);
static int ak_vk[6]={0x46,0x04,1,1,0x09,0x48}; /* uder, znacka, naklon vlevo/vpravo (1 = klavesa vlevo dole podle polohy), tabulka */
static struct{u32 d;int ud,zn,na,ce;}aq[8];
static int aq_i(u32 d){for(int i=0;i<8;i++)if(aq[i].d==d)return i;for(int i=0;i<8;i++)if(!aq[i].d){memset(&aq[i],0,sizeof aq[i]);aq[i].d=d;return i;}memset(aq,0,sizeof aq);aq[0].d=d;return 0;}
static void ak_zadost(u32 d,int co,int v){int i=aq_i(d);if(co==1)aq[i].ud=1;else if(co==2)aq[i].zn=1;else if(co==3)aq[i].na=v&3;else if(co==4)aq[i].ce=1;}
static void ak_posli(int co,int v){
#ifdef TEST_FOTO
  L("AKCE posli %d %d vzdalene %d",co,v,remote_seen);
#endif
  if(remote_seen){u8 b[4]={0xEC,18,(u8)co,(u8)v};u32 ds[2]={4,(u32)b},h=0;void**o=*(void***)(ncli()+4);if(o)cl_send(o,ds,1,0,0,&h,8);}else ak_zadost(1,co,v);}
static int l_delka(const char*s){int n=0;while(s[n]&&n<62)n++;return n;}
static u32 ak_dpn(u32*p){u8*gr=*(u8**)(sv+0x170030);return p==*(u32**)(gr+0x528)?1:pl_dpn(p);}
static void ak_vsem(u8*b,int n){u8*s=nsrv();if(!s[0xc])return;lk();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);if(p)for(p+=4;p<e;p+=4)dpsend(s,p[1],b,n,8);ulk();}
/* ---- co ukazuje obrazovka ---- */
static struct{int typ;u32 ent;float p[3];u32 t;}zk_[5];
static struct{char t[160];u32 od;u32 ms;}at_[2];static char ak_tab[900];static u32 ak_tab_t,ak_tab_ms;static int ak_tab_dole; /* 1 = pod nabidkou po smrti */
static struct{u32 id;float cil;Pr x;u32 s;}ln_[8];static float ln_ja;static Pr ln_p;
static void ln_set(u32 id,int v){u32 g=*(u32*)(cl+0x103fec);if(g&&*(u32*)(g+0x664)==id){ln_ja=v;return;}int j=-1;for(int i=0;i<8;i++)if(ln_[i].id==id)j=i;if(j<0)for(int i=0;i<8;i++)if(!ln_[i].id){j=i;ln_[i].x=(Pr){0,0};ln_[i].id=id;break;}if(j>=0)ln_[j].cil=v;}
static int ak_prijem(const u8*d,u32 n){if(d[0]!=0xEC)return 0;if(d[1]==19&&n==20){int i=d[3]%5;zk_[i].typ=d[2];zk_[i].ent=*(u32*)(d+4);memcpy(zk_[i].p,d+8,12);{u32 t=GetTickCount();zk_[i].t=i==4&&t-zk_[i].t<2500?t-200:t;}return 1;}
  if(d[1]==20&&n>4&&n<310){int i=d[2]&1;static char w[320];memcpy(w,d+4,n-4);w[n-4]=0;jz_vyber(w);{int q=0;while(w[q]&&q<159){at_[i].t[q]=w[q];q++;}while(q&&w[q]&&(w[q]&0xc0)==0x80)q--;at_[i].t[q]=0;}at_[i].od=GetTickCount();at_[i].ms=d[3]*100;return 1;}
  if(d[1]==21&&n>4&&n<900){if(d[2]==255){ak_tab_ms=0;return 1;}memcpy(ak_tab,d+4,n-4);ak_tab[n-4]=0;jz_vyber(ak_tab);ak_tab_dole=d[3];if(d[2]){ak_tab_t=GetTickCount();ak_tab_ms=d[2]*1000;}return 1;}
  if(d[1]==22&&n==8){if(!*(u32*)(d+4)){ak_moz=d[2];return 1;}if(cl)ln_set(*(u32*)(d+4),(signed char)d[2]);return 1;}return na_prijem(d,n);}
static void ak_reset(void){memset(zk_,0,sizeof zk_);memset(at_,0,sizeof at_);memset(ln_,0,sizeof ln_);ln_ja=0;ln_p=(Pr){0,0};ak_tab_ms=0;na_reset();if(remote_seen){ak_moz=0;ak_tab[0]=0;}}
/* ---- Lua hostitele ---- */
static int l_akce(LS*l){{static u32 t;u32 n=GetTickCount();if(n-t>1500){t=n;u8 b[8]={0xEC,22,(u8)(opt("uder")|opt("vyklon")<<1|opt("zasahy")<<2|opt("znacky")<<3|opt("cesta")<<4)};ak_vsem(b,8);ak_prijem(b,8);}}u32*p=pl_by_id((u32)(long long)lnum(l,1));int v=0;if(p){int i=aq_i(ak_dpn(p));v=aq[i].ud|aq[i].zn<<1|aq[i].na<<2|aq[i].ce<<4;aq[i].ud=aq[i].zn=aq[i].ce=0;}lpn(l,v);return 1;}
static int l_aznacka(LS*l){u8 b[20]={0xEC,19,(u8)(int)lnum(l,2),(u8)(int)lnum(l,1)};*(u32*)(b+4)=(u32)(long long)lnum(l,3);for(int i=0;i<3;i++)*(float*)(b+8+4*i)=(float)lnum(l,4+i);ak_vsem(b,20);ak_prijem(b,20);return 0;}
/* text(id nebo 0 = vsem, druh, desetiny vteriny, text); druh 2 = tabulka (cas ve vterinach) */
static int l_atext(LS*l){static u8 b[900];u32 id=(u32)(long long)lnum(l,1);int dr=(int)lnum(l,2);const char*s=lstr(l,4);if(!s)return 0;int n=0,mx=dr==2?890:300;while(s[n]&&n<mx)n++;b[0]=0xEC;b[1]=dr==2?21:20;b[2]=dr==2?(u8)(int)lnum(l,3):(u8)dr;b[3]=dr==2?0:(u8)(int)lnum(l,3);memcpy(b+4,s,n);if(!n){b[4]=' ';n=1;}
  if(id){u32*p=pl_by_id(id);if(!p)return 0;u32 d=ak_dpn(p),*q=*(u32**)(nsrv()+0x1c);if(d==1||!d||(q&&q[1]==d))ak_prijem(b,n+4);else raw_to(d,b,n+4);}else{ak_vsem(b,n+4);ak_prijem(b,n+4);}return 0;}
/* ---- naklon na hostiteli: posune oci hrace, strely i pohled nepratel tedy vychazeji zpoza rohu ---- */
static struct{u32 a;float cil,x,t;int posl;}lnh[8];static void*(TC*tt_oci)(u32,float*);
static u32 ak_postava(u32*p){if(!p||p[2]==0xffffffff)return 0;for(u8*q=*(u8**)(k+0xbab30+0x63b34);q;q=*(u8**)(q+0x48)){u32 e=*(u32*)(q+8);if(e&&*(u32*)(e+4)==p[2]&&*(u32*)e!=sv+0x13b880){static int h;if(!h++)L("AKCE: jina trida hrace sv+%x",*(u32*)e-sv);}
    if(e&&*(u32*)(e+4)==p[2])return *(u32*)e==sv+0x13b880?((u32 TC(*)(u32))VT(e+0x40,0x4c))(e+0x40):0;}return 0;}
/* uder miri na nepritele, i kdyz neni presne uprostred obrazu: po dobu uderu se hre podstrci jiny smer pohledu */
static float ud_sm[3];static u32 ud_a;static void*(TC*tt_smer)(u32,float*);
static void*TC smer_c(u32 a,float*o){if(a==ud_a&&ud_a){o[0]=ud_sm[0];o[1]=ud_sm[1];o[2]=ud_sm[2];return o;}return tt_smer(a,o);}
static int l_usmer(LS*l){u32 a=ak_postava(pl_by_id((u32)(long long)lnum(l,1)));ud_a=0;if(!a||lnum(l,5)==0)return 0;if(!tt_smer){u32 f=*(u32*)(*(u32*)a+0x108);static const u8 b[]={0x81,0xec,0xdc,0,0,0};if(!same(f,b,6)){L("uder: jiny kod smeru");return 0;}tt_smer=hook(f,(void*)smer_c,6);}
  for(int i=0;i<3;i++)ud_sm[i]=(float)lnum(l,2+i);ud_a=a;return 0;}
static void ln_vpravo(u32 a,float*r){float d[4];float*q=((float*TC(*)(u32,float*))VT(a,0x108))(a,d);float x=q[1],y=-q[0],n=l_odm(x*x+y*y);if(n<.01f){r[0]=r[1]=0;return;}r[0]=x/n;r[1]=y/n;}
static float*TC oci_c(u32 a,float*o){float*r=tt_oci(a,o);for(int i=0;i<8;i++)if(lnh[i].a==a&&(lnh[i].x>.3f||lnh[i].x<-.3f)){float v[2];ln_vpravo(a,v);float x=lnh[i].x;r[0]+=v[0]*x;r[1]+=v[1]*x;r[2]-=(x<0?-x:x)*.16f;}return r;}
/* paprsek po mape: vraci vzdalenost, nebo d kdyz nic */
static float ak_paprsek(u32 a,const float*od,const float*sm,float d,int maska){static u8 h[0x100];memset(h,0,sizeof h);u32 w=*(u32*)(sv+0x27059c);if(!w)return d;float o[4]={od[0],od[1],od[2]},s[4]={sm[0],sm[1],sm[2]};
  int r=((int TC(*)(u32,float*,float*,float,void*,int,u32,int,int))(sv+0x54390))(w,o,s,d,h,1,a+0xc30,maska,1);float q=*(float*)(h+0x20);return r&&q>=0&&q<d?q:d;}
#define LN_MAX 32.f
/* coop_c_naklon(id, smer): dopocita, kam az se da vyklonit; vraci skutecny posun */
static int l_naklon(LS*l){u32 id=(u32)(long long)lnum(l,1);int sm=(int)lnum(l,2);u32*p=pl_by_id(id);u32 a=ak_postava(p);if(!a){lpn(l,0);return 1;}int j=-1;for(int i=0;i<8;i++)if(lnh[i].a==a)j=i;if(j<0){if(!sm){lpn(l,0);return 1;}for(int i=0;i<8;i++)if(!lnh[i].a){j=i;break;}if(j<0)j=0;memset(&lnh[j],0,sizeof lnh[j]);lnh[j].a=a;lnh[j].t=GetTickCount()&0xffffff;}
  if(!tt_oci){u32 f=*(u32*)(*(u32*)a+0x104);L("vyklon: oci sv+%x smer sv+%x",f-sv,*(u32*)(*(u32*)a+0x108)-sv);u32 z=ak_oci_fce(f);if(!z){lpn(l,0);return 1;}tt_oci=hook(f,(void*)oci_c,z);}
  float c=0;if(sm){float o[4],v[3]={0,0,0};float*e=tt_oci(a,o);ln_vpravo(a,v);float s=sm==1?-1:1;v[0]*=s;v[1]*=s;float q=ak_paprsek(a,e,v,LN_MAX+14,0x103)-14;c=s*zf(q,0,LN_MAX);}
  float t=GetTickCount()&0xffffff,dt=(t-lnh[j].t)*.001f;lnh[j].t=t;if(dt<0||dt>.1f)dt=.1f;lnh[j].cil=c;lnh[j].x+=(c-lnh[j].x)*zf(dt*13,0,1);
  if((int)c!=lnh[j].posl){lnh[j].posl=(int)c;u8 b[8]={0xEC,22,(u8)(signed char)(int)c,0};*(u32*)(b+4)=id;ak_vsem(b,8);ak_prijem(b,8);}if(!sm&&s_abs(lnh[j].x)<.3f)lnh[j].a=0,lnh[j].posl=0;lpn(l,c);return 1;}
/* coop_c_bod(id): kam hrac kouka: vzdalenost, x, y, z */
static int l_bod(LS*l){u32 a=ak_postava(pl_by_id((u32)(long long)lnum(l,1)));if(!a){lpn(l,-1);return 1;}float o[4],d[4];float*e=((float*TC(*)(u32,float*))VT(a,0x104))(a,o),*s=((float*TC(*)(u32,float*))VT(a,0x108))(a,d);float q=ak_paprsek(a,e,s,6000,0x103);lpn(l,q);for(int i=0;i<3;i++)lpn(l,e[i]+s[i]*q);return 4;}
static int l_finale(LS*l){z_fin=(GetTickCount()+(int)lnum(l,1))|1;return 0;}
/* nejlepsi skore v preziti, drzi se v souboru vedle hry */
static int l_rekord(LS*l){H kn=GetModuleHandleA("kernel32.dll");int(SC*ReadFile)(H,void*,u32,u32*,void*)=(void*)GetProcAddress(kn,"ReadFile");int(SC*CloseHandle)(H)=(void*)GetProcAddress(kn,"CloseHandle");int s=(int)lnum(l,1),r=0;char b[16]={0};u32 n=0;H f=CreateFileA("coop_rekord.txt",0x80000000,1,0,3,0,0);if(f!=(H)-1){ReadFile(f,b,15,&n,0);CloseHandle(f);for(int i=0;b[i]>='0'&&b[i]<='9';i++)r=r*10+b[i]-48;}
  if(s>r){r=s;hd_cis(b,r);n=l_delka(b);f=CreateFileA("coop_rekord.txt",0x40000000,0,0,2,0,0);if(f!=(H)-1){u32 w;WriteFile(f,b,n,&w,0);CloseHandle(f);}}lpn(l,r);return 1;}
/* uder: animace u hrace, ktery ho vyvolal */
static int l_uder(LS*l){(void)l;return 0;}
/* ---- statistiky: podle pocitace hrace, preziji zmenu kapitoly ---- */
static struct{u32 d;int v[8];}st_[8];static char st_mapa[64];static int st_zm;
static int st_i(u32 d){for(int i=0;i<8;i++)if(st_[i].d==d)return i;for(int i=0;i<8;i++)if(!st_[i].d){memset(&st_[i],0,sizeof st_[i]);st_[i].d=d;return i;}return 7;}
static int l_stat(LS*l){u32*p=pl_by_id((u32)(long long)lnum(l,1));int c=(int)lnum(l,2);u32 d=p?ak_dpn(p):0;if(d&&c>=0&&c<8){st_[st_i(d)].v[c]+=(int)lnum(l,3);st_zm=1;}return 0;}
static int st_txt(char*b,int j,const char*s){while(*s&&j<860)b[j++]=*s++;return j;}
static int st_cis(char*b,int j,int n){char t[12];hd_cis(t,n);return st_txt(b,j,t);}
/* coop_c_stattab(mapa, vteriny, nadpis): 0 vterin = jen podklad pro Tab. Vraci 1, kdyz zacala jina mapa (a pocty se maji ukazat a vynulovat) */
static int l_stattab(LS*l){const char*m=lstr(l,1),*na=lstr(l,3);int s=(int)lnum(l,2),nova=0;if(!m||!na)return 0;if(s==-2){u8 z[8]={0xEC,21,255};ak_vsem(z,8);ak_prijem(z,8);}if(s<0){for(int i=0;i<8;i++)memset(st_[i].v,0,sizeof st_[i].v);cpn(st_mapa,(const u8*)m,(int)l_delka(m));st_zm=1;return 0;}
  if(!seq(st_mapa,m)){int su=0;for(int i=0;i<8;i++)for(int k=0;k<8;k++)su+=st_[i].v[k];nova=st_mapa[0]&&su?1:2;}
  if(!s){static u32 t;u32 n=GetTickCount();if(n-t>4000){t=n;st_zm=1;}} /* i bez zasahu: aby tabulku mel i ten, kdo se prave pripojil */
  if(s>0||(st_zm&&!nova)){st_zm=0;static u8 b[900];int j=4;b[0]=0xEC;b[1]=21;b[2]=(u8)(s>100?s-100:s);b[3]=s>100;char*c=(char*)b;j=st_txt(c,j,na);j=st_txt(c,j,"\n{PLAYER|HR\xc3\x81\xc4\x8c|プレイヤー}\t{KILLS|ZABIT\xc3\x8d|撃破}\t{ACCURACY|P\xc5\x98""ESNOST|命中率}\t{HEADSHOTS|HLAVA|頭部}\t{REVIVES|O\xc5\xbdIVEN\xc3\x8d|救助}");
    u8*gr=*(u8**)(sv+0x170030);for(u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c);p&&p<e;p+=4){if(!p[0]||p[2]==0xffffffff)continue;u32 d=ak_dpn(p);int i=st_i(d);const char*nm=d==1?my_name:"{Player|Hr\xc3\xa1\xc4\x8d|プレイヤー}";for(int q=0;q<16;q++)if(d!=1&&cnm[q].dpn==d)nm=cnm[q].n;int*v=st_[i].v;
      j=st_txt(c,j,"\n");{int z=0,si=0;/* japonsky znak je dvakrat sirsi, jmeno nerezat uprostred znaku */while(nm[z]&&j<850){u8 b=nm[z];if((b&0xc0)!=0x80&&(si+=b>=0xe0?2:1)>24)break;c[j++]=b<' '?' ':b;z++;}}j=st_txt(c,j,"\t");j=st_cis(c,j,v[0]);j=st_txt(c,j,"\t");if(v[1]>0){int q=(v[2]*100+v[1]/2)/v[1];j=st_cis(c,j,q>100?100:q);j=st_txt(c,j," %");}else j=st_txt(c,j,"-");j=st_txt(c,j,"\t");j=st_cis(c,j,v[3]);j=st_txt(c,j,"\t");j=st_cis(c,j,v[4]);}
    ak_vsem(b,j);ak_prijem(b,j);}
  lpn(l,nova);return 1;}
/* ---- klavesy ---- */
static u32 ud_t;static int ak_vkod(int i){int v=ak_vk[i];if(v!=1)return v;static int m[2];int k=i-2;if(!m[k]){int(SC*f)(u32,u32)=(void*)GetProcAddress(GetModuleHandleA("user32.dll"),"MapVirtualKeyA");m[k]=f?f(0x2c+k,1):0;if(!m[k])m[k]=k?0x58:0x5a;}return m[k];}
static int ak_tuk(int v){return v&&(GetAsyncKeyState(v)&0x8001)!=0;} /* i kratke tuknuti mezi snimky */
static int ak_dole(int v){return v&&(GetAsyncKeyState(v)&0x8000)!=0;}
static void ak_klavesy(void){static int w[3],na;static u32 zn_c;u32 pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);int my=pid==GetCurrentProcessId(),hr=my&&z_hraje()&&!z_leta();
  int u=ak_tuk(ak_vkod(0))&&my,z=ak_tuk(ak_vkod(1))&&my;u32 n=GetTickCount();
  if(u&&!w[0]&&hr&&ak_moz&1&&n-ud_t>620){ud_t=n|1;ak_posli(1,0);}if(z&&!w[1]&&hr&&ak_moz&8&&n-zn_c>350){zn_c=n;ak_posli(2,0);}w[0]=u;w[1]=z;{static int wc;static u32 ct;int c=ak_tuk(ak_vkod(5))&&my;if(c&&!wc&&hr&&ak_moz&16&&n-ct>500){ct=n;ak_posli(4,0);}wc=c;}
  int l=hr&&ak_moz&2&&ak_dole(ak_vkod(2)),p=hr&&ak_moz&2&&ak_dole(ak_vkod(3)),v=l==p?0:l?1:2;if(v!=na){na=v;ak_posli(3,v);}w[2]=hr&&ak_dole(ak_vkod(4))&&ak_tab[0];ak_tab_drz=w[2];}
/* ---- kresleni ---- */
static int ak_vidi(void){u32 n=GetTickCount();if(ak_tab_drz||(ak_tab_ms&&n-ak_tab_t<ak_tab_ms))return 1;for(int i=0;i<2;i++)if((u8)at_[i].t[0]>' '&&(!at_[i].ms||n-at_[i].od<at_[i].ms))return 1;for(int i=0;i<5;i++)if(zk_[i].typ&&n-zk_[i].t<7000)return 1;return na_vidi();}
static float ak_sirka(const char*s,int vel,float v,float mez){float m=v/(vel?HF_V:HF_M),w=0;for(const u8*q=(const u8*)s;*q;){int k=*q++;if(k>=0xe0&&*q&&q[1]){k=(k&15)<<12|(*q&63)<<6|(q[1]&63);q+=2;}else if(k>=0xc0&&*q)k=(k&31)<<6|(*q++&63);w+=hd_zn(k+(vel?0x1000:0),0,0,m,0)+mez;}return w;}
static void ak_stred(const char*s,float x,float y,float v,float mez,const float*c,float a){hd_text(s,0,x-ak_sirka(s,0,v,mez)/2,y,v,mez,0,c,a);}
static void ak_kos(float x,float y,float r,float a,const float*c){float t=511.5f/512;hC(c[0],c[1],c[2],a);hT(t,t);hV(x,y-r);hT(t,t);hV(x+r,y);hT(t,t);hV(x,y+r);hT(t,t);hV(x-r,y);}
static void ak_kresli(float W,float Hh){if(!ak_vidi())return;if(!hC){hC=glp("glColor4f");hT=glp("glTexCoord2f");hV=glp("glVertex2f");hB=glp("glBegin");hE=glp("glEnd");}hS=Hh/1080.f;if(hS<.62f)hS=.62f;float s=hS;u32 n=GetTickCount();
  ((void(SC*)(u32))glp("glEnable"))(0xde1);((void(SC*)(u32,u32,int))glp("glTexEnvi"))(0x2300,0x2200,0x2100);if(!hd_tex)hd_atlas();((void(SC*)(u32,u32))glp("glBindTexture"))(0xde1,hd_tex);hB(7);
  static const float bi[3]={.96f,.97f,.95f},se[3]={.72f,.75f,.76f},cv[3]={.95f,.28f,.22f},hr[4][3]={{1,.82f,.35f},{.45f,.85f,1},{.6f,1,.5f},{1,.6f,.75f}};
  na_kresli(W,Hh,s);if(ti_jen){hE();return;}for(int i=0;i<5;i++){u32 a=n-zk_[i].t;if(!zk_[i].typ||a>=7000)continue;if(zk_[i].typ==2&&zk_[i].ent){u32 e=cl_ent(zk_[i].ent);if(!e){zk_[i].typ=0;continue;}zk_[i].p[0]=*(float*)(e+0x1c4);zk_[i].p[1]=*(float*)(e+0x1d4);zk_[i].p[2]=*(float*)(e+0x1e4)+92;}
    float*p=zk_[i].p,v[4],c[4];for(int r=0;r<4;r++)v[r]=mV[r]*p[0]+mV[4+r]*p[1]+mV[8+r]*p[2]+mV[12+r];for(int r=0;r<4;r++)c[r]=mP[r]*v[0]+mP[4+r]*v[1]+mP[8+r]*v[2]+mP[12+r]*v[3];
    float d=l_odm(v[0]*v[0]+v[1]*v[1]+v[2]*v[2])/64,w=c[3],x,y;int ven=0;if(w<1){w=w<0?-w:1;if(w<1)w=1;c[1]=-w;ven=1;}x=c[0]/w;y=c[1]/w;if(x>.93f){x=.93f;ven=1;}if(x<-.93f){x=-.93f;ven=1;}if(y>.86f)y=.86f;if(y<-.6f){y=-.6f;ven=1;}
    x=(x*.5f+.5f)*W;y=(.5f-y*.5f)*Hh;float al=a>6000?(7000-a)/1000.f:1,k=a<180?1+(180-a)/110.f:1;static const float cb[3]={.55f,.95f,.85f};const float*b=zk_[i].typ==2?cv:i==4?cb:hr[i];if(i==4)d=(float)zk_[i].ent;static const float cr[3]={0,0,0};ak_kos(x,y,9.5f*s*k,al*.6f,cr);ak_kos(x,y,7.5f*s*k,al*.95f,b);ak_kos(x,y,3*s*k,al*.7f,cr);
    char t[48];int j=0;const char*q=zk_[i].typ==2?T_("ENEMY","NEP\xc5\x98\xc3\x8dTEL","敵"):zk_[i].typ==3?T_("AMMO","N\xc3\x81""BOJE","弾薬"):zk_[i].typ==4?T_("MEDKIT","L\xc3\x89K\xc3\x81RNI\xc4\x8cKA","救急キット"):zk_[i].typ==5?T_("WEAPON","ZBRA\xc5\x87","武器"):zk_[i].typ==6?T_("SUPPLIES","Z\xc3\x81SOBY","物資"):zk_[i].typ==7?T_("GOAL","C\xc3\x8dL","目標"):zk_[i].typ==8?T_("OPEN","OTEV\xc5\x98\xc3\x8dT","開ける"):T_("HERE","TADY","ここ");while(*q)t[j++]=*q++;t[j++]=' ';t[j++]=' ';hd_cis(t+j,(int)(d+.5f));while(t[j])j++;t[j++]=' ';t[j++]='m';t[j]=0;ak_stred(t,x,y-17*s,12*s,.7f*s,bi,al*.92f);}
  if((u8)at_[0].t[0]>' '){u32 a=n-at_[0].od;if(a<at_[0].ms){float al=zf(a/160.f,0,1)*zf((at_[0].ms-a)/400.f,0,1);char r[160];int j=0,k=0;while(at_[0].t[j]&&at_[0].t[j]!='\n'){r[j]=at_[0].t[j];j++;}r[j]=0;float y=Hh*.235f;ak_stred(r,W/2,y,30*s,3.2f*s,bi,al);hC(cv[0],cv[1],cv[2],al*.95f);hd_q(W/2-32*s,y+15*s,64*s,2.2f*s);if(at_[0].t[j]=='\n')ak_stred(at_[0].t+j+1,W/2,y+46*s,15*s,.8f*s,se,al);}}
  if((u8)at_[1].t[0]>' '&&(!at_[1].ms||n-at_[1].od<at_[1].ms))ak_stred(at_[1].t,W/2,44*s,15*s,1.1f*s,bi,.88f);
  int cas=ak_tab_ms&&n-ak_tab_t<ak_tab_ms;if((cas||ak_tab_drz)&&ak_tab[0]){float al=cas&&!ak_tab_drz?zf((ak_tab_ms-(n-ak_tab_t))/500.f,0,1)*zf((n-ak_tab_t)/250.f,0,1):1;
    int ra=1;for(char*q=ak_tab;*q;q++)if(*q=='\n')ra++;float bw=760*s,rh=34*s,bh=(ra+1)*rh+18*s,x0=(W-bw)/2,y0=Hh*(ak_tab_dole&&cas?.665f:.35f);hC(.03f,.035f,.035f,al*.80f);hd_q(x0,y0,bw,bh);hC(cv[0],cv[1],cv[2],al);hd_q(x0,y0,bw,2.5f*s);
    float y=y0+40*s;int r=0;for(char*q=ak_tab;*q;r++){int sl=0;for(;;){char b[96];int j=0;while(*q&&*q!='\t'&&*q!='\n'){if(j<95)b[j++]=*q;q++;}b[j]=0;float v=r==0?20*s:r==1?11.5f*s:15*s;if(sl==0)hd_text(b,0,x0+26*s,y,v,(r?.6f:2)*s,0,r==1?se:r==0?bi:hr[(r-2)&3],al*.95f);else hd_text(b,0,x0+(310+sl*105)*s,y,v,.6f*s,1,r==1?se:bi,al*.95f);sl++;if(*q!='\t')break;q++;}if(*q=='\n')q++;y+=r==0?rh*1.25f:rh;}}
  hE();((void(SC*)(u32))glp("glDisable"))(0xde1);}
/* ---- naklon na obrazovce ---- */
static void ak_snimek(void){static float t0;float t=cl_now(),d=(t-t0)*.001f;t0=t;if(d<0||d>.3f){ln_p=(Pr){0,0};return;}d/=z_now>.05f?z_now:1;pr(&ln_p,ln_ja,13.f,.95f,d);}
/* naklon obrazu: pri vykloneni a pri skoku stranou */
static float ln_px(void){return ln_p.x;}
static float ak_roll(void){return ln_p.x*.34f+(s_on()?skr.x*57.3f*.35f:0)+skn.x*9.f;}
/* ---- cizi hrac ---- */
static void ln_snimek(u32 me){static float t0;float t=cl_now(),d=(t-t0)*.001f;t0=t;if(d<0||d>.3f)d=0;for(int j=0;j<8;j++)if(ln_[j].id){pr(&ln_[j].x,ln_[j].cil,11.f,1.f,d);ln_[j].s=0;if(s_abs(ln_[j].x.x)<.4f){if(ln_[j].cil==0&&s_abs(ln_[j].x.v)<1)ln_[j].id=0;continue;}
    u32 e=ln_[j].id==me?0:cl_ent(ln_[j].id);if(!e)continue;u32 ks=let_kostra(e);if(!ks)continue;let_role(4+j,*(u32*)(ks+0x3c));ln_[j].s=ks;}}
static int ln_kost(u32 s,float*m,int i){for(int j=0;j<8;j++)if(ln_[j].id&&ln_[j].s==s){int r=lr[4+j][i];if(!r)return 0;float x=ln_[j].x.x,u=x*.0125f,a[3]={0,1,0},o[3]={m[3],m[7],m[11]};
    /* model kouka do +y, vpravo je +x */
    if(r==1){l_rot(m,a,u,o);m[3]+=x*.30f;m[11]-=s_abs(x)*.05f;}else if(r==5||r==7)l_rot(m,a,-u*1.35f,o);else if(r==3)l_rot(m,a,-u*.5f,o);return 1;}return 0;}
/* zacatek funkce, ktera vraci oci postavy: jen znamy tvar */
static u32 ak_oci_fce(u32 f){static const u8 a[]={0x83,0xec,0x0c,0x56,0x8b,0xf1};return same(f,a,6)?6:0;}
