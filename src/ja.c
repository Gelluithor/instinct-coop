/* Japonstina (coop.cfg jazyk=2). Rozhrani hry uvnitr pracuje se sirokymi znaky, ale texty nacita po bajtech: tady se z nich udela UTF-8.
   Pismo hry umi libovolne velkou tabulku ("dimension" v .size); kod znaku -> policko je v gameres/coop_znaky.bin.
   gameres/coop_pismo.bin je pismo pro nas HUD, titulky a jmenovky (jmeno spoluhrace muze byt japonsky i bez japonskeho launcheru). Oboji vyrabi launcher (ja.rs). */
typedef unsigned short u16_;static const u16_ cp50[128];
static int jz_najdi(const u16_*t,int n,u32 c){int a=0,b=n-1;while(a<=b){int m=(a+b)>>1;if(t[m]==c)return m;if(t[m]<c)a=m+1;else b=m-1;}return -1;}
/* ---- pismo HUDu: hlavicka {"JAP1", n, sloupcu, velikost pisma, ucari, policko}, kody, sirky, bitmapa 2048x2048 ---- */
static void(SC*hT)(float,float),(SC*hV)(float,float),(SC*hB)(u32),(SC*hE)(void);
static struct{u32 zn,n,d,em,uc,po;}*jp_;static u16_*jp_k;static u8*jp_w,*jp_b;static u32 jp_tex;
static int jp_mam(void){static int s;if(!s){u32 l=0;u8*b=na_soubor("gameres/coop_pismo.bin",&l);s=2;if(b&&l>24&&*(u32*)b==0x3150414a){u32 n=((u32*)b)[1];if(n&&n<8000&&l==24+n*3+2048*2048){jp_=(void*)b;jp_k=(u16_*)(b+24);jp_w=b+24+n*2;jp_b=jp_w+n;s=1;}}if(s==2)L("PISMO: chybi coop_pismo.bin");}return s==1;}
static int jp_ma(int k){return k>=0x2000&&jp_mam()&&jz_najdi(jp_k,jp_->n,k)>=0;}
static void jp_gl(void){void(SC*tp)(u32,u32,int)=glp("glTexParameteri");void(SC*pi)(u32,int)=glp("glPixelStorei");((void(SC*)(int,u32*))glp("glGenTextures"))(1,&jp_tex);((void(SC*)(u32,u32))glp("glBindTexture"))(0xde1,jp_tex);
  pi(0xcf5,1);pi(0xcf2,0);pi(0xcf3,0);pi(0xcf4,0);tp(0xde1,0x2801,0x2703);tp(0xde1,0x2800,0x2601);tp(0xde1,0x2802,0x812f);tp(0xde1,0x2803,0x812f);tp(0xde1,0x813d,2);tp(0xde1,0x8191,1);
  ((void(SC*)(u32,int,int,int,int,int,u32,u32,const void*))glp("glTexImage2D"))(0xde1,0,0x803c,2048,2048,0,0x1906,0x1401,jp_b);}
/* jeden znak; vel = vyska velkych pismen okolniho textu. Volat mezi hB(7) a hE() s nasi texturou hd_tex */
static float jp_zn(int k,float x,float y,float vel,int kr){if(k==0x3000)return vel*1.3f;if(!jp_mam())return 0;int i=jz_najdi(jp_k,jp_->n,k);if(i<0&&(i=jz_najdi(jp_k,jp_->n,0x25a1))<0)return vel;float m=vel*1.30f/jp_->em;
  if(kr){static void(SC*bt)(u32,u32);if(!bt)bt=glp("glBindTexture");hE();if(!jp_tex)jp_gl();else bt(0xde1,jp_tex);hB(7);float po=jp_->po,u=(i%jp_->d)*po/2048,v=(i/jp_->d)*po/2048,q=po/2048,a=x,b=y+vel*.13f-jp_->uc*m,w=po*m;
    hT(u,v);hV(a,b);hT(u+q,v);hV(a+w,b);hT(u+q,v+q);hV(a+w,b+w);hT(u,v+q);hV(a,b+w);hE();bt(0xde1,hd_tex);hB(7);}return jp_w[i]*m;}
/* jmenovka a napoveda pri vypnutem HUDu: text do bitmapy TW x TH misto pisma Windows; vraci sirku, 0 = neni treba */
static int jp_tag(const u16_*s,int n,u8*a){int j=0;for(int i=0;i<n;i++)j|=s[i]>=0x2e80;if(!j||!jp_mam())return 0;float m=jp_->em/32.f,x=2;memset(a,0,TW*TH);
  for(int i=0;i<n;i++){int g=jz_najdi(jp_k,jp_->n,s[i]==0x3000?' ':s[i]);if(g<0)g=jz_najdi(jp_k,jp_->n,'?');if(g<0)continue;const u8*b=jp_b+(g/jp_->d)*jp_->po*2048+(g%jp_->d)*jp_->po;int w=(int)(jp_->po/m);
    for(int r=0;r<w&&r+4<TH;r++)for(int c=0;c<w&&(int)x+c<TW;c++){float fx=c*m,fy=r*m;int ix=(int)fx,iy=(int)fy;if(ix+1>=(int)jp_->po||iy+1>=(int)jp_->po)continue;fx-=ix;fy-=iy;const u8*q=b+iy*2048+ix;int v=(int)((q[0]*(1-fx)+q[1]*fx)*(1-fy)+(q[2048]*(1-fx)+q[2049]*fx)*fy);u8*o=a+(r+4)*TW+(int)x+c;if(v>*o)*o=v;}
    x+=(s[i]==0x3000?jp_->em:jp_w[g])/m;}return x>TW-6?TW-6:(int)x;}
