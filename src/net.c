/* FIX 5: sit. Puvodne sla kazda drobna zprava jako samostatny paket (2-3 za 200 ms) a hostitel mluvil pres sit i sam se sebou.
   Mistni hrac dostava data primo z pameti, vzdaleny v balicich: 0xEE {u16 delka, data}* */
static void stack(u32);static void z_rcv(const u8*);static volatile u32 zreq;static u32 net; static int nl1,nl2,nl3;
#define NTC __attribute__((thiscall))
#define CAP 60000
#define UCAP 1300
typedef struct{u32 id;int n,rel;u8 b[CAP+8];} Batch; static Batch bt[16];
static volatile long nlk; static u32 nown; static int ndep; static u32 st_msgs,st_pk,st_bytes,st_fail;
static void lk(void){u32 t=GetCurrentThreadId();if(nown==t){ndep++;return;}while(__sync_lock_test_and_set(&nlk,1))Sleep(0);nown=t;ndep=1;}
static void ulk(void){if(--ndep==0){nown=0;__sync_lock_release(&nlk);}}
static u8*nsrv(void){return (u8*)(net+0xf1a0);} static u8*ncli(void){return (u8*)(net+0xf140);}
/* FIX 23: komprese velkych spolehlivych zprav (svet mise ma ~700 kB a DirectPlay ho poustel ~40 kB/s): 0xEF {u32 delka, lz}
   lz: 0..127 = c+1 bajtu beze zmeny; 128..255 = opakovani delky (c&127)+4 (127 -> dalsi bajty +255), u16 vzdalenost */
/* st = kolik bajtu na zacatku uz druha strana zna (historie), pise se az od nich */
static u32 cz_h(const u8*s,u32 st,u32 n,u8*o,u32 cap,u32*ht){memset(ht,0,32768);u32 i=st,lit=st,w=0;for(u32 q=0;q<st&&q+4<n;q++)ht[(*(u32*)(s+q)*2654435761u)>>19]=q+1;
  while(i<n){u32 m=0,off=0;if(i+4<n){u32 v=*(u32*)(s+i),h=(v*2654435761u)>>19,q=ht[h];ht[h]=i+1;if(q&&i-(q-1)<65535&&*(u32*)(s+q-1)==v){off=i-(q-1);m=4;while(i+m<n&&s[i+m]==s[i+m-off])m++;}}
    if(m||i-lit==128){while(lit<i){u32 k=i-lit;if(k>128)k=128;if(w+k+1>cap)return 0;o[w++]=k-1;memcpy(o+w,s+lit,k);w+=k;lit+=k;}}
    if(m){u32 k=m-4;if(w+8+k/255>cap)return 0;o[w++]=128|(k<127?k:127);if(k>=127){k-=127;while(k>=255){o[w++]=255;k-=255;}o[w++]=k;}o[w++]=off;o[w++]=off>>8;i+=m;lit=i;}else i++;}
  while(lit<n){u32 k=n-lit;if(k>128)k=128;if(w+k+1>cap)return 0;o[w++]=k-1;memcpy(o+w,s+lit,k);w+=k;lit+=k;}return w;}
static u32 cz(const u8*s,u32 n,u8*o,u32 cap){static u32 ht[8192];return cz_h(s,0,n,o,cap,ht);}
static int dz_h(const u8*s,u32 n,u8*o,u32 w,u32 cap){u32 i=0;while(i<n){u32 c=s[i++];if(c<128){c++;if(i+c>n||w+c>cap)return -1;memcpy(o+w,s+i,c);w+=c;i+=c;}
    else{u32 m=c&127;if(m==127){u32 e;do{if(i>=n)return -1;e=s[i++];m+=e;}while(e==255);}m+=4;if(i+2>n)return -1;u32 f=s[i]|s[i+1]<<8;i+=2;if(!f||f>w||w+m>cap)return -1;while(m--){o[w]=o[w-f];w++;}}}return w;}
static int dz(const u8*s,u32 n,u8*o,u32 cap){return dz_h(s,n,o,0,cap);}
extern __attribute__((dllimport,stdcall)) int VirtualFree(void*,u32,u32);extern __attribute__((dllimport,stdcall)) u32 GetEnvironmentVariableA(const char*,char*,u32);
/* FIX 41: rychla cesta. DirectPlay pri trose ztrat nebo delsi odezve posle jen 1-2 baliky za vterinu a zpozdeni naroste na vteriny. Resi proto jen navazani spojeni,
   vsechna data pak jdou mistnim TCP (127.0.0.1, port v INSTINCT_RYCHLE) do launcheru a tam spolehlivym proudem k druhemu pocitaci.
   ramec {u32 delka, u8 druh}: 0 = zprava hry, 1 = potvrzeni (u32 prijatych bajtu), 2 = ahoj (u32 cislo).
   Prepnuti: klient posle DirectPlayem {EC,10,0,0,cislo}; server odpovi {EC,11} a dal pise jen rychlou; klient {EC,12} a taky. Prijemce ceka na tu znacku, takze poradi zustane. */
