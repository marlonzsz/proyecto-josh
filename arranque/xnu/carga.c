/* PROYECTO JOSH: carga la bateria de la K10 sin sistema operativo. Corre en el DA, 32 bits, sin cache ni memoria virtual.
   Valores del kernel de fabrica (charging_hw_init, charging_enable, fan5405_set_oreg): 4.20 V; corriente reducida a mas o menos la mitad.
   Cada 5 s repite la configuracion y le da cuerda al temporizador del cargador. Cada 30 s parpadea la luz: un destello por cada 10 %;
   un destello largo = NO esta cargando. */
typedef unsigned int u32;
#define R(a) (*(volatile u32*)(a))
#define I2C 0x11009000u
#define INFRA 0x10001000u
#define PW 0x1000D000u
#define GP 0x10005000u
static u32 reloj(void){ u32 l,h; __asm__ volatile("isb\n mrrc p15,0,%0,%1,c14":"=r"(l),"=r"(h)); return l; }
static void espera(u32 us){ u32 a=reloj(), n=us*13; while(reloj()-a<n); }
static int fin(void){ for(u32 i=0;i<3000;i++){ u32 e=R(I2C+0xc)&0x1f; if(e&6){ R(I2C+0xc)=e; R(I2C+0x50)=1; return 0; } if(e&1) return 1; espera(10); } R(I2C+0x50)=1; return 0; }
static void base(u32 ctl){ R(I2C+0x50)=1; R(I2C+0x40)=3; R(I2C+0x54)=0; R(I2C+0x20)=0x710; R(I2C+0x48)=0; R(I2C+0x1c)=2; R(I2C+0x28)=0x8001;
  R(I2C+0x10)=ctl; R(I2C+0xc)=0x1f; R(I2C+0x38)=1; R(I2C+4)=0x6a<<1; }
static int lee(u32 r){ base(0x3a); R(I2C+0x14)=1; R(I2C+0x6c)=1; R(I2C+0x18)=2; R(I2C)=r; R(I2C+0x24)=1; if(!fin()) return -1; u32 d=R(I2C)&255; R(I2C+0xc)=0x1f; return d; }
static int pon(u32 r,u32 v){ base(0x28); R(I2C+0x14)=2; R(I2C+0x18)=1; R(I2C)=r; R(I2C)=v; R(I2C+0x24)=1; int k=fin(); R(I2C+0xc)=0x1f; return k; }
static int pmic(u32 r){ for(int i=0;i<200;i++){ u32 f=R(PW+0xa4)>>16&7; if(f==6) R(PW+0xa8)=1; else if(!f) break; espera(5); } R(PW+0xa0)=r>>1<<16;
  for(int i=0;i<2000;i++){ u32 e=R(PW+0xa4); if((e>>16&7)==6){ R(PW+0xa8)=1; return e&0xffff; } espera(2); } return -1; }
static void pmicw(u32 r,u32 m,u32 v){ int a=pmic(r); if(a<0) return; R(PW+0xa0)=1u<<31|r>>1<<16|(a&~m&0xffff)|v; for(int i=0;i<2000&&R(PW+0xa4)>>16&7;i++) espera(2); }
static u32 bateria(void){ u32 t=0,n=0; for(int k=0;k<4;k++){ pmicw(0x758,0x10,0x10); int l=pmic(0x76e)&0x1ff; pmicw(0x76e,0x1ff,l&~128); pmicw(0x76e,0x1ff,l|128); espera(1000);
    for(int i=0;i<50;i++){ int v=pmic(0x714); if(v>=0&&v&0x8000){ t+=v&0x7fff; n++; break; } espera(1000); } } return n? t/n*225/1024:0; }   /* x4 x1800/32768 */
static void luz(u32 v){ u32 o=v?4:8; R(GP+0x420+o)=1<<11; R(GP+0x430+o)=1<<11; R(GP+0x24)=1<<11; R(GP+0x34)=1<<11; }      /* pines 43 y 59 */
static const unsigned short T[9]={3560,3650,3710,3750,3790,3840,3910,4000,4100};
static u32 quita,pared;
static void duerme(u32 ms){ for(u32 i=0;i<ms;i+=50){ int c=pmic(0); if(c>=0){ if(!(c>>5&1)) quita=1; else if(quita) pared=1; } espera(50000); } }   /* nota el cambio al cargador de pared */
typedef struct { u32 pared,vueltas,mv,estado,cable; } S;
__attribute__((section(".text.a"),used)) u32 carga(S*s){
  R(0x10200674)=0; R(0x10200670)=0x201; R(0x10200674)=0; R(INFRA+0x84)=7<<11;
  u32 n=0, tope=s->vueltas; pared=s->pared; quita=0;
  for(;;n++){
    int c=pmic(0), cable=c>=0&&c>>5&1;
    if(!cable) quita=1; else if(quita) pared=1;                /* se paso de la PC al cargador de pared */
    int e=-1;
    if(cable){ pon(6,0x70); pon(1,pared?0xf8:0x78); pon(5,3); pon(2,0x8e); pon(4,pared?0x52:0x32); pon(0,0xc0); espera(200000); e=lee(0); }
    u32 mv=bateria(); s->mv=mv; s->estado=e; s->cable=cable|pared<<1;
    if(tope&&n+1>=tope) return mv;
    if(n%6==0){
      u32 st=e>>4&3;
      if(!cable||e<0||st==0||st==3){ luz(1); duerme(2500); luz(0); }
      else { u32 k=1; for(int i=0;i<9;i++) k+=mv>T[i]; if(st==2) k=10; while(k--){ luz(1); duerme(250); luz(0); duerme(350); } }
    }
    duerme(5000);
  }
}
