/* Mod "obraz" (Hezci obraz): do hotove 3D sceny, tesne pred ukazateli, dopocita svetlo.
   Jen obraz na pocitaci hrace, po siti nic; kdyz cokoliv nesedi (ovladac, shader), sam se vypne a hra vypada jako driv.
   Vstup = kopie barvy a hloubky z obrazovky. Pruchody: 1) zastineni koutu + odrazene barevne svetlo (polovicni rozliseni), 2) jeho vyhlazeni podle hloubky,
   3) zare jasnych mist (ctvrtina a sestnactina), 4) slozeni: hrany, ostrost, svetlo zablesku, barvy. */
static u32 ob_cl; /* klient enginu, drzi jmeno mapy */
static int ob_on=1,ob_stav; /* 0 = nepripraveno, 1 = bezi, -1 = nejde */
static float ob_vystrel=-9999;static int ob_dbg;
#define OBF(X) X(void,GenTextures,(int,u32*)) X(void,DeleteTextures,(int,const u32*)) X(void,BindTexture,(u32,u32)) X(void,TexParameteri,(u32,u32,int)) X(void,TexImage2D,(u32,int,int,int,int,int,u32,u32,const void*)) \
 X(void,CopyTexSubImage2D,(u32,int,int,int,int,int,int,int)) X(void,ActiveTexture,(u32)) X(void,GenFramebuffers,(int,u32*)) X(void,DeleteFramebuffers,(int,const u32*)) X(void,BindFramebuffer,(u32,u32)) X(void,FramebufferTexture2D,(u32,u32,u32,u32,int)) X(u32,CheckFramebufferStatus,(u32)) \
 X(u32,CreateShader,(u32)) X(void,ShaderSource,(u32,int,const char*const*,const int*)) X(void,CompileShader,(u32)) X(void,GetShaderiv,(u32,u32,int*)) X(void,GetShaderInfoLog,(u32,int,int*,char*)) X(u32,CreateProgram,(void)) X(void,AttachShader,(u32,u32)) X(void,LinkProgram,(u32)) X(void,GetProgramiv,(u32,u32,int*)) \
 X(void,UseProgram,(u32)) X(int,GetUniformLocation,(u32,const char*)) X(void,Uniform1i,(int,int)) X(void,Uniform1f,(int,float)) X(void,Uniform2f,(int,float,float)) X(void,Uniform4f,(int,float,float,float,float)) X(void,Uniform4fv,(int,int,const float*)) \
 X(void,GetFloatv,(u32,float*)) X(u8,IsEnabled,(u32)) X(void,BlendFunc,(u32,u32)) X(void,DepthFunc,(u32)) X(void,Color4f,(float,float,float,float)) X(void,TexCoord2f,(float,float)) X(void,Vertex4f,(float,float,float,float)) X(void,GetIntegerv,(u32,int*)) X(u32,GetError,(void)) X(void,Viewport,(int,int,int,int)) X(void,Disable,(u32)) X(void,Enable,(u32)) X(void,Begin,(u32)) X(void,End,(void)) X(void,Vertex2f,(float,float)) X(void,DepthMask,(u8)) X(void,ColorMask,(u8,u8,u8,u8))
#define X(r,n,a) static r(SC*g##n)a;
OBF(X)
#undef X
static const char ob_vs[]="#version 120\nvarying vec2 u;void main(){u=gl_Vertex.xy;gl_Position=vec4(gl_Vertex.xy*2.-1.,0.,1.);}";
#define OB_POS OB_POSV("varying vec2 u;")
#define OB_POSV(v) "#version 120\n" v "uniform sampler2D C,D,A,B1,B2;uniform vec4 P;uniform vec2 px;\n" \
 "float lin(vec2 t){return P.w/min(texture2D(D,t).r*2.-1.+P.z,-1e-6);}\n" \
 "vec3 pos(vec2 t){float z=lin(t);return vec3((t*2.-1.)*P.xy*z,-z);}\n" \
 "vec2 sn(vec2 t){return (floor(t/px+.25)+.5)*px;}\n" \
 "vec3 nor2(vec3 p,vec2 u){vec3 r=pos(u+vec2(px.x,0.))-p,l=p-pos(u-vec2(px.x,0.)),t=pos(u+vec2(0.,px.y))-p,b=p-pos(u-vec2(0.,px.y));" \
 "vec3 h=abs(r.z)<abs(l.z)?r:l,v=abs(t.z)<abs(b.z)?t:b;return normalize(cross(h,v)+vec3(0.,0.,1e-6));}vec3 nor(vec3 p){return nor2(p,u);}\n" \
 "float ign(vec2 f){return fract(52.9829189*fract(dot(f,vec2(.06711056,.00583715))));}\n"