typedef struct{u32 s;u32 dpn,tok;volatile int used,on,go,dead;volatile long k;u32 snt,mk,mt;volatile u32 ack,rtt;u32 rcvd;int srv;volatile int busy;u32 tid,win,mn,mnt;u8*sh,*rh;u32 sn,rn;} Fast;
#define HIST 32768
#define HMAX 65536
static Fast fst[16];static Fast*volatile fcl;static int f_port;
static u32(SC*w_socket)(int,int,int);static int(SC*w_connect)(u32,void*,int),(SC*w_send)(u32,const void*,int,int),(SC*w_recv)(u32,void*,int,int),(SC*w_close)(u32),(SC*w_opt)(u32,int,int,const void*,int),(SC*w_shut)(u32,int);
static int f_init(void){static int st;if(st)return st>0;st=-1;char b[16];int n=GetEnvironmentVariableA("INSTINCT_RYCHLE",b,15);if(n<=0||n>14){L("FIX41 bez launcheru, jen DirectPlay");return 0;}for(int i=0;i<n;i++)f_port=f_port*10+b[i]-'0';
  H w=LoadLibraryA("ws2_32.dll");int(SC*su)(int,void*)=(void*)GetProcAddress(w,"WSAStartup");static u8 wd[512];w_socket=(void*)GetProcAddress(w,"socket");w_connect=(void*)GetProcAddress(w,"connect");w_send=(void*)GetProcAddress(w,"send");w_recv=(void*)GetProcAddress(w,"recv");w_close=(void*)GetProcAddress(w,"closesocket");w_opt=(void*)GetProcAddress(w,"setsockopt");w_shut=(void*)GetProcAddress(w,"shutdown");
  if(!su||su(0x202,wd)||!w_socket||!w_connect||!w_send||!w_recv||!w_close||!w_opt||!w_shut||f_port<=0||f_port>65535){L("FIX41 !! sit nejde");return 0;}st=1;L("FIX41 ok, port %d",f_port);return 1;}
static u32 f_open(void){u32 s=w_socket(2,1,6);if(s==~0u)return s;int one=1,big=4<<20;w_opt(s,6,1,&one,4);w_opt(s,0xffff,0x1001,&big,4);u8 a[16]={2,0,f_port>>8,f_port,127,0,0,1};if(w_connect(s,a,16)){w_close(s);return ~0u;}return s;}
static int f_all(u32 s,const u8*d,u32 n){while(n){int r=w_send(s,d,n,0);if(r<=0)return 0;d+=r;n-=r;}return 1;}
static int f_get(u32 s,u8*d,u32 n){while(n){int r=w_recv(s,d,n,0);if(r<=0)return 0;d+=r;n-=r;}return 1;}
/* historie: poslednich 32 kB zprav; obe strany ji vedou stejne, protoze cesta je spolehliva a zachovava poradi */
static void h_add(u8*h,u32*hn,const u8*d,u32 n){if(n>=HIST){memcpy(h,d+n-HIST,HIST);*hn=HIST;return;}if(*hn+n>HIST){u32 c=*hn+n-HIST,l=*hn-c;for(u32 i=0;i<l;i++)h[i]=h[i+c];*hn=l;}memcpy(h+*hn,d,n);*hn+=n;}
static u32 f_in,f_out;
static int f_put(Fast*f,int kind,const void*d,u32 n){u8 h[5]={0};while(__sync_lock_test_and_set(&f->k,1))Sleep(0);
  if(!kind){f_in+=n;if(!f->sh)f->sh=VirtualAlloc(0,HIST+HMAX*3+32768,0x3000,4);u8*w=f->sh+HIST;if(f->sh&&n>=16&&n<=HMAX&&f->sn+n<=HIST+HMAX){memcpy(w,f->sh,f->sn);memcpy(w+f->sn,d,n);u8*o=w+HIST+HMAX;u32 r=cz_h(w,f->sn,f->sn+n,o+4,n-4>HMAX-1100?HMAX-1100:n-4,(u32*)(f->sh+HIST+HMAX*3));
      h_add(f->sh,&f->sn,d,n);if(r){*(u32*)o=n;d=o;n=r+4;kind=3;}}else if(f->sh)h_add(f->sh,&f->sn,d,n);f_out+=n;h[0]=0;}
  h[0]=n;h[1]=n>>8;h[2]=n>>16;h[3]=n>>24;h[4]=kind;
  if(!kind||kind==3){f->snt+=n+5;if(!f->mt){f->mt=GetTickCount()|1;f->mk=f->snt;}}
  int ok=!f->dead&&(n<1400?({u8 b[1408];memcpy(b,h,5);memcpy(b+5,d,n);f_all(f->s,b,n+5);}):f_all(f->s,h,5)&&f_all(f->s,d,n));__sync_lock_release(&f->k);return ok;}
