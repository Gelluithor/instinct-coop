/* Volitelne mody a jmenovky. Nastaveni pise launcher do coop.cfg (klic=hodnota); o hernich modech rozhoduje hostitel.
   Lua dostane funkce coop_c_*, vlastni chovani je v lua/engine/coop_mody.lua */
static char my_name[64]="Hrac"; static struct{char k[16];int v,n;}opts[64]; static int nopts;
static int ent_down(u32);static int hd_zap(void);static void hd_hlaska(const char*,int,float,float);static u32 hd_tex;static int hd_hotovo;static void ob_obraz(int,int);static int ob_ma(void);static void ob_hooks(u32);
static int seq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static float na_fov(float,int);static int optn(const char*,int);static void na_hooks(void);
static int opt(const char*k){for(int i=0;i<nopts;i++)if(seq(opts[i].k,k))return opts[i].v;return 0;}
/* jazyk textu: vychozi anglictina, "jazyk=1" cestina, 2 japonstina. Texty od hostitele maji vsechny jazyky jako {anglicky|cesky|japonsky}, kazdy pocitac si vybere */
static int jz(void){static int v=-1;if(v<0&&nopts)v=optn("jazyk",0);return v<0?0:v;}
static int jp_tag(const unsigned short*,int,u8*);
#define T_(en,cs,ja) (jz()==2?(ja):jz()?(cs):(en))
static void jz_vyber(char*s){char*o=s;while(*s){if(*s=='{'){char*m=s,*e;while(*m&&*m!='|'&&*m!='}')m++;e=m;while(*e&&*e!='}')e++;if(*m=='|'&&*e){char*a=s+1,*b=m;for(int i=jz();i>0&&*b=='|';i--){a=b+1;b=a;while(*b!='|'&&*b!='}')b++;}while(a<b)*o++=*a++;s=e+1;continue;}}*o++=*s++;}*o=0;}
static void cfg_read(void){static char b[4096];u32 n=0;H f=CreateFileA("coop.cfg",0x80000000,3,0,3,0,0);if(f==(H)-1){L("coop.cfg chybi, mody vypnute");return;}
  ((int(SC*)(H,void*,u32,u32*,void*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"ReadFile"))(f,b,4095,&n,0);((int(SC*)(H))GetProcAddress(GetModuleHandleA("kernel32.dll"),"CloseHandle"))(f);b[n]=0;
  for(char*p=b;*p;){char*e=p;while(*e&&*e!='\n'&&*e!='\r')e++;char c=*e;*e=0;char*q=p;while(*q&&*q!='=')q++;
    if(*q=='='){*q++=0;if(seq(p,"jmeno")){int i=0;while(q[i]&&i<48){my_name[i]=q[i];i++;}while(i&&(my_name[i]&0xc0)==0x80&&q[i])i--;my_name[i]=0;}
      else if(p[0]&&p[1]=='_'&&seq(p+2,"klavesa")&&*p>='0'&&*p<='5'){int v=0;while(*q>='0'&&*q<='9')v=v*10+*q++-48;ak_vk[*p-48]=v<255?v:0;}else if(seq(p,"sprint_klavesa")){int v=0;while(*q>='0'&&*q<='9')v=v*10+*q++-48;sp_vk=v<255?v:0;}else if(seq(p,"zpomal_klavesa")||seq(p,"skok_klavesa")){int v=0,z=*p=='z';while(*q>='0'&&*q<='9')v=v*10+*q++-48;if(v>0&&v<255){if(z)z_vk=v;else sk_vk=v;}}else if(nopts<64){int i=0;while(p[i]&&i<15){opts[nopts].k[i]=p[i];i++;}opts[nopts].k[i]=0;{int v=0;for(char*c=q;*c>='0'&&*c<='9';c++)v=v*10+*c-48;opts[nopts].n=v;}opts[nopts++].v=*q=='1';L("nastaveni %s=%s",p,q);}}
    p=e;if(c)p++;}}
/* ---- jmena: klient posle sve jmeno {EC,3,delka,0,jmeno}, server rozesila {EC,5,pocet,0,{handle,delka,jmeno}*} ---- */
static struct{u32 dpn;char n[64];}cnm[16]; static struct{u32 h;char n[128];u32 zb;int dole;}tag[8]; static int ntag; static struct{u32 h,z;}drzi[8]; /* kdo drzi kterou zbran (server) */ static int dech=100;
static void cpn(char*d,const u8*s,int n){if(n>63){n=63;while(n&&(s[n]&0xc0)==0x80)n--;}int j=0;for(int i=0;i<n;i++)if(s[i]>=32)d[j++]=s[i];d[j]=0;}
static void name_from(u32 dpn,const u8*s,int n){int f=-1;for(int i=0;i<16;i++)if(cnm[i].dpn==dpn)f=i;for(int i=0;f<0&&i<16;i++)if(!cnm[i].dpn)f=i;if(f<0)f=15;cnm[f].dpn=dpn;cpn(cnm[f].n,s,n);L("jmeno hrace %x: %s",dpn,cnm[f].n);}
static void tags_from(const u8*d,u32 n){int c=d[2],k=0;u32 i=4;while(c--&&k<8&&i+5<=n){u32 l=d[i+4];if(i+5+l>n)break;tag[k].h=*(u32*)(d+i);{int j=0;tag[k].dole=0;for(u32 q=0;q<l&&j<127;q++){u8 c=d[i+5+q];if(c<32)continue;if(c=='{')tag[k].dole=1;tag[k].n[j++]=c;}tag[k].n[j]=0;}jz_vyber(tag[k++].n);i+=5+l;}for(int j=0;j<k;j++)tag[j].zb=0;if(i+1+4*k<=n&&d[i]==0x5a)for(int j=0;j<k;j++)tag[j].zb=*(u32*)(d+i+1+4*j);ntag=k;}
static u32 pl_dpn(u32*pl){/* zaznam hrace -> DirectPlay id; objekt klienta ma na +0xc cislo hrace v seznamu site */
  u32*c=(u32*)pl[0];return c?dpn_of(nsrv(),c[3]):0;}
static u32 raw_to(u32 dpn,u8*b,int n){lk();u32 r=dpsend(nsrv(),dpn,b,n,8);ulk();return r;}
static void names_tick(void){static u32 t;static int lg;u32 now=GetTickCount();if(now-t<1000||!sv||!net||!nsrv()[0xc])return;t=now;u8*gr=*(u8**)(sv+0x170030);if(!gr)return;u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c),*q0=*(u32**)(nsrv()+0x1c),*qe=*(u32**)(nsrv()+0x20);if(!p||!q0)return;
  static u8 b[900];b[0]=0xEC;b[1]=5;b[2]=0;b[3]=0;int w=4;for(;p<e&&b[2]<8;p+=4){if(!p[0]||p[2]==0xffffffff)continue;u32 d=pl_dpn(p);const char*nm=d==q0[1]?my_name:"";for(int i=0;i<16;i++)if(d&&d!=q0[1]&&cnm[i].dpn==d)nm=cnm[i].n;
    int l=0;while(nm[l]&&l<63)l++;if(!l)nm="Hrac",l=4;*(u32*)(b+w)=p[2];memcpy(b+w+5,nm,l);if(ent_down(p[2])){static const char dl[]="{ (down)| (na zemi)| (ダウン)}";if(l>40){l=40;while(l&&(nm[l]&0xc0)==0x80)l--;}memcpy(b+w+5+l,dl,sizeof dl-1);l+=sizeof dl-1;}b[w+4]=l;w+=5+l;b[2]++;if(lg<12&&d){lg++;L("jmenovka %x dpn %x: %s",p[2],d,nm);}}
  b[w++]=0x5a;{u32 i=4;for(int j=0;j<b[2];j++){u32 h=*(u32*)(b+i),z=0;i+=5+b[i+4];for(int m=0;m<8;m++)if(drzi[m].h==h)z=drzi[m].z;*(u32*)(b+w)=z;w+=4;}}
  tags_from(b,w);for(u32*q=q0+4;q<qe;q+=4)raw_to(q[1],b,w);}
