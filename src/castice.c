/* Castice modu "obraz": koure a ohen se u zdi nerezou, kour osvetluji vystrely, k tomu prach ve svetle lamp a zhave uhliky z vybuchu.
   Hra kresli vsechny skupiny castic v jedine fazi (ds2render+36640), kazdou jednim glDrawArrays; po dobu faze misto pevnych funkci bezi nas shader. */
static int ob_ma(void);
static u32 pc_p,pc_b,pm_p2;static int pc_u[8],pc_fz,pc_stare;static u32 pc_sk;
static const char pc_fs[]=OB_POSV("vec2 u;") "uniform float K,T;uniform vec4 F;uniform int M,G;uniform vec4 Q[6],W[6];uniform int N;\n"
 "void main(){vec2 s=gl_FragCoord.xy*px,q=gl_TexCoord[0].xy;u=s;float z=lin(s),zf=P.w/min(gl_FragCoord.z*2.-1.+P.z,-1e-6);vec3 p=vec3((s*2.-1.)*P.xy*zf,-zf);\n"
 "if(G==1&&K>9.)q+=vec2(sin(q.y*8.+T*7.),cos(q.x*7.+T*6.))*.011;\n" /* ohen se vlni */
 "vec4 t=texture2D(C,q),c=M==1?vec4(t.rgb+gl_Color.rgb,t.a*gl_Color.a):t*gl_Color;c.rgb=min(c.rgb,1.);\n"
 "if(F.w>0.)c.rgb=mix(G==1?vec3(0.):F.rgb,c.rgb,clamp(gl_Fog.scale*(gl_Fog.end-gl_FogFragCoord),0.,1.));\n"
 /* prechod u povrchu; castice lezici na zemi nebo zdi (plocha rovnobezna s povrchem) zustane cela */
 "vec3 n=normalize(cross(dFdx(p),dFdy(p))+vec3(0.,0.,1e-7));float f=smoothstep(0.,1.,(z-zf)/K);f=mix(f,1.,smoothstep(.8,.95,abs(dot(n,nor(pos(u))))));if(G!=1)f*=smoothstep(8.,46.,zf);\n"
 "if(G==1||G==4){if(K<9.)c.rgb=c.rgb*1.1+c.rgb*c.rgb*.4;else c.rgb*=vec3(.74,.64,.54);c.rgb*=f;}else if(G==2)c.rgb=mix(vec3(1.),c.rgb,f);else{\n"
 "for(int i=0;i<6;i++){if(i>=N)break;float d=max(0.,1.-length(Q[i].xyz-p)/Q[i].w);c.rgb+=(c.rgb+.05)*W[i].rgb*d*d*1.1;}c.a*=f;}gl_FragColor=c;}";
static const char pm_vs[]="#version 120\nvarying vec4 k;varying vec2 q;void main(){gl_Position=gl_Vertex;k=gl_Color;q=gl_MultiTexCoord0.xy;}";
static const char pm_fs[]="#version 120\nvarying vec4 k;varying vec2 q;void main(){float a=max(0.,1.-dot(q,q));gl_FragColor=vec4(k.rgb*(k.a*a*a),0.);}";
static void pc_init(void){pc_p=ob_prog2(0,pc_fs);if(pc_p){static const char*const n[]={"K","M","G","T","F","px","P"};for(int i=0;i<7;i++)pc_u[i]=gGetUniformLocation(pc_p,n[i]);}pm_p2=ob_prog2(pm_vs,pm_fs);gUseProgram(0);L("CASTICE %d %d",pc_p!=0,pm_p2!=0);}
static void ob_svetla(u32);
static void(SC*o_da)(u32,int,int);
/* zacatek faze: hloubka hotove sceny do textury 1 na jednotce 7 */
static int pc_start(void){if(!ob_ma()||ob_stav!=1||!pc_p||!have_cam||!ob_t[1]||mP[0]==0)return 0;int v[4],a=0,pr=0;gGetIntegerv(0xba2,v);if(v[0]||v[1]||v[2]!=ob_W||v[3]!=ob_H)return 0;gGetIntegerv(0x8b8d,&pr);if(pr)return 0;
  gGetIntegerv(0x84e0,&a);gActiveTexture(0x84c7);gGetIntegerv(0x8069,&pc_stare);gBindTexture(0xde1,ob_t[1]);gCopyTexSubImage2D(0xde1,0,0,0,0,0,ob_W,ob_H);gActiveTexture(a);
  gUseProgram(pc_p);gUniform1i(gGetUniformLocation(pc_p,"D"),7);gUniform2f(pc_u[5],1.f/ob_W,1.f/ob_H);gUniform4f(pc_u[6],1/mP[0],1/mP[5],mP[10],mP[14]);gUniform1f(pc_u[3],(float)((int)cl_now()%60000)*.001f);ob_svetla(pc_p);gUseProgram(0);return 1;}
