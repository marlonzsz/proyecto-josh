/* PROYECTO JOSH, paso 5b: 4 nucleos, memoria virtual, caches y nivel EL1. */
typedef unsigned u32; typedef unsigned long long u64; typedef unsigned char u8;
#include "letra.h"
#define FB   0x90000000ull   /* pantalla, sin cache */
#define ORI  0x91000000ull   /* Josh, cada linea dos veces seguidas */
#define TRAS 0x92000000ull   /* donde se arma cada franja antes de mostrarla */
#define LIN 2400
#define AF 320
#define HZ 13000000ull
#define DUR 12000
#define ORD ((volatile u32*)0x94801800ull)
#define T0  (*(volatile u64*)0x94801808ull)
#define N(n) ((volatile u32*)(0x94801000ull+(n)*0x100))
/* zona con cache, compartida por los 4 */
#define CANDADO ((volatile u32*)0x94680000ull)
#define LISTOS  ((volatile u32*)0x94680040ull)
#define CUENTA  ((volatile u32*)0x94680080ull)
#define VECES 100000
#define LEE(r) ({u64 v;__asm__ volatile("mrs %0," r:"=r"(v));v;})
#define ESC(r,x) __asm__ volatile("msr " r ",%0"::"r"((u64)(x)))
static u64 reloj(void){ __asm__ volatile("isb"); return LEE("cntpct_el0"); }
static void barre(void){ __asm__ volatile("dsb sy"); }
static const u32 COL[4]={0xff3b30,0xffcc00,0x34c759,0x5ac8fa};
static void caja(u64 b,u32 x,u32 y,u32 w,u32 h,u32 c){
  for(u32 j=0;j<h;j++){ volatile u8*p=(volatile u8*)(b+(y+j)*LIN+x*3); for(u32 i=0;i<w;i++){*p++=c;*p++=c>>8;*p++=c>>16;} } }
static u32 letra(u64 b,u32 x,u32 y,char ch,u32 e,u32 c){
  if(ch>='a'&&ch<='z') ch-=32; if(ch<32||ch>95) ch='?';
  for(u32 j=0;j<LH;j++){ u32 m=LETRA[ch-32][j]; for(u32 i=0;i<LW;i++) if(m>>(LW-1-i)&1) caja(b,x+i*e,y+j*e,e,e,c); }
  return x+LW*e; }
static u32 texto(u64 b,u32 x,u32 y,const char*s,u32 e,u32 c){ while(*s) x=letra(b,x,y,*s++,e,c); return x; }
static u32 num(u64 b,u32 x,u32 y,u64 v,u32 e,u32 c){ char t[21]; int i=20; t[20]=0; do{t[--i]='0'+v%10;v/=10;}while(v); return texto(b,x,y,t+i,e,c); }
static void copia(u64 d,u64 s,u32 n){ /* d alineado a 8; n multiplo de 32 */
  for(;n;n-=32) __asm__ volatile("ldp x4,x5,[%1],#16\n ldp x6,x7,[%1],#16\n stp x4,x5,[%0],#16\n stp x6,x7,[%0],#16":"+r"(d),"+r"(s)::"x4","x5","x6","x7","memory"); }
static void franja(u32 n,u32 off){ for(u32 j=0;j<AF;j++) copia(TRAS+(n*AF+j)*LIN,ORI+(u64)(n*AF+j)*LIN*2+off*3,LIN); }
static void muestra(u32 n){ copia(FB+n*AF*LIN,TRAS+n*AF*LIN,AF*LIN); barre(); }
static void marca(u32 n){ u64 b=TRAS+n*AF*LIN; caja(b,0,0,800,4,COL[n]); caja(b,0,4,160,34,0x101018); num(b,texto(b,12,6,"NUCLEO ",1,0xffffff),6,n,1,COL[n]); }

/* ---- EL3, sin cache: prepara todo antes de despertar a nadie ---- */
static void tablas(void){
  volatile u64*l1=(volatile u64*)0x94700000ull,*l2=(volatile u64*)0x94701000ull;
  for(u32 i=0;i<1024;i++) l1[i]=0;
  const u64 DISP=0x0060000000000401ull,NC=0x0060000000000705ull,WB=0x0040000000000709ull; /* bloques */
  l1[0]=DISP; l1[2]=0x94701003ull;
  for(u32 i=0;i<4;i++) l2[128+i]=0x90000000ull+i*0x200000ull|NC;
  for(u32 i=0;i<4;i++) l2[136+i]=0x91000000ull+i*0x200000ull|WB|0x0020000000000000ull;
  for(u32 i=0;i<2;i++) l2[144+i]=0x92000000ull+i*0x200000ull|WB|0x0020000000000000ull;
  l2[162]=0x94400000ull|WB; l2[163]=0x94600000ull|WB|0x0020000000000000ull; l2[164]=0x94800000ull|NC;
  barre();
}
u32 principal(u32 q){
  if(q==0) return 0x64;
  if(q==2){
    tablas();
    for(u32 y=0;y<1280;y++){ volatile u64*s=(volatile u64*)(FB+y*LIN),*d=(volatile u64*)(ORI+(u64)y*LIN*2);
      for(u32 i=0;i<LIN/8;i++){ u64 v=s[i]; d[i]=v; d[i+LIN/8]=v; s[i]=v>>2&0x3f3f3f3f3f3f3f3full; } }
    for(u32 n=0;n<4;n++){ u32 x=num(FB,texto(FB,120,n*AF+130,"NUCLEO ",2,0x808080),n*AF+130,n,2,COL[n]); texto(FB,x,n*AF+130," DORMIDO",2,0x808080); }
    barre(); return 2;
  }
  return 0xffffffff;
}
/* ---- EL1, con memoria virtual y caches ---- */
static u32 megas(void){ /* velocidad del nucleo: ciclos contra el reloj */
  u64 p=LEE("pmcr_el0"); ESC("pmccfiltr_el0",0); ESC("pmcntenset_el0",1u<<31); ESC("pmcr_el0",p|1|64); __asm__ volatile("isb");
  u64 a=reloj(),c=LEE("pmccntr_el0"); while(reloj()-a<HZ/100); u64 b=reloj(),d=LEE("pmccntr_el0");
  return (d-c)*13/(b-a); }
