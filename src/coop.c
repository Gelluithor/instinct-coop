/* Instinct coop mod: obal ogg.dll + hooky. Bez CRT. */
typedef unsigned int u32; typedef unsigned char u8; typedef void *H; typedef u32 size_t;
#define WI __declspec(dllimport) 
#define SC __stdcall
WI H SC CreateFileA(const char*,u32,u32,void*,u32,u32,H); WI int SC WriteFile(H,const void*,u32,u32*,void*);
WI u32 SC GetTickCount(void); WI H SC GetModuleHandleA(const char*); WI int SC VirtualProtect(void*,u32,u32,u32*);
WI void* SC VirtualAlloc(void*,u32,u32,u32); WI H SC LoadLibraryA(const char*); WI int SC FlushInstructionCache(H,void*,u32);
WI H SC GetCurrentProcess(void); WI u32 SC GetCurrentThreadId(void); WI u32 SC VirtualQuery(const void*,void*,u32);
WI void SC GetSystemInfo(void*); WI void* SC AddVectoredExceptionHandler(u32,void*); WI u32 SC GetModuleFileNameA(H,char*,u32);
WI int SC wvsprintfA(char*,const char*,__builtin_va_list); 
WI void* SC GetProcAddress(H,const char*); WI H SC CreateThread(void*,u32,void*,void*,u32,u32*); WI void SC Sleep(u32); WI u32 SC SuspendThread(H); WI u32 SC ResumeThread(H); WI int SC GetThreadContext(H,void*); WI H SC OpenThread(u32,int,u32);
void *memcpy(void*d,const void*s,size_t n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;return d;}
void *memset(void*d,int c,size_t n){u8*a=d;while(n--)*a++=(u8)c;return d;}
int _fltused=0;
static H flog; static u32 t0;
static void raw(const char*s){u32 n=0,w;while(s[n])n++;WriteFile(flog,s,n,&w,0);}
static void L(const char*f,...){char b[1100];__builtin_va_list a;__builtin_va_start(a,f);
  int n=wvsprintfA(b,"%u ",(__builtin_va_list)&(u32){GetTickCount()-t0});b[n]=0;raw(b);wvsprintfA(b,f,a);raw(b);raw("\r\n");__builtin_va_end(a);}
static const char*names[]={"instinct.exe","ds2kernel.dll","ds2network.dll","sv_game.dll","cl_game.dll","ds2physics.dll","ds2render.dll","ds2base.dll","ds2scriptsystem.dll","ds2GameUI_Instinct.dll","ds2ui.dll","ds2soundsystem.dll","ds2NavSystem.dll","ds2CollisionSystem.dll","ds2MemoryManager.dll","dpnet.dll",0};
static int modof(u32 a,const char**nm,u32*rva){u32 mbi[7];if(VirtualQuery((void*)a,mbi,28)!=28||mbi[6]!=0x1000000)return 0;
  if(!(mbi[5]&0xf0))return 0;for(int i=0;names[i];i++){u32 b=(u32)GetModuleHandleA(names[i]);if(b&&b==mbi[1]){*nm=names[i];*rva=a-b;return 1;}}return 0;}
static void stack(u32 sp){u32 mbi[7];if(VirtualQuery((void*)sp,mbi,28)!=28)return;u32 end=mbi[0]+mbi[3];int c=0;
  for(;sp<end&&c<45;sp+=4){const char*n;u32 r,v=*(u32*)sp;if(v>0x10000&&modof(v,&n,&r)){u8*p=(u8*)v;
    if(p[-5]==0xe8||(p[-2]==0xff&&(p[-1]&0x38)==0x10)||(p[-3]==0xff&&(p[-2]&0x38)==0x10)||(p[-6]==0xff&&(p[-5]&0x38)==0x10)){L("   %s+%x  [sp %x]",n,r,sp);c++;}}}}
static void patch(void*d,const void*s,u32 n){u32 o;VirtualProtect(d,n,0x40,&o);memcpy(d,s,n);VirtualProtect(d,n,o,&o);FlushInstructionCache(GetCurrentProcess(),d,n);}
static void jmp(u32 at,void*to){u8 b[5]={0xe9};*(u32*)(b+1)=(u32)to-at-5;patch((void*)at,b,5);}
static void* hook(u32 at,void*to,u32 len){u8*t=VirtualAlloc(0,64,0x3000,0x40);memcpy(t,(void*)at,len);t[len]=0xe9;*(u32*)(t+len+1)=at+len-(u32)(t+len)-5;jmp(at,to);return t;}
static int av;
static long SC veh(u32**ep){u32*r=ep[0],*c=ep[1];u32 code=r[0];
  if((code==0xc0000005||code==0xc0000094||code==0xc00000fd||code==0xc000001d)&&av++<6){const char*n="?";u32 v=0;modof(r[3],&n,&v);
    L("!! EXC %x at %x (%s+%x) data %x tid %x eax %x ecx %x edx %x esi %x edi %x",code,r[3],n,v,r[6],GetCurrentThreadId(),c[44],c[43],c[42],c[40],c[39]);stack(c[49]);}
  return 0;}

