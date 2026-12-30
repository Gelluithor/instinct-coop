/* Poza cizi postavy pri skoku stranou: render pocita kosti po jedne (ds2render+0xd8170) od korene k potomkum, uprava kosti se tedy prenese dal i na zbran v ruce. */
static u32 lrd;
static u32 let_kostra(u32 e){u32 q=((u32 TC(*)(u32,u32))VT(e+0x318,0x14))(e+0x318,0);if(!q)return 0;u32 m=*(u32*)(q+0x24);if(!m)return 0;u32 r=(u32)GetModuleHandleA("ds2render.dll");lrd=r;
  if(*(u32*)m!=r+0x18f470)return 0;u32 s=*(u32*)(m+0x170);return s&&*(u32*)s==r+0x19023c?s:0;}
#ifdef TEST_FOTO
static void let_vypis(u32 e){static u32 t;static int nn;if(nn>1||GetTickCount()-t<5000)return;t=GetTickCount();u32 s=let_kostra(e);if(!s){L("LET bez kostry");return;}nn++;u32 sk=*(u32*)(s+0x3c),b=*(u32*)(sk+0x34);int n=*(unsigned short*)(sk+0x44);
  L("LET entita %d %d %d osy %d %d %d / %d %d %d kosti %d",(int)*(float*)(e+0x1c4),(int)*(float*)(e+0x1d4),(int)*(float*)(e+0x1e4),(int)(*(float*)(e+0x1b8)*100),(int)(*(float*)(e+0x1c8)*100),(int)(*(float*)(e+0x1d8)*100),(int)(*(float*)(e+0x1bc)*100),(int)(*(float*)(e+0x1cc)*100),(int)(*(float*)(e+0x1dc)*100),n);
  for(int i=0;i<n;i++){float*m=(float*)(*(u32*)(s+0x5c)+i*64);u32 nm=*(u32*)(b+i*0xd0+0xc0);L("KOST %d rodic %d %s poloha %d %d %d osax %d %d %d",i,*(short*)(b+i*0xd0+0xca),nm?(char*)(nm+0x14):"?",(int)m[3],(int)m[7],(int)m[11],(int)(m[0]*100),(int)(m[4]*100),(int)(m[8]*100));}}
#endif
/* stav letu: server posle {EC,16,smer,0,entita}; smer = bity vpred 1, vzad 2, vlevo 4, vpravo 8, skluz 16; 0 = dopad */
#define LET_UHEL 1.36f     /* naklon tela ve vzduchu (rad) */
#define SK_UHEL -.62f     /* zaklon pri skluzu */
#define LET_ZEM 1.48f      /* naklon vleze */
static struct{u32 id,s;float t0,t1,x,y,a,w,z,mx,my;int smer,nova,sk;}lt_[4];
static float l_cos(float a){__asm__("fcos":"+t"(a));return a;}static float l_odm(float a){__asm__("fsqrt":"+t"(a));return a;}
static float l_hl(float x){x=zf(x,0,1);return x*x*(3-2*x);}
static void let_prijem(u32 id,int smer){float t=cl_now();int j=0;for(int i=0;i<4;i++)if(lt_[i].id==id){j=i;goto mam;}if(!smer)return;for(int i=0;i<4;i++)if(!lt_[i].id){j=i;break;}
  mam:if(smer){lt_[j].id=id;lt_[j].s=0;lt_[j].t0=t;lt_[j].t1=0;lt_[j].sk=smer>>4&1;lt_[j].smer=smer&15;lt_[j].nova=1;}else if(lt_[j].t1==0)lt_[j].t1=t;}
static int l_let(LS*l){u32 id=(u32)(long long)lnum(l,1);int sm=(int)lnum(l,2);u8 b[8]={0xEC,16,(u8)sm,0};*(u32*)(b+4)=id;u8*s=nsrv();lk();u32*p=*(u32**)(s+0x1c),*e=*(u32**)(s+0x20);if(s[0xc]&&p)for(p+=4;p<e;p+=4)dpsend(s,p[1],b,8,8);ulk();let_prijem(id,sm);return 0;}
/* m: 3x4 po radcich, sloupce jsou osy kosti; otocit kolem osy (jednotkove) a bodu */
static void l_rot(float*m,const float*a,float u,const float*c){float S=s_sin(u),C=l_cos(u),D=1-C,x=a[0],y=a[1],z=a[2];float R[9]={C+x*x*D,x*y*D-z*S,x*z*D+y*S,y*x*D+z*S,C+y*y*D,y*z*D-x*S,z*x*D-y*S,z*y*D+x*S,C+z*z*D};
  m[3]-=c[0];m[7]-=c[1];m[11]-=c[2];for(int j=0;j<4;j++){float p=m[j],q=m[4+j],r=m[8+j];for(int i=0;i<3;i++)m[4*i+j]=R[3*i]*p+R[3*i+1]*q+R[3*i+2]*r;}m[3]+=c[0];m[7]+=c[1];m[11]+=c[2];}
