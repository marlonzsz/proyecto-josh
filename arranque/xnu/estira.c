/* PROYECTO JOSH: descomprime un bloque LZ4 dentro de la RAM de la K10. Corre en el DA: 32 bits, sin cache de datos ni memoria virtual,
   asi que todo acceso de 4 bytes va alineado. Devuelve 1 si todo cabe; deja los bytes escritos y su suma en la estructura. */
typedef unsigned int u32; typedef unsigned char u8;
typedef struct { u32 src, n, dst, m, hecho, suma; } T;
#define W(a) (*(volatile u32*)(a))
#define B(a) (*(volatile u8*)(a))
static inline void copia(u32 d, u32 s, u32 n){           /* d y s no se pisan dentro de 4 bytes */
  while(n && (d&3)){ B(d++)=B(s++); n--; }
  if(!(s&3)){ for(;n>=4;n-=4,d+=4,s+=4) W(d)=W(s); }
  else if(n>=8){ u32 k=(s&3)*8; u32 a=s&~3u; u32 v=W(a); for(;n>=8;n-=4,d+=4,s+=4){ a+=4; u32 z=W(a); W(d)=v>>k|z<<(32-k); v=z; } }
  while(n--) B(d++)=B(s++);
}
__attribute__((section(".text.a"),used)) u32 estira(T*t){
  u32 s=t->src, f=s+t->n, d=t->dst, d0=d, g=d+t->m; t->hecho=0;
  while(s<f){
    u32 k=B(s++), l=k>>4, b;
    if(l==15) do{ if(s>=f) return 2; b=B(s++); l+=b; }while(b==255);
    if(l>f-s || l>g-d) return 3;
    copia(d,s,l); d+=l; s+=l;
    if(s==f) break;
    if(f-s<2) return 4;
    u32 o=B(s)|B(s+1)<<8; s+=2; l=(k&15)+4;
    if(l==19) do{ if(s>=f) return 5; b=B(s++); l+=b; }while(b==255);
    if(!o || o>d-d0 || l>g-d) return 6;
    if(o>=4) copia(d,d-o,l);
    else if(o==1 && l>=8){ u32 v=B(d-1); v|=v<<8; v|=v<<16; while(d&3){ B(d++)=v; l--; } for(;l>=4;l-=4,d+=4) W(d)=v; while(l--) B(d++)=v; l=0; continue; }
    else { for(u32 i=0;i<l;i++) B(d+i)=B(d+i-o); }
    d+=l;
  }
  __asm__ volatile("dsb");
  u32 x=0, p=d0; for(;p+4<=d;p+=4) x+=W(p);
  t->hecho=d-d0; t->suma=x; __asm__ volatile("dsb"); return d==g;
}
