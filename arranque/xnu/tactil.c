/* PROYECTO JOSH: prueba el tactil de la K10 (Silead GSL, I2C 0, 0x40) sin sistema operativo. Corre en el DA, 32 bits.
   Secuencia del kernel de fabrica (init_chip, reset_chip, startup_chip, report_data_handle). Reinicio = pin 44, 2.8 V = VGP2. */
#include "tactil_base.h"
static int leer(u32 r,u8*d,u32 n){ base(0x3a); R(I2C+0x14)=1; R(I2C+0x6c)=n; R(I2C+0x18)=2; R(I2C)=r; R(I2C+0x24)=1; if(!fin()) return 0; for(u32 i=0;i<n;i++) d[i]=R(I2C); R(I2C+0xc)=0x1f; return 1; }
static int pon(u32 r,u32 v,u32 n){ base(0x28); R(I2C+0x14)=n+1; R(I2C+0x18)=1; R(I2C)=r; while(n--){ R(I2C)=v&255; v>>=8; } R(I2C+0x24)=1; int k=fin(); R(I2C+0xc)=0x1f; return k; }
static void ms(u32 n){ while(n--) espera(1000); }
static u32 RST;
static void reinicio(u32 v){ u32 g=RST/16*16, b=1u<<(RST&15); R(GP+0x400+g+(v?4:8))=b; R(GP+g+4)=b; }
typedef struct { u32 orden,fw,pares,arg, paso,chip,mem,fallas,n; u32 p[10]; u32 bus,rst; } S;
static u32 reinicia(void){ u32 f=!pon(0xe0,0x88,1); ms(20); f+=!pon(0xe4,4,1); ms(10); f+=!pon(0xbc,0,4); ms(10);
  for(int i=0;i<5;i++){ f+=!pon(0xf0,0x01fe0000,4); f+=!pon(0x78,0x80000005,4); ms(5); } ms(50); return f; }
static u32 arranca(void){ u32 f=!pon(0xe0,0,1); ms(10); return f; }
static void luz(u32 v){ u32 o=v?4:8; R(GP+0x420+o)=1<<11; R(GP+0x430+o)=1<<11; R(GP+0x24)=1<<11; R(GP+0x34)=1<<11; }
__attribute__((section(".text.a"),used)) u32 tactil(S*s){
  u32 b=0; I2C=s->bus; RST=s->rst; R(0x10200674)=0; R(0x10200670)=0x201; R(0x10200674)=0; R(INFRA+0x84)=7<<11;
  if(s->orden==1){
    s->paso=s->mem=s->fallas=0; s->chip=0xffffffff; reinicio(0); ms(100); pmicw(0x532,0xe0,0xa0); pmicw(0x50c,0x8000,0x8000); ms(100); reinicio(1); ms(100);
    R(GP+0x38)=1;                                            /* pin 48 (aviso) como entrada */
    if(!leer(0xf0,(u8*)&b,1)) return 0;
    s->paso=1; pon(0xf0,0x12,1); ms(2); b=0; leer(0xf0,(u8*)&b,1); s->mem=b; if(b!=0x12) return 1;
    s->paso=2; u32 f=!pon(0xe0,0x88,1); ms(20); f+=!pon(0x80,3,1); ms(5); f+=!pon(0xe4,4,1); ms(5); f+=!pon(0xe0,0,1); ms(20); f+=reinicia();
    u32*w=(u32*)s->fw; for(u32 i=0;i<s->pares;i++) f+=!pon(w[2*i],w[2*i+1],4);
    f+=arranca(); f+=reinicia(); f+=arranca(); s->fallas=f; s->paso=3;
    ms(200); b=0; leer(0xb0,(u8*)&b,4); s->mem=b; b=0; leer(0xfc,(u8*)&b,4); s->chip=b; return 3;
  }
  if(s->orden==2){                                           /* espera hasta arg ms a que haya dedos */
    for(u32 t=0;t<s->arg;t+=10){ if(!leer(0x80,(u8*)&b,4)){ s->fallas++; ms(10); continue; } u32 n=b&255; if(n>10) n=10;
      if(n){ for(u32 i=0;i<n;i+=2) if(!leer(0x84+4*i,(u8*)&s->p[i],8)) s->fallas++; s->n=n; luz(1); return n; } luz(0); ms(10); }
    s->n=0; return 0; }
  if(s->orden==4){                                           /* quien contesta en este bus; arg = una sola direccion, o 0 = todas. Solo lee */
    s->n=0; for(u32 i=0;i<4;i++) s->p[i]=0;
    for(u32 a=s->arg?s->arg:8;a<(s->arg?s->arg+1:0x78);a++){ base(0x28); R(I2C+4)=a<<1|1; R(I2C+0x14)=1; R(I2C+0x18)=1; R(I2C+0x24)=1;
      if(fin()){ b=R(I2C); s->p[a>>5]|=1u<<(a&31); s->n++; } R(I2C+0xc)=0x1f; }
    return s->n; }
  luz(0); reinicio(0); pmicw(0x50c,0x8000,0); return 9;
}