/* kost (osa x jde podel ni) natocit do smeru d, w = jak moc */
static void l_smer(float*m,const float*d,float w){float n=l_odm(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]),g[3]={d[0]/n,d[1]/n,d[2]/n},x[3]={m[0],m[4],m[8]},k[3]={x[1]*g[2]-x[2]*g[1],x[2]*g[0]-x[0]*g[2],x[0]*g[1]-x[1]*g[0]};
  float s=l_odm(k[0]*k[0]+k[1]*k[1]+k[2]*k[2]),c=x[0]*g[0]+x[1]*g[1]+x[2]*g[2];if(s<.001f)return;float u;__asm__("fpatan":"=t"(u):"0"(c),"u"(s):"st(1)");k[0]/=s;k[1]/=s;k[2]/=s;float o[3]={m[3],m[7],m[11]};l_rot(m,k,u*w,o);}
static void(TC*tt_kost)(u32,u32);
/* postavy maji ruzne kostry, kosti se hledaji podle jmena; role: 1 panev 2 hrudnik 3 hlava 4 klicni kost 5.. stehno L, lytko L, stehno P, lytko P */
static u8 lr[12][128];static u32 lr_sk[12];static u8 lr_ma[12];
/* cizi hrac se vyklani zpoza rohu: panev do strany, nohy zustanou na zemi */
static int ln_kost(u32 s,float*m,int i);static void ln_snimek(u32 me);
static int l_kon(const char*a,const char*b){int n=0,m=0;while(a[n])n++;while(b[m])m++;if(m>n)return 0;for(int i=0;i<m;i++)if(a[n-m+i]!=b[i])return 0;return 1;}
static void let_role(int j,u32 sk){if(lr_sk[j]==sk)return;lr_sk[j]=sk;memset(lr[j],0,128);lr_ma[j]=0;static const struct{const char*n;u8 r;}T[]={{"Spine2",2},{" Head",3},{"L Clavicle",4},{"R Clavicle",4},{"L Thigh",5},{"L Calf",6},{"R Thigh",7},{"R Calf",8}};
  int n=*(unsigned short*)(sk+0x44),c=0;u32 b=*(u32*)(sk+0x34);if(n>128)return;for(int i=0;i<n;i++){u32 nm=*(u32*)(b+i*0xd0+0xc0);if(!nm)continue;const char*q=(char*)(nm+0x14);if(l_kon(q,"Pelvis")){lr[j][i]=1;c++;continue;}
    for(int t=0;t<8;t++)if(l_kon(q,T[t].n)){lr[j][i]=T[t].r;if(T[t].r==2)lr_ma[j]=1;else if(T[t].r!=3)c++;}}
  if(c!=7)memset(lr[j],0,128);L("let: kostra %d kosti, nalezeno %d, hrudnik %d",n,c,lr_ma[j]);}
/* skluz: panev u zeme, trup zakloneny, jedna noha natazena dopredu, druha pokrcena; ruce a hlava zustanou k mireni */
static void sk_kost(int j,float*m,int r){float w=lt_[j].w,u=SK_UHEL*w,fx=lt_[j].mx,fy=lt_[j].my,a[3]={-fy,fx,0},o[3]={m[3],m[7],m[11]};
  if(r==1){l_rot(m,a,u,o);m[11]+=(lt_[j].z-m[11])*w;}else if(r==2)l_rot(m,a,-u*.30f,o);else if(r==3)l_rot(m,a,-u*(lr_ma[j]?.6f:.9f),o);else if(r==4)l_rot(m,a,-u*(lr_ma[j]?.7f:1.f),o);
  else{static const float d[4][3]={{.97f,.12f,.10f},{.98f,.05f,-.16f},{.80f,-.22f,.55f},{.10f,-.05f,-1}};const float*q=d[r-5];float g[3]={fx*q[0]-fy*q[1],fy*q[0]+fx*q[1],q[2]};l_smer(m,g,w);}}