/* zastineni: 16 vzorku ve spirale; co je blizko nad povrchem, bere svetlo a naopak na nej odrazi svou barvu */
static const char ob_ao[]=OB_POS
 "void main(){vec2 s0=sn(u);vec3 p=pos(s0);float z=-p.z;if(z>4000.){gl_FragColor=vec4(0.,0.,0.,1.);return;}vec3 n=nor2(p,s0);float a0=ign(gl_FragCoord.xy)*6.2832,s=0.;vec3 gi=vec3(0.);\n"
 "for(int k=0;k<2;k++){float R=k==0?34.:120.;vec2 rs=min(R*.5/(P.xy*z),vec2(.18,.24));float w=0.;\n"
 "for(int i=0;i<8;i++){float f=(float(i)+.5)/8.,a=a0+float(i)*2.39996+float(k)*1.3;vec2 t=sn(s0+vec2(cos(a),sin(a))*rs*sqrt(f));if(t.x<0.||t.y<0.||t.x>1.||t.y>1.)continue;"
 "vec3 v=pos(t)-p;float vv=dot(v,v),f2=max(0.,1.-vv/(R*R)),c=max(0.,dot(v,n)-.6-z*.004)/sqrt(vv+1.);w+=f2*c;gi+=texture2D(C,t).rgb*f2*c;}\n"
 "s+=w*(k==0?.21:.18);}\n"
 "gl_FragColor=vec4(gi/8.,clamp(1.-s,0.,1.));}";
static const char ob_bl[]=OB_POS "uniform vec2 d;void main(){float z=lin(sn(u)),w=1.;vec4 s=texture2D(A,u);for(int i=-4;i<=4;i++){if(i==0)continue;vec2 t=u+d*float(i);float q=max(0.,1.-abs(lin(sn(t))-z)/(2.+z*.03));s+=texture2D(A,t)*q;w+=q;}gl_FragColor=s/w;}";
static const char ob_br[]=OB_POS "void main(){vec3 c=vec3(0.);for(int y=0;y<2;y++)for(int x=0;x<2;x++)c+=texture2D(C,u+(vec2(float(x),float(y))*2.-1.)*px).rgb*.25;float m=max(c.r,max(c.g,c.b));gl_FragColor=vec4(c*(.55*smoothstep(.45,1.,m)+.55*smoothstep(.85,1.,m))*mix(1.,.10,smoothstep(2500.,6000.,lin(u))),1.);}";
static const char ob_ga[]=OB_POS "uniform vec2 d;void main(){vec3 c=texture2D(A,u).rgb*.227027;c+=(texture2D(A,u+d*1.384615).rgb+texture2D(A,u-d*1.384615).rgb)*.316216;c+=(texture2D(A,u+d*3.230769).rgb+texture2D(A,u-d*3.230769).rgb)*.070270;gl_FragColor=vec4(c,1.);}";
/* odlesky na podlahach: paprsek od oka odrazeny od vodorovne plochy hleda v hloubce, co by se v ni zrcadlilo */
static const char ob_od[]=OB_POS "uniform vec4 U;void main(){gl_FragColor=vec4(0.);vec2 s0=sn(u);vec3 p=pos(s0);float z=-p.z;if(z<45.||z>1800.)return;vec3 n=nor2(p,s0);float up=dot(n,U.xyz);if(up<.9)return;n=U.xyz;\n"
 "vec3 e=normalize(p),r=reflect(e,n);float fr=1.-max(0.,dot(-e,n)),st=10.+z*.02,j=ign(gl_FragCoord.xy),tt=st*(.4+j),pt=0.;r=normalize(r+vec3(ign(gl_FragCoord.yx+7.)-.5,j-.5,0.)*.035);\n"
 "for(int i=0;i<22;i++){vec3 q=p+n*1.5+r*tt;if(q.z>-4.)return;vec2 t=q.xy/(-q.z*P.xy)*.5+.5;if(t.x<0.||t.y<0.||t.x>1.||t.y>1.)return;float d=-q.z-lin(t);\n"
 "if(d>0.&&d<(tt-pt)*1.6+6.){float a=pt,b=tt;for(int k=0;k<4;k++){float m=(a+b)*.5;q=p+n*1.5+r*m;t=q.xy/(-q.z*P.xy)*.5+.5;if(-q.z-lin(t)>0.)b=m;else a=m;}\n"
 "if(lin(t)<45.)return;vec2 g=smoothstep(vec2(0.),vec2(.12),t)*smoothstep(vec2(0.),vec2(.12),1.-t);gl_FragColor=vec4(texture2D(C,t).rgb,1.)*g.x*g.y*(.22+.78*fr*fr)*smoothstep(.9,.97,up)*smoothstep(1800.,900.,z);return;}\n"
 "pt=tt;tt*=1.22;tt+=st*.35;}}";