static u32 f_wait(Fast*f){return f->dead?0:f->snt-f->ack;}
/* kolik smi byt na ceste: jakmile odezva roste nad nejlepsi namerenou, nekde se tvori fronta (preposilaci server pusti jen ~50 kB/s) -> ubrat a posilat vetsi, lepe stlacene baliky */
static void f_rtt(Fast*f,u32 r){u32 n=GetTickCount();f->rtt=r;if(!f->mnt||r<f->mn||n-f->mnt>60000){f->mn=r;f->mnt=n|1;}if(!f->win)f->win=16384;if(r>f->mn+60+f->mn/4)f->win=f->win*3/4<2500?2500:f->win*3/4;else if(f->win<65536)f->win+=1500;}
static int f_full(Fast*f){return f_wait(f)>(f->win?f->win:16384);}
static u32 f_dpsend(u32 dpn,const u8*d,u32 n);
static Fast*f_of(u32 dpn){if(dpn)for(int i=0;i<16;i++)if(fst[i].used&&fst[i].on&&fst[i].srv&&fst[i].dpn==dpn)return fst+i;return 0;}
static Fast*f_new(u32 s,int srv,u32 tok){Fast*f=0;for(int i=0;i<16&&!f;i++)if(!fst[i].used)f=fst+i;if(!f)return 0;memset(f,0,sizeof*f);f->s=s;f->srv=srv;f->tok=tok;f->used=1;return f;}
/* cteni; predava primo prijimaci funkci hry, stejne jako to dela DirectPlay ze sveho vlakna */
static void f_read(Fast*f){f->tid=GetCurrentThreadId();u8 h[5];u8*b=0;u32 cap=0;
  while(f_get(f->s,h,5)){u32 n=*(u32*)h;if(n>64u<<20)break;if(n>cap){if(b)VirtualFree(b,0,0x8000);cap=n+65536;b=VirtualAlloc(0,cap,0x3000,4);if(!b)break;}if(!f_get(f->s,b,n))break;
    if(h[4]==1&&n==4){f->ack=*(u32*)b;if(f->mt&&(int)(f->ack-f->mk)>=0){f_rtt(f,GetTickCount()-(f->mt&~1u));f->mt=0;}}
    else if(!h[4]||h[4]==3){while(!f->go&&!f->dead)Sleep(1);if(f->dead)break;u8*d=b;u32 raw=n;
      if(!f->rh&&!(f->rh=VirtualAlloc(0,HIST*2+HMAX+16,0x3000,4)))break;
      if(h[4]==3){raw=n<5?~0u:*(u32*)b;u8*w=f->rh+HIST;if(raw>HMAX){L("FIX41 !! vadny balik");break;}memcpy(w,f->rh,f->rn);if(dz_h(b+4,n-4,w,f->rn,f->rn+raw)!=(int)(f->rn+raw)){L("FIX41 !! rozbaleni selhalo");break;}d=w+f->rn;}
      h_add(f->rh,&f->rn,d,raw);u32 m[12]={48,f->dpn,0,(u32)d,raw};f->busy=1;__sync_synchronize();if(f->dead){f->busy=0;break;}((u32(SC*)(void*,u32,void*))(net+(f->srv?0x2da0:0x1540)))((void*)(net+(f->srv?0xf1a0:0xf140)),0xffff0011,m);f->busy=0;f->rcvd+=n+5;u32 r=f->rcvd;f_put(f,1,&r,4);}}
  L("FIX41 rychla cesta skoncila");f->dead=1;w_close(f->s);if(b)VirtualFree(b,0,0x8000);}
static void f_free(Fast*f){f->on=0;f->dead=1;while(__sync_lock_test_and_set(&f->k,1))Sleep(0);if(f->sh)VirtualFree(f->sh,0,0x8000);if(f->rh)VirtualFree(f->rh,0,0x8000);f->sh=f->rh=0;f->used=0;__sync_lock_release(&f->k);}
static u32 SC f_srv_read(Fast*f){f_read(f);for(int i=0;i<200;i++)Sleep(100);f_free(f);return 0;}
/* pred odpojenim (server i klient) prestat dorucovat a pockat na rozdelanou zpravu; pozdejsi by sahla do rusene hry */
static void f_stop(int srv){u32 me=GetCurrentThreadId();for(int i=0;i<16;i++){Fast*f=fst+i;if(!f->used||f->srv!=srv||f->dead)continue;f->dead=1;__sync_synchronize();if(f->s&&f->s!=~0u)w_shut(f->s,2);if(f->tid!=me)for(int j=0;f->busy&&j<500;j++)Sleep(1);}if(!srv)fcl=0;}
static u32 f_tok[16][2];static int f_tn;static void f_match(void);
static u32 SC f_srv(void*x){for(;;){u32 s=f_open();if(s==~0u){Sleep(1000);continue;}u8 h[9];if(!f_get(s,h,9)||h[4]!=2){w_close(s);Sleep(200);continue;}
  lk();Fast*f=f_new(s,1,*(u32*)(h+5));ulk();if(!f){w_close(s);continue;}CreateThread(0,0,(void*)f_srv_read,f,0,0);f_match();}}
static u32 SC f_cli(Fast*f){f->s=f_open();if(f->s==~0u){L("FIX41 launcher neodpovida");f->dead=1;f->used=0;return 0;}
  if(f_put(f,2,&f->tok,4)){u32 b[2]={0x0AEC,f->tok},ds[2]={8,(u32)b},q=0;void**o=*(void***)(net+0xf144);if(o)((u32(SC*)(void*,void*,u32,u32,void*,u32*,u32))((void**)*o)[8])(o,ds,1,0,0,&q,8);}
  f_read(f);for(int i=0;i<50;i++)Sleep(100);if(fcl==f)fcl=0;f_free(f);return 0;}
