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
extern "C" void unixnu_board_init(void)
{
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