static const char ob_fi[]=OB_POS "uniform float T,K;uniform vec4 S;uniform int G;uniform sampler2D R;uniform vec4 Q[6],W[6],BS,BG;uniform int N;uniform sampler2D VO;\n"
 "float lu(vec3 c){return dot(c,vec3(.299,.587,.114));}vec3 cc(vec2 t){return texture2D(C,t).rgb;}\n"
 "void main(){vec3 c=cc(u),nw=cc(u+vec2(-1.,-1.)*px),ne=cc(u+vec2(1.,-1.)*px),sw=cc(u+vec2(-1.,1.)*px),se=cc(u+px);\n"
 /* hrany (FXAA) a jinde naopak lehke doostreni */
 "float a=lu(nw),b=lu(ne),e=lu(sw),f=lu(se),m=lu(c),mi=min(m,min(min(a,b),min(e,f))),ma=max(m,max(max(a,b),max(e,f)));\n"
 "vec2 d=vec2(-((a+b)-(e+f)),(a+e)-(b+f));float rd=max((a+b+e+f)*.03125,.0078125),ri=1./(min(abs(d.x),abs(d.y))+rd);d=clamp(d*ri,-8.,8.)*px;\n"
 "vec3 A1=.5*(cc(u+d*(1./3.-.5))+cc(u+d*(2./3.-.5))),B=A1*.5+.25*(cc(u-d*.5)+cc(u+d*.5));float lb=lu(B);vec3 aa=(lb<mi||lb>ma)?A1:B;\n"
 "float ed=smoothstep(.04,.14,ma-mi);vec3 sh=c+clamp(c-(nw+ne+sw+se)*.25,-.05,.05)*.55;c=mix(max(sh,0.),aa,ed);\n"
 /* zastineni slozit podle hloubky, aby neteklo pres hrany */
 "float z=lin(u);vec4 o=vec4(0.);float w=0.;for(int i=0;i<4;i++){vec2 t=u+(vec2(i==1||i==3?1.:-1.,i>1?1.:-1.))*px;float q=1e-3+max(0.,1.-abs(lin(t)-z)/(2.+z*.02));o+=texture2D(A,t)*q;w+=q;}o/=w;\n"
 "float bz=smoothstep(26.,60.,z)*(1.-smoothstep(1200.,3000.,z)),l=lu(c);o.a=mix(1.,o.a,bz*(1.-.75*smoothstep(.55,.95,l)));o.rgb*=bz;\n"
 "if(G==1){gl_FragColor=vec4(vec3(o.a),1.);return;}if(G==2){gl_FragColor=vec4(o.rgb*3.,1.);return;}if(G==3){gl_FragColor=vec4(nor(pos(u))*.5+.5,1.);return;}if(G==4){gl_FragColor=vec4(vec3(z/800.),1.);return;}\n"
 "vec4 od=K>0.?texture2D(R,u)*K:vec4(0.);od.rgb/=1.+1.8*lu(od.rgb);if(G==6){gl_FragColor=vec4(od.rgb,1.);return;}\n"
 "float l0=l,fl;vec3 al=(c+.03)/(l+.22);c=c*o.a*(1.-od.a*.35)+al*o.rgb*.6;c+=od.rgb*(.35+.65*smoothstep(.02,.4,l));float lf=lu(c);\n"
 /* zablesk vystrelu: opravdove bodove svetlo v miste hlavne */
 "if(S.w>0.&&z<1500.){vec3 p=pos(u),n=nor(p),L=S.xyz-p;float r=length(L),q=max(0.,1.-r/620.);c+=al*vec3(1.,.72,.40)*S.w*q*q*(.25+.75*max(0.,dot(n,L/r)))*smoothstep(8.,40.,z);}\n"
 /* svetla ve scene: cizi vystrely a vybuchy; kratky paprsek ke svetlu hleda, jestli neco nestini */
 "if(N>0&&z<3000.){vec3 p=pos(u),n=nor(p);float j=ign(gl_FragCoord.xy);for(int i=0;i<6;i++){if(i>=N)break;vec3 L=Q[i].xyz-p;float r=length(L);if(r>=Q[i].w)continue;float q=1.-r/Q[i].w,h=1.;\n"
 "for(int k=0;k<9;k++){vec3 t=p+n*2.+L*((float(k)+j)/9.5);if(t.z>-4.)break;vec2 v=t.xy/(-t.z*P.xy)*.5+.5;if(v.x<0.||v.y<0.||v.x>1.||v.y>1.)break;float d=-t.z-lin(v);if(d>4.+z*.006&&d<70.)h-=.28;}\n"
 "c+=al*W[i].rgb*q*q*(.2+.8*max(0.,dot(n,L/max(r,1.))))*max(h,.12)*smoothstep(20.,50.,z);}}\n"
 "fl=max(0.,lu(c)-lf);vec3 vo=texture2D(VO,u).rgb;if(G==7){gl_FragColor=vec4(vo,1.);return;}vo*=.55+.9*smoothstep(.0,.25,l);c=1.-(1.-min(c,1.))*(1.-min(vo,.8));\n"
 "vec3 bl=texture2D(B1,u).rgb*.26+texture2D(B2,u).rgb*.50;bl/=1.+1.2*lu(bl);c=1.-(1.-min(c,1.))*(1.-min(bl,1.));\n"
 "if(G==5){gl_FragColor=vec4(bl,1.);return;}\n"
 /* barvy: jemna krivka, stiny dostudena, svetla dotepla */
 "c=clamp(c,0.,1.);l=lu(c);c*=(1.+.62*exp(-l*3.2));c=c*1.12/(1.+.12*c);l=lu(c);c=mix(vec3(l),c,1.10*BS.w);c*=mix(vec3(1.),BG.rgb,smoothstep(.0,.35,l));c+=BS.rgb*smoothstep(0.,.05,l);c=clamp(c,0.,1.);c=mix(c,c*c*(3.-2.*c),BG.w);c+=mix(vec3(-.004,.000,.010),vec3(.012,.004,-.012),smoothstep(.05,.6,l))*smoothstep(0.,.08,l);\n"
 "l=lu(c);c*=min(1.,(l0+.18*(1.-l0)+fl*1.2)/max(l,1e-3));\n" /* pojistka: krome zablesku nic nesmi byt o moc jasnejsi nez v puvodni hre */
 "vec2 v=(u-.5)*vec2(1.,.85);c*=1.-.30*smoothstep(.12,.62,dot(v,v)*1.6)*(1.-.7*smoothstep(.5,.95,l));\n"
 "float g=fract(sin(dot(gl_FragCoord.xy+T,vec2(12.9898,78.233)))*43758.5453)-.5;c+=g*(.010+.016*(1.-l)*smoothstep(0.,.1,l));gl_FragColor=vec4(clamp(c,0.,1.),1.);}";