static void f_drop(void){f_stop(0);}
static void f_start(void){if(!f_init())return;static u32 c;lk();Fast*f=f_new(0,0,GetTickCount()*2654435761u+ ++c);ulk();if(f){fcl=f;CreateThread(0,0,(void*)f_cli,f,0,0);}}
static u32 dpsend(u8*s,u32 dpn,u8*d,u32 n,u32 dpf){{Fast*f=f_of(dpn);if(f&&s==nsrv()){st_pk++;st_bytes+=n;f_put(f,0,d,n);return 0;}}u32 desc[2]={n,(u32)d},h=0;void**o=*(void***)(s+4);if(!o)return 1;
  u32 hr=((u32(__stdcall*)(void*,u32,void*,u32,u32,void*,u32*,u32))((void**)*o)[14])(o,dpn,desc,1,0,0,&h,dpf);
  st_pk++;st_bytes+=n;if((int)hr<0&&st_fail++<20)L("SendTo selhalo hr=%x len=%d",hr,n);return hr;}
#define CZCAP (4u<<20)
static void sk_zadost(u32);static void tk_zadost(u32);static void ak_zadost(u32,int,int);static int ak_prijem(const u8*,u32);static void let_prijem(u32,int);static u32 cz_in,cz_out;static void name_from(u32,const u8*,int);static void tags_from(const u8*,u32);static int dech,takt;static void lw_set(const u8*);
static void lk(void);static void ulk(void);
static u32 dpsend_z0(u8*s,u32 dpn,u8*d,u32 n,u32 fl){static u8*b;if(n<=HMAX&&f_of(dpn))return dpsend(s,dpn,d,n,fl);if(n>400&&(fl&8)&&n<CZCAP){if(!b)b=VirtualAlloc(0,CZCAP,0x3000,4);if(b){b[0]=0xEF;*(u32*)(b+1)=n;u32 w=cz(d,n,b+5,n-n/16);if(w){cz_in+=n;cz_out+=w+5;return dpsend(s,dpn,b,w+5,fl);}}}return dpsend(s,dpn,d,n,fl);}
static u32 dpsend_z(u8*s,u32 dpn,u8*d,u32 n,u32 fl){lk();u32 r=dpsend_z0(s,dpn,d,n,fl);ulk();return r;}
static u32 dpn_of(u8*s,u32 id){u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);if(p)for(;p<e;p+=4)if(p[2]==id)return p[1];return 0;}
/* FIX 35: DirectPlay pusti jen ~15-30 zprav za vterinu, hra jich posilala tolik, kolik mela snimku -> fronta rostla bez konce a spoluhrac videl svet i sebe
   se stale vetsim zpozdenim. Dokud je ve fronte neco neodeslaneho, dalsi zpravy se sbiraji do jednoho baliku. */
static u32 sv_queue(u8*s,u32 dpn){u32 m=0,b=0;void**o=*(void***)(s+4);if(!o||!dpn)return 0;{Fast*f=f_of(dpn);if(f)return f_full(f)?2:0;}if((int)((u32(SC*)(void*,u32,u32*,u32*,u32))((void**)*o)[6])(o,dpn,&m,&b,0)<0)return 0;return m;}
static u32 cl_queue(void){{Fast*f=fcl;if(f&&f->on)return f_wait(f)>4096?2:0;}u32 m=0,b=0;void**o=*(void***)(ncli()+4);if(!o||(int)((u32(SC*)(void*,u32*,u32*,u32))((void**)*o)[9])(o,&m,&b,0)<0)return 0;return m;}
static void flush1(u8*s,Batch*b){if(!b->n)return;u32 d=dpn_of(s,b->id);int n=b->n;b->n=0;if(d)dpsend_z(s,d,b->b,n,b->rel?8:0);}
static void net_flush(void){if(!net)return;lk();for(int i=0;i<16;i++)if(bt[i].n&&sv_queue(nsrv(),dpn_of(nsrv(),bt[i].id))<2)flush1(nsrv(),bt+i);ulk();}
static u32 dflags(u32 f){return (f&1?8:0)|(f&2?0x80:f&4?0x40:0)|(f&8?0x100:0);}
#ifdef TEST_FOTO
static void h_log(u8*d,u32 n,u32 fl){static struct{u32 k,k2,c,b,same,h;}t[64];static u32 t0;u32 k=n>1?d[0]|d[1]<<8:d[0],k2=n>7?*(u32*)(d+4):0;u32 h=0;for(u32 i=0;i<n;i++)h=h*31+d[i];int j=0;for(;j<64&&t[j].c;j++)if(t[j].k==k&&t[j].k2==k2)break;
  if(j<64){t[j].k=k;t[j].k2=k2;t[j].c++;t[j].b+=n;if(t[j].h==h)t[j].same++;t[j].h=h;}u32 q=GetTickCount();if(!t0)t0=q;if(q-t0>4000){for(int r=0;r<9;r++){int m=0;for(int i=1;i<64;i++)if(t[i].b>t[m].b)m=i;if(!t[m].b)break;L("DRUH %x ent %x: %d zprav %d B, stejnych %d",t[m].k,t[m].k2,t[m].c,t[m].b,t[m].same);t[m].b=0;}memset(t,0,sizeof t);t0=q;}}