static void let_kost(int j,float*m,int i){int r=lr[j][i];if(!r)return;if(lt_[j].sk){sk_kost(j,m,r);return;}float w=lt_[j].w,u=lt_[j].a*w,a[3]={-lt_[j].my,lt_[j].mx,0};float o[3]={m[3],m[7],m[11]};
  if(r==1){l_rot(m,a,u,o);m[11]+=(lt_[j].z-m[11])*w;}
  else if(r==2)l_rot(m,a,-u*.28f,o);
  else if(r==3)l_rot(m,a,-u*(lr_ma[j]?.45f:.73f),o);
  else if(r==4)l_rot(m,a,-u*(lr_ma[j]?.72f:1.f),o);
  else{static const float d[4][3]={{-.12f,.16f,-1},{-.06f,-.22f,-1},{.12f,-.10f,-1},{.06f,-.55f,-1}};float v[12]={0};const float*q=d[r-5];v[3]=q[0];v[7]=q[1];v[11]=q[2];float nul[3]={0,0,0};l_rot(v,a,u,nul);float g[3]={v[3],v[7],v[11]};l_smer(m,g,w);}}
static void __attribute__((fastcall)) kost_c(u32 s,u32 x,u32 i){tt_kost(s,i);i&=0xffff;if(i<128)ln_kost(s,(float*)(*(u32*)(s+0x5c)+i*64),i);if(i<128)for(int j=0;j<4;j++)if(lt_[j].s==s&&lt_[j].w>.001f){u32 sk=*(u32*)(s+0x3c);if(lr_sk[j]==sk){float*m=(float*)(*(u32*)(s+0x5c)+i*64);let_kost(j,m,i);
#ifdef TEST_FOTO
  {static int nk,nz;nk++;for(int c=0;c<3;c++){float q=m[c]*m[c]+m[4+c]*m[4+c]+m[8+c]*m[8+c];if(!(q>.8f&&q<1.25f)&&nz++<20)L("LET VADNA KOST %d osa %d delka %d",i,c,(int)(q*100));}for(int c=3;c<12;c+=4)if(!(m[c]>-250&&m[c]<250)&&nz++<20)L("LET VADNA KOST %d poloha %d",i,(int)m[c]);if(nk%20000==0)L("LET kontrola: %d kosti, vadnych %d",nk,nz);}
#endif
  }return;}}
static void let_hook(void){static int d;u32 r=(u32)GetModuleHandleA("ds2render.dll");if(d||!r)return;d=1;static const u8 q[]={0x81,0xec,0xe8,0,0,0,0x53,0x55};if(!same(r+0xd8170,q,8)){L("let: kosti nesedi");return;}tt_kost=hook(r+0xd8170,(void*)kost_c,6);L("let: kosti ok");}
static void let_snimek(void){if(!cl)return;let_hook();float t=cl_now();u32 g=*(u32*)(cl+0x103fec),me=g?*(u32*)(g+0x664):0;
#ifdef TEST_FOTO
  for(int i=0;i<ntag;i++)if(tag[i].h!=me){u32 e=cl_ent(tag[i].h);if(e)let_vypis(e);}
#endif
  ln_snimek(me);
  for(int j=0;j<4;j++)if(lt_[j].id){u32 e=lt_[j].id==me?0:cl_ent(lt_[j].id);lt_[j].s=0;float v=t-lt_[j].t0;if(!lt_[j].t1&&v>1600)lt_[j].t1=t;float q=lt_[j].t1?t-lt_[j].t1:0;if(!e||v<-50||q>760||q<0){lt_[j].id=0;continue;}
    float X[2]={*(float*)(e+0x1b8),*(float*)(e+0x1c8)},Y[2]={*(float*)(e+0x1bc),*(float*)(e+0x1cc)};
    if(lt_[j].nova){lt_[j].nova=0;int b=lt_[j].smer;float f=(float)((b&1)-(b>>1&1)),l=(float)((b>>2&1)-(b>>3&1));if(f==0&&l==0)f=1;float n=l_odm(f*f+l*l);f/=n;l/=n;lt_[j].x=X[0]*f+Y[0]*l;lt_[j].y=X[1]*f+Y[1]*l;}
    /* smer letu je dany ve svete, hrac se ve vzduchu muze otacet */
    lt_[j].my=lt_[j].x*X[0]+lt_[j].y*X[1];lt_[j].mx=-(lt_[j].x*Y[0]+lt_[j].y*Y[1]);
    float d=l_hl(q/130);lt_[j].a=LET_UHEL+(LET_ZEM-LET_UHEL)*d;lt_[j].z=62-44*d;lt_[j].w=l_hl(v/190)*(1-l_hl((q-330)/420));if(lt_[j].sk){lt_[j].z=11;lt_[j].w=l_hl(v/150)*(1-l_hl(q/240));}{u32 ks=let_kostra(e);if(ks)let_role(j,*(u32*)(ks+0x3c));lt_[j].s=ks;}
#ifdef TEST_FOTO
    {static float tl;if(t-tl>60||t<tl){tl=t;L("LET stav w %d smer %d %d dopad %d kostra %x",(int)(lt_[j].w*100),(int)(lt_[j].mx*100),(int)(lt_[j].my*100),(int)q,lt_[j].s);}}
#endif
  }}