/* textury: 0 barva, 1 hloubka, 2/3 zastineni, 4/5 zare 1/4, 6/7 zare 1/16 */
static u32 ob_t[12],ob_f[12],ob_p[7];static int ob_W,ob_H;
static void ob_nejde(const char*c){L("OBRAZ vypnut: %s",c);ob_stav=-1;}
static u32 ob_prog2(const char*vs,const char*fs){u32 p=gCreateProgram();const char*z[2]={vs,fs};for(int i=0;i<2;i++){if(!z[i])continue;u32 s=gCreateShader(i?0x8b30:0x8b31);int ok=0;gShaderSource(s,1,&z[i],0);gCompileShader(s);gGetShaderiv(s,0x8b81,&ok);
   if(!ok){static char b[600];int n=0;gGetShaderInfoLog(s,590,&n,b);L("OBRAZ shader: %s",b);return 0;}gAttachShader(p,s);}int ok=0;gLinkProgram(p);gGetProgramiv(p,0x8b82,&ok);if(!ok)return 0;
  gUseProgram(p);static const char*const n[]={"C","D","A","B1","B2","R","VO"};for(int i=0;i<7;i++)gUniform1i(gGetUniformLocation(p,n[i]),i);return p;}
static u32 ob_prog(const char*fs){return ob_prog2(ob_vs,fs);}
#include "castice.c"
static int ob_init(void){
#define X(r,n,a) if(!(g##n=glp("gl"#n))){ob_nejde("chybi gl"#n);return 0;}
OBF(X)
#undef X
  const char*const s[7]={ob_ao,ob_bl,ob_br,ob_ga,ob_fi,ob_od,lb_fs};for(int i=0;i<7;i++)if(!(ob_p[i]=ob_prog(s[i]))){ob_nejde("shader");return 0;}
  pc_init();gUseProgram(0);ob_stav=1;L("OBRAZ pripraven");return 1;}