#endif
static int toremote(u8*s,u32*p,u8*d,u32 n,u32 fl){Batch*b=0;int rel=fl&1;st_msgs++;
#ifdef TEST_FOTO
  h_log(d,n,fl);if(n>200&&n<1600&&d[0]==2&&d[1]==2){static int c1,c2;int*c=d[2]==0x25?&c1:&c2;if((*c)++==40||*c==41){L("ODKUD ent %x typ %x %d B",d[2]|d[3]<<8,d[6],n);stack((u32)__builtin_frame_address(0));}}if(st_msgs%97==0){char x[200];int o=0;for(u32 i=0;i<n&&i<60;i++){x[o++]="0123456789abcdef"[d[i]>>4];x[o++]="0123456789abcdef"[d[i]&15];if(i%4==3)x[o++]=' ';}x[o]=0;static int c;if(c++<60)L("VZOR %d fl %x: %s",n,fl,x);}
#endif

#ifdef TEST_SIT
  {static int c;if(c++<400)L("SIT ven %x: %d B %x %x %x",p[2],n,*(u32*)d,n>7?*(u32*)(d+4):0,n>11?*(u32*)(d+8):0);}
#endif
  
  for(int i=0;i<16;i++)if(bt[i].id==p[2]){b=bt+i;break;} if(!b)for(int i=0;i<16;i++)if(!bt[i].n){b=bt+i;b->id=p[2];break;}
  if(!b)return (int)dpsend_z(s,p[1],d,n,dflags(fl))>=0;
  if(b->n&&(b->rel!=rel||b->n+n+3>(rel?CAP:UCAP))){if(b->n+n+3<=CAP&&sv_queue(s,p[1])>=2)b->rel=rel=1;else flush1(s,b);}
  if(n+4>(rel?CAP:UCAP))return (int)dpsend_z(s,p[1],d,n,dflags(fl))>=0;
  if(!b->n){b->b[b->n++]=0xEE;b->rel=rel;} *(unsigned short*)(b->b+b->n)=n;memcpy(b->b+b->n+2,d,n);b->n+=n+2;return 1;}
#ifdef TEST_FOTO
/* jen test: zatez jako ve skutecne hre (250 zprav/s po 110 B, neslisitelne) a mereni, za jak dlouho dojdou (obe hry na jednom PC = stejne hodiny) */
static int lehka;static int zatez_on(void){static int on=-1;if(on<0)on=((u32(SC*)(const char*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetFileAttributesA"))("zatez.txt")!=0xffffffff;if(!on&&((u32(SC*)(const char*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetFileAttributesA"))("lehka.txt")!=0xffffffff)on=lehka=1;return on;}
static void zatez(void){static u32 t,r=1;if(!zatez_on())return;u32 n=GetTickCount();if(!t||n-t>2000)t=n;u8*s=nsrv();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);if(!s[0xc]||!p)return;lk();
  int st=lehka?100:4;for(;n-t>=st;t+=st)for(u32*q=p+4;q<e;q+=4){u8 b[110];if(!f_of(q[1]))continue;for(int i=0;i<110;i++){r=r*1103515245+12345;b[i]=i<28?r>>(8+i%4*4):i;}b[0]=0xEC;b[1]=99;*(u32*)(b+4)=n;toremote(s,q,b,110,1);}ulk();}
static void zatez_in(u8*d){static u32 t0,c,sum,mx;u32 n=GetTickCount(),v=n-*(u32*)(d+4);c++;sum+=v;if(v>mx)mx=v;if(!t0)t0=n;if(n-t0>=3000){L("ZPOZDENI prumer %d ms, nejvic %d ms, zprav %d",sum/c,mx,c);t0=n;c=sum=mx=0;}}
#endif
static int NTC send_c(u8*s,u32 tgt,u8*d,u32 n,u32 to,u32 fl){
  u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20),*p0=p;if(!s[0xc]||!p||p>=e)return 0;int r=0;lk();
  for(;p<e;p+=4)if(tgt==0x800||p[2]==tgt){
    if(p==p0&&ncli()[0x24]){((void NTC(*)(void*,u32,u8*))(net+0x1520))(ncli(),n,d);r=1;}
    else r|=toremote(s,p,d,n,fl);}
  ulk();return r;}
/* sparuje cislo z DirectPlay s mistnim spojenim a prepne; co uz ceka v baliku, odejde jeste starou cestou */
static void f_match(void){lk();for(int i=0;i<16;i++){Fast*f=fst+i;if(!f->used||!f->srv||f->on||f->dead)continue;for(int j=0;j<16;j++)if(f_tok[j][0]&&f_tok[j][0]==f->tok){u32 d=f_tok[j][1];f_tok[j][0]=0;f->dpn=d;
  for(int k=0;k<16;k++)if(bt[k].n&&dpn_of(nsrv(),bt[k].id)==d)flush1(nsrv(),bt+k);u8 b[4]={0xEC,11};dpsend(nsrv(),d,b,4,8);f->on=1;L("FIX41 hrac %x na rychle ceste",d);break;}}ulk();}
