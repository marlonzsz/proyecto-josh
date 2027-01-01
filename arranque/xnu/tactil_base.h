typedef unsigned int u32; typedef unsigned char u8;
#define R(a) (*(volatile u32*)(a))
static u32 I2C;
#define INFRA 0x10001000u
#define PW 0x1000D000u
#define GP 0x10005000u
static u32 reloj(void){ u32 l,h; __asm__ volatile("isb\n mrrc p15,0,%0,%1,c14":"=r"(l),"=r"(h)); return l; }
static void espera(u32 us){ u32 a=reloj(), n=us*13; while(reloj()-a<n); }
static int fin(void){ for(u32 i=0;i<3000;i++){ u32 e=R(I2C+0xc)&0x1f; if(e&6){ R(I2C+0xc)=e; R(I2C+0x50)=1; return 0; } if(e&1) return 1; espera(10); } R(I2C+0x50)=1; return 0; }
static void base(u32 ctl){ R(I2C+0x50)=1; R(I2C+0x40)=3; R(I2C+0x54)=0; R(I2C+0x20)=0x710; R(I2C+0x48)=0; R(I2C+0x1c)=2; R(I2C+0x28)=0x8001;
  R(I2C+0x10)=ctl; R(I2C+0xc)=0x1f; R(I2C+0x38)=1; R(I2C+4)=0x40<<1; }
static int pmic(u32 r){ for(int i=0;i<200;i++){ u32 f=R(PW+0xa4)>>16&7; if(f==6) R(PW+0xa8)=1; else if(!f) break; espera(5); } R(PW+0xa0)=r>>1<<16;
  for(int i=0;i<2000;i++){ u32 e=R(PW+0xa4); if((e>>16&7)==6){ R(PW+0xa8)=1; return e&0xffff; } espera(2); } return -1; }
static void pmicw(u32 r,u32 m,u32 v){ int a=pmic(r); if(a<0) return; R(PW+0xa0)=1u<<31|r>>1<<16|(a&~m&0xffff)|v; for(int i=0;i<2000&&R(PW+0xa4)>>16&7;i++) espera(2); }