static void ob_wh(int i,int*w,int*h){int d=i<2?1:i<4||i>7?2:i<6?4:16;*w=(ob_W+d-1)/d;*h=(ob_H+d-1)/d;}
static int ob_vel(int W,int H_){if(W==ob_W&&H_==ob_H)return 1;if(ob_t[0]){gDeleteTextures(12,ob_t);gDeleteFramebuffers(12,ob_f);}ob_W=W;ob_H=H_;gGenTextures(12,ob_t);gGenFramebuffers(12,ob_f);
  for(int i=0;i<12;i++){int w,h;ob_wh(i,&w,&h);gBindTexture(0xde1,ob_t[i]);int fl=i==1?0x2600:0x2601;gTexParameteri(0xde1,0x2801,fl);gTexParameteri(0xde1,0x2800,fl);gTexParameteri(0xde1,0x2802,0x812f);gTexParameteri(0xde1,0x2803,0x812f);
    if(i==1)gTexImage2D(0xde1,0,0x81a6,w,h,0,0x1902,0x1405,0);else gTexImage2D(0xde1,0,i?0x881a:0x8058,w,h,0,0x1908,i?0x1406:0x1401,0);
    if(i>1){gBindFramebuffer(0x8d40,ob_f[i]);gFramebufferTexture2D(0x8d40,0x8ce0,0xde1,ob_t[i],0);if(gCheckFramebufferStatus(0x8d40)!=0x8cd5){ob_nejde("framebuffer");return 0;}
      /* nova textura ma nahodny obsah; odlesky se v nekterych kapitolach nekresli, ale shader z nich cte -> bez vycisteni obcas cernobily obraz */
      float cb[4];gGetFloatv(0xc22,cb);((void(SC*)(float,float,float,float))glp("glClearColor"))(0,0,0,0);gColorMask(1,1,1,1);gDisable(0xc11);((void(SC*)(u32))glp("glClear"))(0x4000);((void(SC*)(float,float,float,float))glp("glClearColor"))(cb[0],cb[1],cb[2],cb[3]);}}
  L("OBRAZ velikost %d x %d",W,H_);return 1;}
static int ob_u(u32 p,const char*n){return gGetUniformLocation(p,n);}
static void ob_bt(int j,int t){gActiveTexture(0x84c0+j);gBindTexture(0xde1,ob_t[t]);}
static void ob_kresli(void){gBegin(7);gVertex2f(0,0);gVertex2f(1,0);gVertex2f(1,1);gVertex2f(0,1);gEnd();}
/* cil i, program p, vstup A = textura a, posun vyhlazeni */
static void ob_krok(int i,int p,int a,float dx,float dy){int w,h;ob_wh(i,&w,&h);gBindFramebuffer(0x8d40,ob_f[i]);gViewport(0,0,w,h);gUseProgram(ob_p[p]);gUniform2f(ob_u(ob_p[p],"px"),1.f/ob_W,1.f/ob_H);gUniform4f(ob_u(ob_p[p],"P"),1/mP[0],1/mP[5],mP[10],mP[14]);
  if(p==6)lb_uni(ob_p[p]);if(p==5)gUniform4f(ob_u(ob_p[p],"U"),mV[8],mV[9],mV[10],0);if(p==1||p==3)gUniform2f(ob_u(ob_p[p],"d"),dx/w,dy/h);if(p==2)gUniform2f(ob_u(ob_p[p],"px"),1.f/ob_W,1.f/ob_H);ob_bt(2,a);ob_kresli();}
static int ob_ma(void){static int v=-1;if(v<0)v=opt("obraz");return v&&ob_on&&ob_stav>=0;}
/* uvnitr se podlahy leskne; venku je pisek a skala */
static float ob_odlesk(void){if(!ob_cl)return 0;u8*q=(u8*)ob_cl;const char*m=*(u32*)(q+0xec)>=16?*(char**)(q+0xd8):(char*)(q+0xd8);static const char*v[]={"out","tunnels","urban",0};for(int i=0;v[i];i++){int j=0;while(v[i][j]&&m[j]==v[i][j])j++;if(!v[i][j])return i==2?.35f:0;}return .8f;}
/* svetla: hra pri kazdem (znovu)spusteni efektu vola cl_game+28240; efekt zna predlohu (jmeno, vlastni svetlo tvurcu) i polohu ve svete */
static struct{float p[3],c[3],R,t,d;}sv_[6];
static int ob_ma2(const char*a,const char*b){for(;*a;a++){int i=0;while(b[i]&&a[i]==b[i])i++;if(!b[i])return 1;}return 0;}
static void ob_svetlo(const float*p,const float*c,float s,float R,float d){float t=cl_now();int j=0;for(int i=0;i<6;i++){float x=sv_[i].p[0]-p[0],y=sv_[i].p[1]-p[1],z=sv_[i].p[2]-p[2];if(sv_[i].R>0&&x*x+y*y+z*z<50*50&&sv_[i].R<=R){j=i;break;}if(sv_[i].t<sv_[j].t)j=i;}
  for(int i=0;i<3;i++){sv_[j].p[i]=p[i];sv_[j].c[i]=c[i]*s;}sv_[j].R=R;sv_[j].t=t;sv_[j].d=d;}
