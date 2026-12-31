/* PROYECTO JOSH, paso 5d: lo que en Android hacia el TEE. Interrupciones para el kernel y PSCI 0.2/1.0 por SMC. Todo en EL3, sin cache. */
typedef unsigned u32; typedef unsigned long long u64;
#define R(a) (*(volatile u32*)(u64)(a))
#define GUARDA 0xBFF00000u
#define ENTRA  0xBFE10000u
#define CPU ((volatile struct{u64 entrada,contexto;u32 estado,x[11];}*)0xBFF01000ull)   /* 0 apagado, 1 pedido, 2 corriendo */
#ifdef ENSAYO
#define GICD 0x08000000u
#define GICC 0x08010000u
#else
#define GICD 0x10221000u
#define GICC 0x10222000u
#endif
#define SPM 0x10006000u
#define MCU 0x10200000u
#define RGU 0x10007000u
static void barre(void){ __asm__ volatile("dsb sy\nisb"); }
static u64 reloj(void){ u64 v; __asm__ volatile("isb\nmrs %0,cntpct_el0":"=r"(v)); return v; }
static void pausa(u32 us){ u64 a=reloj(); while(reloj()-a<us*13ull); }
static void bits(u32 a,u32 m,u32 v){ R(a)=(R(a)&~m)|v; barre(); }
static void gic_nucleo(void){ R(GICD+0x80)=~0u; for(u32 i=0;i<8;i++) R(GICD+0x400+4*i)=0xa0a0a0a0; R(GICC+4)=0xff; R(GICC)=0x1e2; barre(); }
/* avisos en pantalla, 32 bits por punto, a mano desde EL3 */
#include "letra.h"
#define FB 0xBF000000u
static u32 letra(u32 x,u32 y,char ch,u32 e,u32 c){ if(ch<32||ch>95) ch='?';
  for(u32 j=0;j<LH*e;j++) for(u32 i=0;i<LW*e;i++) R(FB+(y+j)*3200+(x+i)*4)=LETRA[ch-32][j/e]>>(LW-1-i/e)&1?c:0x101018u; return x+LW*e; }
static u32 texto(u32 x,u32 y,const char*s,u32 e,u32 c){ while(*s) x=letra(x,y,*s++,e,c); return x; }
static u32 hexa(u32 x,u32 y,u64 v,u32 c){ for(int i=60;i>=0;i-=4) x=letra(x,y,"0123456789ABCDEF"[v>>i&15],1,c); return x; }
/* error en EL3 con XNU ya al mando: se escribe y se queda ahi */
void informe(u64 vec,u64 esr,u64 elr,u64 far){
  u32 y=1100; texto(0,y,"ERROR FUERA DE XNU. FOTO PARA CLAUDE",1,0xff3b30);
  hexa(texto(0,y+34,"VECTOR ",1,0xffffff),y+34,vec,0xffcc00); hexa(texto(0,y+64,"CAUSA  ",1,0xffffff),y+64,esr,0xffcc00);
  hexa(texto(0,y+94,"LUGAR  ",1,0xffffff),y+94,elr,0xffcc00); hexa(texto(0,y+124,"DATO   ",1,0xffffff),y+124,far,0xffcc00); barre(); }
/* antes del despegue: todas las interrupciones pasan al lado no seguro, apagadas */
void prepara_xnu(void){
  u32 n=(R(GICD+4)&31)+1;
  R(GICD)=0;
  for(u32 i=1;i<n;i++){ R(GICD+0x180+4*i)=~0u; R(GICD+0x280+4*i)=~0u; R(GICD+0x80+4*i)=~0u; }
  for(u32 i=8;i<n*8;i++) R(GICD+0x400+4*i)=0xa0a0a0a0;
  gic_nucleo(); R(GICD)=3; barre();
  CPU[0].estado=2; R(GUARDA+0x48)=1; barre();
  texto(16,20,"DESPEGUE: LE TOCA A XNU",2,0x34c759); barre();
}
volatile void*despierta(u64 n){ gic_nucleo(); CPU[n].estado=2; barre(); return &CPU[n]; }
static long enciende(u32 n){
#ifdef ENSAYO
  R(0x40280000u+4*n)=1; barre(); return 0;
#else
  static const unsigned short C[4]={0,0x218,0x21c,0x220},M[4]={0,0x264,0x26c,0x274}; u32 c=SPM+C[n],m=SPM+M[n],b=1u<<(9+n),k;
  if(R(c)&1) return -4;
  R(MCU+0x38+8*n)=ENTRA; bits(MCU+0x3c,0,0x1000u<<n); R(SPM)=0x0b160001; barre();
  bits(c,0,4); pausa(1); bits(c,0,8);
  for(k=0;!(R(SPM+0x60c)&R(SPM+0x610)&b);k++){ if(k>10000) return -6; pausa(1); }
  bits(c,2,0); bits(m,1,0); for(k=0;R(m)&0x100;k++){ if(k>10000) return -6; pausa(1); }
  pausa(1); bits(c,0,0x40); bits(c,0x20,0); bits(c,0x10,0); bits(c,0,1); return 0;
#endif
}
static void reinicia(void){
#ifdef ENSAYO
  R(GUARDA+0x4c)=0x9e57; barre();
#else
  R(RGU)=0x22000014; R(RGU+8)=0x1971; R(RGU+0x14)=0x1209; barre();
#endif
  for(;;) __asm__ volatile("wfi");
}
long atiende(u64 f,u64 a,u64 b,u64 c){
  u32 id=(u32)f&~0x40000000u; R(GUARDA+0x70)++; R(GUARDA+0x74)=(u32)f; R(GUARDA+0x78)=(u32)a;
  switch(id){
  case 0x84000000: return 0x10000;                         /* version 1.0 */
  case 0x84000003: {                                       /* encender nucleo */
    if((a&~3ull)||a==0) return a?-2:-4;
    if(CPU[a].estado) return CPU[a].estado==2?-4:-5;
    CPU[a].entrada=b; CPU[a].contexto=c; CPU[a].estado=1; barre();
    long r=enciende((u32)a); if(r) CPU[a].estado=0; return r; }
  case 0x84000004: return (a&~3ull)?-2:CPU[a].estado==2?0:CPU[a].estado==1?2:1;
  case 0x84000006: return 2;                               /* sin migracion */
  case 0x84000008: case 0x84000009: reinicia(); return 0;  /* apagar y reiniciar */
  case 0x8400000a: { u32 q=(u32)a&~0x40000000u; return q==0x84000000||q==0x84000003||q==0x84000004||q==0x84000008||q==0x84000009||q==0x8400000a?0:-1; }
  }
  return -1;
}
u32 pedido(u32 q){ return q==0?0x64:0xffffffff; }