static void name_send(void){u8 b[80]={0xEC,3};int l=0;while(my_name[l])l++;b[2]=l;memcpy(b+4,my_name,l);u32 ds[2]={l+4,(u32)b},h=0;void**o=*(void***)(ncli()+4);if(o)cl_send(o,ds,1,0,0,&h,8);L("posilam sve jmeno");}
/* ---- funkce pro Lua ---- */
typedef struct lua_State LS; static int l_ads(LS*),l_skok(LS*),l_zpomal(LS*),l_let(LS*); static void(*lpcc)(LS*,void*,int),(*lpn)(LS*,double),(*lps)(LS*,const char*),(*lset)(LS*,int),(*lget)(LS*,int),(*ltop)(LS*,int);static int(*ltype)(LS*,int);static double(*lnum)(LS*,int);static const char*(*lstr)(LS*,int);static int(*lpcall)(LS*,int,int,int);
static int l_zbran(LS*l){u32 h=(u32)(long long)lnum(l,1),z=(u32)(long long)lnum(l,2);int j=0;for(int i=7;i>=0;i--)if(!drzi[i].h)j=i;for(int i=0;i<8;i++)if(drzi[i].h==h)j=i;drzi[j].h=h;drzi[j].z=z;return 0;}
static int l_opt(LS*l){const char*s=lstr(l,1);lpn(l,s?opt(s):0);return 1;}
static int l_log(LS*l){const char*s=lstr(l,1);if(s)L("MOD %s",s);return 0;}
#ifdef TEST_FOTO /* jen test: cisla z tune.txt pro ladeni za behu */
static int next_req;static int l_num(LS*l){if(lnum(l,1)<-1.5){next_req=1;return 0;}if(lnum(l,1)<0){for(int i=0;i<nopts;i++)if(seq(opts[i].k,"nezranit"))opts[i].v=0;L("TEST ochrana vypnuta");}static char b[200];static u32 t;static double v[8];if(GetTickCount()-t>200){t=GetTickCount();u32 n=0;H f=CreateFileA("tune.txt",0x80000000,3,0,3,0,0);if(f!=(H)-1){((int(SC*)(H,void*,u32,u32*,void*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"ReadFile"))(f,b,199,&n,0);((int(SC*)(H))GetProcAddress(GetModuleHandleA("kernel32.dll"),"CloseHandle"))(f);b[n]=0;char*p=b;for(int i=0;i<8;i++){while(*p==' ')p++;int g=*p=='-',x=0;if(g)p++;while(*p>='0'&&*p<='9')x=x*10+*p++-'0';v[i]=(g?-x:x)/100.0;}}}lpn(l,v[((int)lnum(l,1)-1)&7]);return 1;}
#endif
static float pmT[12];static int pm_on;
static int l_pm(LS*l){for(int i=0;i<12;i++)pmT[i]=(float)lnum(l,i+1);pm_on=1;return 0;}
static int l_dech(LS*l){u32 h=(u32)(long long)lnum(l,1);int v=(int)lnum(l,2),tk=lnum(l,3)==1;u8*gr=*(u8**)(sv+0x170030);u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c);for(;p&&p<e;p+=4)if(p[2]==h){u32 d=pl_dpn(p),*q=*(u32**)(nsrv()+0x1c);if(!d||(q&&q[1]==d)){dech=v;takt=tk;}else{u8 b[4]={0xEC,6,v,tk};raw_to(d,b,4);}}return 0;}
/* skluz: v drepu fyzika pouziva pevnou rychlost (nosic +0x1b8), rychlost chuze (+0x1b0) ignoruje. Lua behem skluzu nastavuje
   rychlost chuze se zlomkem presne .4375; podle nej ji tady pouziju i v drepu. Jinak plati puvodni hodnota. */
static void TC(*tt_creep)(void*);
static void __attribute__((fastcall)) creep_c(u8*c){float*w=(float*)(c+0x1b0),*v=(float*)(c+0x1b8),o=*v,f=*w-(float)(int)*w;if(f==.4375f&&*w>*v&&*w<900.f){*v=*w;tt_creep(c);*v=o;}else tt_creep(c);}
static void creep_hook(void){static int d;u32 p=(u32)GetModuleHandleA("ds2physics.dll");if(d||!p)return;d=1;static const u8 s[]={0x83,0xec,0x78,0x56,0x8b,0xf1};for(int i=0;i<6;i++)if(((u8*)p)[0x12b80+i]!=s[i]){L("skluz: fyzika nesedi");return;}tt_creep=hook(p+0x12b80,(void*)creep_c,6);}
/* tlacitka mysi: hra pri dvou stisknutych tlacitkach udalosti zbranim ztraci. Tady se berou primo z prikazu hrace (maska na obj+4)
   a radi do fronty; Lua si je vybira. 1/2 = leve dolu/nahoru, 3/4 = prave dolu/nahoru */
static struct{u32 o;u8 q[32];u8 r,w;}bq[8];
static void(__stdcall*tt_cmd)(u32,u32,u32);
#ifdef TEST_FOTO
static u32 n_cmd,n_srcv,n_ucmd;static int remote_seen;
#endif
#define CMD_DREP 0x40
#define CMD_POUZIT 0x4000
/* padly hrac (mod "ozivit"): jeho povely se prepisou na pouhy drep, skutecna tlacitka zustanou v tlac */
static struct{u32 o,m;}tlac[8];static u32 down[8];static int ent_down(u32 id){for(int i=0;i<8;i++)if(id&&down[i]==id)return 1;return 0;}
static int obj_down(u32 o){u8*gr=*(u8**)(sv+0x170030);if(!gr)return 0;for(u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c);p&&p<e;p+=4)if(p[1]&&p[1]+0x404==o)return ent_down(p[2]);return 0;}
static void __stdcall cmd_c(u32 o,u32 st,u32 n){u32 a=o?*(u32*)(o+4):0;if(o&&st&&n>=16){u32*q=(u32*)(st+12);int i;for(i=0;i<8&&tlac[i].o&&tlac[i].o!=o;i++);if(i==8){memset(tlac,0,sizeof tlac);i=0;}tlac[i].o=o;
#ifdef TEST_FOTO
  if(tlac[i].m!=*q)L("TLAC %x maska %x",o,*q);
#endif
  tlac[i].m=*q;if(obj_down(o))*q=CMD_DREP;}tt_cmd(o,st,n);
#ifdef TEST_FOTO
  n_cmd++;if(o&&*(u32*)(o+4)!=a)L("SRV %x maska %x",o,*(u32*)(o+4));
#endif
  if(!o)return;u32 b=*(u32*)(o+4),d=a^b;if(!(d&0x180))return;int i;for(i=0;i<8&&bq[i].o&&bq[i].o!=o;i++);if(i==8){i=0;bq[0].r=bq[0].w=0;}bq[i].o=o;
  for(int k=0;k<2;k++)if(d&(0x80<<k)){bq[i].q[bq[i].w++&31]=k*2+((b&(0x80<<k))?1:2);if((u8)(bq[i].w-bq[i].r)>32)bq[i].r=bq[i].w-32;}}