static void pc_konec(void){int a=0;gGetIntegerv(0x84e0,&a);gActiveTexture(0x84c7);gBindTexture(0xde1,pc_stare);gActiveTexture(a);}
static void SC da_c(u32 m,int f,int n){if(!pc_fz||!pc_sk){o_da(m,f,n);return;}u32 e=pc_sk,r=*(u32*)(rnd+0x1ad0fc);int env=*(int*)(e+0x98),ty=*(int*)(e+0x88),s=*(int*)(r+0x90),d=*(int*)(r+0x94);
  int g=!*(u8*)(r+0x8d)?0:s==1&&d==1?1:s==0x306&&d==0?2:s==0x302&&d==0x303?3:s==0x303&&d==1?4:0;
  if(!g||env>1||(*(u8*)(e+0x1fc)&8)){o_da(m,f,n);return;}
#ifdef TEST_FOTO
  {static int c;if(c++<40)L("CASTICE typ %d env %d michani %d pocet %d",ty,env,g,n/4);if(ob_dbg==7){o_da(m,f,n);return;}}
#endif
  float fc[4]={0,0,0,0};if(gIsEnabled(0xb60)){gGetFloatv(0xb66,fc);fc[3]=1;}
  gUseProgram(pc_p);gUniform1f(pc_u[0],ty==1||ty>=4?5:g==1?22:38);gUniform1i(pc_u[1],env);gUniform1i(pc_u[2],g);gUniform4f(pc_u[4],fc[0],fc[1],fc[2],fc[3]);o_da(m,f,n);gUseProgram(0);}
static void(TC*tt_pcs)(u32);static void __attribute__((fastcall)) pcs_c(u32 e){pc_sk=e;tt_pcs(e);pc_sk=0;}
static void(TC*tt_pcf)(u32);static void __attribute__((fastcall)) pcf_c(u32 e){pc_fz=pc_start();tt_pcf(e);if(pc_fz){pc_fz=0;pc_konec();}}
static void pc_hooks(u32 r){static const u8 a[]={0x81,0xec,0x7c,2,0,0},b[]={0xa1};if(!same(r+0x34280,a,6)||!same(r+0x36640,b,1)){L("CASTICE: jiny kod");return;}
  tt_pcs=hook(r+0x34280,(void*)pcs_c,6);tt_pcf=hook(r+0x36640,(void*)pcf_c,5);o_da=*(void**)(r+0x183364);iat(r+0x183364,(void*)da_c);}
/* ---- lampy v okoli kamery ---- */
static struct{float p[3],w[3],d[3],c[3],R,t,s;}lb_[10];static int lbn;static float km[3];
static int ob_zac(const char*,const char*);
static const char*ob_mapa(void){if(!ob_cl)return"";u8*q=(u8*)ob_cl;const char*m=*(u32*)(q+0xec)>=16?*(char**)(q+0xd8):(char*)(q+0xd8);return ob_zac(m,"preziti_gen")?"gen_room_part_01":m;}
static int ob_zac(const char*m,const char*p){int j=0;while(p[j]&&m[j]==p[j])j++;return !p[j];}
/* lampy z map: gameres/coop_lampy.bin, vyrabi launcher z map ve hre hrace (launcher/src/data.rs) */
typedef struct{int x,y,z;short R;u8 c[3];signed char d[3];u8 t;}Lp;typedef struct{char m[28];short a,n;}Lm;static u8*na_soubor(const char*,u32*);static Lp*lp_;static Lm*lm_;static int lm_n;
static void lp_nacti(void){static int bylo;if(bylo)return;bylo=1;u32 n=0;u8*b=na_soubor("gameres/coop_lampy.bin",&n);if(!b||n<12||*(u32*)b!=0x314d414c){L("LAMPY: chybi coop_lampy.bin");return;}u32 m=*(u32*)(b+4),l=*(u32*)(b+8);if(m>200||l>32000||12+m*sizeof(Lm)+l*sizeof(Lp)>n){L("LAMPY: vadny soubor");return;}
  lm_=(Lm*)(b+12);lp_=(Lp*)(lm_+m);for(u32 i=0;i<m;i++){lm_[i].m[27]=0;if(lm_[i].a<0||lm_[i].n<0||lm_[i].a+lm_[i].n>(int)l)return;}lm_n=m;L("LAMPY: %d map, %d lamp",m,l);}
