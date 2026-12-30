/* Mod "skok": skok stranou jako v Max Payneovi. Klavesa (vychozi V) -> server -> Lua (coop_skok v coop_mody.lua) odrazi hrace ve smeru chuze.
   Fyzika si pri odrazu (Begin_Jump) ulozi smer a rychlost chuze a drzi je az do dopadu, ve vzduchu se tedy da volne otacet a strilet.
   Rychlost chuze se zlomkem presne .3125 je znacka "tohle je skok stranou": nizsi a delsi oblouk nez obycejny vyskok. */
static int sk_vk=0x56;static struct{u32 d,t;}sq[8];
static void sk_zadost(u32 d){u32 n=GetTickCount();int j=0;for(int i=0;i<8;i++){if(sq[i].d==d){j=i;break;}if(!sq[i].d||n-sq[i].t>2000)j=i;}sq[j].d=d;sq[j].t=n;}
/* takticky sprint: dvojite tuknuti pozna pocitac, na kterem hrac tuka (po siti by se obe tuknuti mohla slit), a posle zadost hostiteli */
static struct{u32 d,t;}tq[8];
static void tk_zadost(u32 d){u32 n=GetTickCount();int j=0;for(int i=0;i<8;i++){if(tq[i].d==d){j=i;break;}if(!tq[i].d||n-tq[i].t>2000)j=i;}tq[j].d=d;tq[j].t=n;}
static int l_taktz(LS*l){u32*p=pl_by_id((u32)(long long)lnum(l,1));int v=0;if(p){u8*gr=*(u8**)(sv+0x170030);u32 d=p==*(u32**)(gr+0x528)?1:pl_dpn(p);for(int i=0;i<8;i++)if(tq[i].d==d){v=GetTickCount()-tq[i].t<700;tq[i].d=0;}}lpn(l,v);return 1;}
static void tk_klavesa(void){static int was;static u32 t0;u32 pid=0;int dn=0;if(!sp_vk)return;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid==GetCurrentProcessId()){int a=GetAsyncKeyState(sp_vk);dn=(a&0x8000)!=0;if(a&1&&!was)dn=1;}
  if(dn&&!was){u32 n=GetTickCount();if(n-t0<400&&z_hraje()){if(remote_seen){u8 b[4]={0xEC,17};u32 ds[2]={4,(u32)b},h=0;void**o=*(void***)(ncli()+4);if(o)cl_send(o,ds,1,0,0,&h,8);}else tk_zadost(1);}t0=n;}was=dn;}
static void sk_klavesa(void){static int was;u32 pid=0;int dn=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid==GetCurrentProcessId()){int a=GetAsyncKeyState(sk_vk);dn=(a&0x8000)!=0;if(a&1&&!was)dn=1;}
  if(dn&&!was&&z_hraje()&&!z_leta()){if(remote_seen){u8 b[4]={0xEC,15};u32 ds[2]={4,(u32)b},h=0;void**o=*(void***)(ncli()+4);if(o)cl_send(o,ds,1,0,0,&h,8);}else sk_zadost(1);}was=dn;}
static int l_skok(LS*l){u32*p=pl_by_id((u32)(long long)lnum(l,1));int v=0;if(p){u8*gr=*(u8**)(sv+0x170030);u32 d=p==*(u32**)(gr+0x528)?1:pl_dpn(p);for(int i=0;i<8;i++)if(sq[i].d==d){v=GetTickCount()-sq[i].t<500&&!z_scena&&!waiting&&!z_leta();sq[i].d=0;}}lpn(l,v);return 1;}
/* 1 = nekdo leti, 0 = dopadl; zpomaleni zapnute skokem skonci s dopadem posledniho */
static int l_zpomal(LS*l){int on=(int)lnum(l,1);if(on){if(!z_on)sk_n=0;sk_n++;if(opt("zpomal")&&!z_on&&z_en>=12&&!z_scena&&!waiting){z_on=1;z_skok=1;L("zpomaleni: skok, energie %d",(int)z_en);}}else{if(sk_n>0)sk_n--;if(!sk_n&&z_skok){z_skok=0;z_on=0;}}return 0;}
static void(TC*tt_bj)(u8*);static void __attribute__((fastcall)) bj_c(u8*c){float w=*(float*)(c+0x1b0),*h=(float*)(c+0x1dc),o=*h;if(w-(float)(int)w==.3125f&&w<900.f){*h=64.f;tt_bj(c);*h=o;L("skok stranou: rychlost %d",(int)w);}else tt_bj(c);}
static void sk_hook(void){static int d;u32 p=(u32)GetModuleHandleA("ds2physics.dll");if(d||!p)return;d=1;static const u8 s[]={0x83,0xec,0x14,0x53,0x56,0x57,0x8b,0xf9};if(!same(p+0x12780,s,8)){L("skok: fyzika nesedi");return;}tt_bj=hook(p+0x12780,(void*)bj_c,8);}