static u32*pl_by_id(u32 h){u8*gr=*(u8**)(sv+0x170030);if(!gr)return 0;u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c);for(;p&&p<e;p+=4)if(p[2]==h)return p;return 0;}
static int l_btn(LS*l){u32*p=pl_by_id((u32)(long long)lnum(l,1));int v=0;if(p){u32 e=p[1];for(int i=0;e&&i<8;i++)if(bq[i].o==e+0x404&&bq[i].r!=bq[i].w){v=bq[i].q[bq[i].r++&31];break;}}lpn(l,v);return 1;}
/* druha zbran na obrazovku: jmeno a naboje; {EC,7,typ,nabito,zasoba16}. typ 0 = nic, 9 = hrac nema druhou zbran */
static u8 lw[4];static u32 lw_t;
static void lw_set(const u8*b){if(b[0]==17||b[0]==18){s_znacka(b[0]==18);return;}if(b[0]==19){s_naklon=b[1]==1?-1:b[1]==2?1:0;return;}memcpy(lw,b,4);lw_t=GetTickCount();}
/* znovu rozeslat obsah inventaru vsech postav: vracejici se hrac ho nedostal (hra ho posila jen jednou, hned po nacteni) a nevidel by zadne zbrane */
static int l_inv(LS*l){int n=0;for(u8*s=*(u8**)(k+0xbab30+0x63b34);s;s=*(u8**)(s+0x48)){u8*e=*(u8**)(s+8);if(!e)continue;u8*o=e+0x40;u8*a=((u8*TC(*)(void*))VT(o,0x48))(o);if(!a)continue;u8*v=a+0x18e4;if(*(u32*)v!=sv+0x13b5f8||*(u32*)(v+0x3c))continue;v[4]=0;((void TC(*)(void*))SVF(0x7ca30))(v);n++;}L("FIX36 inventare znovu rozeslany: %d",n);return 0;}
static int l_leva(LS*l){u32*p=pl_by_id((u32)(long long)lnum(l,1));int z=(int)lnum(l,4);u8 b[6]={0xEC,7,(u8)(int)lnum(l,2),(u8)(int)lnum(l,3),(u8)z,(u8)(z>>8)};if(p){u32 d=pl_dpn(p),*q=*(u32**)(nsrv()+0x1c);if(!d||(q&&q[1]==d))lw_set(b+2);else raw_to(d,b,6);}return 0;}
/* tym: kdo hraje, kdo lezi, kdo drzi "pouzit" */
static int pl_count(void){u8*gr=*(u8**)(sv+0x170030);int n=0;if(!gr)return 0;for(u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c);p&&p<e;p+=4)if(p[0])n++;return n;}
static u32 load_t;static int load_n;
static int l_hraje(LS*l){u32*p=pl_by_id((u32)(long long)lnum(l,1));lpn(l,(p&&p[0])||!resume?1:load_n>1&&GetTickCount()-load_t<130000?2:0);return 1;}
/* prave ozivly hrac 1,5 s nic nedostane: zbyle broky z teze rany by ho znovu srazily na 0 a smrt uz by hra nevyvolala */
static struct{u32 h,t;}chran[8];static int ent_chran(u32 h){for(int i=0;i<8;i++)if(chran[i].h==h&&GetTickCount()-chran[i].t<1500)return 1;return 0;}
static int l_lezi(LS*l){u32 h=(u32)(long long)lnum(l,1);int v=(int)lnum(l,2);if(v==3){int j=0;for(int i=0;i<8;i++){if(chran[i].h==h){j=i;break;}if(chran[i].t<chran[j].t)j=i;}chran[j].h=h;chran[j].t=GetTickCount();return 0;}if(v<2){for(int i=0;i<8;i++)if(down[i]==h)down[i]=0;if(v)for(int i=0;i<8;i++)if(!down[i]){down[i]=h;break;}}lpn(l,ent_down(h));return 1;}
static int l_pouzit(LS*l){u32*p=pl_by_id((u32)(long long)lnum(l,1));int v=0;if(p&&p[1])for(int i=0;i<8;i++)if(tlac[i].o==p[1]+0x404)v=(tlac[i].m&CMD_POUZIT)!=0;lpn(l,v);return 1;}
static int l_sens(LS*l){float v=(float)lnum(l,1);if(v<.999f){v*=optn("mireni_citl",100)*.01f;if(v<.02f)v=.02f;}u8*i=((u8*TC(*)(void*,int))(cl+0xa6b20))(((void*(*)(void))(cl+0xa7150))(),1);((void TC(*)(void*,float))VT(i,0x14))(i,v);return 0;}
static int l_zkrok(LS*);static int l_taktz(LS*);static int l_akce(LS*),l_aznacka(LS*),l_atext(LS*),l_naklon(LS*),l_bod(LS*),l_finale(LS*),l_rekord(LS*),l_usmer(LS*),l_uder(LS*),l_stat(LS*),l_stattab(LS*),l_dvere(LS*),l_cesta(LS*),l_cznacka(LS*),l_misto(LS*),l_odkud(LS*),l_titulek(LS*),l_ulozeno(LS*),l_optn(LS*);
static void lua_reg(LS*l,int client){lps(l,"coop_c_opt");lget(l,-10001);int t=ltype(l,-1);ltop(l,-2);if(t)return;
  static const struct{const char*n;void*f;int c;}fn[]={{"coop_c_opt",(void*)l_opt,2},{"coop_c_optn",(void*)l_optn,2},{"coop_c_dvere",(void*)l_dvere,0},{"coop_c_cesta",(void*)l_cesta,0},{"coop_c_cznacka",(void*)l_cznacka,0},{"coop_c_misto",(void*)l_misto,0},{"coop_c_odkud",(void*)l_odkud,0},{"coop_c_titulek",(void*)l_titulek,0},{"coop_c_ulozeno",(void*)l_ulozeno,0},{"coop_c_log",(void*)l_log,2},{"coop_c_pm",(void*)l_pm,1},{"coop_c_sens",(void*)l_sens,1},{"coop_c_dech",(void*)l_dech,0},{"coop_c_btn",(void*)l_btn,0},{"coop_c_leva",(void*)l_leva,0},{"coop_c_let",(void*)l_let,0},{"coop_c_zbran",(void*)l_zbran,0},{"coop_c_hraje",(void*)l_hraje,0},{"coop_c_lezi",(void*)l_lezi,0},{"coop_c_pouzit",(void*)l_pouzit,0},{"coop_c_inv",(void*)l_inv,0},{"coop_c_zkrok",(void*)l_zkrok,0},{"coop_c_ads",(void*)l_ads,1},{"coop_c_skok",(void*)l_skok,0},{"coop_c_taktz",(void*)l_taktz,0},{"coop_c_akce",(void*)l_akce,0},{"coop_c_aznacka",(void*)l_aznacka,0},{"coop_c_atext",(void*)l_atext,0},{"coop_c_naklon",(void*)l_naklon,0},{"coop_c_bod",(void*)l_bod,0},{"coop_c_smer",(void*)l_usmer,0},{"coop_c_rekord",(void*)l_rekord,0},{"coop_c_finale",(void*)l_finale,0},{"coop_c_uder",(void*)l_uder,0},{"coop_c_stat",(void*)l_stat,0},{"coop_c_stattab",(void*)l_stattab,0},{"coop_c_zpomal",(void*)l_zpomal,0}};
#ifdef TEST_FOTO
  lps(l,"coop_c_num");lpcc(l,(void*)l_num,0);lset(l,-10001);
#endif
  for(int i=0;i<(int)(sizeof fn/sizeof*fn);i++)if(fn[i].c==2||fn[i].c==client){lps(l,fn[i].n);lpcc(l,fn[i].f,0);lset(l,-10001);}L("Lua funkce pridany (%s)",client?"klient":"server");}
