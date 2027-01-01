// SPDX-License-Identifier: BSD-2-Clause-Patent
// Dragon Touch K10: gancho de la placa antes de montar la raiz (CONFIG_XNU_BOARD_INIT=y).
// Arranca el sustituto de AppleKeyStore (KeyStoreProbe.cpp + UniXNU drivers/NativeKeyStoreEvents): sin codigo, nada bloqueado, sin llaves.
#include <IOKit/IOLib.h>
#include <pexpert/pexpert.h>
extern "C" {
void native_keystore_probe(void);
extern volatile uint32_t native_keyevents_stage;
extern volatile int native_keyevents_status;
char boot_progress_ext[8][48];   // filas de diagnostico que escribe KeyStoreProbe.cpp
void unixnu_board_init(void);
}
static void k10_cargador_inicia();
extern "C" void unixnu_board_init(void)
{
  k10_cargador_inicia();
  native_keystore_probe();
  IOLog("k10: llavero sustituto, etapa %u estado 0x%x\n", native_keyevents_stage, (unsigned)native_keyevents_status);
}

// ---- Pantalla -----------------------------------------------------------------------------------------------------------
// El texto del kernel y la imagen de iPadOS comparten el mismo cuadro. El texto sigue hasta que iPadOS entrega una imagen que no
// sea casi negra; desde ahi se calla (k10-texto=1 lo deja siempre). Mientras hay texto se copia el cuadro entero, no solo lo que cambia.
#include <kern/thread.h>
extern "C" {
extern int disableConsoleOutput;                     // osfmk/console/serial_console.c
extern kern_return_t kernel_thread_start(void (*)(void *, wait_result_t), void *, thread_t *);
extern void thread_deallocate(thread_t);
void a04br3_display_report_set(void (*report)(void));  // la llama LegacyDisplayProbe.cpp
void a04br3_input_start(void);                         // el tactil de la K10 viene en otra etapa
bool k10_cuadro(const void *pixels, uint64_t stride, uint32_t width, uint32_t height);
volatile uint32_t k10_cuadros, k10_muestras_con_luz;
}
static volatile bool gTexto = true;
static void (*volatile gInforme)(void);
static void informa(void *, wait_result_t)
{
  for (;;) {
    IOSleep(60000);
    if (!gTexto) break;
    if (gInforme) gInforme();
    IOLog("k10 pantalla: cuadros %u, luz %u de 20000\n", k10_cuadros, k10_muestras_con_luz);
  }
  thread_terminate(current_thread());
}
extern "C" void a04br3_display_report_set(void (*report)(void))
{
  if (gInforme || !report) return;
  gInforme = report;
  thread_t t = nullptr;
  if (kernel_thread_start(informa, nullptr, &t) == KERN_SUCCESS) thread_deallocate(t);
}
extern "C" void a04br3_input_start(void) {}
extern "C" bool k10_cuadro(const void *pixels, uint64_t stride, uint32_t width, uint32_t height)
{
  k10_cuadros = k10_cuadros + 1;
  if (!gTexto) return false;
  uint32_t n = 0;
  for (uint32_t y = 0; y < 100; ++y) {
    const uint32_t *row = reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(pixels) + uint64_t(height) * y / 100 * stride);
    for (uint32_t x = 0; x < 200; ++x) {
      const uint32_t p = row[uint64_t(width) * x / 200];
      if ((p & 0xff) > 24 || (p >> 8 & 0xff) > 24 || (p >> 16 & 0xff) > 24) ++n;
    }
  }
  k10_muestras_con_luz = n;
  unsigned siempre = 0;
  if (n > 100 && !(PE_parse_boot_argn("k10-texto", &siempre, sizeof(siempre)) && siempre == 1)) {
    gTexto = false;
    disableConsoleOutput = 1;
  }
  return true;
}