static void despierta(u32 n){
  volatile u32*e=N(n); u32 m=megas(); e[1]=LEE("CurrentEL")>>2&3; e[2]=LEE("sctlr_el1"); e[3]=m;
  franja(n,0); marca(n); u64 b=TRAS+n*AF*LIN;
  caja(b,100,110,600,130,0x101018); caja(b,100,110,600,5,COL[n]);
  num(b,texto(b,190,124,"DESPERTO ",2,0xffffff),124,n,2,COL[n]);
  u32 x=texto(b,190,196,"NIVEL EL",1,0xffffff); x=num(b,x,196,e[1],1,COL[n]); x=texto(b,x,196,"  ",1,0); x=num(b,x,196,m,1,COL[n]); texto(b,x,196," MHZ",1,0xffffff);
  muestra(n); e[0]=2; barre();
}
static u32 suma(volatile u32*p,u32 v){ u32 a,f; do __asm__ volatile("ldaxr %w0,[%2]\n add %w0,%w0,%w3\n stlxr %w1,%w0,[%2]":"=&r"(a),"=&r"(f):"r"(p),"r"(v):"memory"); while(f); return a; }
static u32 toma(void){ u32 a,f,k=0; do{ if(++k>400000000u) return 0; __asm__ volatile("ldaxr %w0,[%2]\n cbnz %w0,1f\n stxr %w1,%w3,[%2]\n b 2f\n1: clrex\n mov %w1,#1\n2:":"=&r"(a),"=&r"(f):"r"(CANDADO),"r"(1):"memory"); }while(f); return 1; }
static void cuenta(u32 n){
  suma(LISTOS,1); u64 a=reloj(); while(*LISTOS<4) if(reloj()-a>HZ) break; /* salen todos a la vez */
  N(n)[4]=*LISTOS; a=reloj();
  for(u32 i=0;i<VECES;i++){ if(!toma()){ N(n)[5]=0xffffffff; return; } *CUENTA=*CUENTA+1; __asm__ volatile("stlr wzr,[%0]"::"r"(CANDADO):"memory"); }
  N(n)[5]=(reloj()-a)/13; /* microsegundos */
  suma(LISTOS+1,1); a=reloj(); while(LISTOS[1]<4) if(reloj()-a>HZ) break;
  N(n)[6]=*CUENTA; N(n)[0]=3; barre();
}
static const int DIR[4]={4,-5,6,-4};
static u32 arma(u32 n,u64 hasta){ /* mueve su franja; cada vez mas lento, hasta que encaja */
  u32 c=0,fin=0;
  while(!fin){ u64 t=(reloj()-T0)/(HZ/1000); if(t>=DUR){t=DUR;fin=1;}
    int r=DUR-(int)t; int d=(int)((long long)DIR[n]*r*r/192000)%800; if(d<0) d+=800;
    franja(n,d); marca(n); muestra(n); c++; if(!fin&&reloj()>hasta) break; }
  N(n)[7]+=c; if(fin) N(n)[0]=4; barre(); return fin; }
u32 kernelito(u32 n,u32 q){
  if(n==0){
    if(q==0x8001){ despierta(0); return 1; }
    if(q==0x8002){ cuenta(0); return *CUENTA; }
    if(q==0x8003){ T0=reloj(); barre(); ORD[0]=2; barre(); return 3; }
    if(q==0x8004) return arma(0,reloj()+HZ*3/2);
    if(q==0xffff) return *(volatile u32*)0x50000000ull; /* error a proposito: memoria sin mapa */
    return 0xffffffff;
  }
  despierta(n); u32 h=0;
  for(;;){ u32 o=ORD[0]; if(o==h){ u64 a=reloj(); while(reloj()-a<1300); continue; } h=o;
    if(o==1) cuenta(n); else if(o==2) arma(n,~0ull); else if(o==3) return 0; else if(o==0xbad) return *(volatile u32*)0x50000000ull; }
}