static int f_srv_ctl(u32 dpn,u8*d,u32 n){if(n==8&&d[1]==10){lk();int j=f_tn++&15;f_tok[j][0]=*(u32*)(d+4);f_tok[j][1]=dpn;ulk();f_match();return 1;}if(n==4&&d[1]==12){Fast*f=f_of(dpn);if(f)f->go=1;return 1;}return 0;}
static u32 cl_dp(void*o,void*ds,u32 c,u32 t,void*x,u32*h,u32 fl){return ((u32(SC*)(void*,void*,u32,u32,void*,u32*,u32))((void**)*(void**)o)[8])(o,ds,c,t,x,h,fl);}
__attribute__((used)) static u32 SC cl_send(void*o,u32*ds,u32 c,u32 t,void*x,u32*h,u32 fl){lk();u32 r;Fast*f=fcl;if(f&&f->on&&c==1){f_put(f,0,(void*)ds[1],ds[0]);if(h)*h=0;r=0;}else r=cl_dp(o,ds,c,t,x,h,fl);ulk();return r;}
__attribute__((naked)) static void st_clsend(void){__asm__ volatile("pushl 28(%esp)\n pushl 28(%esp)\n pushl 28(%esp)\n pushl 28(%esp)\n pushl 28(%esp)\n pushl 28(%esp)\n pushl 28(%esp)\n call _cl_send@28\n testl %eax,%eax\n ret $28\n");}
static void f_cl_go(void){Fast*f=fcl;if(!f||f->on)return;lk();u8 b[4]={0xEC,12};u32 ds[2]={4,(u32)b},h=0;void**o=*(void***)(ncli()+4);if(o)cl_dp(o,ds,1,0,0,&h,8);f->on=1;f->go=1;ulk();L("FIX41 jsem na rychle ceste");}
static void f_stat(void){static int c;for(int i=0;i<16;i++)if(fst[i].used&&fst[i].on&&!fst[i].dead&&c++<400)L("sit: rychla cesta odezva %d ms (nejlepsi %d), na ceste %d B z %d, komprese %d->%d kB",fst[i].rtt,fst[i].mn,f_wait(fst+i),fst[i].win,f_in>>10,f_out>>10);}
/* zmeny sveta se skladaji az pri odeslani, takze delsi rozestup je sam slouci; jen kdyz je cesta k nekomu ucpana */
static int sync_gap(void){int g=0;for(int i=0;i<16;i++){Fast*f=fst+i;if(!f->used||!f->srv||!f->on||f->dead||!f->win)continue;int v=f->win<5000?66:f->win<14000||f_full(f)?40:0;if(v>g)g=v;}return g;}
static void*tt_sync;static void NTC sync_c(void*e){static u32 t;u32 n=GetTickCount();if((int)(n-t)<sync_gap())return;t=n;((void NTC(*)(void*))tt_sync)(e);}
/* rizeni spolecneho startu: {0xEC, typ, u16 cislo}. server->klient: 1 = hrajeme, 2 = konec komiksu c.; klient->server: 1 = mam nacteno, 2 = preskocit */
static volatile int go_n,endk,skip_req,go_req,reconn; static int conn_ok; static char conn_host[64]; static u32 rd_dpn[16]; static volatile int rd_n[16]; static int rd_owed[16];
static int rd_slot(u32 dpn){for(int i=0;i<16;i++)if(rd_dpn[i]==dpn)return i;for(int i=0;i<16;i++)if(!rd_dpn[i]){rd_dpn[i]=dpn;rd_n[i]=rd_owed[i]=0;return i;}return 0;}
static void ctl_all(int t,int v){u8*s=nsrv();if(!s[0xc])return;lk();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);u8 b[4]={0xEC,t,v,v>>8};if(p)for(p+=4;p<e;p+=4){for(int i=0;i<16;i++)if(bt[i].id==p[2])flush1(s,bt+i);dpsend(s,p[1],b,4,8);}ulk();}
static void ctl_cli(int t,int v){u8 b[4]={0xEC,t,v,v>>8};u32 ds[2]={4,(u32)b},h=0;void**o=*(void***)(ncli()+4);if(!o)return;u32 hr=cl_send(o,ds,1,0,0,&h,8);L("rizeni: posilam %d/%d hr=%x",t,v,hr);}
static void rd_begin(void){u8*s=nsrv();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);for(int i=0;i<16;i++)if(rd_dpn[i]){int f=0;if(p)for(u32*q=p+4;q<e;q+=4)if(q[1]==rd_dpn[i])f=1;if(!f)rd_dpn[i]=0;}if(p)for(p+=4;p<e;p+=4)rd_owed[rd_slot(p[1])]++;}
static int rd_missing(void){u8*s=nsrv();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);int m=0;if(s[0xc]&&p)for(p+=4;p<e;p+=4){int i=rd_slot(p[1]);if(rd_n[i]<rd_owed[i])m++;}return m;}
#ifdef TEST_FOTO
static u32 n_srcv;
#endif
__attribute__((used)) static int __cdecl srcv_c(u8*m){
#ifdef TEST_FOTO
  n_srcv++;
#endif
  u8*d=*(u8**)(m+0xc);u32 sz=*(u32*)(m+0x10);if(!d||sz<4||d[0]!=0xEC)return 0;if(f_srv_ctl(*(u32*)(m+4),d,sz))return 1;if(d[1]==3&&sz==4u+d[2]){name_from(*(u32*)(m+4),d+4,d[2]);return 1;}if(sz!=4)return 0;if(d[1]==14){zreq=*(u32*)(m+4);return 1;}if(d[1]==15){sk_zadost(*(u32*)(m+4));return 1;}if(d[1]==17){tk_zadost(*(u32*)(m+4));return 1;}if(d[1]==18){ak_zadost(*(u32*)(m+4),d[2],d[3]);return 1;}int v=d[2]|d[3]<<8,i=rd_slot(*(u32*)(m+4));L("rizeni: hrac %d hlasi %d/%d",i,d[1],v);if(d[1]==1){rd_n[i]=v;go_req=1;}else if(d[1]==2)skip_req=1;return 1;}