static void(TC*tt_efk)(u32,u32);
static void __attribute__((fastcall)) efk_c(u32 e,u32 x,u32 on){tt_efk(e,on);if(!(on&255)||!ob_ma())return;u32 t=*(u32*)(e+4);if(!t)return;const char*n=(char*)t;float p[3]={*(float*)(e+0x54),*(float*)(e+0x64),*(float*)(e+0x74)};
#ifdef TEST_FOTO
  {static int c;if(ob_ma2(n,"hit_")&&c++<150)L("EFEKT %s poloha %d %d %d pripojen %x svetlo %d dosah %d trvani %d ms",n,(int)p[0],(int)p[1],(int)p[2],*(u32*)(e+0xa8),*(u32*)(t+0x40)&1,(int)*(float*)(t+0x44),(int)(*(float*)(t+0x48)*1000));}
#endif
  /* zbran jineho hrace: efekt ma jen polohu vuci zbrani, svetlo patri k tomu, kdo ji drzi */
  if(ob_ma2(n,"pfx_shot_")&&!ob_ma2(n,"trace")&&*(u32*)(e+0xa8)){u32 id=*(u32*)(e+0xb0),me=*(u32*)(*(u32*)(cl+0x103fec)+0x664);for(int k=0;k<ntag;k++){int q=(int)(tag[k].zb-id);if(!tag[k].zb||q>4||q<-4)continue;if(tag[k].h==me){ob_vystrel=cl_now();return;}
    u32 h=cl_ent(tag[k].h);if(!h)return;p[0]=*(float*)(h+0x1c4)+*(float*)(h+0x1b8)*48;p[1]=*(float*)(h+0x1d4)+*(float*)(h+0x1c8)*48;p[2]=*(float*)(h+0x1e4)+82;break;}}
  if(p[0]==0&&p[1]==0&&p[2]==0)return;
  if(ak_moz&4&&ob_zac(n,"hit_")){int k=ob_zac(n+4,"metal")||ob_zac(n+4,"fence")||ob_zac(n+4,"turret")||ob_zac(n+4,"sparks")?1:ob_zac(n+4,"wood")?3:ob_zac(n+4,"body")||ob_zac(n+4,"water")?0:2;if(k){static float ut;static int un;float w=cl_now();if(w<ut||w-ut>100){ut=w;un=0;}if(un++<8)uh_zasah(p,k);}}
  if(ob_ma2(n,"pfx_shot_")){if(ob_ma2(n,"trace"))return;float d=0;for(int i=0;i<3;i++){float c=-(mV[4*i]*mV[12]+mV[4*i+1]*mV[13]+mV[4*i+2]*mV[14])-p[i];d+=c*c;}if(d<95*95)return;static const float c[3]={1,.72f,.4f};ob_svetlo(p,c,.95f,520,85);return;}
  if(ob_ma2(n,"pfx_expl")){static float zt,zp[3];float d=0,w=cl_now();for(int i=0;i<3;i++)d+=(p[i]-zp[i])*(p[i]-zp[i]);if(w<zt||w-zt>150||d>40000){zt=w;memcpy(zp,p,12);static const float c[3]={1,.62f,.32f};ob_svetlo(p,c,1.05f,1050,520);uh_vybuch(p);}return;}
  if(!(*(u32*)(t+0x40)&1))return;float R=*(float*)(t+0x44),d=*(float*)(t+0x48);if(R>=400)ob_svetlo(p,(float*)(t+0x4c),2.1f,1050,520);else if(R>=15&&d>0)ob_svetlo(p,(float*)(t+0x4c),.8f,260,130);}
static void ob_cl_hook(void){static const u8 a[]={0x8a,0x44,0x24,4,0x83,0xec,0x0c};if(same(cl+0x28240,a,7))tt_efk=hook(cl+0x28240,(void*)efk_c,7);else L("OBRAZ svetla efektu: jiny kod");}
static void ob_svetla(u32 p){float q[24],w[24];int n=0;float t=cl?cl_now():0;for(int i=0;i<6;i++){if(sv_[i].R<=0)continue;float a=t-sv_[i].t;if(a<0||a>sv_[i].d){sv_[i].R=0;continue;}a=a<25?1:1-(a-25)/(sv_[i].d-25);if(sv_[i].d>300)a*=a;
    for(int r=0;r<3;r++){q[4*n+r]=mV[r]*sv_[i].p[0]+mV[4+r]*sv_[i].p[1]+mV[8+r]*sv_[i].p[2]+mV[12+r];w[4*n+r]=sv_[i].c[r]*a;}q[4*n+3]=sv_[i].R;w[4*n+3]=1;n++;}
  if(n){gUniform4fv(gGetUniformLocation(p,"Q"),n,q);gUniform4fv(gGetUniformLocation(p,"W"),n,w);}gUniform1i(gGetUniformLocation(p,"N"),n);}