static void lb_vyber(void){lp_nacti();for(int i=0;i<3;i++)km[i]=-(mV[4*i]*mV[12]+mV[4*i+1]*mV[13]+mV[4*i+2]*mV[14]);lbn=0;const char*m=ob_mapa();int a=0,n=0;for(int i=0;i<lm_n;i++)if(ob_zac(m,lm_[i].m)){a=lm_[i].a;n=lm_[i].n;}
  float dd[10];for(int k=a;k<a+n;k++){float x=lp_[k].x-km[0],y=lp_[k].y-km[1],z=lp_[k].z-km[2],q=x*x+y*y+z*z;if(q>1500.f*1500)continue;
    float ez=mV[2]*x+mV[6]*y+mV[10]*z;if(ez>260)continue; /* cela za kamerou */
    int j=lbn;if(j==10){j=0;for(int i=1;i<10;i++)if(dd[i]>dd[j])j=i;if(dd[j]<=q)continue;}else lbn++;dd[j]=q;
    lb_[j].w[0]=lp_[k].x;lb_[j].w[1]=lp_[k].y;lb_[j].w[2]=lp_[k].z;float R=lp_[k].R*.55f;lb_[j].R=zf(R,110,250);lb_[j].t=lp_[k].t?zf(lp_[k].t*.01f,.15f,.8f):.5f;lb_[j].s=zf((1500.f*1500-q)/(700.f*700),0,1);
    for(int r=0;r<3;r++){lb_[j].p[r]=mV[r]*x+mV[4+r]*y+mV[8+r]*z;lb_[j].d[r]=(mV[r]*lp_[k].d[0]+mV[4+r]*lp_[k].d[1]+mV[8+r]*lp_[k].d[2])*.01f;lb_[j].c[r]=(lp_[k].c[r]*.6f+(lp_[k].c[0]+lp_[k].c[1]+lp_[k].c[2])*(.4f/3))/255.f;}}}
static void lb_uni(u32 p){float a[40],b[40],c[40];for(int i=0;i<lbn;i++){for(int r=0;r<3;r++){a[4*i+r]=lb_[i].p[r];b[4*i+r]=lb_[i].c[r]*lb_[i].s;c[4*i+r]=lb_[i].d[r];}a[4*i+3]=lb_[i].R;b[4*i+3]=0;c[4*i+3]=lb_[i].t;}
  if(lbn){gUniform4fv(gGetUniformLocation(p,"LA"),lbn,a);gUniform4fv(gGetUniformLocation(p,"LB"),lbn,b);gUniform4fv(gGetUniformLocation(p,"LD"),lbn,c);}gUniform1i(gGetUniformLocation(p,"LN"),lbn);
  float v[12];for(int i=0;i<3;i++){for(int r=0;r<3;r++)v[4*i+r]=mV[4*i+r];v[4*i+3]=km[i];}gUniform4fv(gGetUniformLocation(p,"V"),3,v);gUniform1f(gGetUniformLocation(p,"T"),(float)((int)cl_now()%600000)*.001f);}
/* paprsky: pruchod kuzelem svetla podel pohledu az po nejblizsi povrch */
static const char lb_fs[]=OB_POS "uniform vec4 LA[10],LB[10],LD[10],V[3];uniform int LN;uniform float T;\n"
 "float h3(vec3 p){p=fract(p*.3183099+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}float ns(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);"
 "return mix(mix(mix(h3(i),h3(i+vec3(1,0,0)),f.x),mix(h3(i+vec3(0,1,0)),h3(i+vec3(1,1,0)),f.x),f.y),mix(mix(h3(i+vec3(0,0,1)),h3(i+vec3(1,0,1)),f.x),mix(h3(i+vec3(0,1,1)),h3(i+vec3(1,1,1)),f.x),f.y),f.z);}\n"
 "void main(){vec3 e=pos(sn(u));float D=length(e),j=ign(gl_FragCoord.xy);e/=D;vec3 s=vec3(0.);for(int i=0;i<10;i++){if(i>=LN)break;vec3 d=LD[i].xyz;float H=LA[i].w,tg=LD[i].w;vec3 c=LA[i].xyz+d*H*.5;float r=H*(.5+tg*.6),b=dot(c,e),q=r*r-dot(c,c)+b*b;if(q<=0.)continue;q=sqrt(q);\n"
 "float t0=max(b-q,24.),t1=min(b+q,D);if(t1<=t0)continue;float st=(t1-t0)/9.,g=0.;for(int k=0;k<9;k++){vec3 p=e*(t0+st*(float(k)+j)),v=p-LA[i].xyz;float h=dot(v,d),ro=length(v-d*h),w=9.+max(h,0.)*tg;\n"
 "float a=smoothstep(w,w*.45,ro)*smoothstep(-8.,10.,h)*(1.-smoothstep(H*.35,H,h))/(1.+h*.006)+.25*exp(-dot(v,v)/900.);if(a<.004)continue;\n"
 "vec3 x=vec3(dot(V[0].xyz,p)+V[0].w,dot(V[1].xyz,p)+V[1].w,dot(V[2].xyz,p)+V[2].w);g+=a*(.35+1.3*ns(x*.024+vec3(T*.10,T*.05,-T*.04)));}\n"
 "s+=LB[i].rgb*g*st;}gl_FragColor=vec4(s*.0036,1.);}";