__attribute__((used)) static u32 srx; __attribute__((used)) static void*tt_srcv;
__attribute__((naked)) static void st_srcv(void){__asm__ volatile("pushal\n pushl 16(%ebp)\n call _srcv_c\n addl $4,%esp\n testl %eax,%eax\n popal\n jnz 1f\n jmp *_tt_srcv\n1: jmp *_srx\n");}
static u8*zb_alloc(u32 n){return VirtualAlloc(0,n,0x3000,4);}
extern __attribute__((dllimport,stdcall)) int VirtualFree(void*,u32,u32);
static int __cdecl rcv_c(u8*ebp){u8*m=*(u8**)(ebp+0x10),*d=*(u8**)(m+0xc);u32 n=*(u32*)(m+0x10);u8*c=*(u8**)(ebp+8);void*h=*(void**)(c+0x14);
#ifdef TEST_SIT
  {static int q;if(d&&n>3&&q++<400)L("SIT dovnitr c=%x: %d B %x %x",c-(u8*)net,n,*(u32*)d,n>7?*(u32*)(d+4):0);}
#endif

  if(!h||!d||!n)return 0;
  if(d[0]==0xEC&&n>4&&d[1]>=19&&d[1]<=24&&ak_prijem(d,n))return 1;
  if(d[0]==0xEC&&n>4&&d[1]==5){tags_from(d,n);return 1;}if(n==4&&d[0]==0xEC&&d[1]==6){dech=d[2];takt=d[3]==1;return 1;}if(n==6&&d[0]==0xEC&&d[1]==7){lw_set(d+2);return 1;}
  if(n==8&&d[0]==0xEC&&d[1]==16){let_prijem(*(u32*)(d+4),d[2]);return 1;}if(n==12&&d[0]==0xEC&&d[1]==13){z_rcv(d);return 1;}if(n==4&&d[0]==0xEC&&d[1]==11){f_cl_go();return 1;}if(n==4&&d[0]==0xEC){int v=d[2]|d[3]<<8;if(d[1]==1)go_n++;else if(d[1]==2)endk=v;else if(d[1]==8&&!reconn)reconn=1;L("rizeni: server rika %d/%d",d[1],v);return 1;}
  u8*zb=0;if(d[0]==0xEF&&n>5){u32 r=*(u32*)(d+1);if(r>64u<<20||!(zb=zb_alloc(r+16))){L("rozbaleni: malo pameti %d",r);return 1;}int k=dz(d+5,n-5,zb,r);if(k!=(int)r){L("rozbaleni selhalo %d/%d",k,r);VirtualFree(zb,0,0x8000);return 1;}d=zb;n=r;}
  if(d[0]!=0xEE){if(!zb)return 0;((void NTC(*)(void*,u8*,u32))(**(void***)h))(h,d,n);VirtualFree(zb,0,0x8000);return 1;} u32 i=1;
  while(i+2<=n){u32 l=*(unsigned short*)(d+i);i+=2;if(i+l>n){L("vadny balik");break;}
#ifdef TEST_FOTO
    if(l==110&&d[i]==0xEC&&d[i+1]==99){zatez_in(d+i);i+=l;continue;}
#endif
    ((void NTC(*)(void*,u8*,u32))(**(void***)h))(h,d+i,l);i+=l;}if(zb)VirtualFree(zb,0,0x8000);return 1;}
void*tt_rcv,*tt_rcvx;
__attribute__((naked)) static void st_rcv(void){__asm__ volatile("pushal\n pushl %ebp\n call _rcv_c\n addl $4,%esp\n testl %eax,%eax\n popal\n jnz 1f\n jmp *_tt_rcv\n1: jmp *_tt_rcvx\n");}
__attribute__((used)) static void*keepn[]={(void*)rcv_c,(void*)send_c,(void*)srcv_c,&tt_srcv};
/* do logu, kdyby se fronta zase hromadila (hostitel: nejvetsi ze vsech hracu) */
static void q_stat(int remote){static u32 t,mx;static int c;u32 n=GetTickCount(),q=0;if(!net)return;if(remote)q=cl_queue();else{u8*s=nsrv();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);if(s[0xc]&&p)for(p+=4;p<e;p+=4){u32 v=sv_queue(s,p[1]);if(v>q)q=v;}}
  if(q>mx)mx=q;if(n-t<5000)return;t=n;f_stat();if(mx>5&&c++<200)L("sit: ve fronte az %d zprav",mx);mx=0;}