/* stav OpenGL uz ulozil a vypnul z_podklad */
static void ob_obraz(int W,int H_){if(!ob_ma())return;int fb=0,pr0=0;if(!ob_stav&&!ob_init())return;if(mP[0]==0||mP[5]==0||mP[14]==0)return;
  while(gGetError());gGetIntegerv(0x8ca6,&fb);gGetIntegerv(0x8b8d,&pr0);gActiveTexture(0x84c0);
  if(ob_vel(W,H_)){gBindFramebuffer(0x8d40,fb);ob_bt(0,0);gCopyTexSubImage2D(0xde1,0,0,0,0,0,W,H_);ob_bt(1,1);gCopyTexSubImage2D(0xde1,0,0,0,0,0,W,H_);
    if(gGetError()){static int n;if(n++<3)L("OBRAZ kopie obrazu selhala");if(n>2)ob_nejde("kopie");}
    else{gDisable(0xbe2);gDisable(0xb71);gDepthMask(0);gColorMask(1,1,1,1);
      ob_krok(2,0,2,0,0);ob_krok(3,1,2,1,0);ob_krok(2,1,3,0,1);float od=ob_odlesk();if(od>0){ob_krok(8,5,2,0,0);ob_krok(9,1,8,1,0);ob_krok(8,1,9,0,1);}
      lb_vyber();ob_krok(10,6,2,0,0);ob_krok(11,1,10,1,0);ob_krok(10,1,11,0,1);
      ob_krok(4,2,2,0,0);ob_krok(5,3,4,1,0);ob_krok(4,3,5,0,1);ob_krok(7,3,4,1,0);ob_krok(6,3,7,0,1);ob_krok(7,3,6,2,0);ob_krok(6,3,7,0,2);
      gBindFramebuffer(0x8d40,fb);gViewport(0,0,W,H_);gColorMask(1,1,1,0);u32 p=ob_p[4];gUseProgram(p);gUniform2f(ob_u(p,"px"),1.f/W,1.f/H_);gUniform4f(ob_u(p,"P"),1/mP[0],1/mP[5],mP[10],mP[14]);
      float s=cl?cl_now()-ob_vystrel:999;s=s>=0&&s<110?(s<25?1:1-(s-25)/85):0;if(ob_dbg==8)s=1;gUniform4f(ob_u(p,"S"),6,-6,-55,s*s*.85f);ob_svetla(p);gUniform1f(ob_u(p,"T"),(float)(GetTickCount()/40%97));gUniform1i(ob_u(p,"G"),ob_dbg);ob_bt(2,2);ob_bt(3,4);ob_bt(4,6);gUniform1f(ob_u(p,"K"),od);ob_bt(5,8);ob_bt(6,10);bv_uni(p);ob_kresli();pm_kresli();
      for(int j=6;j>=0;j--)ob_bt(j,j),gBindTexture(0xde1,0);gEnable(0xbe2);}}
  gBindFramebuffer(0x8d40,fb);gUseProgram(pr0);gActiveTexture(0x84c0);gViewport(0,0,W,H_);{int n=0;while(gGetError())n++;static int lg;if(n&&lg++<3)L("OBRAZ chyba GL");}}
/* ostrejsi textury zesikma: kdyz hra nastavi filtr s mipmapami, pridat anizotropii */
static void(SC*o_tpi)(u32,u32,int);static void SC tpi_c(u32 t,u32 n,int v){o_tpi(t,n,v);static int an=-1;if(n==0x2801&&v==0x2703&&t==0xde1){if(an<0){an=0;if(opt("obraz"))((void(SC*)(u32,int*))GetProcAddress(GetModuleHandleA("opengl32.dll"),"glGetIntegerv"))(0x84ff,&an);if(an>16)an=16;L("OBRAZ anizotropie %d",an);}if(an>1)o_tpi(t,0x84fe,an);}}
/* FIX 43: hra prepocitava kostry (postavy, auta ve scenach) nejvys jednou za 20 ms, dal od kamery az za 30 ms; kamera ale jede kazdy snimek,
   takze auto v uvodni scene a postavy poskakovaly. Podminka "uz ubehla prodleva" (jp) plati vzdy -> kostra se hybe s kazdym snimkem. */
static void ani_set(int on){static const u32 at[]={0xdab2b,0xdac88};for(int i=0;i<2;i++)patch((void*)(rnd+at[i]),on?"\xeb":"\x7a",1);}
static void fix_ani(u32 r){static const u8 s1[]={0xf6,0xc4,5,0x7a,7},s2[]={0xf6,0xc4,5,0x7a,0xb};if(!same(r+0xdab28,s1,5)||!same(r+0xdac85,s2,5)){L("FIX43 nesedi");return;}
#ifdef TEST_FOTO
  H f=CreateFileA("anivyp.txt",0x80000000,7,0,3,0,0);if(f!=(H)-1){L("FIX43 TEST vypnuto");return;}
#endif
  ani_set(1);L("FIX43 plynule animace ok");}
