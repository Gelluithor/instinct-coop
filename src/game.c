#include "net.c"
__declspec(dllimport) short __stdcall GetAsyncKeyState(int); __declspec(dllimport) void*__stdcall GetForegroundWindow(void); __declspec(dllimport) u32 __stdcall GetWindowThreadProcessId(void*,u32*); __declspec(dllimport) u32 __stdcall GetCurrentProcessId(void);
static void iat(u32 at,void*fn){patch((void*)at,&fn,4);}
static void let_snimek(void);static void let_prijem(u32,int);static int same(u32,const u8*,int);static int remote_seen,waiting;static void*ui_comics;static void z_reset(void);static void zk_reset(void);static int z_scena;static float z_now;static void z_obraz(int,int);static int z_vk,sk_vk,sp_vk;static int ak_vk[6];static int ak_moz; /* co hostitel povolil: 1 uder, 2 vyklon, 4 zasahy, 8 znacky */static int ak_tab_drz;static u32 ud_t;static int ak_prijem(const u8*,u32);static void ak_zadost(u32,int,int);static void ak_kresli(float,float);static int ak_vidi(void);static void ak_klavesy(void);static void ak_snimek(void);static float ak_roll(void);static void ak_reset(void);static u32 ak_oci_fce(u32);static volatile int sk_ma;static void sk_hook(void);static int z_stav(int*);static void s_snimek(void);static const float*s_zbran(const float*);static int s_zn(void);static void s_kresli(float,float);static void s_znacka(int);static float s_naklon;static float cl_now(void);
/* trasovani: ecx + 1. argument */
#define STB(id) __attribute__((naked)) static void ts_##id(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _tl_" #id "\n addl $8,%esp\n popal\n jmp *_tt_" #id "\n");} __attribute__((used)) static void*keepx_##id[]={(void*)tl_##id};
#define TRACE(id,name) void*tt_##id; static void __cdecl tl_##id(u32 ecx,u32*a){L("[%s] this=%x a=%x,%x ret=%x",name,ecx,a[1],a[2],a[0]);} \
 __attribute__((naked)) static void ts_##id(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _tl_" #id "\n addl $8,%esp\n popal\n jmp *_tt_" #id "\n");}