static int pcall_s(LS*l,int a,int b,int c){lua_reg(l,0);return lpcall(l,a,b,c);} static int pcall_c(LS*l,int a,int b,int c){lua_reg(l,1);return lpcall(l,a,b,c);}
static void lua_hook(u32 at,void*fn){H h=GetModuleHandleA("ds2scriptsystem.dll");
#define G(v,n) *(void**)&v=GetProcAddress(h,n)
  G(lpcc,"lua_pushcclosure");G(lpn,"lua_pushnumber");G(lps,"lua_pushstring");G(lset,"lua_settable");G(lget,"lua_gettable");G(ltop,"lua_settop");G(ltype,"lua_type");G(lnum,"lua_tonumber");G(lstr,"lua_tostring");G(lpcall,"lua_pcall");
  if(!lpcc||!lpn||!lps||!lset||!lget||!ltop||!ltype||!lnum||!lstr||!lpcall||*(void**)at!=(void*)lpcall){L("MODY: Lua rozhrani nesedi");return;}iat(at,fn);}
/* projekce zbrane v ruce: P' = P*T, T = posun/otoceni zbrane pred kamerou (mireni, druha zbran) */
static float*(*tt_pm)(float*,float,float,float,float);
static float*pm_c(float*o,float fov,float as,float zn,float zf){
#ifdef TEST_FOTO
 {static struct{u32 r;float f;}v[24];static int n;u32 ra=(u32)__builtin_return_address(0)-cl;int j=0;while(j<n&&!(v[j].r==ra&&v[j].f==fov))j++;if(j==n&&n<24){v[n].r=ra;v[n++].f=fov;L("PM ret cl+%x fov %d/100 as %d/1000 zn %d zf %d zbran %d",ra,(int)(fov*100),(int)(as*1000),(int)zn,(int)zf,pm_on);}}
#endif
 float*r=tt_pm(o,fov,as,zn,zf);if(!pm_on)return r;pm_on=0;float p[16];memcpy(p,o,64);
  for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=j==3?p[i*4+3]:0;for(int q=0;q<3;q++)s+=p[i*4+q]*pmT[q*4+j];o[i*4+j]=s;}return r;}
/* ---- kresleni pres hru ---- */
static float mP[16],mV[16];static int have_cam;static u32 rnd;
static int ff_old;static void(SC*o_ff)(u32);static void(SC*o_mm)(const float*);
#ifdef TEST_FOTO
static struct{u32 r;float a,b,c,d;}mmz[64];static int mmn;
#endif
static void SC mm_c(const float*m){u32 r=(u32)__builtin_return_address(0)-rnd;
#ifdef TEST_FOTO
 if(mmn<64){mmz[mmn].r=r;mmz[mmn].a=m[0];mmz[mmn].b=m[5];mmz[mmn].c=m[12];mmz[mmn++].d=m[15];}
#endif
if(r==0x41891)memcpy(mP,m,64);else if(r==0x418c8){memcpy(mV,m,64);have_cam=1;s_snimek();let_snimek();}
  else if(r==0xc7b62&&m[0]<0&&!ff_old){((void(SC*)(u32,int*))GetProcAddress(GetModuleHandleA("opengl32.dll"),"glGetIntegerv"))(0xb46,&ff_old);o_ff(ff_old==0x900?0x901:0x900);}o_mm(r==0xc7b62?s_zbran(m):m);}
/* zrcadlena zbran ma obracene steny; po jejim vykresleni vratit */
static void(SC*o_pop)(void);static void SC pop_c(void){if(ff_old){o_ff(ff_old);ff_old=0;}o_pop();}
#define GLF(n) n##_
static void*glp(const char*n){static void*(SC*w)(const char*);H h=GetModuleHandleA("opengl32.dll");void*p=GetProcAddress(h,n);if(p)return p;if(!w)w=(void*)GetProcAddress(h,"wglGetProcAddress");return w?w(n):0;}
static struct{char n[96];u32 tex;int w,h;}tx[12];static int ntx;
#define TW 1024
#define TH 48
static int text_tex(const char*s){for(int i=0;i<ntx;i++)if(seq(tx[i].n,s))return i;int k=ntx<12?ntx++:11;
  H g=GetModuleHandleA("gdi32.dll"),u=GetModuleHandleA("user32.dll");unsigned short ws[96];int n=((int(SC*)(u32,u32,const char*,int,unsigned short*,int))GetProcAddress(GetModuleHandleA("kernel32.dll"),"MultiByteToWideChar"))(65001,0,s,-1,ws,96);if(n>0)n--;
  static int bi[11]={40,TW,-TH,1|32<<16};u32*px=0;void*dc=((void*(SC*)(void*))GetProcAddress(g,"CreateCompatibleDC"))(0);void*bm=((void*(SC*)(void*,void*,u32,u32**,void*,u32))GetProcAddress(g,"CreateDIBSection"))(dc,bi,0,&px,0,0);if(!px)return -1;
  void*(SC*sel)(void*,void*)=(void*)GetProcAddress(g,"SelectObject");int(SC*del)(void*)=(void*)GetProcAddress(g,"DeleteObject");void*ob=sel(dc,bm);
  void*f=((void*(SC*)(int,int,int,int,int,u32,u32,u32,u32,u32,u32,u32,u32,const char*))GetProcAddress(g,"CreateFontA"))(-34,0,0,0,700,0,0,0,1,0,0,4,0,"Tahoma"),*of=sel(dc,f);
  ((u32(SC*)(void*,u32))GetProcAddress(g,"SetTextColor"))(dc,0xffffff);((u32(SC*)(void*,u32))GetProcAddress(g,"SetBkColor"))(dc,0);int sz[2]={0,0};
  ((int(SC*)(void*,int,int,const unsigned short*,int))GetProcAddress(g,"TextOutW"))(dc,2,2,ws,n);((int(SC*)(void*,const unsigned short*,int,int*))GetProcAddress(g,"GetTextExtentPoint32W"))(dc,ws,n,sz);((int(SC*)(void))GetProcAddress(g,"GdiFlush"))();
  static u8 a[TW*TH];int jw=jp_tag(ws,n,a);if(jw)sz[0]=jw;else for(int i=0;i<TW*TH;i++)a[i]=(px[i]>>8)&255;sel(dc,of);sel(dc,ob);del(f);del(bm);((int(SC*)(void*))GetProcAddress(g,"DeleteDC"))(dc);
  int i=0;while(s[i]&&i<95){tx[k].n[i]=s[i];i++;}tx[k].n[i]=0;tx[k].w=sz[0]+4>TW?TW:sz[0]+4;tx[k].h=TH;
  if(!tx[k].tex)((void(SC*)(int,u32*))glp("glGenTextures"))(1,&tx[k].tex);((void(SC*)(u32,u32))glp("glBindTexture"))(0xde1,tx[k].tex);
  void(SC*pi)(u32,int)=glp("glPixelStorei");pi(0xcf5,1);pi(0xcf2,0);pi(0xcf3,0);pi(0xcf4,0);void(SC*tp)(u32,u32,int)=glp("glTexParameteri");tp(0xde1,0x2801,0x2601);tp(0xde1,0x2800,0x2601);tp(0xde1,0x2802,0x812f);tp(0xde1,0x2803,0x812f);
  ((void(SC*)(u32,int,int,int,int,int,u32,u32,const void*))glp("glTexImage2D"))(0xde1,0,0x1906,TW,TH,0,0x1906,0x1401,a);return k;}
