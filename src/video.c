/* FIX 9: videa (cutsceny) - vlastni MJPEG dekoder misto kodeku Indeo 5, ktery Wine ani nove Windows nemaji */
#include <stddef.h>
typedef unsigned int u32; typedef unsigned char u8;
#define SC __stdcall
#define WI __declspec(dllimport)
WI void*SC GetProcessHeap(void); WI u32 SC GetTickCount(void); WI void*SC HeapAlloc(void*,u32,u32); WI void*SC HeapReAlloc(void*,u32,void*,u32); WI int SC HeapFree(void*,u32,void*);
WI void*SC GetProcAddress(void*,const char*); WI void*SC GetModuleHandleA(const char*);
static void*al(u32 n){return HeapAlloc(GetProcessHeap(),0,n);} static void fr(void*p){if(p)HeapFree(GetProcessHeap(),0,p);}
static void*re(void*p,u32 n){return p?HeapReAlloc(GetProcessHeap(),0,p,n):al(n);}
int abs(int x){return x<0?-x:x;}
#define STBI_MALLOC(n) al(n)
#define STBI_FREE(p) fr(p)
#define STBI_REALLOC(p,n) re(p,n)
#define STBI_ASSERT(x) ((void)0)
#define STBI_NO_STDIO
#define STBI_ONLY_JPEG
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_FAILURE_STRINGS
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define MAGIC 0x4d4a5047
typedef struct{u32 magic;void*st;int w,h,last;u8*raw;u32 cap;u8*dib;}V;
static int(SC*rd)(void*,int,int,void*,int,int*,int*); static int(SC*fmt)(void*,int,void*,int*);
static void*(SC*o_open)(void*,void*); static void*(SC*o_get)(void*,int); static int(SC*o_close)(void*);
static int(SC*len)(void*); static void(*lg)(const char*,...);
static void*SC v_open(void*st,void*want){u8 f[256];int n=sizeof f;
  if(fmt(st,0,f,&n)||*(u32*)(f+16)!=0x47504a4d)return o_open(st,want);
  /* uvodni logo (512x512, 412 snimku) preskocit: po jeho konci by hra prekryla cutscenu hlavnim menu */
  if(*(int*)(f+4)==512&&len&&len(st)==412){lg("video: logo preskoceno");return 0;}
  V*v=al(sizeof*v);if(!v)return 0;v->magic=MAGIC;v->st=st;v->w=*(int*)(f+4);v->h=*(int*)(f+8);v->last=-1;v->raw=0;v->cap=0;
  u32 row=(v->w*3+3)&~3u;v->dib=al(40+row*v->h);if(!v->dib){fr(v);return 0;}u32*h=(u32*)v->dib;for(int i=0;i<10;i++)h[i]=0;
  h[0]=40;h[1]=v->w;h[2]=v->h;h[3]=1|24<<16;h[5]=row*v->h;for(u32 i=0;i<row*v->h;i++)v->dib[40+i]=0;lg("video: MJPEG %dx%d",v->w,v->h);return v;}
static void*SC v_get(V*v,int pos){if(!v)return 0;if(v->magic!=MAGIC)return o_get(v,pos);if(pos==v->last)return v->dib;
  int n=0,s=0;if(rd(v->st,pos,1,0,0,&n,&s)||n<=0)return v->last<0?0:v->dib;
  if((u32)n>v->cap){fr(v->raw);v->cap=n+n/2;v->raw=al(v->cap);if(!v->raw){v->cap=0;return 0;}}
  if(rd(v->st,pos,1,v->raw,v->cap,&n,&s))return v->dib;
  int w,h,c;u8*p=stbi_load_from_memory(v->raw,n,&w,&h,&c,3);if(!p)return v->dib;
  if(w==v->w&&h==v->h){u32 row=(w*3+3)&~3u;for(int y=0;y<h;y++){u8*d=v->dib+40+(h-1-y)*row,*q=p+y*w*3;for(int x=0;x<w;x++,d+=3,q+=3){d[0]=q[2];d[1]=q[1];d[2]=q[0];}}v->last=pos;}
  {static int c;static u32 t0;u32 t=GetTickCount();c++;if(v->w==720&&t-t0>1000){u32 h=0;for(u32 i=40;i<40+v->w*v->h*3;i+=97)h=h*31+v->dib[i];lg("video %x snimek %d dekodovano %d hash %x",v,pos,c,h);t0=t;c=0;}}
  fr(p);return v->dib;}
static int SC v_close(V*v){if(!v)return 0;if(v->magic!=MAGIC)return o_close(v);v->magic=0;fr(v->raw);fr(v->dib);fr(v);return 0;}
void video_hooks(u32 r,void(*j)(u32,void*),void*log){void*a=GetModuleHandleA("avifil32.dll");lg=log;if(!a){lg("video: chybi avifil32");return;}
  rd=GetProcAddress(a,"AVIStreamRead");len=GetProcAddress(a,"AVIStreamLength");fmt=GetProcAddress(a,"AVIStreamReadFormat");o_open=GetProcAddress(a,"AVIStreamGetFrameOpen");o_get=GetProcAddress(a,"AVIStreamGetFrame");o_close=GetProcAddress(a,"AVIStreamGetFrameClose");
  j(r+0xf6b0e,(void*)v_open);j(r+0xf6afc,(void*)v_get);j(r+0xf6af6,(void*)v_close);lg("FIX9 video ok");}