TRACE(bind,"bind_player") static int resume; static int want_restart; static u32 restart_at; static int nclients;
static void snap_flush(void);static int saved_slot(u8*,u8*);
void*tt_newcl; static void __cdecl tl_newcl(u32 ecx,u32*a){nclients++;L("[new_client] #%d slot=%x",nclients,a[1]);int back_ok=resume&&saved_slot((u8*)ecx,(u8*)a[1]);snap_flush();if(nclients>1&&back_ok)L("FIX36 navrat do nactene hry, bez restartu");else if(nclients>1){resume=0;want_restart=1;restart_at=GetTickCount()+1500;}}
__attribute__((naked)) static void ts_newcl(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _tl_newcl\n addl $8,%esp\n popal\n jmp *_tt_newcl\n");}
 void*tt_delcl; static void __cdecl tl_delcl(u32 ecx,u32*a){if(nclients>0)nclients--;L("[client_gone] zbyva %d",nclients);}
__attribute__((naked)) static void ts_delcl(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _tl_delcl\n addl $8,%esp\n popal\n jmp *_tt_delcl\n");}
__attribute__((used)) static void*keep2[]={(void*)tl_bind,(void*)tl_newcl,(void*)tl_delcl};
#define TC __attribute__((thiscall))
#define VT(o,off) (*(void**)(*(u8**)(o)+(off)))
#define SVF(rva) ((void*)(sv+(rva)))
static int want_restart; static u32 restart_at; static int restart_mode=2;
#ifdef TEST_FOTO
static long long q0;static int(SC*o_qpc)(long long*);static float cl_now(void);
static u32 ts_e;static struct{int us;float t,gt,c[3],m[3][3],b[3][3];}ts_r[1500];static int ts_n;static void ts_dump(void){for(int i=0;i<ts_n;i++){for(int m=0;m<3;m++)L("STRED %d %d %d %d %d %d %d %d",i,m,(int)(ts_r[i].m[m][0]*100),(int)(ts_r[i].m[m][1]*100),(int)(ts_r[i].m[m][2]*100),(int)(ts_r[i].b[m][0]*100),(int)(ts_r[i].b[m][1]*100),(int)(ts_r[i].b[m][2]*100));L("SNIMEK %d us %d t %d cas %d cam %d %d %d",i,ts_r[i].us,(int)(ts_r[i].t*1000),(int)(ts_r[i].gt*1000),(int)(ts_r[i].c[0]*100),(int)(ts_r[i].c[1]*100),(int)(ts_r[i].c[2]*100));}ts_n=0;}
#endif
#include "mody.c"
#include "nacteni.c"
#include "zpomal.c"
#include "obraz.c"
#include "ja.c"
#include "hud.c"
#include "strelba.c"
#include "skok.c"
#include "let.c"
#include "akce.c"
#include "nast.c"
/* postava podle kapitoly (v mapach bez vlastni postavy ji hra prenasi z predchozi casti) */
static int pre(const char*a,const char*b){while(*b)if(*a++!=*b++)return 0;return 1;}
static const char*lvl_class(void){u8*srv=(u8*)(k+0xbab30);char*nm=*(u32*)(srv+0x260)>=16?*(char**)(srv+0x24c):(char*)(srv+0x24c);
  static const char*f[]={"out","urban","level_domnin_female","vivarium_female",0},*z[]={"silo","storage","dark_","final",0},*m2[]={"lab_","vivarium",0},*m1[]={"tunnels","elev","level_domnin","kitchen","gen_room","preziti",0};
  for(int i=0;f[i];i++)if(pre(nm,f[i]))return "actor_player_female"; for(int i=0;z[i];i++)if(pre(nm,z[i]))return "actor_player_male2_zombie";
  for(int i=0;m2[i];i++)if(pre(nm,m2[i]))return "actor_player_male2"; for(int i=0;m1[i];i++)if(pre(nm,m1[i]))return "actor_player_male1"; return "actor_player";}
/* FIX 2: kazdy hrac ma vlastni postavu (puvodni kod vracel vsem tu prvni) */
static void __cdecl spawn_c(u8*p){
  u8*gr=*(u8**)(sv+0x170030); u8*beg=*(u8**)(gr+0x528); int idx=(int)(p-beg)>>4; void*h=p+8;
  void TC(*seth)(void*,void*)=SVF(0x337f0); void*TC(*geth)(void*)=SVF(0x33810);
  void*TC(*find)(void*)=SVF(0x40810); void*TC(*mk)(void*,const char*,const char*)=SVF(0x338f0); void TC(*add)(void*,void*)=SVF(0x33940);
  void*ex=idx==0?find(gr):0; if(ex)seth(h,ex);
  if(idx==0&&!ex)seth(h,0);
  if(idx>0)seth(h,0);
  if(geth(h)){L("spawn idx %d: existujici postava",idx);return;}
  char name[64]; u32 a[1]={(u32)idx}; int n=wvsprintfA(name,"actor_player_p%u",(__builtin_va_list)a);name[n]=0;
  void*e=mk(gr,lvl_class(),name); seth(h,e);
  u8*o=(u8*)geth(h)+0x40; void*act=((void*TC(*)(void*))VT(o,0x48))(o);
  ((void TC(*)(void*,int))VT(act,0xd8))(act,1);
  add(gr,geth(h)); L("spawn idx %d: nova postava %s (%s) ent=%x actor=%x",idx,name,lvl_class(),e,act);}
__attribute__((naked)) static void st_spawn(void){__asm__ volatile("pushl %ecx\n call _spawn_c\n popl %ecx\n ret\n");}
/* FIX 3: po pripojeni dalsiho hrace spust aktualni level znovu pro vsechny */
static void*tt_frame; static int intro_now;
static void pos_log(void);
/* FIX 12: pred spolecnym startem zastavit rozehrany komiks, jeho ulohy i pauzu, jinak dalsi komiks hned probehne */
static void*ui_comics; static void comics_reset(int server){u32 u=(u32)GetModuleHandleA("ds2GameUI_Instinct.dll");
  if(u&&ui_comics&&((u8*)ui_comics)[0x59]){L("zastavuji rozehrany komiks");((void TC(*)(void*))(u+0x12f90))(ui_comics);}
  if(server)((void TC(*)(void*))SVF(0xf6d10))(((void*(__cdecl*)(void))SVF(0xf78c0))());
  if(cl){void*(__cdecl*gm)(int)=(void*)(cl+0xa7150);(void)gm;}
  void*v=sv?*(void**)(sv+0x274fe4):0;if(v&&server&&*(u32*)((u8*)v+0x100))((void TC(*)(void*,int))SVF(0x45b00))(v,0);}
static void drop_empty(void);
static void wait_tick(void); static int waiting,started; static void sv_pause(int);
static void __cdecl frame_c(u8*srv){
#ifdef TEST_FOTO
  if(next_req){next_req=0;L("TEST dalsi kapitola");((void TC(*)(void*,const char*,int))SVF(0x3d5e0))(*(void**)(sv+0x170030),"silo_full",0);return;}
#endif
drop_empty();pos_log();wait_tick();
  if(!want_restart||GetTickCount()<restart_at)return; want_restart=0;
  char*nm=*(u32*)(srv+0x260)>=16?*(char**)(srv+0x24c):(char*)(srv+0x24c); if(!nm[0]||nm[0]==' '){L("restart: zadny level");return;}
  static char lv[128];int i=0;while(nm[i]&&i<127){lv[i]=nm[i];i++;}lv[i]=0;
  comics_reset(1);resume=0;intro_now=1;L("restart levelu %s (rezim %d)",lv,restart_mode);
  int r=((int TC(*)(void*,const char*,int))VT(srv,0x30))(srv,lv,restart_mode)&0xff; L("start_level -> %d",r);}
__attribute__((naked)) static void st_frame(void){__asm__ volatile("pushal\n pushl %ecx\n call _frame_c\n addl $4,%esp\n popal\n jmp *_tt_frame\n");}
/* FIX 20: po odchodu hrace zustane v seznamu prazdne misto a dalsi start levelu na nem spadne -> pred startem ho vyradit */
static int drop_gone;static void drop_empty(void){if(!sv||resume)return;u8*gr=*(u8**)(sv+0x170030);if(!gr)return;u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c),*o;if(!p)return;
  for(o=p;p<e;p+=4){if(!p[0]&&(!p[1]||drop_gone)){L("FIX20 prazdne misto po hraci vyrazeno");continue;}if(o!=p){o[0]=p[0];o[1]=p[1];o[2]=p[2];o[3]=p[3];}o+=4;}*(u32**)(gr+0x52c)=o;}
void*tt_start; static void __cdecl tl_start(u32 ecx,u32*a){L("[start_level] this=%x a=%x,%x ret=%x",ecx,a[1],a[2],a[0]);memset(down,0,sizeof down);resume=0;drop_gone=1;drop_empty();drop_gone=0;if(waiting){waiting=0;sv_pause(0);ctl_all(1,0);}started=0;go_req=0;resume=0;load_wait=0;reconn=0;z_reset();rd_begin();}
__attribute__((naked)) static void ts_start(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _tl_start\n addl $8,%esp\n popal\n jmp *_tt_start\n");}
__attribute__((used)) static void*keep3[]={(void*)spawn_c,(void*)frame_c,(void*)tl_start,&tt_frame};
static int same(u32 a,const u8*b,int n){for(int i=0;i<n;i++)if(((u8*)a)[i]!=b[i])return 0;return 1;}
/* FIX 4: vzdalene pripojeni nikdy nezpracovalo odpoved serveru */
static void __cdecl cframe_c(u8*c); static u8*remote_cl; static int remote_seen; static void*tt_cframe;
static int self_disc; static void __cdecl remote_c(u8*cl_){L("CL: Connected (vzdalene) stav=%d data=%x",*(int*)(cl_+0xc),*(u32*)(cl_+0x18c));remote_cl=cl_;remote_seen=1;self_disc=0;cframe_c(cl_);}
__attribute__((naked)) static void st_remote(void){__asm__ volatile("pushal\n pushl %esi\n call _remote_c\n addl $4,%esp\n popal\n ret\n");}
static void __cdecl cframe_c(u8*c){if(c!=remote_cl||!*(u32*)(c+0x18c))return;remote_cl=0;
  L("zpracovavam svet od serveru (%d B)",*(u32*)(c+0x190));((void TC(*)(void*))(k+0x6e70))(c);*(u32*)(c+0x18c)=0;L("svet zpracovan, stav=%d",*(int*)(c+0xc));name_send();}
__attribute__((naked)) static void st_cframe(void){__asm__ volatile("pushal\n pushl %ecx\n call _cframe_c\n addl $4,%esp\n popal\n jmp *_tt_cframe\n");}
static int chm_n,play_n,rdy_sent,conn_scr;
#ifdef TEST_POMALU
#define pomalu() if(remote_seen){L("TEST pomaly pocitac");Sleep(TEST_POMALU);L("TEST probuzen");}
#else
#define pomalu()
#endif
void*tt_chmap; static void __cdecl tl_chmap(u32 ecx,u32*a){ob_cl=ecx;L("[CL ChangeMap] this=%x a=%x,%x ret=%x",ecx,a[1],a[2],a[0]);chm_n++;play_n=0;endk=0;own_actor=0;rdy_sent=0;zk_reset();pomalu()} STB(chmap)
__attribute__((used)) static void*keep4[]={(void*)remote_c,(void*)cframe_c,(void*)tl_chmap,&tt_cframe};
static void reconn_tick(void);
/* FIX 8: odlesky svetel se ptaji na viditelnost pres rozhrani, ktere cisty klient nema */
__attribute__((naked)) static void trace_no(void){__asm__ volatile("xorl %eax,%eax\n ret $20\n");}
static void*trace_vt[8]={(void*)trace_no,(void*)trace_no,(void*)trace_no,(void*)trace_no}; static void*trace_obj[2]={trace_vt,0};
/* nahrada se vraci primo z dotazu: drive ji nasazovala az hlavni smycka a prvni snimek po nacteni ji nekdy predbehl (pad ds2render+1c0f1) */
static u32*trace_p; static void*__cdecl trace_get(void){void*o=(void*)*trace_p;if(o)return o;static int n;if(!n++)L("FIX8 nahradni trace pro odlesky");return trace_obj;}
static void fix_trace(void){u32 r=(u32)GetModuleHandleA("ds2render.dll");if(!r||trace_p)return;u8*p=(u8*)(r+0x39b60);trace_p=(u32*)(r+0x1d3aac);
  if(p[0]!=0xa1||*(u32*)(p+1)!=(u32)trace_p||p[5]!=0xc3){L("FIX8 nesedi verze ds2render.dll");return;}jmp((u32)p,(void*)trace_get);L("FIX8 ok");}
/* mezernik = dalsi stranka, Enter = konec cutsceny (jen kdyz je okno hry aktivni) */
static void comics_end(void){((void TC(*)(void*,void*))((u32)GetModuleHandleA("ds2GameUI_Instinct.dll")+0x11d50))(ui_comics,0);}
static void comics_keys(void){static int was;if(!ui_comics||!((u8*)ui_comics)[0x59]){was=1;skip_req=0;return;}
  if(remote_seen&&endk>=play_n){L("cutscena: konec od hostitele (c.%d)",play_n);comics_end();return;}
  if(!remote_seen&&skip_req){skip_req=0;L("cutscena: konec na prani spoluhrace");comics_end();return;}
  u32 pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid!=GetCurrentProcessId())return;
  int en=(GetAsyncKeyState(13)&0x8000)!=0,now=en||(GetAsyncKeyState(32)&0x8000)!=0;
  if(now&&!was){L("cutscena: %s",en?"konec":"dalsi stranka");if(en){if(remote_seen)ctl_cli(2,play_n);else comics_end();}else ((void TC(*)(void*,void*))((u32)GetModuleHandleA("ds2GameUI_Instinct.dll")+0x14060))(ui_comics,0);}was=now;}
#ifdef TEST_FOTO
/* jen test: snimek primo z grafiky hry (snimani okna z X vraci zastarale obrazky); foto.txt -> foto.ppm */
#ifdef TEST_MTX
static void(SC*o_mm)(const float*);static int mm_n;static void SC mm_t(const float*m){static int lastfoto;if(mm_n>0){mm_n--;int md=0;((void(SC*)(u32,int*))GetProcAddress(GetModuleHandleA("opengl32.dll"),"glGetIntegerv"))(0xBA0,&md);
  int q[16];for(int i=0;i<16;i++)q[i]=(int)(m[i]*1000);u32 r=(u32)__builtin_return_address(0)-(u32)GetModuleHandleA("ds2render.dll");L("MTX mod %x ret %x: %d %d %d %d | %d %d %d %d | %d %d %d %d | %d %d %d %d",md,r,q[0],q[1],q[2],q[3],q[4],q[5],q[6],q[7],q[8],q[9],q[10],q[11],q[12],q[13],q[14],q[15]);if(!(mm_n%20))stack((u32)__builtin_frame_address(0));}o_mm(m);}
#endif
static int(SC*o_swap)(void*);
static int SC swap_t(void*dc){H f=CreateFileA("foto.txt",0x80010000,7,0,3,0x04000000,0);if(f!=(H)-1){static u8*b;int(SC*cl_)(H)=(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"CloseHandle");
  int vp[4]={0,0,800,600};((void(SC*)(u32,int*))GetProcAddress(GetModuleHandleA("opengl32.dll"),"glGetIntegerv"))(0xba2,vp);if(vp[2]!=1920)vp[2]=800,vp[3]=600;if(!b)b=VirtualAlloc(0,1920*1080*3,0x3000,4);((void(SC*)(int,int,int,int,u32,u32,void*))GetProcAddress(GetModuleHandleA("opengl32.dll"),"glReadPixels"))(0,0,vp[2],vp[3],0x1907,0x1401,b);
  H o=CreateFileA("foto.ppm",0x40000000,3,0,2,0x80,0);u32 w;WriteFile(o,vp[2]==1920?"P6\n1920 1080\n255\n":"P6\n800 600\n255\n",vp[2]==1920?17:15,&w,0);WriteFile(o,b,vp[2]*vp[3]*3,&w,0);cl_(o);cl_(f);
#ifdef TEST_MTX
  mm_n=60;
#endif
  }return o_swap(dc);}
static void foto_init(void){static int d;u32 r=(u32)GetModuleHandleA("ds2render.dll");if(d||!r)return;d=1;o_swap=*(void**)(r+0x183054);iat(r+0x183054,(void*)swap_t);L("TEST foto");
#ifdef TEST_MTX
  o_mm=*(void**)(r+0x1832f0);iat(r+0x1832f0,(void*)mm_t);
#endif
}
#else
#define foto_init()
#define test_pos()
#define test_cas() 0
#endif
/* spojeni skoncilo, aniz jsme odesli sami (hostitel nacita a zprava {EC,8} nestihla prijit, nebo vypadek site) -> vratit se */
static void*tt_fsv,*tt_fcl;static void __cdecl tl_fsv(u32 e,u32*a){f_stop(1);}static void __cdecl tl_fcl(u32 e,u32*a){f_stop(0);}STB(fsv) STB(fcl)
static int reconn_max=120000;static void*tt_disc,*tt_lost;
static void __cdecl tl_disc(u32 e,u32*a){self_disc=1;} STB(disc)
static void __cdecl tl_lost(u32 c,u32*a){L("spojeni ztraceno: vzdalene %d, map %d, sam %d, navrat %d",remote_seen,chm_n,self_disc,reconn);if(remote_seen&&chm_n&&!self_disc&&!reconn){reconn_max=60000;reconn=1;L("FIX36 spojeni s hostitelem skoncilo, zkusim se vratit");}} STB(lost)
static int back; static void reconn_tick(void){static u32 t,t1;u8*E=(u8*)(k+0xb3d00);if(!reconn)return;u32 n=GetTickCount();
  if(reconn==1){reconn=2;t=t1=n;L("FIX36 odpojuji se a budu se vracet");((void TC(*)(void*))(k+0xcc00))(E);chm_n=play_n=rdy_sent=own_actor=conn_scr=0;go_n=endk=0;remote_cl=0;t=GetTickCount();return;}
  {u8 b[4]={15,0,0,0};lw_set(b);}if(n-t<1500)return;conn_ok=0;self_disc=0;((void TC(*)(void*,const char*))(k+0xcd30))(E,conn_host);t=GetTickCount();if(conn_ok){L("FIX36 zpatky u hostitele po %d ms",t-t1);reconn=0;reconn_max=120000;back=1;}else if(t-t1>reconn_max){L("FIX36 hostitel se nevratil");reconn=0;reconn_max=120000;}}
static void game_shown(void); static void*tt_loop; static void __cdecl loop_c(void){beat++;foto_init();draw_init();reconn_tick();names_tick();z_tick();ob_klavesa();test_pos();game_shown();comics_keys();
#ifdef TEST_FOTO
  if(!remote_seen&&go_req!=99)zatez();
#endif
  net_flush();net_stat();q_stat(remote_seen);}
__attribute__((naked)) static void st_loop(void){__asm__ volatile("pushal\n call _loop_c\n popal\n jmp *_tt_loop\n");}
__attribute__((used)) static void*keep5[]={(void*)loop_c,&tt_loop};
static void*tt_disp; static u32 mcnt[16];
static void __cdecl disp_c(u32 id){id&=0xffff;if(id<16&&mcnt[id]++<4)L("zprava klientovi id=%d",id);}
__attribute__((naked)) static void st_disp(void){__asm__ volatile("pushal\n pushl 36(%esp)\n call _disp_c\n addl $4,%esp\n popal\n jmp *_tt_disp\n");}
__attribute__((used)) static void*keep6[]={(void*)disp_c,&tt_disp};
/* FIX 6: klient nesmi spadnout, kdyz se entita zmenila mezi snimkem sveta a pripojenim */
/* FIX 27: svet pro noveho hrace se sestavi uz pri zadosti o pripojeni a pak se dlouho prenasi. Co mezitim vzniklo a restart mise to nesmaze
   (hlavne ridici entity ostatnich hracu), mu po pripojeni doposlat. Svet samotny navic zkomprimovat. */
#define NT5 __attribute__((thiscall))
#define SNMAX 5200
static struct{u8*srv,*cli;u32 n;u32*id;}snp[4];
static void NT5 snap_c(u8*srv,u8*b,u8*cli){((void NT5(*)(void*,void*,void*))(k+0x331e0))(srv,b,cli);lk();
  int i,f=-1;for(i=0;i<4;i++)if(snp[i].cli==cli)f=i;for(i=0;f<0&&i<4;i++)if(!snp[i].cli)f=i;if(f<0)f=0;
  if(!snp[f].id)snp[f].id=VirtualAlloc(0,SNMAX*4,0x3000,4);u32 n=0;for(u8*s=*(u8**)(srv+0x63b34);s&&n<SNMAX;s=*(u8**)(s+0x48))snp[f].id[n++]=*(u32*)(*(u8**)(s+8)+4);snp[f].n=n;snp[f].srv=srv;snp[f].cli=cli;
  u32 raw=*(u32*)(b+0x10);u8*d=*(u8**)(b+8),*t=raw>4096?VirtualAlloc(0,raw,0x3000,4):0;u32 w=t?cz(d,raw,t,raw-raw/8):0;
  if(w){memcpy(d,"C0OPSVET",8);*(u32*)(d+8)=raw;memcpy(d+12,t,w);*(u32*)(b+0x10)=w+12;}if(t)VirtualFree(t,0,0x8000);ulk();L("FIX27 svet pro noveho hrace: %d entit, %d -> %d B",n,raw,*(u32*)(b+0x10));}
static void snap_flush(void){lk();for(int i=0;i<4;i++){u8*c=snp[i].cli,*srv=snp[i].srv;if(!c)continue;int st=((int NT5(*)(void*))VT(c,0xc))(c);if(st!=2){L("FIX27 klient %x stav %d",(u32)c,st);if(st!=1)snp[i].cli=0;continue;}int m=0;
    for(u8*s=*(u8**)(srv+0x63b34),*nx;s;s=nx){nx=*(u8**)(s+0x48);u8*e=*(u8**)(s+8);u32 id=*(u32*)(e+4),q;for(q=0;q<snp[i].n&&snp[i].id[q]!=id;q++);if(q<snp[i].n)continue;
      u8 fl=s[4];if((fl&3)==3&&!(fl&4)&&!((int NT5(*)(void*,int))VT(e,0x3c))(e,2))continue; /* tohle restart smaze a zalozi znovu */
      ((void NT5(*)(void*,void*,void*))(k+0x32a70))(srv,c,s);L("FIX27 doposlana entita %x",id);m++;}
    snp[i].cli=0;L("FIX27 novemu hraci doposlano %d entit",m);}ulk();}
__attribute__((used)) static u8*uz_p; __attribute__((used)) static u32 uz_n,uz_ret; static u8*uz_b;
__attribute__((used)) static void __cdecl unz_c(u8*c){uz_p=*(u8**)(c+0x18c);uz_n=*(u32*)(c+0x190);if(uz_b){VirtualFree(uz_b,0,0x8000);uz_b=0;}
  if(uz_n<12||*(u32*)uz_p!=0x504f3043||*(u32*)(uz_p+4)!=0x54455653)return;u32 r=*(u32*)(uz_p+8);if(r>64u<<20||!(uz_b=VirtualAlloc(0,r+16,0x3000,4)))return;int n=dz(uz_p+12,uz_n-12,uz_b,r);L("svet rozbalen %d -> %d B",uz_n,n);if(n==(int)r){uz_p=uz_b;uz_n=r;}}
__attribute__((naked)) static void st_unz(void){__asm__ volatile("pushal\n pushl %esi\n call _unz_c\n addl $4,%esp\n popal\n movl _uz_p,%ecx\n movl _uz_n,%eax\n jmp *_uz_ret\n");}
static void snap_hooks(void){if(*(u8*)(k+0x29be3)!=0xe8||*(int*)(k+0x29be4)!=0x331e0-0x29be8||*(u32*)(k+0x6ec2)!=0x018c8e8b){L("FIX27 nesedi");return;}int r=(u32)snap_c-(k+0x29be8);patch((void*)(k+0x29be4),&r,4);uz_ret=k+0x6ece;jmp(k+0x6ec2,(void*)st_unz);}
static void*tt_put,*tt_rem,*tt_upd; static u8*slot_ent(u8*c,u32 idx){return idx>0x13e8?0:*(u8**)(c+0x1b8+idx*0x2c);}
static void __cdecl put_c(u8*mgr,u32 idx){idx&=0xffff;u8*c=mgr-0x1b8,*e=slot_ent(c,idx);
#ifdef TEST_ENT
  if(idx>=1160)L("ENT + mgr=%x slot %d",(u32)mgr,idx);
#endif
if(e){static int n;if(n++<12)L("sit: slot %d obsazen %x, nahrazuji",idx,*(u32*)(e+4));((void TC(*)(void*,u32))(k+0x6560))(c,*(u32*)(e+4));}}
static int __cdecl rem_c(u8*c,u32 id){u8*e=slot_ent(c,id>>16);
#ifdef TEST_ENT
  if((id>>16)>=1160)L("ENT - c=%x id %x (ve slotu %x)",(u32)c,id,e?*(u32*)(e+4):0);
#endif
if(e&&*(u32*)(e+4)!=id){static int n;
  /* FIX 26: kdo se pripoji po restartu, dostane svet s generaci 1, server uz maze generaci 2+ -> stary svet musi pryc taky */
  if((*(u32*)(e+4)&0xffff)<(id&0xffff)){static int o;if(!o++)L("FIX26 mazu starsi entity (%x misto %x)",*(u32*)(e+4),id);((void TC(*)(void*,u32))(k+0x6560))(c,*(u32*)(e+4));return 1;}
if(n++<12)L("sit: preskakuji smazani stare entity %x, ve slotu %x",id,*(u32*)(e+4));return 1;}return 0;}
static int __cdecl upd_c(u8*c,u32*st){if(st[2]+4>st[1])return 0;u32 id=*(u32*)(st[0]+st[2]);u8*e=slot_ent(c,id>>16);if(!e||*(u32*)(e+4)!=id){static int n;if(n++<20)L("sit: zprava pro neexistujici entitu %x (ve slotu %x)",id,e?*(u32*)(e+4):0);return 1;}return 0;}
__attribute__((naked)) static void st_put(void){__asm__ volatile("pushal\n pushl 36(%esp)\n pushl %ecx\n call _put_c\n addl $8,%esp\n popal\n jmp *_tt_put\n");}
__attribute__((naked)) static void st_rem(void){__asm__ volatile("pushal\n pushl 36(%esp)\n pushl %ecx\n call _rem_c\n addl $8,%esp\n testl %eax,%eax\n popal\n jnz 1f\n jmp *_tt_rem\n1: ret $4\n");}
__attribute__((naked)) static void st_upd(void){__asm__ volatile("pushal\n pushl 36(%esp)\n pushl %ecx\n call _upd_c\n addl $8,%esp\n testl %eax,%eax\n popal\n jnz 1f\n jmp *_tt_upd\n1: ret $4\n");}
__attribute__((used)) static void*keep7[]={(void*)put_c,(void*)rem_c,(void*)upd_c,&tt_put,&tt_rem,&tt_upd};
/* FIX 15: konec serveru s pripojenymi hraci - sit uz neexistuje, odpojeni se preskoci */
__attribute__((used)) static u32 kr_ok,kr_skip; __attribute__((used)) static void __cdecl nonet_c(void){if(nclients>0)nclients--;L("FIX15 klient bez site, zbyva %d",nclients);}
__attribute__((naked)) static void st_destroy(void){__asm__ volatile("movl 0x198(%esi),%ecx\n testl %ecx,%ecx\n jz 1f\n movl (%ecx),%edx\n addl $8,%esp\n jmp *_kr_ok\n1: addl $8,%esp\n pushal\n call _nonet_c\n popal\n jmp *_kr_skip\n");}
static void jmp_at(u32 at,void*to,int n){u8 b[16];for(int i=0;i<n;i++)b[i]=0x90;b[0]=0xe9;*(u32*)(b+1)=(u32)to-at-5;patch((void*)at,b,n);}
/* FIX 16: nacteni hry by odpojilo spoluhrace -> s nimi se misto toho spolecne restartuje aktualni cast; pripojeny hrac nacitat nemuze */
static u32 start_t; __attribute__((used)) static u32 ld_next,ld_end,ld_fn; __attribute__((used)) static int __cdecl load_c(void){if(remote_seen){L("FIX16 nacteni u pripojeneho hrace ignorovano");return 1;}if(load_wait||(start_t&&GetTickCount()-start_t<3000)){L("FIX36 nacteni prilis brzy po startu, ignoruji");return 1;}load_begin();return 0;}
__attribute__((naked)) static void st_load(void){__asm__ volatile("call _load_c\n testl %eax,%eax\n jnz 1f\n pushl $1\n call *_ld_fn\n jmp *_ld_next\n1: jmp *_ld_end\n");}
#ifdef TEST_FOTO
static void*tt_ql; static void __cdecl tl_ql(u32 ecx,u32*a){L("TEST quickload this=%x ee=%d ef=%d",ecx,((u8*)ecx)[0xee],((u8*)ecx)[0xef]);} STB(ql)
#endif
static void fix_load(void){
#ifdef TEST_FOTO
tt_ql=hook(cl+0x5c440,(void*)ts_ql,7);
#endif
static const u8 sig[]={0x6a,1,0xe8};u8*p=(u8*)(cl+0x5a933);for(int i=0;i<3;i++)if(p[i]!=sig[i]){L("FIX16 nesedi");return;}ld_next=cl+0x5a93a;ld_end=cl+0x5a96e;ld_fn=cl+0xa7150;jmp_at(cl+0x5a933,(void*)st_load,7);}
/* FIX 19: zmena entity, kterou klient (uz/jeste) nema, hru ukoncila; ted se jen zahodi zbytek te zpravy (konzole ji dal vypise) */
static void fix_badent(void){static const u8 sig[]={0xff,0xd5,0x83,0xc4,4},nop[]={0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90};u8*p=(u8*)(k+0x51d2);int ok=p[0]==0x68;for(int i=0;i<5;i++)if(p[5+i]!=sig[i])ok=0;if(ok)patch(p,nop,10);else L("FIX19 nesedi");}
/* FIX 33: hra pocita cas v ms od zapnuti pocitace a uklada ho do floatu: po dnech behu (Windows s rychlym spustenim dobu pri vypnuti nenuluje)
   ma krok 8-128 ms, snimky pak "netrvaji nic" a hrac se u sebe nehybe / scena neskonci. Cas se proto pocita od spusteni hry. */
static long long q0;static int(SC*o_qpc)(long long*);static int SC qpc_c(long long*r){int x=o_qpc(r);*r-=q0;return x;}
static void fix_cas(void){static const u8 s[]={0x8d,4,0x24,0x50,0xff,0x15};for(int i=0;i<6;i++)if(((u8*)k)[0x346f3+i]!=s[i]){L("FIX33 nesedi");return;}
  if(*(u32*)(k+0x346f9)!=k+0x66068||*(u32*)(k+0x34710)!=k+0x120cc8){L("FIX33 nesedi");return;}
  o_qpc=(void*)*(u32*)(k+0x66068);o_qpc(&q0);long long f=*(long long*)(k+0x120cc0);u32 up=f>0?(u32)((float)q0/(float)f/3600.f):0;void*p=(void*)qpc_c;patch((void*)(k+0x66068),&p,4);
  *(float*)(k+0x120cc8)=0;*(float*)(k+0x120cd0)=0;*(float*)(k+0x120cd4)=0;L("FIX33 cas ok, pocitac bezi %u h",up);}
static void kernel_hooks(void){fix_badent();z_hooks();
  {static const u8 sig[]={0x8b,0x8e,0x98,1,0,0,0x8b,0x11,0x83,0xc4,8};int ok=1;for(int i=0;i<11;i++)if(((u8*)k)[0x290f9+i]!=sig[i])ok=0;if(ok){kr_ok=k+0x29104;kr_skip=k+0x2910f;jmp_at(k+0x290f9,(void*)st_destroy,11);}else L("FIX15 nesedi");}
snap_hooks();tt_put=hook(k+0x61c0,(void*)st_put,5);tt_rem=hook(k+0x6560,(void*)st_rem,6);tt_upd=hook(k+0x4cb0,(void*)st_upd,8);tt_disp=hook(k+0x5e50,(void*)st_disp,5);tt_fsv=hook(k+0x2ad60,(void*)ts_fsv,5+2);tt_fcl=hook(k+0x8250,(void*)ts_fcl,5+2);{static const u8 q[]={0x56,0x8b,0xf1,0x66,0x83,0xbe};if(same(k+0x328b0,q,6))tt_sync=hook(k+0x328b0,(void*)sync_c,11);else L("FIX42 nesedi");}tt_disc=hook(k+0xcc00,(void*)ts_disc,6);tt_lost=hook(k+0x8390,(void*)ts_lost,7);tt_loop=hook(k+0xcb50,(void*)st_loop,6);tt_cframe=hook(k+0x6f40,(void*)st_cframe,7);
  {u8 b[5]={0xe8};*(u32*)(b+1)=(u32)st_remote-(k+0x796a)-5;patch((void*)(k+0x796a),b,5);}
  tt_chmap=hook(k+0x5b30,(void*)ts_chmap,7);tt_frame=hook(k+0x2a2f0,(void*)st_frame,7);tt_start=hook(k+0x2ac30,(void*)ts_start,6);}
TRACE(pdeath,"smrt")
void*tt_pdeath2; static void __cdecl tl_pdeath2(u32 ecx,u32*a){L("smrt hrace actor=%x ret=%x",a[1],a[0]);stack((u32)a);}
__attribute__((naked)) static void ts_pdeath2(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _tl_pdeath2\n addl $8,%esp\n popal\n jmp *_tt_pdeath2\n");} __attribute__((used)) static void*keep8[]={(void*)tl_pdeath2,(void*)tl_pdeath};
/* args: utocnik, a2, float dmg, typ, ... */
void*tt_dmg; static int __cdecl dmg_c(u32 ecx,u32*a){static int n;if(team_dmg((u8*)ecx,a))return 1;if(!*(u8*)(ecx+0xa34)||n++>25)return 0;u8*w=(u8*)a[1];L("poskozeni hrace %x od %x (vt sv+%x) a2=%x dmg(float)=%x typ=%x,%x,%x",ecx,w,w?*(u32*)w-sv:0,a[2],a[3],a[4],a[5],a[6]);return 0;}
__attribute__((naked)) static void ts_dmg(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _dmg_c\n addl $8,%esp\n testl %eax,%eax\n popal\n jnz 1f\n jmp *_tt_dmg\n1: ret $32\n");}
__attribute__((used)) static void*keep9[]={(void*)dmg_c};
/* FIX 7: dotyk spoluhrace neni naraz predmetem (KNOCK=2) */
static void ent_pos(u8*e,float*o){float b[4];float*r=((float*TC(*)(void*,void*))VT(e+0x400,4))(e+0x400,b);o[0]=r[0];o[1]=r[1];o[2]=r[2];}
static void pos_log(void){static u32 t;static int last[8][3];u32 n=GetTickCount();if(!sv||n-t<1000)return;t=n;u8*gr=*(u8**)(sv+0x170030);if(!gr)return;u8*p=*(u8**)(gr+0x528),*e=*(u8**)(gr+0x52c);void*TC(*geth)(void*)=SVF(0x33810);
  for(int i=0;p&&p<e&&i<8;p+=16,i++){u8*o=geth(p+8);if(!o)continue;float f[3];ent_pos(o,f);int c[3]={(int)f[0],(int)f[1],(int)f[2]};if(c[0]!=last[i][0]||c[1]!=last[i][1]||c[2]!=last[i][2]){L("pozice hrac%d: %d %d %d",i+1,c[0],c[1],c[2]);last[i][0]=c[0];last[i][1]=c[1];last[i][2]=c[2];}}}
static int near_mate(u8*me){u8*gr=*(u8**)(sv+0x170030);u8*p=*(u8**)(gr+0x528),*e=*(u8**)(gr+0x52c);float a[3],b[3];void*TC(*geth)(void*)=SVF(0x33810);
  ent_pos(me,a);for(;p&&p<e;p+=16){u8*o=geth(p+8);if(!o||o==me)continue;ent_pos(o,b);float x=a[0]-b[0],y=a[1]-b[1],z=a[2]-b[2];if(x*x+y*y+z*z<200.f*200.f)return 1;}return 0;}
static int __cdecl knock_c(u8*me,u32*a){if(me[0xa34]&&team_dmg(me,a))return 1;if(a[2]!=2||!*(u8*)(me+0xa34)||!near_mate(me))return 0;static int n;if(n++<8)L("naraz od spoluhrace ignorovan");return 1;}
void*tt_knock; __attribute__((naked)) static void st_knock(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _knock_c\n addl $8,%esp\n testl %eax,%eax\n popal\n jnz 1f\n jmp *_tt_knock\n1: ret $32\n");}
__attribute__((used)) static void*keep10[]={(void*)knock_c};
static void pz(const char*w,u8*v,u32*a){static u32 gp;if(!v)return;if(!gp){u8*n=v+0x80;(void)n;}u32 c=*(u32*)(v+0x100);if(v!=*(u8**)(sv+0x274fe4)||c==a[1])return;static int q;if(q++<24){L("PAUZA %s %d->%d",w,c,a[1]);stack((u32)a);}}
void*tt_svp,*tt_clp; static void __cdecl tl_svp(u32 ecx,u32*a){pz("sv",(u8*)ecx,a);} static void __cdecl tl_clp(u32 ecx,u32*a){pz("cl",(u8*)ecx,a);}
STB(svp) STB(clp)
TRACE(svcom,"sv play_comics") 
/* FIX 11: spolecny start kapitoly prehraje i uvodni komiks (hra by ho pri restartu preskocila) */
/* FIX 24: uvod kapitoly se spusti, az maji vsichni nacteno; do te doby svet stoji */
static u8*lvl_o; static char wait_nm[128]; static int waiting; static u32 wait_t;
static void sv_pause(int v){void*w=*(void**)(sv+0x274fe4);if(w)((void TC(*)(void*,int))(sv+0x45b00))(w,v);}
static int TC corun_c(void*mgr,const char*nm,int f){int m=rd_missing();if(!m){started=1;ctl_all(1,0);return ((int TC(*)(void*,const char*,int))(sv+0xf7870))(mgr,nm,f);}
  int i=0;while(nm[i]&&i<127){wait_nm[i]=nm[i];i++;}wait_nm[i]=0;waiting=1;wait_t=GetTickCount();sv_pause(1);L("FIX24 cekam na %d hrace, pak %s",m,wait_nm);return 0;}
static int started; static void wait_tick(void){if(!waiting){if(go_req&&started){go_req=0;ctl_all(1,0);}return;}go_req=0;started=1;int m=rd_missing();u32 t=GetTickCount()-wait_t;if(m&&t<120000)return;waiting=0;L("FIX24 %s po %d ms",m?"uz necekam":"vsichni nacteno",t);sv_pause(0);ctl_all(1,0);
  void*mgr=((void*(*)(void))(sv+0xf78c0))();if(((int TC(*)(void*,const char*,int))(sv+0xf7870))(mgr,wait_nm,0)==-1&&lvl_o)((void TC(*)(void*))(sv+0x3a9b0))(lvl_o-0x400);}
static void fix_wait(void){if(*(u8*)(sv+0x3b8d4)!=0xe8||*(int*)(sv+0x3b8d5)!=0xf7870-0x3b8d9){L("FIX24 nesedi");return;}int r=(u32)corun_c-(sv+0x3b8d9);patch((void*)(sv+0x3b8d5),&r,4);}
/* FIX 38: pusteni F8 behem nacitani se ztratilo, hra mela klavesu za drzenou a dalsi stisk nic neudelal */
static void f8_up(void){H u=GetModuleHandleA("user32.dll");void*(__stdcall*ga)(void)=(void*)GetProcAddress(u,"GetActiveWindow");int(__stdcall*pm)(void*,u32,u32,u32)=(void*)GetProcAddress(u,"PostMessageA");void*w=ga?ga():0;L("FIX38 okno %x",(u32)w);if(w&&pm)pm(w,0x101,0x77,0xc0420001);}
static void*tt_intro; static void __cdecl intro_c(u8*o){lvl_o=o;load_wait=0;start_t=GetTickCount();if(resume)f8_up();L("start kapitoly: restart=%d intro=%d",o[0xf6],intro_now);if(intro_now){intro_now=0;o[0xf6]=0;}if(o[0xf6]){started=1;ctl_all(1,0);}}
__attribute__((naked)) static void st_intro(void){__asm__ volatile("pushal\n pushl %esi\n call _intro_c\n addl $4,%esp\n popal\n jmp *_tt_intro\n");}
__attribute__((used)) static void*keep12[]={(void*)intro_c,&tt_intro};
/* FIX 13: hraci do sebe nenarazi (oba maji znacku 0x400), jinak je spolecny start od sebe odhodi a zabije */
static u32 ph_skip; static void*tt_pair;
__attribute__((naked)) static void st_pair(void){__asm__ volatile("movl 0x48(%ebp),%ecx\n andl 0x48(%esi),%ecx\n testl $0x400,%ecx\n jz 2f\n movl 0x48(%ebp),%ecx\n orl 0x48(%esi),%ecx\n js 2f\n jmp *_ph_skip\n2: jmp *_tt_pair\n");}
__attribute__((used)) static void*keep14[]={&ph_skip,&tt_pair};
static void phys_hooks(void){u32 p=(u32)GetModuleHandleA("ds2physics.dll");static const u8 sig[]={0x8b,0x4d,0x48,0x8b,0x46,0x44};if(!p||tt_pair)return;for(int i=0;i<6;i++)if(((u8*)p)[0x44f8d+i]!=sig[i]){L("FIX13 nesedi verze ds2physics.dll");return;}
  ph_skip=p+0x4501d;tt_pair=hook(p+0x44f8d,(void*)st_pair,6);L("FIX13 ok");}
/* FIX 14: ulozeni hry ve chvili, kdy se nekdo pripojuje a jeste nema postavu */
__attribute__((naked)) static void save_actor(void){__asm__ volatile("testl %eax,%eax\n jz 1f\n leal 0x40(%eax),%ecx\n movl (%ecx),%eax\n jmp *0x48(%eax)\n1: ret\n");}
static void fix_save(void){static const u8 sig[]={0x8d,0x48,0x40,0x8b,0x01,0xff,0x50,0x48};u8*p=(u8*)(sv+0x3967e),b[8]={0xe8,0,0,0,0,0x90,0x90,0x90};for(int i=0;i<8;i++)if(p[i]!=sig[i]){L("FIX14 nesedi");return;}
  *(u32*)(b+1)=(u32)save_actor-(u32)p-5;patch(p,b,8);}
/* FIX 37: ukladani hry, kdyz nektery hrac neni pripojeny (odesel, nebo se jeste nevratil po nacteni): hra sahala na jeho neexistujiciho klienta a spadla.
   Zaznam bez postavy vyradit, zaniklou ridici entitu neukladat, cislo klienta vzit ze zaznamu. */
static void __cdecl svrec_c(void){u8*gr=*(u8**)(sv+0x170030);if(!gr)return;u32*p=*(u32**)(gr+0x528),*e=*(u32**)(gr+0x52c),*o=p;if(!p)return;
  for(;p<e;p+=4){if(!p[0]){if(!((void*TC(*)(void*))SVF(0x33810))(p+2)){L("FIX37 zaznam hrace bez postavy vyrazen");continue;}if(p[1]&&!ent_alive((u8*)p[1]))p[1]=0;}if(o!=p){o[0]=p[0];o[1]=p[1];o[2]=p[2];o[3]=p[3];}o+=4;}*(u32**)(gr+0x52c)=o;}
__attribute__((used)) static void*tt_svrec,*tt_svid;__attribute__((naked)) static void st_svrec(void){__asm__ volatile("pushal\n call _svrec_c\n popal\n jmp *_tt_svrec\n");}
__attribute__((naked)) static void st_svid(void){__asm__ volatile("movl (%eax),%ecx\n testl %ecx,%ecx\n jz 1f\n movl (%ecx),%edx\n call *4(%edx)\n jmp *_tt_svid\n1: movl 12(%eax),%eax\n jmp *_tt_svid\n");}
/* a totez pri nacitani: ridici entita chybi -> nechat prazdnou (dostane novou, az se hrac vrati) */
__attribute__((used)) static void*tt_ldok,*tt_ldno;__attribute__((naked)) static void st_ldrec(void){__asm__ volatile("movl %eax,%ebp\n testl %ebx,%ebx\n jz 1f\n movl 0x40(%ebx),%edx\n jmp *_tt_ldok\n1: movl 0x10(%esp),%eax\n movl 0x52c(%eax),%edi\n movl $0,-0xc(%edi)\n jmp *_tt_ldno\n");}
__attribute__((used)) static void*keep37[]={(void*)svrec_c,&tt_svrec,&tt_svid};
static void fix_svrec(void){static const u8 a[]={0x83,0xec,8,0x53,0x55},b[]={0x8b,0,0x8b,0x10,0x8b,0xc8,0xff,0x52,4};int i;for(i=0;i<5;i++)if(((u8*)sv)[0x395e0+i]!=a[i])break;if(i<5){L("FIX37 nesedi");return;}for(i=0;i<9;i++)if(((u8*)sv)[0x3962d+i]!=b[i])break;if(i<9){L("FIX37 nesedi 2");return;}
  {static const u8 c[]={0x8b,0x53,0x40,0x8b,0xe8};for(i=0;i<5;i++)if(((u8*)sv)[0x3d2aa+i]!=c[i])break;if(i<5)L("FIX37 nesedi 3");else{tt_ldok=(void*)(sv+0x3d2af);tt_ldno=(void*)(sv+0x3d2c5);jmp_at(sv+0x3d2aa,(void*)st_ldrec,5);}}
  tt_svrec=hook(sv+0x395e0,(void*)st_svrec,5);tt_svid=(void*)(sv+0x39636);jmp_at(sv+0x3962d,(void*)st_svid,9);}
static void sv_hooks(void){mody_sv();fix_svrec();fix_wait();phys_hooks();fix_save();tt_svp=hook(sv+0x45b00,(void*)ts_svp,11);tt_svcom=hook(sv+0x398e0,(void*)ts_svcom,7);tt_intro=hook(sv+0x3b854,(void*)st_intro,6);tt_knock=hook(sv+0x6dcb0,(void*)st_knock,7);tt_dmg=hook(sv+0x1ecf0,(void*)ts_dmg,7);tt_pdeath2=hook(sv+0x410c0,(void*)ts_pdeath2,6);iat(sv+0x135200,st_warn);iat(sv+0x135204,st_err);iat(sv+0x135208,st_as);
  /* FIX 1: vector<CPlayer> pri zvetseni nicil entity drivejsich hracu */
  static const u8 fix1[]={0x83,0xc4,0x08,0x90,0x90};
  if(*(u8*)(sv+0x3b3b6)==0xe8)patch((void*)(sv+0x3b3b6),fix1,5);else L("FIX1 nesedi verze sv_game.dll");
  jmp(sv+0x408c0,(void*)st_spawn);
  tt_bind=hook(sv+0x40480,(void*)ts_bind,7);
  tt_newcl=hook(sv+0x41310,(void*)ts_newcl,5);
  tt_delcl=hook(sv+0x41170,(void*)ts_delcl,5);}
/* FIX 10: animace pro model, ktery na klientovi (jeste) neexistuje, se preskoci misto padu */
static void*tt_anim; static int __cdecl anim_c(u8*o,u32 i){u8*a=*(u8**)(o+0x18),*ae=*(u8**)(o+0x1c),*m=*(u8**)(o+8),*me=*(u8**)(o+0xc);static int n;
  if(!a||a+(i+1)*0x3c>ae){if(n++<20)L("FIX10 animace %d mimo rozsah",i);return 1;}u32 mi=*(u32*)(a+i*0x3c);
  if(!m||m+(mi+1)*0x38>me||!*(u32*)(m+mi*0x38+0x24)||!*(u32*)(a+i*0x3c+0x28)){if(n++<20){u8*x=a+i*0x3c;L("FIX10 anim %d (%s) model %d bez modelu, preskakuji",i,*(u32*)(x+0x1c)>=16?*(char**)(x+8):(char*)(x+8),mi);}return 1;}return 0;}
__attribute__((naked)) static void st_anim(void){__asm__ volatile("pushal\n pushl 36(%esp)\n pushl %ecx\n call _anim_c\n addl $8,%esp\n testl %eax,%eax\n popal\n jnz 1f\n jmp *_tt_anim\n1: ret $16\n");}
__attribute__((used)) static void*keep11[]={(void*)anim_c,&tt_anim};
void*tt_uistop; static void __cdecl tl_uistop(u32 ecx,u32*a){L("[UI stop] c.%d",play_n);if(!remote_seen&&nclients>1)ctl_all(2,play_n);} STB(uistop) TRACE(uiskip,"UI skip")
void*tt_uiplay; static void __cdecl tl_uiplay(u32 ecx,u32*a){ui_comics=(void*)ecx;play_n++;L("[UI play] %s ovladani=%d ret=%x c.%d",a[1],a[2]&255,a[0],play_n);}
__attribute__((naked)) static void ts_uiplay(void){__asm__ volatile("pushal\n leal 32(%esp),%eax\n pushl %eax\n pushl %ecx\n call _tl_uiplay\n addl $8,%esp\n popal\n jmp *_tt_uiplay\n");}
__attribute__((used)) static void*keep13[]={(void*)tl_uiplay,(void*)tl_svcom,(void*)tl_uistop,(void*)tl_uiskip};
/* FIX 18: vzhled modelu mimo seznam (klient ho jeste nema) -> vychozi vzhled misto padu */
__attribute__((used)) static u32 sk_back; __attribute__((used)) static void __cdecl skin_c(u32 i){static int n;if(n++<20)L("FIX18 vzhled %d mimo seznam",i/4);}
__attribute__((naked)) static void st_skin(void){__asm__ volatile("testl %ecx,%ecx\n jz 1f\n pushl %eax\n movl 0x30(%ebp),%eax\n subl %ecx,%eax\n cmpl %eax,%esi\n popl %eax\n jae 1f\n movl (%esi,%ecx),%ecx\n jmp 2f\n"
 "1: pushal\n pushl %esi\n call _skin_c\n addl $4,%esp\n popal\n xorl %ecx,%ecx\n2: pushl %ecx\n movl 0x20(%ebx,%edi),%ecx\n jmp *_sk_back\n");}
static void fix_skin(void){static const u8 sig[]={0x8b,0x0c,0x0e,0x51,0x8b,0x4c,0x3b,0x20};for(int i=0;i<8;i++)if(((u8*)cl)[0x6474d+i]!=sig[i]){L("FIX18 nesedi");return;}sk_back=cl+0x64755;jmp_at(cl+0x6474d,(void*)st_skin,8);}
/* FIX 21: okna hry na klientovi (zasobnik +0x84; hlavni menu +0x18, hra +0x38) */
static u8*wman; static u32 win_top(u8*w){u32 n=*(u32*)(w+0x94);if(!n)return 0;u32 i=*(u32*)(w+0x90)+n-1,b=i>>2,sz=*(u32*)(w+0x8c);if(b>=sz)b-=sz;return (*(u32**)(w+0x88))[b]?((u32*)(*(u32**)(w+0x88))[b])[i&3]:0;}
static const char*win_name(u32 w){static const char*TC(*gn)(void*);if(!gn)gn=(void*)GetProcAddress(GetModuleHandleA("ds2ui.dll"),"?get_name@CWindow@ds2ui@@QBEPBDXZ");return w&&gn?gn((void*)w):"-";}
static void*tt_wpush,*tt_whide,*tt_wpop;
static void __cdecl tl_wpush(u32 e,u32*a){wman=(u8*)e;L("OKNA otevrit %s (%d), nahore %s, celkem %d ret=%x",win_name(a[1]),a[2],win_name(win_top(wman)),*(u32*)(wman+0x94),a[0]-cl);}
static void __cdecl tl_whide(u32 e,u32*a){wman=(u8*)e;L("OKNA zavrit %s, nahore %s, celkem %d ret=%x",win_name(a[1]),win_name(win_top(wman)),*(u32*)(wman+0x94),a[0]-cl);}
static void __cdecl tl_wpop(u32 e,u32*a){wman=(u8*)e;L("OKNA zavrit az po %s, nahore %s, celkem %d ret=%x",win_name(a[1]),win_name(win_top(wman)),*(u32*)(wman+0x94),a[0]-cl);}
STB(wpush) STB(whide) STB(wpop)
static void fix_wins(void){tt_wpush=hook(cl+0x4c830,(void*)ts_wpush,10);tt_whide=hook(cl+0x48b90,(void*)ts_whide,9);tt_wpop=hook(cl+0x48c80,(void*)ts_wpop,9);}
/* udalost "hra zacala" chodi na klienta pozde nebo vubec: menu by zustalo pres hru, nebo by utnula uvodni cutscenu -> vyvolat ji hned, jak ma hrac postavu (jako u hostitele) */
static void show_game(const char*w){L("FIX21 %s, zaviram menu (nahore %s)",w,win_name(win_top(wman)));wman[0xee]=0;((void TC(*)(void*))(cl+0x59160))(wman+4);}
static int in_stack(u8*w,u32 x){u32 n=*(u32*)(w+0x94),sz=*(u32*)(w+0x8c);for(u32 k=0;k<n&&k<64;k++){u32 i=*(u32*)(w+0x90)+k,b=i>>2;if(b>=sz)b-=sz;u32*c=(*(u32**)(w+0x88))[b];if(c&&c[i&3]==x)return 1;}return 0;}
static int me_alive(void){u32 g=*(u32*)(cl+0x103fec);return g&&((u32 TC(*)(void*))(cl+0x344f0))((void*)(g+0x664));}
static int z_hraje(void){return wman&&me_alive()&&win_top(wman)==*(u32*)(wman+0x38);}
static void game_shown(void){static u32 bad;if(!remote_seen||!wman){own_actor=0;return;}
  static u32 rt;u32 load=*(u32*)(wman+0x34);
  if(!conn_scr&&win_top(wman)==*(u32*)(wman+0x18)){conn_scr=1;L("nacitaci obrazovka misto menu");((void TC(*)(void*,u32,u32))(cl+0x4c830))(wman,load,6);}
  /* po navratu do nactene hry zadny start kapitoly neprijde, obrazovku nacitani zavrit rovnou */
  if(back&&own_actor){back=0;own_actor=0;go_n=0;show_game("zpatky v nactene hre");return;}
  if(own_actor&&chm_n&&!rdy_sent){rdy_sent=1;rt=GetTickCount();ctl_cli(1,chm_n);}
  if(rdy_sent==1&&(go_n>=chm_n||GetTickCount()-rt>120000)){rdy_sent=2;own_actor=0;go_n=chm_n;if(!wman[0xee]||in_stack(wman,load))show_game("hra zacala");return;}
#ifdef TEST_MENU
  {static u32 t;static int d;if(in_stack(wman,*(u32*)(wman+0x38))&&me_alive()){if(!t)t=GetTickCount();if(!d&&GetTickCount()-t>TEST_MENU){d=1;L("TEST vnucuji menu");((void TC(*)(void*,u32,u32))(cl+0x4c830))(wman,*(u32*)(wman+0x18),6);}}}
#endif
  /* FIX 39: v nekterych kapitolach (Silo...) zavira okno uvodniho komiksu az udalost "hra zacala", ktera sem neprijde -> zustala cerna obrazovka */
  {static u32 cs;const char*tn=win_top(wman)?win_name(win_top(wman)):"";if(!ui_comics||((u8*)ui_comics)[0x59]||!play_n||!seq(tn,"comics_window")||!me_alive())cs=0;else if(!cs)cs=GetTickCount()|1;else if(GetTickCount()-cs>400){cs=0;show_game("komiks skoncil");return;}}
  /* mam postavu ve svete, a presto sviti hlavni menu misto hry -> po vterine ho zavrit */
  if(!in_stack(wman,*(u32*)(wman+0x18))||in_stack(wman,*(u32*)(wman+0x38))||in_stack(wman,*(u32*)(wman+0x34))||!me_alive()){bad=0;return;}
  u32 n=GetTickCount();if(!bad)bad=n|1;else if(n-bad>1000){bad=0;show_game("menu zustalo pres hru");}}
/* FIX 22: hide_model(id,false) na klientovi zapominal druhy parametr a model vzdy schoval -> spoluhrac zustal navzdy neviditelny */
static void fix_hide(void){if(*(u32*)(cl+0x303c0)==0x08245489){patch((void*)(cl+0x303c0),"\x90\x90\x90\x90",4);L("FIX22 ok");}else L("FIX22 !! jiny kod");}
/* FIX 25: filmove sceny na klientovi. Zacatek sceny posila server ve svem case, klient ma jine hodiny -> scena rovnou na konci */
static float cl_now(void){u8*i=((u8*TC(*)(void*,int))(cl+0xa6a00))(((void*(*)(void))(cl+0xa7150))(),1);return (*(float(**)(void))(i+0x18))();}
static void*tt_scn,*tt_scp; static void __cdecl tl_scn(u32 e,u32*a){if(!remote_seen)return;static u32 ob[32];static float mine[32];static int w;float*st=(float*)(e+0x3f0);if(*st<0)return;int i;for(i=0;i<32&&ob[i]!=e;i++);
  if(i<32&&*(u32*)&mine[i]==*(u32*)st)return;if(i==32){i=w++&31;ob[i]=e;}float n=cl_now();if(n<0)n=0;L("FIX25 scena: zacatek serveru %d ms, muj cas %d ms",(int)*st,(int)n);*st=mine[i]=n;}
#ifdef TEST_FOTO
#endif
static void __cdecl tl_scp(u32 e,u32*a){
#ifdef TEST_FOTO
 if(a[1]){ts_dump();ts_e=0;}else{ts_e=e;u32*v=*(u32**)(e+0x488);u32 o=v[2],vt=*(u32*)o;static const char*mn[]={"cl_game.dll","ds2render.dll","ds2kernel.dll","ds2physics.dll","ds2AnimationSystem.dll",0};for(int i=0;mn[i];i++)L("MODUL %s %x",mn[i],(u32)GetModuleHandleA(mn[i]));for(int i=0;i<60;i++)L("VT %x: %x",i*4,((u32*)vt)[i]);L("VT adr %x",vt);}
#endif
L("scena %x: %s",e,a[1]?"konec":"hraje");z_scena=!a[1];if(remote_seen&&!a[1])*(u8*)(e+0x3cc)=1;}
STB(scn) STB(scp)
static void fix_scene(void){if(*(u32*)(cl+0x7da70)!=0x0110ec81||*(unsigned short*)(cl+0x7dcd0)!=0x5553){L("FIX25 nesedi");return;}tt_scn=hook(cl+0x7da70,(void*)ts_scn,6);tt_scp=hook(cl+0x7dcd0,(void*)ts_scp,6);}
/* FIX 32: kolizni zprava pro entitu, ktera u hrace (jeste/uz) neni, shodila hru pri pripojeni; polozku preskocit */
extern char col1[]__asm__("_col1"),col2[]__asm__("_col2");u32 colb1 __asm__("_colb1"),cols1 __asm__("_cols1"),colb2 __asm__("_colb2"),cols2 __asm__("_cols2");
__asm__(".text\n_col1: test %eax,%eax\n jz 1f\n lea 0x40(%eax),%ecx\n mov (%ecx),%eax\n jmp *_colb1\n1: jmp *_cols1\n_col2: test %eax,%eax\n jz 1f\n lea 0x40(%eax),%ecx\n mov (%ecx),%eax\n jmp *_colb2\n1: jmp *_cols2\n");
static void fix_col(void){static const u8 w[]={0x8d,0x48,0x40,0x8b,0x01};for(int i=0;i<5;i++)if(((u8*)cl)[0x67522+i]!=w[i]||((u8*)cl)[0x67885+i]!=w[i]){L("FIX32 nesedi");return;}
  colb1=cl+0x67527;cols1=cl+0x6779e;colb2=cl+0x6788a;cols2=cl+0x67907;jmp(cl+0x67522,col1);jmp(cl+0x67885,col2);}
/* FIX 35: povely hrace: zmena tlacitek hned, jinak jen smer pohledu, a to nejvys 40x za vterinu a jen kdyz sit stiha */
static void*tt_ucmd;static void TC ucmd_c(u8*o){if(remote_seen){static u32 lm,lt;u32 m=*(u32*)(o+4),t=GetTickCount();if(m==lm&&(t-lt<25||cl_queue()>=2))return;if(m!=lm)*(float*)(o+8)=0;lm=m;lt=t;}
#ifdef TEST_FOTO
  n_ucmd++;
#endif
  ((void TC(*)(void*))tt_ucmd)(o);}
static void fix_ucmd(void){static const u8 a[]={0x6a,0xff,0x68};if(same(cl+0x1f060,a,3)){tt_ucmd=hook(cl+0x1f060,(void*)ucmd_c,7);L("FIX35 ok");}else L("FIX35 nesedi");}
/* FIX 40: zprava o inventari muze predbehnout seznam nebo samotny predmet: odebrani predmetu, ktery klient nema (erase(end)), nebo predmet, ktery jeste neexistuje -> pad cl_game+22073 */

#ifdef TEST_FOTO
static int GetFileAttributesT(const char*f){static u32(SC*g)(const char*);if(!g)g=(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetFileAttributesA");return g(f)!=0xffffffff;}
#endif
__attribute__((used)) static u32 iv_er,iv_ok1,iv_no1,iv_ok2,iv_no2; __attribute__((used)) static void __cdecl inv_c(int w){static int n;if(n++<40)L("FIX40 inventar: %s, preskakuji",w?"predmet tu jeste neni":"odebrani neznameho predmetu");}
__attribute__((naked)) static void st_iver(void){__asm__ volatile("movl 8(%esp),%eax\n cmpl 8(%ecx),%eax\n jne 1f\n pushal\n pushl $0\n call _inv_c\n addl $4,%esp\n popal\n movl 4(%esp),%edx\n movl %eax,(%edx)\n movl %edx,%eax\n ret $8\n"
 "1: pushl %ebx\n pushl %ebp\n movl 0x10(%esp),%ebp\n jmp *_iv_er\n");}
#define IVST(n) __attribute__((naked)) static void st_iv##n(void){__asm__ volatile("testl %eax,%eax\n jz 1f\n leal 0x40(%eax),%ecx\n movl (%ecx),%eax\n call *0xc(%eax)\n jmp *_iv_ok" #n "\n1: pushal\n pushl $1\n call _inv_c\n addl $4,%esp\n popal\n jmp *_iv_no" #n "\n");}
IVST(1) IVST(2)
#ifdef TEST_FOTO
/* jen test: kazde odebrani dvakrat (podruhe uz predmet v seznamu neni) a jeden neexistujici predmet */
static void*tt_ivt;static void __cdecl tl_ivt(u32 e,u32*a){static int on=-1,in,n;if(on<0)on=GetFileAttributesT("inv2.txt");if(!on||in||!remote_seen||(a[1]&0xffff)!=12||(a[3]&0xffff)<8)return;u8*m=(u8*)a[2];
  if(m[0]!=1||m[1]<1||m[1]>3||n>12)return;n++;in=1;u32 f=*(u32*)m,g[2];L("TEST inventar op %d %d->%d",m[1],m[3],m[2]);void TC(*h)(void*,u32,void*,u32)=(void*)tt_ivt;h((void*)e,12,m,a[3]);g[0]=f;g[1]=0x7ffffff;if(!GetFileAttributesT("inv1.txt"))h((void*)e,12,g,8);in=0;} STB(ivt)
#endif
static void fix_inv(void){
#ifdef TEST_FOTO
  if(GetFileAttributesT("inv2.txt"))tt_ivt=hook(cl+0x673b0,(void*)ts_ivt,8);
  if(GetFileAttributesT("inv1.txt")){L("FIX40 TEST vypnuto");return;}
#endif
static const u8 a[]={0x8b,0x44,0x24,8,0x53,0x55,0x8b,0x6c,0x24,0x10},b[]={0x8d,0x48,0x40,0x8b,1,0xff,0x50,0xc};u8*c=(u8*)cl;int ok=1;
  for(int i=0;i<10;i++)if(c[0x66ca0+i]!=a[i])ok=0;for(int i=0;i<8;i++)if(c[0x67522+i]!=b[i]||c[0x67885+i]!=b[i])ok=0;if(!ok){L("FIX40 nesedi");return;}
  iv_er=cl+0x66caa;iv_ok1=cl+0x6752a;iv_no1=cl+0x6779e;iv_ok2=cl+0x6788d;iv_no2=cl+0x67907;
  jmp_at(cl+0x66ca0,(void*)st_iver,10);jmp_at(cl+0x67522,(void*)st_iv1,8);jmp_at(cl+0x67885,(void*)st_iv2,8);L("FIX40 ok");}
/* FIX 42: pozice ulozena behem vytahovani zbrane: po nacteni prijde on_enter_show driv nez on_take, model zbrane z pohledu hrace jeste neni -> pad cl_game+8eed3 (i v puvodni hre) */
__attribute__((used)) static u32 fp_ok,fp_no; __attribute__((used)) static void __cdecl fp_c(void){static int n;if(n++<20)L("FIX42 model zbrane jeste neni, preskakuji");}
__attribute__((naked)) static void st_fp(void){__asm__ volatile("movl 0x24(%eax),%esi\n testl %esi,%esi\n jz 1f\n movl (%esi),%eax\n jmp *_fp_ok\n1: pushal\n call _fp_c\n popal\n jmp *_fp_no\n");}
static void fix_fp(void){static const u8 a[]={0x8b,0x70,0x24,0x8b,0x06},b[]={0x5e,0x83,0xc4,0x48,0xc2,0x1c,0};if(!same(cl+0x8eed0,a,5)||!same(cl+0x8ef15,b,7)){L("FIX42 nesedi");return;}
  fp_ok=cl+0x8eed5;fp_no=cl+0x8ef15;jmp(cl+0x8eed0,(void*)st_fp);L("FIX42 ok");}
static void cl_hooks(void){hd_hooks();s_hooks();ob_cl_hook();fix_inv();fix_fp();fix_ucmd();fix_col();fix_scene();foto_init();draw_init();mody_cl();fix_hide();fix_trace();fix_wins();fix_load();fix_skin();fix_mys();tt_clp=hook(cl+0x48460,(void*)ts_clp,11);{u32 u=(u32)GetModuleHandleA("ds2GameUI_Instinct.dll");if(u){tt_uiplay=hook(u+0x14530,(void*)ts_uiplay,6);tt_uistop=hook(u+0x12f90,(void*)ts_uistop,6);tt_uiskip=hook(u+0x14060,(void*)ts_uiskip,7);}}tt_anim=hook(cl+0xd270,(void*)st_anim,7);iat(cl+0xd6300,st_as);iat(cl+0xd6304,st_warn);iat(cl+0xd6308,st_err);}