static void quad(float x,float y,float w,float h,float u,float v){void(SC*tc)(float,float)=glp("glTexCoord2f");void(SC*vx)(float,float)=glp("glVertex2f");((void(SC*)(u32))glp("glBegin"))(7);tc(0,0);vx(x,y);tc(u,0);vx(x+w,y);tc(u,v);vx(x+w,y+h);tc(0,v);vx(x,y+h);((void(SC*)(void))glp("glEnd"))();}
static u32 cl_ent(u32 id){static void*TC(*ga)(void*);if(!ga)ga=(void*)GetProcAddress((H)k,"?get_client_game_api@IEntityBaseClient@@QAEPAVIClientGameAPI@@XZ");void*g=*(void**)(cl+0x103fec);if(!g||!ga)return 0;void*o=ga(g);return o?((u32 TC(*)(void*,u32))VT(o,0x40))(o,id):0;}
static int z_kn(char*b,int j,int v){const char*a=v==0x11?"Ctrl":v==0x10?"Shift":v==0x12?"Alt":v==0x20?T_("Space","Mezern\xc3\xadk","スペース"):v==9?"Tab":v==0x14?"CapsLock":v==4?T_("Mouse 3","Kole\xc4\x8dko","マウス3"):v==5?T_("Mouse 4","My\xc5\xa1 4","マウス4"):v==6?T_("Mouse 5","My\xc5\xa1 5","マウス5"):0;if(v>=0x70&&v<=0x7b){b[j++]='F';v-=0x6f;if(v>9){b[j++]='1';v-=10;}b[j++]='0'+v;return j;}if(a)while(*a)b[j++]=*a++;else b[j++]=v;return j;}
static const char*z_text(void){static char b[128];int j=z_kn(b,0,z_vk);const char*a=T_(" slows time"," zpomal\xc3\xad \xc4\x8d""as"," スロー");while(*a)b[j++]=*a++;if(remote_seen?sk_ma:opt("skok")){b[j++]=',';b[j++]=' ';j=z_kn(b,j,sk_vk);a=T_(" dives"," sko\xc4\x8d\xc3\xad stranou"," ダイブ");while(*a)b[j++]=*a++;}if((remote_seen?ak_moz&16:opt("cesta"))&&ak_vk[5]>1){b[j++]=',';b[j++]=' ';j=z_kn(b,j,ak_vk[5]);a=T_(" shows the way"," uk\xc3\xa1\xc5\xbe""e cestu"," 道案内");while(*a)b[j++]=*a++;}b[j]=0;return b;}
/* efekt zpomaleni patri pod ukazatele: kresli se tesne pred prvnim 2D kreslenim snimku (CRender2D::Render_Begin) */
static int z_kr;static void z_podklad(void){z_kr=1;void*dc=((void*(SC*)(void))GetProcAddress(GetModuleHandleA("opengl32.dll"),"wglGetCurrentDC"))();if(!dc)return;
  int rc[4]={0};H u=GetModuleHandleA("user32.dll");void*w=((void*(SC*)(void*))GetProcAddress(u,"WindowFromDC"))(dc);if(!w)return;((int(SC*)(void*,int*))GetProcAddress(u,"GetClientRect"))(w,rc);float W=rc[2],Hh=rc[3];if(W<100||Hh<100)return;
  static void(SC*en)(u32),(SC*dis)(u32),(SC*push)(u32),(SC*pop)(void),(SC*cpush)(u32),(SC*cpop)(void),(SC*mm)(u32),(SC*pm)(void),(SC*ppm)(void),(SC*li)(void),(SC*orth)(double,double,double,double,double,double),(SC*vp)(int,int,int,int),(SC*col)(float,float,float,float),(SC*bl)(u32,u32),(SC*te)(u32,u32,int),(SC*bt_)(u32,u32),(SC*at)(u32),(SC*cm)(u8,u8,u8,u8),(SC*pgm)(u32),(SC*pmode)(u32,u32),(SC*bb)(u32,u32);
  if(!en){en=glp("glEnable");dis=glp("glDisable");push=glp("glPushAttrib");pop=glp("glPopAttrib");cpush=glp("glPushClientAttrib");cpop=glp("glPopClientAttrib");mm=glp("glMatrixMode");pm=glp("glPushMatrix");ppm=glp("glPopMatrix");li=glp("glLoadIdentity");orth=glp("glOrtho");vp=glp("glViewport");col=glp("glColor4f");bl=glp("glBlendFunc");te=glp("glTexEnvi");bt_=glp("glBindTexture");at=glp("glActiveTextureARB");cm=glp("glColorMask");pgm=glp("glUseProgramObjectARB");pmode=glp("glPolygonMode");bb=glp("glBindBufferARB");}
  push(0xfffff);cpush(0xffffffff);int nu=0;((void(SC*)(u32,int*))glp("glGetIntegerv"))(0x84e2,&nu);if(nu>8)nu=8;if(at)for(int i=nu-1;i>=0;i--){at(0x84c0+i);dis(0xde1);dis(0x806f);dis(0x8513);dis(0xde0);dis(0x84f5);dis(0xc60);dis(0xc61);dis(0xc62);}
  dis(0x8620);dis(0x8804);dis(0xb71);dis(0xb44);dis(0xb50);dis(0xb60);dis(0xc11);dis(0xb90);dis(0xbc0);pmode(0x408,0x1b02);cm(1,1,1,0);if(bb)bb(0x88ec,0);
  mm(0x1702);pm();li();mm(0x1701);pm();li();orth(0,W,Hh,0,-1,1);mm(0x1700);pm();li();vp(0,0,rc[2],rc[3]);en(0xbe2);bl(0x302,0x303);ob_obraz(rc[2],rc[3]);if(z_now<1)z_obraz(rc[2],rc[3]);
  mm(0x1700);ppm();mm(0x1701);ppm();mm(0x1702);ppm();cpop();pop();}