// ---- Cargador de la bateria ---------------------------------------------------------------------------------------------
// fan5405 o compatible: I2C 2 (0x11009000), direccion 0x6a. Necesita que le den cuerda cada 32 s; sin eso vuelve a sus valores de
// fabrica y deja de cargar. Valores del kernel Android de la K10 (charging_hw_init, charging_enable, fan5405_set_oreg): 4.20 V.
// Por omision pide 500 mA, lo que da una PC; si el cable se quita y se vuelve a poner, supone un cargador de pared.
// k10-carga=0 lo apaga, k10-carga=2 supone pared desde el principio. No vigila la temperatura de la bateria.
extern "C" vm_offset_t ml_io_map(vm_offset_t phys_addr, vm_size_t size);
extern "C" { volatile uint32_t k10_bateria_mv; volatile int k10_cargador_estado = -1; }
namespace {
volatile uint8_t *gBus, *gPw, *gInfra;
inline uint32_t lee32(volatile uint8_t *b, uint32_t o) { const uint32_t v = *reinterpret_cast<volatile uint32_t *>(b + o); __asm__ volatile("dsb sy"); return v; }
inline void pon32(volatile uint8_t *b, uint32_t o, uint32_t v) { __asm__ volatile("dsb sy"); *reinterpret_cast<volatile uint32_t *>(b + o) = v; __asm__ volatile("dsb sy"); }
int pmicEspera(uint32_t fase)
{
  for (int i = 0; i < 2000; ++i) {
    const uint32_t e = lee32(gPw, 0xa4);
    if (((e >> 16) & 7) == fase) return int(e & 0xffff);
    if (!fase && ((e >> 16) & 7) == 6) pon32(gPw, 0xa8, 1);
    IODelay(2);
  }
  return -1;
}
int pmicLee(uint32_t reg)
{
  if (pmicEspera(0) < 0) return -1;
  pon32(gPw, 0xa0, (reg >> 1) << 16);
  const int v = pmicEspera(6);
  if (v >= 0) pon32(gPw, 0xa8, 1);
  return v;
}
void pmicPon(uint32_t reg, uint32_t v)
{
  if (pmicEspera(0) < 0) return;
  pon32(gPw, 0xa0, 1u << 31 | (reg >> 1) << 16 | (v & 0xffff));
  pmicEspera(0);
}
void pmicBits(uint32_t reg, uint32_t m, uint32_t v) { const int a = pmicLee(reg); if (a >= 0) pmicPon(reg, (uint32_t(a) & ~m) | v); }
bool i2cFin()
{
  for (int i = 0; i < 3000; ++i) {
    const uint32_t e = lee32(gBus, 0xc) & 0x1f;
    if (e & 6) break;
    if (e & 1) return true;
    IODelay(10);
  }
  pon32(gBus, 0xc, 0x1f); pon32(gBus, 0x50, 1);
  return false;
}
void i2cBase(uint32_t control)
{
  static const uint32_t t[][2] = {{0x50, 1}, {0x40, 3}, {0x54, 0}, {0x20, 0x710}, {0x48, 0}, {0x1c, 2}, {0x28, 0x8001}};
  for (const auto &x : t) pon32(gBus, x[0], x[1]);
  pon32(gBus, 0x10, control); pon32(gBus, 0xc, 0x1f); pon32(gBus, 0x38, 1); pon32(gBus, 4, 0x6a << 1);
}
int cargadorLee(uint32_t r)
{
  i2cBase(0x3a); pon32(gBus, 0x14, 1); pon32(gBus, 0x6c, 1); pon32(gBus, 0x18, 2); pon32(gBus, 0, r); pon32(gBus, 0x24, 1);
  if (!i2cFin()) return -1;
  const int d = int(lee32(gBus, 0) & 0xff); pon32(gBus, 0xc, 0x1f);
  return d;
}
bool cargadorPon(uint32_t r, uint32_t v)
{
  i2cBase(0x28); pon32(gBus, 0x14, 2); pon32(gBus, 0x18, 1); pon32(gBus, 0, r); pon32(gBus, 0, v); pon32(gBus, 0x24, 1);
  const bool ok = i2cFin(); pon32(gBus, 0xc, 0x1f);
  return ok;
}
uint32_t bateriaMv()
{
  uint32_t suma = 0, n = 0;
  for (int k = 0; k < 4; ++k) {
    pmicBits(0x758, 0x10, 0x10);
    const int l = pmicLee(0x76e);
    if (l < 0) continue;
    pmicPon(0x76e, uint32_t(l) & ~128u); pmicPon(0x76e, uint32_t(l) | 128u);
    for (int i = 0; i < 20; ++i) {
      IOSleep(2);
      const int v = pmicLee(0x714);
      if (v >= 0 && (v & 0x8000)) { suma += uint32_t(v) & 0x7fff; ++n; break; }
    }
  }
  return n ? suma / n * 225 / 1024 : 0;              // 4 x 1800 mV / 32768
}
void cargador(void *arg, wait_result_t)
{
  bool pared = arg != nullptr, quitado = false;
  pmicPon(0x8000, 0x430d); pmicPon(0x803c, 1);       // mantenerse encendida sin el cable, igual que el arranque de fabrica
  for (uint32_t n = 0;; ++n) {                       // una vuelta cada segundo
    const int c = pmicLee(0);
    const bool cable = c >= 0 && (c >> 5 & 1);
    bool cambio = false;
    if (c >= 0 && !cable) quitado = true;
    if (cable && quitado) { quitado = false; pared = true; cambio = true; }
    if (cable && (cambio || n % 10 == 0)) {
      pon32(gInfra, 0x84, 1u << 13);                 // reloj del bus
      const bool ok = cargadorPon(6, 0x70) && cargadorPon(1, pared ? 0xf8 : 0x78) && cargadorPon(5, 0x03) && cargadorPon(2, 0x8e)
        && cargadorPon(4, pared ? 0x52 : 0x32) && cargadorPon(0, 0xc0);
      IOSleep(200);
      k10_cargador_estado = ok ? cargadorLee(0) : -1;
    } else if (!cable) k10_cargador_estado = -1;
    if (n % 60 == 5) {
      static const char *const e[] = {"NO CARGA", "CARGANDO", "LLENA", "FALLA"};
      const int s = k10_cargador_estado;
      k10_bateria_mv = bateriaMv();
      IOLog("k10 bateria: %u mV, cable %s, %s (%x)%s\n", k10_bateria_mv, cable ? "si" : "no", s < 0 ? "sin cargador" : e[s >> 4 & 3], unsigned(s) & 0xff, pared ? ", pared" : "");
    }
    IOSleep(1000);
  }
}
}
static void k10_cargador_inicia()
{
  unsigned modo = 1;
  PE_parse_boot_argn("k10-carga", &modo, sizeof(modo));
  if (!modo) return;
  gBus = reinterpret_cast<volatile uint8_t *>(ml_io_map(0x11009000, 0x1000));
  gPw = reinterpret_cast<volatile uint8_t *>(ml_io_map(0x1000d000, 0x1000));
  gInfra = reinterpret_cast<volatile uint8_t *>(ml_io_map(0x10001000, 0x1000));
  if (!gBus || !gPw || !gInfra) { IOLog("k10 bateria: sin acceso al cargador\n"); return; }
  thread_t t = nullptr;
  if (kernel_thread_start(cargador, modo == 2 ? &gBus : nullptr, &t) == KERN_SUCCESS) thread_deallocate(t);
}
