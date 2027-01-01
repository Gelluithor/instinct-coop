/* FIX 45: mapy schovavaji vzdalene casti (AreaHide), kdyz hrac projde spoustecem. Ve hre vic hracu by tak ten, kdo zustal pozadu
   (nebo byl prenesen dopredu), stal v sede prazdnote. Oblast, ve ktere je moje kamera, se proto u me neschova. */
static struct{u32 h;float b[6];u8 chce,je;}oa_[64];static int oa_n;
static u32(SC*tt_oav)(float*);static void(SC*tt_oaz)(u32);static void(SC*tt_oas)(u32,u32);
static int oa_najdi(u32 h){for(int i=0;i<oa_n;i++)if(oa_[i].h==h)return i;return -1;}
static u32 SC oav_c(float*b){u32 h=tt_oav(b);if(!h)return h;int i=oa_najdi(h);if(i<0){if(oa_n>=64)return h;i=oa_n++;}oa_[i].h=h;memcpy(oa_[i].b,b,24);oa_[i].chce=oa_[i].je=1;return h;}
static void SC oaz_c(u32 h){int i=oa_najdi(h);if(i>=0)oa_[i]=oa_[--oa_n];tt_oaz(h);}
static int oa_uvnitr(int i,const float*c){for(int j=0;j<3;j++)if(c[j]<oa_[i].b[j]-300||c[j]>oa_[i].b[j+3]+300)return 0;return 1;}
static void oa_kamera(float*c){for(int i=0;i<3;i++)c[i]=-(mV[4*i]*mV[12]+mV[4*i+1]*mV[13]+mV[4*i+2]*mV[14]);}
static void SC oas_c(u32 h,u32 v){int i=oa_najdi(h);v&=255;if(i>=0){float c[3];oa_[i].chce=v!=0;if(!v&&have_cam){oa_kamera(c);if(oa_uvnitr(i,c))v=1;}oa_[i].je=v!=0;}tt_oas(h,v);}
static void oa_snimek(void){if(!oa_n||!have_cam)return;float c[3];oa_kamera(c);for(int i=0;i<oa_n;i++){u8 v=oa_[i].chce||oa_uvnitr(i,c);if(v!=oa_[i].je){oa_[i].je=v;tt_oas(oa_[i].h,v);
#ifdef TEST_FOTO
  L("OBLAST %x %s",oa_[i].h,v?"ukazana":"schovana");
#endif
  }}}
static void fix_oblasti(u32 r){static const u8 a[]={0x8b,0x88,0,1,0,0,0x85,0xc9},b[]={0x8b,0x44,0x24,8,0x8b,0x4c,0x24,4,0x50,0x51};
  if(*(u8*)(r+0x3a180)!=0xa1||!same(r+0x3a185,a,8)||*(u8*)(r+0x3a1b0)!=0xa1||!same(r+0x3a1b5,a,8)||!same(r+0x3a200,b,10)){L("FIX45 nesedi");return;}
  tt_oav=hook(r+0x3a180,(void*)oav_c,5);tt_oaz=hook(r+0x3a1b0,(void*)oaz_c,5);tt_oas=hook(r+0x3a200,(void*)oas_c,8);L("FIX45 oblasti ok");}