static void*tt_r2b;static void __cdecl tl_r2b(u32 e,u32*a){if(have_cam&&!z_kr&&(z_now<1||ob_ma()))z_podklad();}
/* uvodni obrazovka kapitoly (bez 3D sceny): kresli se jen titulky */
static int ti_jen;static int ti_on(void);static int z_leta(void);
static void overlay(void*dc){static u32 td;int cam=have_cam;have_cam=0;ti_jen=!cam&&z_leta()&&ti_on();if((!cam&&!ti_jen)||!cl)return;u32 g=*(u32*)(cl+0x103fec);if(!g)return;u32 me=*(u32*)(g+0x664);static int od=100;if(dech!=od){od=dech;td=GetTickCount();}
  int zen=100,zs=z_stav(&zen);if(lw[0]!=16&&zs<0)zs=0;int bar=opt("sprint")||dech<100;if(bar&&dech>=100&&GetTickCount()-td>1200)bar=0;int lt=lw[0];if(lt>=8&&GetTickCount()-lw_t>(lt==16?6000:lt>12?900:lt>9?5000:2200))lt=lw[0]=0;int any=opt("jmenovky")&&ntag>0;if(ti_jen)any=bar=lt=zs=0;if(!any&&!bar&&!lt&&!zs&&!s_zn()&&!ak_vidi())return;
  int rc[4]={0};H u=GetModuleHandleA("user32.dll");void*w=((void*(SC*)(void*))GetProcAddress(u,"WindowFromDC"))(dc);if(!w)return;((int(SC*)(void*,int*))GetProcAddress(u,"GetClientRect"))(w,rc);float W=rc[2],Hh=rc[3];if(W<100||Hh<100)return;
  static void(SC*en)(u32),(SC*dis)(u32),(SC*push)(u32),(SC*pop)(void),(SC*cpush)(u32),(SC*cpop)(void),(SC*mm)(u32),(SC*pm)(void),(SC*ppm)(void),(SC*li)(void),(SC*orth)(double,double,double,double,double,double),(SC*vp)(int,int,int,int),(SC*col)(float,float,float,float),(SC*bl)(u32,u32),(SC*te)(u32,u32,int),(SC*bt_)(u32,u32),(SC*at)(u32),(SC*cm)(u8,u8,u8,u8),(SC*pgm)(u32),(SC*pmode)(u32,u32),(SC*bb)(u32,u32);
  if(!en){en=glp("glEnable");dis=glp("glDisable");push=glp("glPushAttrib");pop=glp("glPopAttrib");cpush=glp("glPushClientAttrib");cpop=glp("glPopClientAttrib");mm=glp("glMatrixMode");pm=glp("glPushMatrix");ppm=glp("glPopMatrix");li=glp("glLoadIdentity");orth=glp("glOrtho");vp=glp("glViewport");col=glp("glColor4f");bl=glp("glBlendFunc");te=glp("glTexEnvi");bt_=glp("glBindTexture");at=glp("glActiveTextureARB");cm=glp("glColorMask");pgm=glp("glUseProgramObjectARB");pmode=glp("glPolygonMode");bb=glp("glBindBufferARB");}
  push(0xfffff);cpush(0xffffffff);int nu=0;((void(SC*)(u32,int*))glp("glGetIntegerv"))(0x84e2,&nu);if(nu>8)nu=8;if(at)for(int i=nu-1;i>=0;i--){at(0x84c0+i);dis(0xde1);dis(0x806f);dis(0x8513);dis(0xde0);dis(0x84f5);dis(0xc60);dis(0xc61);dis(0xc62);}
  dis(0x8620);dis(0x8804);dis(0xb71);dis(0xb44);dis(0xb50);dis(0xb60);dis(0xc11);dis(0xb90);dis(0xbc0);pmode(0x408,0x1b02);cm(1,1,1,0);if(bb)bb(0x88ec,0);
  mm(0x1702);pm();li();mm(0x1701);pm();li();orth(0,W,Hh,0,-1,1);mm(0x1700);pm();li();vp(0,0,rc[2],rc[3]);en(0xbe2);bl(0x302,0x303);
  if(any){en(0xde1);te(0x2300,0x2200,0x2100);static const float cc[4][3]={{1,.82f,.35f},{.45f,.85f,1},{.6f,1,.5f},{1,.6f,.75f}};
   for(int i=0;i<ntag;i++){if(tag[i].h==me)continue;u32 e=cl_ent(tag[i].h);if(!e)continue;float p[3]={*(float*)(e+0x1c4),*(float*)(e+0x1d4),*(float*)(e+0x1e4)+128.f},v[4],c[4];
    for(int r=0;r<4;r++)v[r]=mV[r]*p[0]+mV[4+r]*p[1]+mV[8+r]*p[2]+mV[12+r];for(int r=0;r<4;r++)c[r]=mP[r]*v[0]+mP[4+r]*v[1]+mP[8+r]*v[2]+mP[12+r]*v[3];if(c[3]<20.f)continue;
    float x=(c[0]/c[3]*.5f+.5f)*W,y=(.5f-c[1]/c[3]*.5f)*Hh;float s=400.f/c[3];if(s>1)s=1;if(s<.62f)s=.62f;float al=c[3]>2500.f?.6f:.95f;int t=text_tex(tag[i].n);if(t<0)continue;
    bt_(0xde1,tx[t].tex);float h=Hh/(hd_zap()?34.f:22.f)*s,wd=h*tx[t].w/TH,uu=(float)tx[t].w/TW;x-=wd/2;y-=h;float o=h/22.f;if(o<1)o=1;col(0,0,0,al*.8f);quad(x-o,y,wd,h,uu,1);quad(x+o,y,wd,h,uu,1);quad(x,y-o,wd,h,uu,1);quad(x,y+o,wd,h,uu,1);
    static const float cr[3]={1,.3f,.25f};const float*q=tag[i].dole?cr:cc[i&3];col(q[0],q[1],q[2],al);quad(x,y,wd,h,uu,1);}
   dis(0xde1);}
  if(lt){static const char*wn[]={"","Beretta","HK","AK-47","M4"};char t[128];int j=0;const char*c=lt==10?T_("Subject N. You cannot get out while it lives.","Subjekt N. Dokud \xc5\xbeije, ven se nedostane\xc5\xa1.","被験体N。倒すまで出られない。"):lt==11?T_("Subject N is dead. Climb the ladder to get out.","Subjekt N je mrtv\xc3\xbd. Vylez po \xc5\xbe""eb\xc5\x99\xc3\xadku ven.","被験体Nは死んだ。はしごで脱出しろ。"):lt==12?T_("Subject N grew stronger and called for help.","Subjekt N zes\xc3\xadlil a p\xc5\x99ivolal si pomoc.","被験体Nが強化し、仲間を呼んだ。"):lt==13?T_("You are down. Hold on until someone helps you up.","Jsi na zemi. Vydr\xc5\xbe, ne\xc5\xbe t\xc4\x9b n\xc4\x9bkdo zvedne.","ダウン中。仲間の助けを待て。"):lt==15?T_("Connection lost, reconnecting to the host\xe2\x80\xa6","Spojen\xc3\xad p\xc5\x99""eru\xc5\xa1""eno, vrac\xc3\xadm se k hostiteli\xe2\x80\xa6","接続が切れました。再接続中…"):lt==16?z_text():lt==14?T_("Hold E to help your teammate up","Dr\xc5\xbe E a zvedni spoluhr\xc3\xa1\xc4\x8d""e","Eを長押しで仲間を助け起こす"):lt==9?T_("You need a second weapon","Pot\xc5\x99""ebuje\xc5\xa1 druhou zbra\xc5\x88","二つ目の武器が必要です"):lt==8?T_("This weapon cannot be used that way","S touhle zbran\xc3\xad to nejde","この武器では使えません"):T_("Left: ","Lev\xc3\xa1: ","左: ");while(*c)t[j++]=*c++;
    if(lt<5){c=wn[lt];while(*c)t[j++]=*c++;t[j++]=' ';t[j++]=' ';int v[2]={lw[1],lw[2]|lw[3]<<8};for(int q=0;q<2;q++){char m[8];int k=0;do m[k++]='0'+v[q]%10;while((v[q]/=10)&&k<7);while(k)t[j++]=m[--k];if(!q){t[j++]=' ';t[j++]='/';t[j++]=' ';}}}t[j]=0;
    int i=text_tex(t);if(i>=0){en(0xde1);te(0x2300,0x2200,0x2100);bt_(0xde1,tx[i].tex);float h=Hh/24.f,wd=h*tx[i].w/TH,uu=(float)tx[i].w/TW,x=lt>=8?(W-wd)/2:W*.985f-wd,y=lt>=8?Hh*.72f:Hh*.185f;if(hd_zap()&&hd_tex){hd_hlaska(t,lt<8,W,Hh);y=Hh*.77f;h=Hh/80.f;}else{col(0,0,0,.8f);quad(x+1,y+1,wd,h,uu,1);col(.92f,.92f,.88f,.95f);quad(x,y,wd,h,uu,1);}dis(0xde1);if(lt>12&&lw[1]){float bw=hd_zap()?Hh*.2f:W*.2f,bh=Hh/(hd_zap()?230.f:90.f),bx=(W-bw)/2,by=y+h*1.3f;col(0,0,0,.5f);quad(bx-2,by-2,bw+4,bh+4,1,1);col(.45f,.85f,.4f,.9f);quad(bx,by,bw*lw[1]/100.f,bh,1,1);}}}
  if(bar){float bw=hd_zap()?Hh*.17f:W*.16f,bh=Hh/(hd_zap()?270.f:110.f),x=(W-bw)/2,y=Hh*.955f;col(0,0,0,.45f);quad(x-2,y-2,bw+4,bh+4,1,1);if(dech<25)col(.95f,.35f,.2f,.85f);else col(.85f,.85f,.8f,.75f);quad(x,y,bw*dech/100.f,bh,1,1);}
  if(zs){float bw=hd_zap()?Hh*.17f:W*.16f,bh=Hh/(hd_zap()?270.f:110.f),x=(W-bw)/2,y=Hh*.935f;col(0,0,0,.45f);quad(x-2,y-2,bw+4,bh+4,1,1);if(zen<12&&z_now>=1)col(.45f,.5f,.6f,.8f);else col(.35f,.72f,1,.9f);quad(x,y,bw*zen/100.f,bh,1,1);}
  if(!ti_jen)s_kresli(W,Hh);ak_kresli(W,Hh);
  mm(0x1700);ppm();mm(0x1701);ppm();mm(0x1702);ppm();cpop();pop();}