static u32 k,sv,cl; static volatile u32 beat; static u32 main_tid;
/* volny adresni prostor hry; do logu pri zmene o 64 MB nebo kdyz dochazi */
static void mem_log(void){static u32 last=0xffffffff;u32 m[7],a=0x10000,lo=0,hi=0,big=0,si[9];GetSystemInfo(si);
  for(int i=0;i<200000&&VirtualQuery((void*)a,m,28)==28;i++){u32 e=m[0]+m[3];if(m[4]==0x10000){if(a<0x80000000u)lo+=m[3]>>10;else hi+=m[3]>>10;if(m[3]>big)big=m[3];}if(e<=a)break;a=e;}
  u32 fr=(lo+hi)>>10;if(last==0xffffffff||fr+64<last||fr>last+64){last=fr;L("PAMET volno %u MB pod 2 GB, %u MB nad, nejvetsi dira %u MB, strop %x",lo>>10,hi>>10,big>>20,si[3]);}}
static u32 SC watchdog(void*x){static u32 ctx[256];u32 last=0,n=0,rep=0;H t=OpenThread(0x1fffff,0,main_tid);for(;;){Sleep(1000);{static u32 c;if(!(c++&1))mem_log();}if(beat!=last){last=beat;n=0;rep=0;continue;}
  if(++n>=5&&rep<2&&(n%3)==2){rep++;SuspendThread(t);memset(ctx,0,sizeof ctx);ctx[0]=0x10007;GetThreadContext(t,ctx);u32 r=0;const char*nm="?";modof(ctx[46],&nm,&r);L("## STOJI %u s: eip %x (%s+%x)",n,ctx[46],nm,r);stack(ctx[49]);ResumeThread(t);}}return 0;}
static void __cdecl my_purecall(void){L("!! PURECALL");stack((u32)__builtin_frame_address(0));__builtin_trap();}
static int own_actor;
static void __cdecl log_args(u32*a){char b[1100];int n=wvsprintfA(b,(const char*)a[0],(__builtin_va_list)(a+1));if(n<0)n=0;
  while(n&&(b[n-1]=='\n'||b[n-1]=='\r'))n--;b[n]=0;L("%s",b);
  const char*q=b,*t="COOP telo hrace: vlastni=true";while(*t&&*q==*t){q++;t++;}if(!*t)own_actor=1;}
static void __cdecl log_assert(u32*a){log_args(a);stack((u32)a);}
void*tr_print,*tr_warn,*tr_err,*tr_as;
#define LOGSTUB(n,fn,tr) __attribute__((naked)) static void n(void){__asm__ volatile("pushal\n leal 36(%esp),%eax\n pushl %eax\n call _" #fn "\n addl $4,%esp\n popal\n jmp *_" #tr "\n");}
__attribute__((used)) static void*keep[]={(void*)log_args,(void*)log_assert};
LOGSTUB(st_print,log_args,tr_print) LOGSTUB(st_warn,log_args,tr_warn) LOGSTUB(st_err,log_assert,tr_err) LOGSTUB(st_as,log_assert,tr_as)
#include "game.c"
/* varovna okna jen do logu */
static int SC my_msgbox(H w,const char*t,const char*c,u32 f){L("OKNO [%s] typ %x: %s",c?c:"",f,t?t:"");f&=15;return f==3||f==4?6:f==2?5:f==5?2:1;}
void video_hooks(u32,void(*)(u32,void*),void*);
static H SC my_LoadLibraryA(const char*n){H h=LoadLibraryA(n);L("LoadLibrary %s = %x",n,h);ja_hooks();
  {static int vd;u32 r=(u32)GetModuleHandleA("ds2render.dll");if(r&&!vd){vd=1;video_hooks(r,jmp,(void*)L);}}
  u32 a=(u32)GetModuleHandleA("sv_game.dll"),b=(u32)GetModuleHandleA("cl_game.dll");
  if(a&&a!=sv){sv=a;jmp(sv+0x873d0,(void*)my_purecall);sv_hooks();}
  if(b&&b!=cl){cl=b;cl_hooks();}
  {u32 q=(u32)GetModuleHandleA("ds2network.dll");if(q&&q!=net){net=q;void*p=(void*)st_err;patch((void*)(q+0xb10c),&p,4);net_hooks();}}
  return h;}
int SC DllMain(H h,u32 why,void*x){if(why!=1)return 1;t0=GetTickCount();
  flog=CreateFileA("coop.log",0x40000000,3,0,2,0x80,0);L("coop mod start");
  AddVectoredExceptionHandler(1,(void*)veh);
#ifdef TEST_HOLD /* jen test: zabere adresni prostor pod 2 GB, jako to dela ovladac grafiky na Windows */
  {u32 n=0,p;while(n<TEST_HOLD/8&&(p=(u32)VirtualAlloc(0,0x800000,0x2000,1))&&p<0x7f000000)n++;L("TEST zabrano %u MB",n*8);}
#endif
  k=(u32)GetModuleHandleA("ds2kernel.dll");if(!k){L("kernel nenalezen");return 1;}
  tr_print=hook(k+0x174d0,(void*)st_print,6);
  void*p=(void*)my_LoadLibraryA;patch((void*)(k+0x66044),&p,4);
  u32*w=(u32*)(k+0x661e0);tr_err=(void*)w[0];tr_warn=(void*)w[1];tr_as=(void*)w[2];
  p=(void*)st_err;patch(w,&p,4);p=(void*)st_warn;patch(w+1,&p,4);p=(void*)st_as;patch(w+2,&p,4);
  main_tid=GetCurrentThreadId();CreateThread(0,0,(void*)watchdog,0,0,0);kernel_hooks();cfg_read();if(!test_cas())fix_cas();
  p=GetProcAddress(GetModuleHandleA("user32.dll"),"MessageBoxA");if(p)jmp((u32)p,(void*)my_msgbox);return 1;}