/* ---- prach a uhliky ---- */
static struct{float p[3],v[3],z,d;int k;}uh_[260]; /* k: 0 uhlik, 1 jiskra z kovu, 2 ulomek zdi, 3 trisky */static int uhi;static u32 uh_s=7;
static float uh_r(void){uh_s=uh_s*1664525+1013904223;return (float)(uh_s>>16)*(1.f/65536);}
static void uh_vybuch(const float*p){float t=cl_now();for(int i=0;i<46;i++){int j=uhi++%260;uh_[j].k=0;for(int r=0;r<3;r++)uh_[j].p[r]=p[r]+(uh_r()-.5f)*40;uh_[j].v[0]=(uh_r()-.5f)*760;uh_[j].v[1]=(uh_r()-.5f)*760;uh_[j].v[2]=uh_r()*520+40;uh_[j].z=t;uh_[j].d=700+uh_r()*1900;}}
/* zasah do zdi: jiskry nebo ulomky odletuji od zdi, tedy zhruba zpatky ke kamere */
static void uh_zasah(const float*p,int k){float t=cl_now(),s[3]={km[0]-p[0],km[1]-p[1],km[2]-p[2]},l=s[0]*s[0]+s[1]*s[1]+s[2]*s[2];if(l>1800.f*1800.f)return;__asm__("fsqrt":"+t"(l));if(l<1)l=1;int n=k==1?15:10;float v=k==1?330:170;
  for(int i=0;i<n;i++){int j=uhi++%260;float q=.35f+uh_r()*.9f;for(int r=0;r<3;r++){uh_[j].p[r]=p[r]+s[r]/l*2;uh_[j].v[r]=(s[r]/l*.75f+(uh_r()-.5f)*1.5f+(r==2?.35f:0))*v*q;}uh_[j].z=t;uh_[j].d=k==1?160+uh_r()*420:300+uh_r()*450;uh_[j].k=k;}}
static void pm_bod(const float*w,float r,const float*c,float a){float x=w[0]-km[0],y=w[1]-km[1],z=w[2]-km[2],e[3];for(int i=0;i<3;i++)e[i]=mV[i]*x+mV[4+i]*y+mV[8+i]*z;if(e[2]>-14)return;float W=-e[2],X=mP[0]*e[0]+mP[8]*e[2],Y=mP[5]*e[1]+mP[9]*e[2],Zz=mP[10]*e[2]+mP[14];if(X>W*1.1f||X<-W*1.1f||Y>W*1.1f||Y<-W*1.1f)return;
  float m=W*1.1f/(mP[5]*ob_H)*2;if(r<m){a*=r*r/(m*m)*1.6f;if(a>1)a=1;r=m;}float sx=mP[0]*r,sy=mP[5]*r;gColor4f(c[0],c[1],c[2],a);gTexCoord2f(-1,-1);gVertex4f(X-sx,Y-sy,Zz,W);gTexCoord2f(1,-1);gVertex4f(X+sx,Y-sy,Zz,W);gTexCoord2f(1,1);gVertex4f(X+sx,Y+sy,Zz,W);gTexCoord2f(-1,1);gVertex4f(X-sx,Y+sy,Zz,W);}