static int(SC*o_swap2)(void*);static int SC swap_c(void*dc){
#ifdef TEST_FOTO
 {static u8*fb;static int fn;if(0&&ts_e&&ts_n>=70&&fn<40){if(!fb)fb=VirtualAlloc(0,40*400*300*3,0x3000,4);((void(SC*)(int,int,int,int,u32,u32,void*))GetProcAddress(GetModuleHandleA("opengl32.dll"),"glReadPixels"))(200,100,400,300,0x1907,0x1401,fb+fn*360000);fn++;
   if(fn==40){H o=CreateFileA("film.raw",0x40000000,3,0,2,0x80,0);u32 w;WriteFile(o,fb,40*360000,&w,0);((int(SC*)(H))GetProcAddress(GetModuleHandleA("kernel32.dll"),"CloseHandle"))(o);}}}
 if(0&&ts_e&&ts_n<1500){static long long f;long long q;if(!f)((int(SC*)(long long*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"QueryPerformanceFrequency"))(&f);o_qpc(&q);q-=q0;ts_r[ts_n].us=(int)((double)q*1e6/(double)f);ts_r[ts_n].t=*(float*)(ts_e+0x4b4);ts_r[ts_n].gt=cl_now();for(int i=0;i<3;i++)ts_r[ts_n].c[i]=-(mV[4*i]*mV[12]+mV[4*i+1]*mV[13]+mV[4*i+2]*mV[14]);{u32*v=*(u32**)(ts_e+0x488),*ve=*(u32**)(ts_e+0x48c);for(int m=0;v+3*m<ve&&m<3;m++){float*g=(float*)(v[3*m+2]+0x264),*h=(float*)(v[3*m+2]+0x1e8c);for(int i=0;i<3;i++){ts_r[ts_n].m[m][i]=g[i];ts_r[ts_n].b[m][i]=h[i];}}}ts_n++;}
#endif
#ifdef TEST_FOTO
 {static u32 t;if(have_cam&&GetTickCount()-t>9000){t=GetTickCount();for(int i=0;i<mmn;i++)L("MM %x  %d %d %d %d",mmz[i].r,(int)(mmz[i].a*1000),(int)(mmz[i].b*1000),(int)(mmz[i].c*1000),(int)(mmz[i].d*1000));L("MM konec");}mmn=0;}
#endif
 if(have_cam&&!z_kr&&ob_ma())z_podklad();overlay(dc);z_kr=0;hd_hotovo=0;return o_swap2(dc);}
STB(r2b)
static void draw_init(void){static int d;u32 r=(u32)GetModuleHandleA("ds2render.dll");if(d||!r)return;d=1;rnd=r;ob_hooks(r);na_hooks();
  if(*(unsigned short*)(r+0x4188b)!=0x15ff&&*(u8*)(r+0x4188c)!=0xe8)L("MODY: kamera - jiny kod");
  o_mm=*(void**)(r+0x1832f0);iat(r+0x1832f0,(void*)mm_c);o_ff=*(void**)(r+0x183250);o_pop=*(void**)(r+0x1832f4);iat(r+0x1832f4,(void*)pop_c);o_swap2=*(void**)(r+0x183054);iat(r+0x183054,(void*)swap_c);{static const u8 rb[]={0x83,0xec,0x10,0x53,0x55,0x56};if(same(r+0x43440,rb,6))tt_r2b=hook(r+0x43440,(void*)ts_r2b,5);else L("2D vrstva: jiny kod");}L("jmenovky ok");}
/* FIX 24: rozhrani hry (ds2ui) ma jediny priznak "mys stisknuta" (+0x3d8) pro vsechna tlacitka: pri drzeni jednoho se stisk druheho zahodil a pak i jeho uvolneni.
   Drzime si tlacitka zvlast; s jednim tlacitkem je chovani stejne jako puvodne. */
static u32 ui_m;static void(__attribute__((fastcall))*tt_ud)(u8*,u32,u32),(__attribute__((fastcall))*tt_uu)(u8*,u32,u32);
static void __attribute__((fastcall)) ud_c(u8*w,u32 e,u32 b){if(ui_m&~(1u<<(b&31)))w[0x3d8]=0;tt_ud(w,e,b);if(w[0x3d8])ui_m|=1u<<(b&31);}
static void __attribute__((fastcall)) uu_c(u8*w,u32 e,u32 b){u32 q=1u<<(b&31);if(ui_m&q)w[0x3d8]=1;ui_m&=~q;tt_uu(w,e,b);if(ui_m)w[0x3d8]=1;}
static void fix_mys(void){static int d;u8*u=(u8*)GetModuleHandleA("ds2ui.dll");if(d||!u)return;d=1;static const u8 s[]={0x83,0xec,0x28,0x56,0x8b,0xf1,0xd9,0x86,0x8c,3,0,0};
  for(int i=0;i<12;i++)if(u[0x345e5+i]!=s[i]||u[0x32df5+i]!=s[i]){L("FIX24 nesedi");return;}tt_ud=hook((u32)u+0x345d0,(void*)ud_c,7);tt_uu=hook((u32)u+0x32de0,(void*)uu_c,7);L("FIX24 mys ok");}
#ifdef TEST_FOTO
/* jen test: COOP_CAS = o kolik dni dele "bezi" pocitac, COOP_DIAG: poloha vlastni postavy a kamery na klientovi */
WI u32 SC GetEnvironmentVariableA(const char*,char*,u32);
static long long qoff,qfr;static int(SC*o_qpt)(long long*);static int SC qpc_t(long long*r){int x=o_qpt(r);*r+=qoff;return x;}
static int test_cas(void){char b[32];if(!GetEnvironmentVariableA("COOP_CAS",b,31))return 0;int d=0;for(char*c=b;*c>='0'&&*c<='9';c++)d=d*10+*c-48;o_qpt=(void*)*(u32*)(k+0x66068);((int(SC*)(long long*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"QueryPerformanceFrequency"))(&qfr);
  qoff=qfr*86400*d;float ms=86400000.f*d;for(int i=0;i<3;i++){static const u32 a[]={0x120cc8,0x120cd0,0x120cd4};float*q=(float*)(k+a[i]);if(*q!=0)*q+=ms;}
  void*p=(void*)qpc_t;patch((void*)(k+0x66068),&p,4);int st=GetEnvironmentVariableA("COOP_STARE",b,31)>0;L("TEST cas posunut o %d dni, zaklad %d, oprava %d",d,(int)*(float*)(k+0x120cc8),!st);return st;}
static u32 n_ucmd,n_srcv,n_cmd;static void test_q(void){static u32 t;u32 q=GetTickCount();if(q-t<1000||!net)return;t=q;u32 m=0,b=0;if(remote_seen)m=cl_queue();else{u32*p=*(u32**)(nsrv()+0x1c),*e=*(u32**)(nsrv()+0x20);if(nsrv()[0xc]&&p&&p+4<e)m=sv_queue(nsrv(),p[5]);}
  L("FRONTA odeslano %d, ve fronte %d zprav, paketu celkem %d | prijato %d, zpracovano %d",n_ucmd,m,st_pk,n_srcv,n_cmd);n_ucmd=n_srcv=n_cmd=0;}
static void test_pos(void){test_q();static u32 t,n;n++;u32 q=GetTickCount();if(!cl||q-t<500)return;u32 fps=n*1000/(q-t);t=q;n=0;u32 g=*(u32*)(cl+0x103fec),me=g?*(u32*)(g+0x664):0,e=me?cl_ent(me):0;if(!e)return;float c[3];for(int i=0;i<3;i++)c[i]=-(mV[4*i]*mV[12]+mV[4*i+1]*mV[13]+mV[4*i+2]*mV[14]);
  L("JA %d %d %d kamera %d %d %d fps %d zad %d %d",(int)*(float*)(e+0x1c4),(int)*(float*)(e+0x1d4),(int)*(float*)(e+0x1e4),(int)c[0],(int)c[1],(int)c[2],fps,(int)(mV[2]*1000),(int)(mV[6]*1000));}
#endif
#ifdef TEST_FOTO
static void(__attribute__((fastcall))*tt_msg)(u32,u32,u32,u32,u32);static void __attribute__((fastcall)) msg_c(u32 a,u32 b,u32 m,u32 w,u32 l){if(m>=0x201&&m<=0x206)L("WM %x w %x",m,w);tt_msg(a,b,m,w,l);}
static void(*tt_key)(const char*,u32);static void key_c(const char*c,u32 m){L("PRIKAZ %s %x",c,m);tt_key(c,m);}
static void test_in(void){tt_key=hook(cl+0x1eeb0,(void*)key_c,5);tt_msg=hook(k+0x416e0,(void*)msg_c,9);}
#endif
/* klavesa "pouzit" neni mezi tlacitky, ktera klient posila; pridat ji jako dalsi bit (drzeni pri zvedani spoluhrace) */
static void(*tt_use)(const char*,u32,u32,u32);static void use_c(const char*c,u32 x,u32 y,u32 z){if(c&&(*c=='+'||*c=='-'))((void(*)(const char*,u32))(cl+0x1eeb0))(c,CMD_POUZIT);tt_use(c,x,y,z);}
static void fix_use(void){static const u8 a[]={0x8b,0x0d};u8*p=(u8*)(cl+0x1ebb0);if(p[0]==a[0]&&p[1]==a[1]&&*(u32*)(p+2)==cl+0x103fec)tt_use=hook(cl+0x1ebb0,(void*)use_c,6);else L("MODY: pouzit nesedi");}
static void mody_cl(void){fix_use();
#ifdef TEST_FOTO
  test_in();
#endif
  lua_hook(cl+0xd655c,(void*)pcall_c);static const u8 s[]={0x83,0xec,0x4c,0xd9,0x44,0x24,0x54};for(int i=0;i<7;i++)if(((u8*)cl)[0xa9da0+i]!=s[i]){L("MODY: projekce nesedi");return;}tt_pm=hook(cl+0xa9da0,(void*)pm_c,7);}
static void mody_sv(void){static const u8 c0[]={0x83,0xec,0x20,0x8b,0x4c,0x24,0x2c};int ok=1;for(int i=0;i<7;i++)if(((u8*)sv)[0x45670+i]!=c0[i])ok=0;if(ok)tt_cmd=hook(sv+0x45670,(void*)cmd_c,7);else L("MODY: tlacitka nesedi");creep_hook();sk_hook();lua_hook(sv+0x1355d0,(void*)pcall_s);}
