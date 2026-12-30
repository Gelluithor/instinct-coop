/* FIX 36: nacteni ulozene hry ve vice hracich. Hostitel hru nacte tak, jak to umi puvodni hra (tim se vsichni odpoji); spoluhraci predem dostanou
   zpravu {EC,8}, sami se odpoji a pripojuji se zpatky, dokud hostitel nenacte. Do nactene hry se vchazi bez restartu kapitoly a kazdy
   dostane svoji ulozenou postavu (jmeno actor_player_pN). */
#ifdef TEST_FOTO
static u32 gfa(const char*n){return ((u32(__stdcall*)(const char*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"GetFileAttributesA"))(n);}
#endif
static void load_begin(void){z_reset();load_t=GetTickCount();load_n=nclients;memset(down,0,sizeof down);resume=1;want_restart=0;load_wait=1;load_wt=load_t;if(nclients<2)return;L("FIX36 nacteni hry s %d hraci",nclients);
#ifdef TEST_FOTO
  if(gfa("bez8.txt")!=0xffffffff){L("TEST bez zpravy o nacitani");return;}
#endif
  ctl_all(8,0);Sleep(250);ctl_all(8,0);Sleep(350);}
static u8*player_act(u8*e){u8*o=e+0x40;u8*a=((u8*TC(*)(void*))VT(o,0x48))(o);return a&&a[0xa34]?a:0;}
/* zaznam hrace v pravidlech hry: {klient, ridici entita, postava, cislo klienta}. Po nacteni se klient paruje podle cisla; ridici entita mezitim
   mohla zaniknout (hra uz bezi) a hra by na ni spadla -> zalozit novou, stejne jako pro noveho hrace. 0 = v ulozene hre nebyl. */
static int ent_alive(u8*x){for(u8*s=*(u8**)(k+0xbab30+0x63b34);s&&x;s=*(u8**)(s+0x48))if(*(u8**)(s+8)==x)return 1;return 0;}
static int saved_slot(u8*rul,u8*c){if(!rul[0xf6])return 0;u32 id=((u32 TC(*)(void*))VT(c,4))(c)&0xffff;
  for(u32*p=*(u32**)(rul+0x128),*e=*(u32**)(rul+0x12c);p&&p<e;p+=4){if(p[3]!=id)continue;if(!((void*TC(*)(void*))SVF(0x33810))(p+2)){L("FIX36 hrac %d nema postavu",id);break;}
    if(!ent_alive((u8*)p[1])){void*gr=*(void**)(sv+0x170030);const char*nm=((const char*TC(*)(void*))VT(c,0))(c);void*n=((void*TC(*)(void*,const char*,const char*))SVF(0x338f0))(gr,(const char*)(sv+0x139424),nm);p[1]=(u32)n;((void TC(*)(void*,void*))SVF(0x33940))(gr,n);L("FIX36 hrac %d: nova ridici entita %x",id,n);}
    return 1;}
  L("FIX36 hrac %d v ulozene hre neni",id);rul[0xf6]=0;return 0;}
/* poskozeni: args utocnik, a2, float dmg...; 1 = zahodit. Spoluhrac nezrani spoluhrace (mod "nezranit"), nepritel vydrzi podle poctu hracu (mod "obtiznost") */
static int team_dmg(u8*me,u32*a){u8*w=(u8*)a[1],*by=w?player_act(w):0;if(me[0xa34]){if(ent_down(*(u32*)(me+4))||ent_chran(*(u32*)(me+4)))return 1;return by&&by!=me&&opt("nezranit");}
  
#ifdef TEST_FOTO
  if(by){static int q;if(q++<40)L("TEST zasah nepritele %d/100, hracu %d, obtiznost %d",(int)(*(float*)&a[3]*100),pl_count(),opt("obtiznost"));}
#endif
  if(by&&opt("obtiznost")){int n=pl_count();if(n>1)*(float*)&a[3]=*(float*)&a[3]/(1.f+.5f*(n-1));}return 0;}