static void pm_kresli(void){if(!pm_p2)return;float t=cl_now();static float t0;float dt=(t-t0)*.001f;t0=t;dt=zf(dt,0,.05f);gUseProgram(pm_p2);gEnable(0xb71);gDepthFunc(0x203);gDepthMask(0);gEnable(0xbe2);gBlendFunc(1,1);gBegin(7);
  /* prach: zrnka v krychli 520 kolem kamery, viditelna jen ve svetle lampy */
  float cas=(float)((int)t%4000000)*.001f;if(lbn)for(int i=0;i<420;i++){u32 h=i*2654435761u;float w[3];for(int r=0;r<3;r++){h^=h>>15;h*=2246822519u;h^=h>>13;float a=(float)(h&0xffff)*(520.f/65536),v=(float)((h>>16)&255)*(1/255.f)-.5f,x=a+cas*v*(r==2?7:11)-km[r];x-=520*(float)(int)(x/520);if(x<0)x+=520;w[r]=km[r]+x-260;}
    float c[3]={0,0,0};for(int k=0;k<lbn;k++){float x=w[0]-lb_[k].w[0],y=w[1]-lb_[k].w[1],z=lb_[k].w[2]-w[2],q=x*x+y*y,s=20+z*.75f;if(z<-10||z>lb_[k].R*1.3f||q>s*s)continue;float a=(1-q/(s*s))*(1-z/(lb_[k].R*1.3f));for(int r=0;r<3;r++)c[r]+=lb_[k].c[r]*a;}
    if(c[0]+c[1]+c[2]<.03f)continue;for(int r=0;r<3;r++)c[r]=zf(c[r],0,1);pm_bod(w,.5f+(float)(h&3)*.16f,c,.95f);}
  for(int i=0;i<260;i++){if(uh_[i].d<=0)continue;float a=(t-uh_[i].z)/uh_[i].d;if(a<0||a>=1){uh_[i].d=0;continue;}uh_[i].v[2]-=430*dt;for(int r=0;r<3;r++){uh_[i].v[r]*=1-1.5f*dt;uh_[i].p[r]+=uh_[i].v[r]*dt;}int k=uh_[i].k;float c[3]={1,.62f-.3f*a,.24f-.2f*a};if(k==1){c[1]=.86f-.4f*a;c[2]=.55f-.5f*a;}else if(k==2){c[0]=.30f;c[1]=.29f;c[2]=.27f;}else if(k==3){c[0]=.34f;c[1]=.24f;c[2]=.13f;}pm_bod(uh_[i].p,k==1?1.1f-.6f*a:k?1.0f:1.5f-.7f*a,c,1-a*a);}
  gEnd();gDisable(0xb71);gBlendFunc(0x302,0x303);}
/* barvy podle kapitoly: stiny (pricist) + sytost, svetla (nasobit) + kontrast */
static const struct{const char*m;float s[4],g[4];}bv_[]={{"lab_",{-.008f,.003f,.014f,.92f},{.94f,1.01f,1.05f,.28f}},{"out",{.003f,.002f,.000f,.98f},{1.01f,.99f,.97f,.26f}},{"tunnels",{-.002f,.004f,.000f,.86f},{.98f,.99f,1.03f,.30f}},{"urban",{-.004f,.001f,.006f,.94f},{.97f,.99f,1.06f,.28f}},
 {"silo",{-.005f,.004f,.008f,.90f},{.97f,1.01f,1.02f,.28f}},{"final",{.008f,-.001f,-.004f,1.04f},{1.07f,.98f,.90f,.32f}},{"kitchen",{-.002f,.004f,.004f,1.02f},{1.04f,1.02f,.93f,.24f}},{"dark_kitchen",{-.006f,.003f,.012f,.94f},{.98f,1.01f,1.03f,.30f}},{"vivarium",{-.004f,.006f,.000f,1.10f},{.98f,1.04f,.95f,.24f}},
 {"storage",{.002f,.002f,.000f,.98f},{1.05f,1.00f,.92f,.28f}},{"elev",{-.006f,.001f,.012f,.96f},{.97f,1.00f,1.05f,.26f}},{"gen_room",{.004f,.002f,-.002f,1.02f},{1.06f,1.00f,.91f,.26f}},{"dark_genroom",{-.004f,.002f,.010f,.92f},{1.00f,1.00f,1.00f,.32f}},{"level_domnin",{-.004f,.002f,.010f,.98f},{.98f,1.00f,1.04f,.24f}}};
static void bv_uni(u32 p){static const float d0[4]={-.002f,.001f,.006f,1.f},d1[4]={1,1,1,.22f};const float*a=d0,*b=d1;const char*m=ob_mapa();for(int i=0;i<(int)(sizeof(bv_)/sizeof(*bv_));i++)if(ob_zac(m,bv_[i].m)){a=bv_[i].s;b=bv_[i].g;}gUniform4fv(gGetUniformLocation(p,"BS"),1,a);gUniform4fv(gGetUniformLocation(p,"BG"),1,b);}