/* ---- rozhrani hry ---- */
static u32 ju_;static u16_*jk_;static int jk_n;
/* UTF-8 -> siroke znaky; co neni platne UTF-8, bere se jako cp1250. Cte nejvys mx bajtu, pise nejvys on znaku */
static void j_w(const char*s0,int mx,u16_*o,int on){const u8*s=(const u8*)s0;int j=0;for(int i=0;i<mx&&s[i]&&j<on;){u32 c=s[i++];if(c>=128){if(c>=0xc2&&c<0xe0&&i<mx&&(s[i]&0xc0)==0x80)c=(c&31)<<6|(s[i++]&63);else if(c>=0xe0&&c<0xf0&&i+1<mx&&(s[i]&0xc0)==0x80&&(s[i+1]&0xc0)==0x80){c=(c&15)<<12|(s[i]&63)<<6|(s[i+1]&63);i+=2;}else c=cp50[c-128]?cp50[c-128]:'?';}o[j++]=c;}o[j]=0;}
static u16_*j_s2w(const char*s,int n){u16_*o=(u16_*)(ju_+0xecf78);j_w(s?s:"",n<0?0x7fffff:n,o,511);return o;}
static void TC j_ins(u32 t,const char*s,u32 a,u32 b){/* hra sem dava i cely ui_strings.lang najednou */int l=0;while(s[l])l++;u16_*w=VirtualAlloc(0,l*2+2,0x3000,4);if(!w)return;j_w(s,l,w,l);((void TC(*)(u32,const u16_*,u32,u32))(ju_+0x4f6d0))(t,w,a,b);VirtualFree(w,0,0x8000);}
static u32 TC j_str(u32 t){static char b[2100];u32 n=*(u32*)(t+0x18);const u16_*w=*(u32*)(t+0x1c)>=8?*(const u16_**)(t+8):(const u16_*)(t+8);int j=0;for(u32 i=0;i<n&&w[i]&&j<2090;i++){u32 c=w[i];if(c<128)b[j++]=c;else if(c<0x800){b[j++]=0xc0|c>>6;b[j++]=0x80|(c&63);}else{b[j++]=0xe0|c>>12;b[j++]=0x80|(c>>6&63);b[j++]=0x80|(c&63);}}b[j]=0;((u32 TC(*)(u32,const char*,u32))(ju_+0x215b0))(t+0x20,b,j);return t+0x20;}
static u32(TC*tt_jz)(u32,u32),(TC*tt_jf)(u32,const char*,u32);
static u32 TC j_znak(u32 f,u32 c){u32 h=*(u32*)(f+0x24);if(h&&*(u32*)(h+0x28)>256){int i=jz_najdi(jk_,jk_n,c&0xffff);c=i<0?jz_najdi(jk_,jk_n,'?'):i;}return tt_jz(f,c);}
/* policko nasi tabulky je 1/D textury, hra pocita s 1/16: podle toho zvetsit pismo. 16 a 19.33 = velikost policka v bodech rozhrani */
static u32 TC j_pismo(u32 t,const char*n,u32 d){u32 f=tt_jf(t,n,d),h=f?*(u32*)(f+0x24):0,z=h?*(u32*)(h+0x28):0;if(z>256){int D=16;while((u32)(D*D)<z)D++;*(float*)(f+0x20)=D*(ob_ma2(n,"_big")?19.333f:16.f);}return f;}
static void ja_hooks(void){static int d;if(d||jz()!=2)return;ju_=(u32)GetModuleHandleA("ds2ui.dll");if(!ju_)return;d=1;u32 l=0;u8*b=na_soubor("gameres/coop_znaky.bin",&l);if(!b||l<400){L("JAPONSTINA: chybi coop_znaky.bin");return;}
  static const u8 a[]={0x53,0x8b,0x5c,0x24,8,0x85,0xdb},c[]={0x56,0x8b,0x74,0x24,8,0x66,0x0f,0xb6,6},e[]={0x55,0x8b,0xec,0x83,0xec,8,0x83,0x79,0x1c,8},g[]={0x51,0x56,0x8b,0xf1,0x8b,0x46,0x24},p[]={0x6a,0xff,0x68};
  if(!same(ju_+0x4d2c0,a,7)||!same(ju_+0x4f670,c,9)||!same(ju_+0x4da50,e,10)||!same(ju_+0xf4e0,g,7)||!same(ju_+0x4cca0,p,3)){L("JAPONSTINA: jiny kod");return;}
  jk_=(u16_*)b;jk_n=l/2;jmp(ju_+0x4d2c0,(void*)j_s2w);jmp(ju_+0x4f670,(void*)j_ins);jmp(ju_+0x4da50,(void*)j_str);tt_jz=hook(ju_+0xf4e0,(void*)j_znak,7);tt_jf=hook(ju_+0x4cca0,(void*)j_pismo,7);L("JAPONSTINA ok, %d znaku",jk_n);}