static void net_stat(void){static u32 t,m,p;u32 n=GetTickCount();if(n-t<2000)return;t=n;if(st_pk!=p){L("sit: zprav %d paketu %d bajtu %d chyb %d komprese %d->%d kB",st_msgs,st_pk,st_bytes,st_fail,cz_in>>10,cz_out>>10);p=st_pk;}}
/* FIX 17: DirectPlay obcas prvni pokus odmitne (hostitel zrovna nacita, vic hracu naraz) - zkouset znovu */
/* hra navic povazovala odmitnuti "plno" (0x80158610) za uspech a hrac zustal v menu */
static void*tt_conn; __attribute__((used)) static int conn_try; __attribute__((used)) static u32 cc_go,cc_skip;
__attribute__((used)) static void __cdecl cc_log(u32 hr){L("FIX17 odmitnuto hr=%x",hr);}
__attribute__((naked)) static void st_cc(void){__asm__ volatile("movl 0xc(%eax),%edi\n testl %edi,%edi\n jns 1f\n pushal\n pushl %edi\n call _cc_log\n addl $4,%esp\n popal\n cmpl $0,_conn_try\n je 1f\n jmp *_cc_skip\n1: movl (%ecx),%edx\n jmp *_cc_go\n");}
/* FIX 36: pripojeni na dalku nese na konci dat znacku; dokud hostitel nacita ulozenou hru, odmita je (jinak by spoluhrac predbehl jeho vlastni pripojeni a hra uvazla) */
static volatile int load_wait;static u32 load_wt;static const char mark[8]="C0OPvzd";
__attribute__((used)) static u32 ic_go,ic_no; __attribute__((used)) static int __cdecl ic_c(u32*m){u8*d=(u8*)m[1];u32 n=m[2];if(!d||n<9)return 0;for(int i=0;i<8;i++)if(d[n-8+i]!=(u8)mark[i])return 0;m[2]=n-8;
  if(load_wait&&GetTickCount()-load_wt>120000)load_wait=0;if(load_wait){static int q;if(q++<30)L("FIX36 spoluhrac jeste musi pockat");return 1;}return 0;}
__attribute__((naked)) static void st_ic(void){__asm__ volatile("movl 0x10(%ebp),%ebx\n pushal\n pushl %ebx\n call _ic_c\n addl $4,%esp\n testl %eax,%eax\n popal\n jnz 1f\n xorl %eax,%eax\n jmp *_ic_go\n1: jmp *_ic_no\n");}
static int NTC conn_c(u8*c,const char*host,u32 port,void*x,u32 y){f_drop();int r=0;static u8 mb[600];int mk=host[0]!='l'&&x&&y&&y<590;if(mk){memcpy(mb,x,y);memcpy(mb+y,mark,8);}if(host[0]!='l'){int j=0;while(host[j]&&j<63){conn_host[j]=host[j];j++;}conn_host[j]=0;}for(int i=1;i<=12;i++){conn_try=(reconn||i<12)&&host[0]!='l';r=((int NTC(*)(u8*,const char*,u32,void*,u32))tt_conn)(c,host,port,mk?mb:x,mk?y+8:y);
  if(!r)conn_ok=1;if(!r&&host[0]!='l')f_start();if(!r&&host[0]=='l'&&f_init()){static int on;if(!on){on=1;CreateThread(0,0,(void*)f_srv,0,0,0);}}if(!r||r==2||host[0]=='l')break;if(reconn){conn_try=0;return r;}L("FIX17 pripojeni na %s:%d, pokus %d: chyba %d",host,port,i,r);Sleep(700);}conn_try=0;if(r)L("FIX17 pripojeni se nepovedlo (%d)",r);return r;}
static void net_hooks(void){static const u8 jb=0x72,js=0xeb;
  if(*(u8*)(net+0x2260)!=0x83||*(u8*)(net+0x1a9c)!=0x75||*(u8*)(net+0x2495)!=0x74){L("FIX5 nesedi verze ds2network.dll");return;}
  jmp(net+0x2260,(void*)send_c);{static const u8 q[]={0x8b,0x5d,0x10,0x33,0xc0};int ok=1;for(int i=0;i<5;i++)if(((u8*)net)[0x2ded+i]!=q[i])ok=0;if(ok){ic_go=net+0x2df2;ic_no=net+0x2dc5;jmp(net+0x2ded,(void*)st_ic);}else L("FIX36 nesedi");}{static const u8 c3[]={0x8b,0x4e,0x1c,0x8b,0x5d,0x10};int ok=1;for(int i=0;i<6;i++)if(((u8*)net)[0x30a2+i]!=c3[i])ok=0;if(ok){srx=net+0x3129;tt_srcv=hook(net+0x30a2,(void*)st_srcv,6);}else L("FIX23 nesedi");}patch((void*)(net+0x1a9c),&jb,1);patch((void*)(net+0x2495),&js,1);
  tt_rcvx=(void*)(net+0x15c7);tt_rcv=hook(net+0x15aa,(void*)st_rcv,6);{static const u8 cs[]={0x81,0xec,0x50,1,0,0};int ok=1;for(int i=0;i<6;i++)if(((u8*)net)[0x17c0+i]!=cs[i])ok=0;static const u8 c2[]={0x8b,0x78,0x0c,0x8b,0x11};for(int i=0;i<5;i++)if(((u8*)net)[0x1579+i]!=c2[i])ok=0;if(*(u8*)(net+0x1429)!=0x75)ok=0;
   if(ok){static const u8 js2=0xeb;patch((void*)(net+0x1429),&js2,1);cc_go=net+0x157e;cc_skip=net+0x158c;u8 jb2[5]={0xe9};*(u32*)(jb2+1)=(u32)st_cc-(net+0x1579)-5;patch((void*)(net+0x1579),jb2,5);tt_conn=hook(net+0x17c0,(void*)conn_c,6);}else L("FIX17 nesedi");}{u8*q=(u8*)(net+0x1adc);if(q[0]==0x50&&q[1]==0xff&&q[2]==0x51&&q[3]==0x20&&q[4]==0x85&&q[5]==0xc0){u8 b[6]={0x50,0xe8};*(u32*)(b+2)=(u32)st_clsend-(net+0x1adc)-6;patch(q,b,6);}else{L("FIX41 !! nesedi");}}L("FIX5 sit ok");}