/* FIX 44: draha kamery ve scenach ma jen 10 poloh za vterinu a hra mezi nimi jede rovne -> v kazde poloze trhne. Tady ji vede hladka krivka stejnymi body.
   Klic 0x2c: kvaternion, poloha +10, zorny uhel +1c, cas +20, +28 bit0 = strih (pred nim se drzi predchozi poloha) */
static void*(__attribute__((fastcall))*tt_kam)(u8*,u32,float*,float);
static void* __attribute__((fastcall)) kam_c(u8*c,u32 x,float*o,float t){void*r=tt_kam(c,x,o,t);u8*k0=*(u8**)(c+0x2c),*k1=*(u8**)(c+0x30);if(!k0)return r;int n=(int)(k1-k0)/0x2c,a=0,b=n-1;
#define KF(i) ((float*)(k0+(i)*0x2c))
#define KS(i) (k0[(i)*0x2c+0x28]&1)
  if(n<3||t<=KF(0)[8]||t>=KF(n-1)[8])return r;while(b-a>1){int m=(a+b)/2;if(KF(m)[8]<=t)a=m;else b=m;}float*A=KF(a),*B=KF(b),h=B[8]-A[8];if(KS(b)||h<1||h>400)return r;
  float*P=a>0&&!KS(a)?KF(a-1):0,*N=b+1<n&&!KS(b+1)?KF(b+1):0;if(P&&A[8]-P[8]<1)P=0;if(N&&N[8]-B[8]<1)N=0;float u=(t-A[8])/h,u2=u*u,u3=u2*u,v[8],l=0;
  for(int i=0;i<8;i++){float sa=1,sb=1,sn=1;if(i<4){float d=0,e=0;for(int j=0;j<4;j++)d+=A[j]*B[j];if(d<0)sb=-1;if(P){for(int j=0;j<4;j++)e+=A[j]*P[j];if(e<0)sa=-1;}if(N){e=0;for(int j=0;j<4;j++)e+=B[j]*N[j];sn=e<0?-sb:sb;}}
    float p0=A[i],p1=B[i]*sb,s=(p1-p0)/h,m0=s,m1=s;
    if(P){float hp=A[8]-P[8],sp=(p0-P[i]*sa)/hp;m0=(sp*h+s*hp)/(h+hp);}if(N){float hn=N[8]-B[8],q=(N[i]*sn-p1)/hn;m1=(q*h+s*hn)/(h+hn);}
    v[i]=(2*u3-3*u2+1)*p0+(u3-2*u2+u)*h*m0+(3*u2-2*u3)*p1+(u3-u2)*h*m1;if(i<4)l+=v[i]*v[i];}
  __asm__("fsqrt":"=t"(l):"0"(l));if(!(l>.5f&&l<2))return r;for(int i=0;i<4;i++)o[i]=v[i]/l;for(int i=4;i<8;i++)o[i]=v[i];return r;}
static void fix_kam(u32 r){static const u8 s[]={0xd9,0x44,0x24,8,0x83,0xec,0x54};if(!same(r+0xb430,s,sizeof s)){L("FIX44 nesedi");return;}
#ifdef TEST_FOTO
  H f=CreateFileA("anivyp.txt",0x80000000,7,0,3,0,0);if(f!=(H)-1)return;
#endif
  tt_kam=hook(r+0xb430,(void*)kam_c,7);L("FIX44 hladka kamera ok");}
static void ob_hooks(u32 r){fix_ani(r);fix_kam(r);fix_oblasti(r);pc_hooks(r);o_tpi=*(void**)(r+0x183238);iat(r+0x183238,(void*)tpi_c);}
/* F11 = porovnani s puvodnim obrazem */
static void ob_klavesa(void){static int was;int now=(GetAsyncKeyState(0x7a)&0x8000)!=0;if(now&&!was&&opt("obraz")){u32 pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);if(pid==GetCurrentProcessId()){ob_on=!ob_on;L("OBRAZ %s",ob_on?"zapnut":"vypnut");}}was=now;
#ifdef TEST_FOTO
  {static u32 t;if(GetTickCount()-t>150){t=GetTickCount();char b[4]={0};u32 n=0;H f=CreateFileA("obraz.txt",0x80000000,7,0,3,0,0);if(f!=(H)-1){((int(SC*)(H,void*,u32,u32*,void*))GetProcAddress(GetModuleHandleA("kernel32.dll"),"ReadFile"))(f,b,3,&n,0);((int(SC*)(H))GetProcAddress(GetModuleHandleA("kernel32.dll"),"CloseHandle"))(f);ob_dbg=b[0]>='0'&&b[0]<='9'?b[0]-48:0;ob_on=ob_dbg!=9;}}}
#endif
}
